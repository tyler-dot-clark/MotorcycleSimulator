#pragma once

#include "CrashBody.h"
#include "CrashCues.h"

// Fixed-step observer. The ride retains the physical event stream and haptic
// policy independently. This captures the audible onsets and sliding state.
struct FCrashSound
{
	using ESurface=FlintContact::ESurface;
	FlintContact::FHistory Hits;
	uint32 Generation=0, Evidence=0, Splashes=0;
	double PeakMps=0.;
	float Scrape=0, GrassDrag=0, GravelDrag=0, MetalDrag=0;

	void Reset()
	{
		const uint32 Next=Generation+1;
		*this=FCrashSound{};
		Generation=Next;
	}
	void Advance(double Dt)
	{
		Hits.Seconds+=Dt;
		CurrentSolid=CurrentWet=INDEX_NONE;
		Scrape=GrassDrag=GravelDrag=MetalDrag=0.f;
	}
	void Contact(const FCrashBody::FEvent& E)
	{
		++Evidence;
		PeakMps=FMath::Max(PeakMps,E.NormalMps);
		if (E.bBed) return;
		if (E.bWater)
		{
			if (CurrentWet==INDEX_NONE) ++Splashes;
			Add(ESurface::Water,.30f+.70f*Level(E.NormalMps),E.SlipMps);
			return;
		}
		// Loads and sustained sliding are audible through Surface. Do not
		// retrigger one-shots as grounded probes exchange support.
		if (!E.bStrike) return;
		const bool Tire=E.Part==FCrashBody::EPart::FrontWheel || E.Part==FCrashBody::EPart::RearWheel;
		const float Weight=.66f+.34f*float(FMath::Sqrt(E.NormalNs/(100.+E.NormalNs)));
		const float Strength=Level(E.NormalMps)*Weight*(Tire ? .68f : 1.f);
		Add(E.bObstacle ? ESurface::Barrier : E.bGrass ? ESurface::Turf :
			E.bGravel ? ESurface::Gravel : ESurface::Pavement,Strength,E.SlipMps);
	}
	void Glance(double Closing,double SlipMps,ESurface=ESurface::Steel,FCrashBody::EPart=FCrashBody::EPart::Bar,uint32=0)
	{
		++Evidence;
		PeakMps=FMath::Max(PeakMps,Closing);
		MetalDrag=Drag(SlipMps);
		if (Closing>.12 && Hits.Seconds-LastGlance>.10)
			Add(ESurface::Barrier,.50f*Level(Closing),SlipMps);
		LastGlance=Hits.Seconds;
	}
	void Surface(const FCrashBody& B,double Dt)
	{
		if (!B.bCrashed || B.bSleeping || B.bStranded || B.bSubmerged)
		{
			Gain=0.f;
			return;
		}
		// As a sliding bike rocks, mostly rolling tires can briefly take
		// the entire load. Follow that envelope at the simulation rate to
		// avoid sampling a single probe's quieter step for a whole frame.
		const float Target=B.bSupported ? Drag(B.SlipMps) : 0.f;
		const double Time=B.bSupported ? (Target>Gain ? .035 : .080) : .022;
		Gain+=float(1.-FMath::Exp(-Dt/Time))*(Target-Gain);
		if (Gain<.0001f) Gain=0.f;
		if (!B.bSupported) return;
		GrassDrag=Gain*B.GrassShare;
		GravelDrag=Gain*B.GravelShare;
		MetalDrag=Gain*(B.MetalShare+B.BarrierShare+B.WoodShare+B.StoneShare);
		Scrape=FMath::Max(0.f,Gain-GrassDrag-GravelDrag-MetalDrag);
	}
#if WITH_DEV_AUTOMATION_TESTS
	static bool Verify();
	void SeedPair()
	{
		// Mimic delivery of two events from the same long frame. Only the
		// timestamp advances. No movement, clock or actor state is changed.
		Glance(.45,8.);
		Advance(.050);
		FCrashBody::FEvent Rail;
		Rail.bStrike=Rail.bObstacle=true;
		Rail.Part=FCrashBody::EPart::Bar;
		Rail.NormalMps=16.;
		Rail.NormalNs=570.;
		Rail.SlipMps=11.;
		Contact(Rail);
	}
#endif

private:
	int32 CurrentSolid=INDEX_NONE, CurrentWet=INDEX_NONE;
	double LastGlance=-1., LastSolid=-1.;
	float LastStrength=0.f, Gain=0.f;

	static float Level(double Closing)
	{
		// Soft saturation with headroom above 12 m/s.
		const double Speed=FMath::Max(0.,Closing);
		return float(FMath::Sqrt(Speed/(8.+Speed)));
	}
	static float Drag(double SlipMps)
	{
		return float(FMath::SmoothStep(.15,5.,SlipMps)*(.48+.52*FMath::SmoothStep(0.,24.,SlipMps)));
	}
	void Add(ESurface Kind,float Strength,double SlipMps)
	{
		const bool Water=Kind==ESurface::Water;
		int32& Slot=Water ? CurrentWet : CurrentSolid;
		const FlintContact::FCue Cue{Hits.Seconds,Strength,float(FMath::SmoothStep(0.,20.,SlipMps)),Kind};
		if (Slot!=INDEX_NONE)
		{
			if (Strength<=Hits.Events[Slot].Strength) return;
			Hits.Events[Slot]=Cue;
		}
		else
		{
			// Cluster minor aftershocks only. Always admit a stronger response,
			// a separate heavy collision or the splash of a substantial entry.
			if (!Water && Strength<.36f && Strength<=LastStrength && Hits.Seconds-LastSolid<.075) return;
			Slot=Hits.Total%Hits.Capacity;
			Hits.Add(Cue);
		}
		if (!Water)
		{
			LastSolid=Hits.Seconds;
			LastStrength=Strength;
		}
	}
};
