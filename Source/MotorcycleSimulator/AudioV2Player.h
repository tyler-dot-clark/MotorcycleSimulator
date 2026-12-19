#pragma once

#include "EngineVoicePreview.h"
#include "AudioV2Settings.h"

namespace EngineVoice
{
	// Immutable PCM belongs to the feed. All cursors, envelopes and trigger
	// history belong to one generator. No disk or game-thread reads in Mix.
	struct FAudioV2Player
	{
		// State-variable filter. Constant Butterworth low pass for exhaust
		// depth and a narrow tracking cut for the synthetic eighth harmonic.
		struct FVoiceFilter
		{
			float A1, A2, A3, S1 = 0.f, S2 = 0.f;
			explicit FVoiceFilter(float Rate) { Tune(Rate, 220.f, 1.41421356f); }
			void Tune(float Rate, float Hz, float InverseQ)
			{
				const float G = FMath::Tan(UE_PI * Hz / Rate);
				A1 = 1.f / (1.f + G * (G + InverseQ));
				A2 = G * A1;
				A3 = G * A2;
			}
			float Step(float Input, bool bBand = false)
			{
				const float Delta = Input - S2;
				const float Band = A1 * S1 + A2 * Delta;
				const float Low = S2 + A2 * S1 + A3 * Delta;
				S1 = 2.f * Band - S1;
				S2 = 2.f * Low - S2;
				return bBand ? Band : Low;
			}
		};
		FVoiceFilter RecordedDepth, BodyDepth, Whine;
		static constexpr float InverseWhineQ = 1.f / 5.f;
		explicit FAudioV2Player(float Rate) : RecordedDepth(Rate), BodyDepth(Rate), Whine(Rate) {}

		struct FCursor
		{
			double Frame = 0.;
			float Target = 0.f, Weight = 0.f;
		};
		FCursor Voices[FPreviewBank::MaxLoops];
		FAudioV2Settings Current, Goal;
		float Wet = 0.f, Blend = 0.f, Pump = 1.f;
		float BodyDC = 0.f, Bass = 0.f;
		int32 NextUpdate = 0, PreviousGear = -1;
		bool bPulled = false, bMoving = false;
		float EventGain = 1.f;
		double Shift = -1., Lever = -1.;

		static uint64 Encode(const FAudioV2Settings& Settings)
		{
			uint64 Bits = Settings.bEnabled ? 1 : 0;
			for (const auto& Channel : AudioV2Menu::Channels)
			{
				const float Value = Settings.*Channel.Member;
				const float Safe = FMath::IsFinite(Value) ? FMath::Clamp(Value, 0.f, 2.f) : 1.f;
				Bits = (Bits << 8) | uint64(FMath::RoundToInt(Safe * 100.f));
			}
			return Bits;
		}

		void BeginBlock(uint64 Bits, int32 Gear, float Clutch, bool bRunning, bool bInMotion)
		{
			for (int32 I = UE_ARRAY_COUNT(AudioV2Menu::Channels)-1; I >= 0; --I)
			{
				Goal.*AudioV2Menu::Channels[I].Member = .01f * float(Bits & 255);
				Bits >>= 8;
			}
			Goal.bEnabled = Bits != 0;
			bMoving = bInMotion;
			if (!bRunning || !Goal.bEnabled)
			{
				PreviousGear = -1;
				Shift = Lever = -1.;
				return;
			}
			if (PreviousGear < 0) bPulled = Clutch > .5f;
			else
			{
				if (!bMoving && Gear != PreviousGear && Shift < 0.) Shift = 0.;
				if (Clutch > .7f) bPulled = true;
				if (bPulled && Clutch < .28f)
				{
					if (!bMoving && Lever < 0.) Lever = 0.;
					bPulled = false;
				}
			}
			PreviousGear = Gear;
		}

		// V2 bank load labels denote separate families, not measured torque.
		// .95 = stationary blips, .42 = accelerating, 0 = light drive, negative = lift.
		void TargetWeights(const FPreviewBank& Bank, float Rpm, float Gas, float Load)
		{
			const float Drive = FMath::SmoothStep(.003f,.029f,Load);
			const float Brake = FMath::SmoothStep(.005f,.11f,-Load) * (1.f-Gas);
			const float Pull = FMath::SmoothStep(.13f,.39f,Load) * FMath::SmoothStep(.12f,.46f,Gas);
			const float Free = 1.f-FMath::SmoothStep(.001f,.011f,FMath::Abs(Load));
			float Total = 0.f;
			for (int32 I = 0; I < Bank.Loops.Num(); ++I)
			{
				const auto& Loop = Bank.Loops[I];
				const float Distance = FMath::Abs(Rpm / Loop.Rpm - 1.f);
				const float Band = 1.f - FMath::SmoothStep(.035f,.29f,Distance);
				float Weight;
				if (Loop.Load >= .9f) Weight = Free * .70f;
				else if (Loop.Load < 0.f) Weight = Brake;
				else if (Loop.Load == 0.f) Weight = Drive * (1.f - Pull);
				else Weight = Drive * (.38f + .62f * Pull);
				// Harsher wind at the top of the road takes. Trust the aligned
				// exhaust cycles less and carry more live synthesis into the cut.
				Voices[I].Target = Band * Weight;
				Total += Voices[I].Target;
			}
			const float Gain = (.82f - .22f * FMath::SmoothStep(6400.f,9800.f,Rpm)) / FMath::Max(1.f,Total);
			for (int32 I = 0; I < Bank.Loops.Num(); ++I) Voices[I].Target *= Gain;
		}

