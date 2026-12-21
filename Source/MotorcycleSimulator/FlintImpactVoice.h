#pragma once

#include "CrashCues.h"
#include "FlintImpactBank.h"
#include "FlintMix.h"
#include <cmath>

// One short, damped mechanical response. All filters, exciter histories and
// debris seeds belong to this contact. The bird, wind and engine voices do
// not consume this random stream, even when several loads overlap.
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

		FMode Mass, Cradle, Bracket, Trim, Target, Skin, Panel, Rim;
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
		float Shell=0, Edge=0, Bite=0, Spall=0;
		float Fast=0, Mid=0, Slow=0, Chip=0, Step=0, Tail=0;
		float Dust=0, Collision=0, LooseDecay=0;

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
			const bool Front=Part==EPart::Fork || Part==EPart::Bar;
			const float Load=C.ImpulseNs/(C.ImpulseNs+460.f);
			const float Loss=C.LossJ/(C.LossJ+1200.f);
			const float Speed=C.ClosingMps/(C.ClosingMps+8.f);
			Shell=TrimHit ? .24f : Part==EPart::Bar ? .72f : 1.f;
			Edge=Tire ? .15f : TrimHit ? 1.35f : Front ? 1.13f : .87f;
			Bite=(.52f+.28f*Speed+.2f*Slip)*(Tire ? .60f : 1.f);
			Spall=.34f+.30f*Loss+.36f*Slip;
			// Loaded fork/case excites a dense low-mid stack. A more elastic
			// tire loses the upper snap. Broken trim has very little low body.
			const float Pitch=(Front ? 1.15f : Tire ? .84f : 1.f)*(1.10f-.19f*Load);
			const float Ring=(Tire ? .72f : 1.f)*(.78f+.31f*Load+.21f*Loss);
			Mass.Set(82.f*Vary()*Pitch,.037f*Ring,Dt);
			Cradle.Set(161.f*Vary()*Pitch,.022f*Ring,Dt);
			Bracket.Set(303.f*Vary()*Pitch,.016f*Ring,Dt);
			Trim.Set((TrimHit ? 1550.f : Front ? 883.f : 647.f)*Vary(),.016f*Ring,Dt);
			Panel.Set((Front ? 879.f : 507.f)*Vary(),.026f*Ring,Dt);
			Rim.Set((Surface==ESurface::Steel ? 1673.f : 1067.f)*Vary(),.034f*Ring,Dt);
			switch (Surface)
			{
			case ESurface::Steel: Target.Set(422.f*Vary(),.033f,Dt); Skin.Set(1070.f*Vary(),.043f,Dt); break;
			case ESurface::Wood: Target.Set(227.f*Vary(),.026f,Dt); Skin.Set(598.f*Vary(),.014f,Dt); break;
			case ESurface::Stone: Target.Set(416.f*Vary(),.024f,Dt); Skin.Set(1430.f*Vary(),.012f,Dt); break;
			case ESurface::Turf: Target.Set(114.f*Vary(),.022f,Dt); Skin.Set(213.f*Vary(),.013f,Dt); break;
			case ESurface::Gravel: Target.Set(209.f*Vary(),.014f,Dt); Skin.Set(902.f*Vary(),.009f,Dt); break;
			default: Target.Set(172.f*Vary(),.012f,Dt); Skin.Set(537.f*Vary(),.009f,Dt); break;
			}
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
			Collision=.58f+.42f*Loss;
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
			// Overlapping fragments disperse as the remaining energy decays.
			// Their impulses bend the resonators rather than replaying a clip.
			const bool Brush=Surface==ESurface::Brush;
			const bool Loose=Surface==ESurface::Gravel || Surface==ESurface::Turf || Surface==ESurface::Wood;
			const float Rate=Brush ? 172.f : Loose ? 223.f : 103.f;
			const bool LooseHit=Unit()<Dt*Rate*(.042f+Dust)*(Brush ? 1.f : Spall);
			const float ChipHit=LooseHit ? .32f+.68f*Unit() : 0.f;
			Chip=LooseHit ? ChipHit : Chip*(1.f-Dt*(Brush ? 170.f : 205.f));
			const float Onset=Attack==0.f ? Strength : 0.f;
			Attack+=(1.f-Attack)*Dt*1370.f;
			const float Snap=Sharp*Attack, Rub=Low*Attack;
			Sharp*=Step;
			Low*=Tail;
			const float Trail=Attack*Dust*Strength;
			Dust*=LooseDecay;
			if (Brush)
				return (.48f*Crunch+.29f*Fibre+.35f*Slow)*(.22f+.67f*Chip)*Rub*
					std::fmin(1.f,(1.f-Sharp/std::fmax(Strength,.00001f))*1.9f)*FlintMix::Level(Levels,Layer::Foliage);

			const float Shake=ChipHit*Trail*(2.f*Unit()-1.f);
			const float Tear=Trail*Chip;
			const float Force=.59f*Onset+.082f*Noise*Snap+.061f*Noise*Rub;
			const float Crack=.67f*Onset+(.13f*Snap+.034f*Rub)*(2.f*Unit()-1.f);
			const float Deep=Mass.Next(Force+.22f*Shake);
			const float Box=Cradle.Next(Crack+.14f*Shake);
			const float Joint=Bracket.Next(Force-.39f*Shake);
			const float Hardware=Trim.Next(Crack+.79f*Shake);
			const float Flap=Panel.Next((.051f*Rub+.115f*Tear)*(2.f*Unit()-1.f)+.9f*Shake);
			const float RimHit=Rim.Next((.11f*Tear+.02f*Rub)*(2.f*Unit()-1.f)-.63f*Shake);
			const float Chassis=Shell*(.112f*Deep+.070f*Box+.051f*Joint+.50f*Slow*Rub)
				+Edge*(.053f*Hardware+Collision*(.061f*Flap+.032f*RimHit)
					+.29f*Crunch*(Snap+Tear)+.34f*Fibre*(Snap+Tear));

			const float Load=Target.Next(Force+.16f*Shake);
			const float Grain=Skin.Next(Crack+.58f*Shake);
			float Detail=0.f, Bus=Impacts;
			switch (Surface)
			{
			case ESurface::Steel:
				// Beam flex plus a shorter metallic edge and abrasive burst.
				Detail=.054f*Load+.045f*Grain+.065f*RimHit+.46f*Fibre*(Snap+.84f*Tear)+.53f*Crunch*Rub;
				break;
			case ESurface::Wood:
				Detail=.11f*Load+.044f*Grain+.88f*Crunch*(Snap+.42f*Rub)+.72f*Fibre*Tear;
				break;
			case ESurface::Stone:
				Detail=.073f*Load+.055f*Grain+.42f*Fibre*Snap+.20f*Crunch*Rub;
				break;
			case ESurface::Turf:
				Detail=.11f*Load+.038f*Grain+(.72f*Slow+.42f*Crunch+.28f*Chip*Fibre)*Rub+.57f*Tear*Crunch;
				Bus=FlintMix::Level(Levels,Layer::Grass);
				break;
			case ESurface::Gravel:
				Detail=.086f*Load+.068f*Grain+(.42f*Crunch+.30f*Slow)*Rub+.81f*Tear*Fibre;
				Bus=FlintMix::Level(Levels,Layer::Gravel);
				break;
			case ESurface::Pavement:
				Detail=.088f*Load+.029f*Grain+.42f*Crunch*Rub+.21f*Fibre*(Snap+.17f*Chip*Rub);
				break;
			default: Detail=.046f*Load+.16f*Crunch*Rub; break;
			}
			// Fade the very last displaced particles before freeing the voice.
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
