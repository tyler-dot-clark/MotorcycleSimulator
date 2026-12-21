#pragma once

#include "CrashBody.h"
#include "CrashCues.h"

// Fixed-step observer. Neither contact grouping nor gain affects the solver.
struct FCrashSound
{
	using ESurface=FlintContact::ESurface;
	using EPart=FCrashBody::EPart;
	using FCue=FlintContact::FCue;
	static_assert(uint8(EPart::FrontWheel)==uint8(FlintContact::EPart::FrontWheel) &&
		uint8(EPart::RearWheel)==uint8(FlintContact::EPart::RearWheel) &&
		uint8(EPart::Frame)==uint8(FlintContact::EPart::Frame) &&
		uint8(EPart::Bar)==uint8(FlintContact::EPart::Bar) &&
		uint8(EPart::Mirror)==uint8(FlintContact::EPart::Mirror) &&
		uint8(EPart::Fork)==uint8(FlintContact::EPart::Fork));
	FlintContact::FHistory Hits;
	uint32 Generation=0, Evidence=0, Splashes=0;
	double PeakMps=0.;
	float Scrape=0, GrassDrag=0, GravelDrag=0, MetalDrag=0, WoodDrag=0, StoneDrag=0, BarrierDrag=0;

	void Reset()
	{
		const uint32 Next=Generation+1;
		*this=FCrashSound{};
		Generation=Next;
	}
	void Advance(double Dt)
	{
		Hits.Seconds+=Dt;
		CurrentWet=INDEX_NONE;
		Groups=0;
		LoadNs=SlideNs=0.;
		Scrape=GrassDrag=GravelDrag=MetalDrag=WoodDrag=StoneDrag=BarrierDrag=0.f;
	}
	void Contact(const FCrashBody::FEvent& E)
	{
		++Evidence;
		PeakMps=FMath::Max(PeakMps,E.NormalMps);
		if (E.bBed) return;
		if (E.bWater)
		{
			FCue Wet{Hits.Seconds,.30f+.70f*Level(E.NormalMps),Slip(E.SlipMps),ESurface::Water};
			if (CurrentWet==INDEX_NONE)
			{
				++Splashes;
				CurrentWet=Hits.Total%Hits.Capacity;
				Hits.Add(Wet);
			}
			else if (Hits.Events[CurrentWet].Strength<Wet.Strength) Hits.Events[CurrentWet]=Wet;
			return;
		}
		LoadNs+=E.NormalNs;
		SlideNs+=E.NormalNs*E.SlipMps;
		// Each probe already represents all solver iterations. Include the
		// signed work of supporting probes on this surface before rectifying.
		const auto Kind=E.bObstacle ? E.Material : E.bGrass ? ESurface::Turf :
			E.bGravel ? ESurface::Gravel : ESurface::Pavement;
		int32 I=0;
		for (;I<Groups;++I)
			if (Cluster[I].Kind==Kind && Cluster[I].Object==E.ObjectId) break;
		if (I==Groups)
		{
			if (Groups==int32(sizeof(Cluster)/sizeof(*Cluster))) return;
			auto& Fresh=Cluster[Groups++];
			Fresh={};
			Fresh.Kind=Kind;
			Fresh.Object=E.ObjectId;
		}
		auto& G=Cluster[I];
		G.Joules+=E.WorkJ;
		G.SupportNs+=E.NormalNs;
		if (!E.bStrike || E.NormalNs<=0.) return;
		G.NormalNs+=E.NormalNs;
		const double Weight=E.NormalNs*E.NormalMps;
		if (Weight>G.Strongest)
		{
			G.Strongest=Weight;
			G.Piece=E.Part;
			G.Closing=E.NormalMps;
			G.SlipMps=E.SlipMps;
		}
	}
	void Glance(double Closing,double SlipMps,ESurface Kind=ESurface::Steel,EPart Part=EPart::Bar,uint32 ObjectId=0)
	{
		++Evidence;
		PeakMps=FMath::Max(PeakMps,Closing);
		const float Rub=Drag(SlipMps)*float(FMath::SmoothStep(.015,.38,Closing));
		if (Kind==ESurface::Steel) MetalDrag=Rub;
		else if (Kind==ESurface::Wood) WoodDrag=Rub;
		else if (Kind==ESurface::Stone) StoneDrag=Rub;
		else BarrierDrag=Rub;
		if (Closing>.12 && (Hits.Seconds-LastGlance>.10 || Kind!=LastKind))
			Hits.Add({Hits.Seconds,.36f*Level(Closing),Slip(SlipMps),Kind,uint8(Part),0.f,float(Closing),0.f,ObjectId});
		LastGlance=Hits.Seconds;
		LastKind=Kind;
	}
	// Called only on a confirmed visual overlap. The brush never supports
	// the body and is independent of the impact cooldown and engine state.
	void Brush(double SpeedMps)
	{
		if (SpeedMps<.8 || Hits.Seconds-LastBrush<.08) return;
		Hits.Add({Hits.Seconds,.10f+.83f*Slip(SpeedMps),Slip(SpeedMps),ESurface::Brush});
		LastBrush=Hits.Seconds;
	}
	void Surface(const FCrashBody& B,double Dt)
	{
		FinishSolids();
		if (!B.bCrashed || B.bSleeping || B.bStranded || B.bSubmerged)
		{
			Gain=0.f;
			return;
		}
		// Last terrain probe support alone misses the rail when airborne.
		// Integrate only loaded contacts. Additional pressure saturates at
		// roughly one static load over 1/120 s, independent of solver count.
		const float Pressure=float(FMath::Sqrt(FMath::Clamp(LoadNs/20.,0.,1.)));
		const float Target=LoadNs>0. ? Pressure*Drag(SlideNs/LoadNs) : 0.f;
		const double Time=LoadNs>0. ? (Target>Gain ? .018 : .080) : .022;
		Gain+=float(1.-FMath::Exp(-Dt/Time))*(Target-Gain);
		if (Gain<.0001f) Gain=0.f;
		if (LoadNs<=0.) return;
		// A rolling sweep may precede the rigid body's first partial
		// Step. That Step resets the body's shares, so weight *all*
		// contacts forwarded this tick, including the initial obstacle.
		for (int32 I=0;I<Groups;++I)
		{
			const float Share=Gain*float(Cluster[I].SupportNs/LoadNs);
			switch (Cluster[I].Kind)
			{
			case ESurface::Turf: GrassDrag+=Share; break;
			case ESurface::Gravel: GravelDrag+=Share; break;
			case ESurface::Steel: MetalDrag+=Share; break;
			case ESurface::Wood: WoodDrag+=Share; break;
			case ESurface::Stone: StoneDrag+=Share; break;
			case ESurface::Barrier: BarrierDrag+=Share; break;
			case ESurface::Pavement: Scrape+=Share; break;
			default: break;
			}
		}
	}
#if WITH_DEV_AUTOMATION_TESTS
	static bool Verify();
	void ReviewStrike(const FCrashBody::FEvent& E)
	{
		Contact(E);
		FinishSolids();
	}
	void ReviewWheel(bool Severe)
	{
		FCrashBody::FEvent Hit;
		Hit.bStrike=Hit.bObstacle=true;
		Hit.Part=EPart::FrontWheel;
		Hit.Material=ESurface::Steel;
		Hit.NormalNs=Severe ? 6361. : 68.;
		Hit.NormalMps=Severe ? 24.16 : 1.8;
		Hit.WorkJ=Severe ? -68850. : -56.;
		Hit.SlipMps=Severe ? 5. : 0.;
		ReviewStrike(Hit);
	}
	void SeedPair()
	{
		Glance(.45,8.);
		Advance(.050);
		FCrashBody::FEvent Rail;
		Rail.bStrike=Rail.bObstacle=true;
		Rail.Material=ESurface::Steel;
		Rail.Part=EPart::Bar;
		Rail.NormalMps=16.;
		Rail.NormalNs=570.;
		Rail.WorkJ=-4380.;
		Rail.SlipMps=11.;
		Contact(Rail);
		FinishSolids();
	}
#endif

private:
	struct FGroup
	{
		ESurface Kind=ESurface::Pavement;
		EPart Piece=EPart::Frame;
		uint32 Object=0;
		double Joules=0., SupportNs=0., NormalNs=0., Closing=0., SlipMps=0., Strongest=0.;
	};
	struct FRecent
	{
		double Time=-1.;
		float Strength=0.f;
	};
	FGroup Cluster[8];
	FRecent Recent[int32(ESurface::Brush)+1];
	int32 Groups=0, CurrentWet=INDEX_NONE;
	double LastGlance=-1., LastBrush=-1., LoadNs=0., SlideNs=0.;
	ESurface LastKind=ESurface::Barrier;
	float Gain=0.f;

