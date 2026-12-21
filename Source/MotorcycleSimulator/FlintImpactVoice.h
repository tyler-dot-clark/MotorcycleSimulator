#pragma once

#include "CrashCues.h"
#include "FlintImpactBank.h"
#include "FlintMix.h"
#include <cmath>

// One short low thump and a filtered surface burst. No independently
// ringing hardware or random secondary impacts in a dry contact.
namespace FlintEnvironment
{
	struct FImpactVoice
	{
		using ESurface=FlintContact::ESurface;
		using EPart=FlintContact::EPart;

		// Unit impulse yields sin(w*t)*exp(-t/Decay). Only Set uses trig.
		struct FMode
		{
			float A=0,B=0,Drive=0,X=0,Y=0;
			void Set(float Hz,float Decay,float Dt)
			{
				const float Angle=6.2831853f*Hz*Dt, Pole=std::exp(-Dt/Decay);
				A=2.f*Pole*std::cos(Angle);
				B=Pole*Pole;
				Drive=std::sin(Angle);
			}
			float Next(float Excitation)
			{
				const float Z=A*X-B*Y+Drive*Excitation;
				Y=X;
				X=Z;
				return Z;
			}
		};

		FMode Mass;
		FlintMix::FRecordedHit Recorded;
#if WITH_DEV_AUTOMATION_TESTS
		float BikeSample=0, SurfaceSample=0;
#endif
		ESurface Surface=ESurface::Barrier;
		std::uint32_t Seed=0;
#if WITH_DEV_AUTOMATION_TESTS
		std::uint32_t Pending=0;
#endif
		int Delay=0;
		float Low=0, Sharp=0, Attack=0, Slip=0, Strength=0;
		float Shell=0, Bite=0;
		float Fast=0, Mid=0, Slow=0, Chip=0, Step=0, Tail=0;
		float Dust=0, LooseDecay=0;

		float Unit()
		{
			Seed=Seed*1664525u+1013904223u;
			return float(Seed>>8)*(1.f/16777216.f);
		}
		float Vary() { return .82f+.36f*Unit(); }

		void Start(const FlintContact::FCue& C,float Dt,int Wait,std::uint32_t Key)
		{
			*this=FImpactVoice{};
			Surface=C.Surface;
			Strength=Low=Sharp=C.Strength;
			Delay=Wait;
			Slip=C.Slip;
			Seed=Key;
			if (Surface==ESurface::Water) return;

			const auto Part=EPart(C.Part);
			const bool Tire=Part==EPart::FrontWheel || Part==EPart::RearWheel;
			const bool TrimHit=Part==EPart::Mirror;
			const float Load=C.ImpulseNs/(C.ImpulseNs+460.f);
			Shell=TrimHit ? .18f : Part==EPart::Bar ? .72f : 1.f;
			Bite=(.56f+.24f*Slip)*(Tire ? .48f : 1.f);
			Mass.Set((88.f-17.f*Load)*Vary(),.013f+.005f*Load,Dt);
			Step=1.f-Dt*(Tire ? 78.f : TrimHit ? 206.f : 125.f);
			Tail=1.f-Dt*(29.f-10.f*Strength);
			Chip=1.f;
			if (Surface==ESurface::Brush)
			{
				// Let the canopy rise into a rustle rather than repeating a
				// hard transient on every new sample of the same shrub.
				Step=1.f-Dt*(24.f+18.f*Unit());
				Tail=1.f-Dt*(13.f+5.f*Unit());
				Chip=.06f;
			}
			Dust=Strength;
			LooseDecay=1.f-Dt*(12.f-5.f*Strength);
		}

		float Next(float Dt,float Ratio,const FlintMix::FLevels& Levels)
		{
			using Layer=FlintMix::ELayer;
			const float Impacts=FlintMix::Level(Levels,Layer::Impacts);
			const float Noise=2.f*Unit()-1.f;
			Fast+=.42f*Ratio*(Noise-Fast);
			Mid+=.14f*Ratio*(Fast-Mid);
			Slow+=.035f*Ratio*(Mid-Slow);
			const float Fibre=Fast-Mid;
			const float Crunch=Mid-Slow;
			const bool Brush=Surface==ESurface::Brush;
			const float Onset=Attack==0.f ? Strength : 0.f;
			Attack+=(1.f-Attack)*Dt*1370.f;
			const float Snap=Sharp*Attack, Rub=Low*Attack;
			Sharp*=Step;
			Low*=Tail;
			if (Brush)
			{
				const bool Leaf=Unit()<Dt*172.f*(.042f+Dust);
				Chip=Leaf ? .32f+.68f*Unit() : Chip*(1.f-Dt*170.f);
				Dust*=LooseDecay;
				return (.48f*Crunch+.29f*Fibre+.35f*Slow)*(.22f+.67f*Chip)*Rub*
					std::fmin(1.f,(1.f-Sharp/std::fmax(Strength,.00001f))*1.9f)*FlintMix::Level(Levels,Layer::Foliage);
			}

			// Keep the fundamental under recorded hits. The fallback uses
			// broadband texture only during the attack, never a ticking tail.
			const float Chassis=Shell*(.145f*Mass.Next(Onset)+.56f*Slow*Rub);
			float Detail=0.f, Bus=Impacts;
			switch (Surface)
			{
			case ESurface::Steel: Detail=.58f*Fibre*Snap+.49f*Crunch*Rub; break;
			case ESurface::Wood: Detail=.92f*Crunch*Snap+.63f*Slow*Rub; break;
			case ESurface::Stone: Detail=.41f*Fibre*Snap+.37f*Crunch*Rub; break;
			case ESurface::Turf:
				Detail=(.91f*Slow+.28f*Crunch)*Rub;
				Bus=FlintMix::Level(Levels,Layer::Grass);
				break;
			case ESurface::Gravel:
				Detail=.42f*Fibre*Snap+.51f*Crunch*Rub;
				Bus=FlintMix::Level(Levels,Layer::Gravel);
				break;
			default: Detail=.37f*Crunch*Snap+.47f*Slow*Rub; break;
			}
			const float TailGain=Low<.0015f ? Low/.0015f : 1.f;
			const float Bike=Impacts*Recorded.Bike.Read();
			const float Material=Bus*Recorded.Surface.Read();
#if WITH_DEV_AUTOMATION_TESTS
			BikeSample=Bike;
			SurfaceSample=Material;
#endif
			return (Impacts*Chassis*Recorded.ShellMix+Bus*Bite*Detail*Recorded.DetailMix)*TailGain+Bike+Material;
		}
	};
}