		static float OneShot(const FRecording& Clip, double& Frame, double Step)
		{
			if (Frame < 0.) return 0.f;
			const int32 End = Clip.PCM.Num();
			const float Value = Clip.Read(Frame, End, 0);
			Frame += Step;
			if (Frame >= End) Frame = -1.;
			return Value;
		}

		float Mix(const FPreviewBank& Bank, float Dry, float Rpm, float Gas, float Load, float Rate,
			bool bRunning, bool bCut, float Body, float Intake, float Mechanical, float Stroke)
		{
			const float Slew = 85.f/Rate;
			Wet += ((Goal.bEnabled ? 1.f : 0.f) - Wet) * Slew;
			if (!Goal.bEnabled && Wet < .00001f) Wet = 0.f;
			for (const auto& Channel : AudioV2Menu::Channels)
			{
				float& Value = Current.*Channel.Member;
				Value += (Goal.*Channel.Member - Value) * Slew;
			}
			if (--NextUpdate <= 0)
			{
				TargetWeights(Bank, Rpm, Gas, Load);
				// Eight cycles per two revolutions. Track shaft speed, even
				// during a clutch pull, with coefficients updated at 1 kHz.
				Whine.Tune(Rate, FMath::Max(100.f, Rpm / 15.f), InverseWhineQ);
				NextUpdate = FMath::Max(1,int32(Rate*.001f));
			}
			const double Step = 48000. / Rate;
			Pump += ((bCut ? .42f : 1.f) - Pump) * (350.f/Rate);
			float Tape = 0.f, Sum = 0.f;
			for (int32 I = 0; I < Bank.Loops.Num(); ++I)
			{
				auto& V = Voices[I];
				const auto& Loop = Bank.Loops[I];
				const int32 End = Loop.Samples.PCM.Num();
				V.Weight += (V.Target - V.Weight) * (65.f/Rate);
				if (V.Weight < .00001f && V.Target == 0.f) V.Weight = 0.f;
				if (V.Weight > 0.f)
				{
					Tape += V.Weight * Loop.Gain * Loop.Samples.Read(V.Frame,End,0);
					Sum += V.Weight;
				}
				// Pitch follows the actual shaft. Keep all banks in phase even when muted.
				V.Frame += Rpm * Step / Loop.Rpm;
				if (V.Frame >= End) V.Frame -= End;
			}
			const float Window = bRunning ? FMath::SmoothStep(1550.f,2220.f,Rpm) : 0.f;
			const float Brake = FMath::SmoothStep(.005f,.12f,-Load) * (1.f-Gas);
			const float Level = Current.Recordings * Pump;
			Blend = Sum * Level * Window * Wet;
			BodyDC += (Body - BodyDC) * (146.f/Rate);
			Bass += (Body - BodyDC - Bass) * (1160.f/Rate);
			const float LowTape = RecordedDepth.Step(Tape);
			const float LowBody = BodyDepth.Step(Bass);
			// Consume edges even while rolling. Fade any stationary tail over
			// 4 ms as we pull away, then discard it so it cannot return at a stop.
			EventGain = FMath::Clamp(EventGain + (bMoving ? -250.f : 250.f) / Rate, 0.f, 1.f);
			if (EventGain == 0.f) Shift = Lever = -1.;
			const float Events = EventGain * (.070f * OneShot(Bank.Shift.Samples,Shift,Step)
				+ .026f * OneShot(Bank.Lever.Samples,Lever,Step));
			if (Wet == 0.f || (Window == 0.f && Events == 0.f))
			{
				Whine.S1 = Whine.S2 = 0.f;
				return Dry;
			}

			// Preserve the base synth's continuously evolving phase and dynamics.
			// Shape its bands independently, then mix measured pulses before the final rider volume.
			const float Recorded = .10f * Tape + (.26f + .64f * Current.Exhaust) * LowTape;
			const float Upper = FMath::SmoothStep(4700.f,8650.f,Rpm);
			const float Tuned = Dry * (1.f - .54f * FMath::Min(1.f,Sum * Level))
				+ (.31f * Current.Exhaust - .215f) * LowBody + (.079f + .04f*Upper) * Stroke
				+ (.44f * Current.Intake - .38f - .15f*Upper) * Intake
				+ (1.65f * Current.Mechanical - 1.f) * Mechanical
				+ Recorded * Level * (1.f + .23f * Upper);
			const float Cut = .80f * FMath::SmoothStep(3300.f,4800.f,Rpm) * InverseWhineQ;
			const float Mix = (Tuned - Cut * Whine.Step(Tuned,true)) * (1.f + Brake * (.68f*Current.Overrun - .58f));
			const float Joint = FMath::Lerp(Dry,Mix,Window) + Events * Current.Events;
			// Unity through the usual range. Round off exceptional layered peaks.
			const float Excess = FMath::Max(0.f,FMath::Abs(Joint)-.73f);
			const float Limited = Excess > 0.f ? FMath::Sign(Joint) * (.73f + Excess/(1.f+4.f*Excess)) : Joint;
			return FMath::Lerp(Dry,Limited,Wet);
		}
	};
}