	static float Level(double Closing)
	{
		const double Speed=FMath::Max(0.,Closing);
		return float(FMath::Sqrt(Speed/(8.+Speed)));
	}
	static float Slip(double Mps) { return float(FMath::SmoothStep(0.,20.,Mps)); }
	static float Drag(double Mps)
	{
		return float(FMath::SmoothStep(.15,5.,Mps)*(.48+.52*FMath::SmoothStep(0.,24.,Mps)));
	}
	static FCue Impact(const FGroup& G,double Time)
	{
		// Tangential loss in a graze belongs mostly to the continuous bed.
		// Only the fraction comparable to normal collision energy drives a hit.
		const double Loss=FMath::Clamp(-G.Joules,0.,G.NormalNs*G.Closing);
		const float Force=float(FMath::Sqrt(G.NormalNs/(240.+G.NormalNs)));
		const float Energy=float(FMath::Sqrt(Loss/(1100.+Loss)));
		const float Weight=.44f*Force+.31f*Energy+.25f*Level(G.Closing);
		const bool Tire=G.Piece==EPart::FrontWheel || G.Piece==EPart::RearWheel;
		const float Scale=Tire ? .79f : G.Piece==EPart::Mirror ? .54f : G.Piece==EPart::Bar ? .90f : 1.f;
		const float Strength=Scale*Weight*float(FMath::SmoothStep(3.,32.,G.NormalNs));
		return {Time,Strength,Slip(G.SlipMps),G.Kind,uint8(G.Piece),float(G.NormalNs),float(G.Closing),float(Loss),G.Object};
	}
	void FinishSolids()
	{
		// A rail and the road can both matter in a single tick. Prefer two
		// different materials over adjacent pieces of the same guard rail.
		FCue First, Second;
		for (int32 I=0;I<Groups;++I)
		{
			if (Cluster[I].Strongest<=0.) continue;
			const FCue C=Impact(Cluster[I],Hits.Seconds);
			const auto& Last=Recent[int32(C.Surface)];
			const double Gap=C.Seconds-Last.Time;
			// Reject support chatter. A true secondary blow may break through
			// immediately if materially harder, even while the first tail plays.
			if (C.Strength<.047f || (Gap<.032 && C.Strength<=Last.Strength*1.22f) ||
				(Gap<.075 && C.Strength<.31f && C.Strength<=Last.Strength)) continue;
			if (C.Strength>First.Strength)
			{
				if (C.Surface!=First.Surface) Second=First;
				First=C;
			}
			else if (C.Surface!=First.Surface && C.Strength>Second.Strength) Second=C;
		}
		for (const FCue& C:{First,Second}) if (C.Strength>0.f)
		{
			Recent[int32(C.Surface)]={C.Seconds,C.Strength};
			Hits.Add(C);
		}
	}
};
