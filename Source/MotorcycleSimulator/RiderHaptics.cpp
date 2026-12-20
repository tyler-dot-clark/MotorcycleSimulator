#include "RiderHaptics.h"
#include "AssistedRide.h"

namespace RiderFeedback
{
	// Normalized amplitude before the existing user gain. Time constants are
	// seconds. Frequencies are envelopes, not literal crank or wheel frequencies.
	constexpr float Engine=.24f, Drive=.24f, Overrun=.13f, Brake=.33f;
	constexpr float Gravel=.19f, Grass=.13f, Slide=.43f, Bump=.29f;
	constexpr float ShiftPeak=.54f, LandingPeak=.78f;
	constexpr float ShiftDecay=.047f, ImpactDecay=.109f, LandingDecay=.071f, BumpDecay=.043f;
	static float Unit(double X) { return FMath::Clamp(float(X),0.f,1.f); }

	static float Pulse(float& Phase, float Hz, float Dt)
	{
		Phase=FMath::Frac(Phase+Dt*Hz);
		return .5f-.5f*FMath::Cos(2.f*PI*Phase);
	}

	static float Slip(const FWheelEnd& Wheel, float SideRad, float SpeedWeight)
	{
		if (!Wheel.bContact) return 0.f;
		if (Wheel.bLocked || Wheel.bSpinning) return 1.f;
		// Positive tread slip is normal under power. Use relaxed slip near
		// the peak, rather than responding to each numerical slip spike.
		return SpeedWeight*FMath::Max(Unit((FMath::Abs(Wheel.PatchSlip)-.135)/.17),
			Unit((FMath::Abs(SideRad)-.14f)/.12f));
	}

	static float Weight(const FWheelEnd& Wheel, EWheelSurface Surface)
	{
		return Wheel.bContact && Wheel.Surface==Surface ? .5f : 0.f;
	}

	static void Approach(float& Value, float Target, float Dt)
	{
		Value+=(Target-Value)*(1.f-FMath::Exp(-Dt/(Target>Value ? .025f : .060f)));
		if (Value<.001f) Value=0.f;
	}
}

float FRiderHaptics::FContact::Touchdown(const FWheelEnd& End, float Dt)
{
	using namespace RiderFeedback;
	if (!End.bContact)
	{
		AirSeconds=FMath::Min(.5f,AirSeconds+Dt);
		GapM=FMath::Max(GapM,float(End.GapM));
		return 0.f;
	}
	// A light unloading or a single missing contact must not feel like a landing.
	const float Strength=Unit((AirSeconds-.035)/.085)*(.25f+.75f*Unit(GapM/.20+AirSeconds/.45));
	AirSeconds=GapM=0.f;
	return Strength;
}

FRiderHaptics::FMotors FRiderHaptics::Sample(const UAssistedRide& Ride, float Dt, float Gain)
{
	const auto& Hit=Ride.LastImpact();
	FFrame Frame;
	Frame.SpeedMps=Ride.GetSpeedKmh()/3.6f;
	Frame.FrontSlipRad=float(Ride.Balance().FrontSlipRad);
	Frame.RearSlipRad=float(Ride.Balance().RearSlipRad);
	Frame.ImpactSerial=Hit.Serial;
	Frame.ImpactMps=Hit.bScrape ? 0.f : float(Hit.NormalMps);
	Frame.bGrass=Hit.bGrass;
	Frame.bAirborne=Ride.IsAirborne();
	Frame.bCrash=Ride.IsFallen() || Ride.IsStranded();
	// Live motion reports impact severity separately. Its blocked flag can
	// flicker on mere scrapes, which should never send a full collision pulse.
	Frame.bBlocked=!Ride.UsesCoupled() && Ride.IsBlocked();
	return Mix(Frame,Ride.Shaft(),Ride.Wheels(),Dt,Gain);
}

FRiderHaptics::FMotors FRiderHaptics::Mix(const FFrame& Frame, const FManualState& Shaft,
	const FWheelState& Wheels, float Dt, float Gain)
{
	using namespace RiderFeedback;
	if (!(Dt>0.f && Dt<=.15f && Gain>0.f && Gain<=1.f))
	{
		Reset();
		return {};
	}
	Shift*=FMath::Exp(-Dt/ShiftDecay);
	Impact*=FMath::Exp(-Dt/ImpactDecay);
	Landing*=FMath::Exp(-Dt/LandingDecay);
	Compression*=FMath::Exp(-Dt/BumpDecay);
	if (bReady)
	{
		if (!Frame.bCrash && Gear!=Shaft.Gear) Shift=ShiftPeak;
		if (Serial!=Frame.ImpactSerial && Frame.ImpactMps>1.f)
		{
			const float Strength=(.20f+.80f*Unit((Frame.ImpactMps-1.f)/8.f))*(Frame.bGrass ? .70f : 1.f);
			Impact=FMath::Max(Impact,Strength);
		}
		else if (!bBlocked && Frame.bBlocked && !Frame.bCrash) Impact=FMath::Max(Impact,.63f);
	}
	bReady=true;
	Gear=Shaft.Gear;
	Serial=Frame.ImpactSerial;
	bBlocked=Frame.bBlocked;

	FMotors Bed;
	if (!Frame.bCrash)
	{
		const float Rpm=Unit((Shaft.Rpm-900.)/9100.);
		const float Load=Unit(FMath::Abs(Shaft.ClutchNm)/65.);
		const float Beat=Pulse(EngineCycles,2.4f+5.3f*Rpm,Dt);
		if (Shaft.bRunning && !Frame.bAirborne)
		{
			// Narrow beats at idle and light cruise, broader under actual load.
			const float Motor=Engine*(.22f+.40f*Rpm+.52f*Load)*Beat*FMath::Lerp(Beat,1.f,Load);
			Bed.Large=Motor*(1.f-.5f*Rpm);
			Bed.Small=Motor*(.18f+.82f*Rpm);
		}
		const auto& F=Wheels.Front;
		const auto& R=Wheels.Rear;
		const float FrontDown=Front.Touchdown(F,Dt);
		const float RearDown=Rear.Touchdown(R,Dt);
		Landing=FMath::Max(Landing,LandingPeak*FMath::Max(FrontDown,RearDown));
		if (!Frame.bAirborne && (F.bContact || R.bContact))
		{
			const float Speed=Unit((Frame.SpeedMps-.30f)/3.f);
			const float Accel=float(Wheels.AccelMps2);
			Bed.Large+=Drive*Unit(Accel/8.f)*Speed+Overrun*Unit(-Accel/6.f)*Speed;
			if (F.bContact) Bed.Small+=Brake*Unit(Shaft.FrontNm/500.)*Speed;
			if (R.bContact) Bed.Large+=Brake*Unit(Shaft.RearNm/270.)*Speed;

			const float Chirp=Slide*(.16f+.84f*Pulse(SlipCycles,7.f,Dt));
			Bed.Small+=Chirp*Slip(F,Frame.FrontSlipRad,Speed);
			Bed.Large+=Chirp*Slip(R,Frame.RearSlipRad,Speed);
			const float Travel=FMath::Max(F.bContact ? float(F.TravelRate) : 0.f,R.bContact ? float(R.TravelRate) : 0.f);
			Compression=FMath::Max(Compression,Bump*Unit((Travel-.06f)/.36f)*Speed);

			const float Loam=Weight(F,EWheelSurface::Grass)+Weight(R,EWheelSurface::Grass);
			const float Stone=Weight(F,EWheelSurface::Gravel)+Weight(R,EWheelSurface::Gravel);
			const float Texture=Pulse(RoadCycles,2.f+Unit(Frame.SpeedMps/18.)*3.f+3.f*Stone,Dt);
			Bed.Small+=Gravel*Stone*Texture*Texture*Speed;
			Bed.Large+=Grass*Loam*Texture*Speed;
		}
	}
	else
	{
		Front=Rear={};
		Shift=Landing=Compression=0.f;
	}
	Approach(Continuous.Large,Bed.Large,Dt);
	Approach(Continuous.Small,Bed.Small,Dt);
	// XInput maps large to the heavy left motor and small to the light right.
	// Preserve individual transients without summing several impacts to saturation.
	const float Heavy=FMath::Max3(Impact,Landing,FMath::Max(Compression,Shift*.55f));
	const float Fine=FMath::Max3(Impact*.60f,Shift,FMath::Max(Landing*.38f,Compression*.60f));
	auto Output=[Gain](float Steady,float Event)
	{
		const float Value=Steady+Event*(1.f-Steady);
		return FMath::IsFinite(Value) && Value>.002f ? Gain*Unit(Value) : 0.f;
	};
	return {Output(Continuous.Large,Heavy),Output(Continuous.Small,Fine)};
}

#if WITH_DEV_AUTOMATION_TESTS
// Reproducible software-side measurements. No device access or writes to a ride.
void FRiderHaptics::Verify()
{
	int32 Checks=0, Failures=0;
	for (const int32 Hz : {30,60,120})
	{
		const float Dt=1.f/Hz;
		FRiderHaptics Mixer;
		FFrame Ride;
		FWheelState W;
		FManualState S;
		S.bRunning=false;
		W.Front.bContact=W.Rear.bContact=true;
		auto Expect=[&](bool Ok,const TCHAR* What)
		{
			++Checks;
			if (!Ok)
			{
				++Failures;
				UE_LOG(LogTemp,Error,TEXT("RiderHapticsTest Hz=%d failure %s"),Hz,What);
			}
		};
		auto Step=[&](float Gain=1.f)
		{
			const FMotors Output=Mixer.Mix(Ride,S,W,Dt,Gain);
			Expect(Output.Large>=0.f && Output.Small>=0.f && Output.Large<=Gain && Output.Small<=Gain,TEXT("gain bound"));
			return Output;
		};
		auto Mean=[&]()
		{
			Mixer.Reset();
			FMotors Sum;
			for (int32 I=0; I<Hz; ++I)
			{
				const auto Output=Step();
				Sum.Large+=Output.Large/Hz;
				Sum.Small+=Output.Small/Hz;
			}
			return Sum;
		};
		auto Silent=[](FMotors Motors){return Motors.Large==0.f && Motors.Small==0.f;};
		Expect(Silent(Step()),TEXT("engine off at rest"));
		S.bRunning=true;
		const auto Idle=Mean();
		S.Rpm=8500.;
		const auto Free=Mean();
		S.ClutchNm=60.;
		const auto Loaded=Mean();
		Expect(Idle.Large>.002f && Idle.Large<.05f && Free.Small>Idle.Small && Loaded.Small>Free.Small,TEXT("rpm and load"));
		S.bRunning=false;
		S.Gear=1;
		Ride.SpeedMps=13.4112f;
		const auto Cruise=Mean();
		W.AccelMps2=7.;
		const auto Drive=Mean();
		W.AccelMps2=-5.;
		const auto Overrun=Mean();
		Expect(Drive.Large>Overrun.Large && Overrun.Large>Cruise.Large,TEXT("same speed different acceleration"));
		S.FrontNm=500.;
		const auto FrontBrake=Mean();
		S.FrontNm=0.;
		S.RearNm=270.;
		const auto RearBrake=Mean();
		Expect(FrontBrake.Small>FrontBrake.Large && RearBrake.Large>RearBrake.Small,TEXT("individual brakes"));
		S.RearNm=0.;
		W.AccelMps2=0.;
		W.Front.Surface=W.Rear.Surface=EWheelSurface::Grass;
		const auto Grass=Mean();
		W.Front.Surface=W.Rear.Surface=EWheelSurface::Gravel;
		const auto Gravel=Mean();
		W.Front.Surface=W.Rear.Surface=EWheelSurface::Asphalt;
		Expect(Grass.Large>.02f && Grass.Small==0.f && Gravel.Small>.02f && Gravel.Large==0.f,TEXT("surface contrast"));
		W.Front.bLocked=true;
		const auto Slide=Mean();
		W.Front.bLocked=false;
		W.Rear.bSpinning=true;
		const auto Spin=Mean();
		W.Rear.bSpinning=false;
		Expect(Slide.Small>.12f && Spin.Large>.12f,TEXT("front lock and rear spin"));
		Ride.FrontSlipRad=.26f;
		Expect(Mean().Small>.12f,TEXT("lateral breakaway"));
		Ride.FrontSlipRad=0.f;
		Mixer.Reset();
		Step();
		++S.Gear;
		const auto ShiftHit=Step();
		Expect(ShiftHit.Small>.5f && ShiftHit.Small>ShiftHit.Large,TEXT("shift onset"));
		for (int32 I=0; I<Hz/2; ++I) Step();
		Expect(Silent(Step()),TEXT("shift ends"));
		W.Front.TravelRate=.42;
		const auto Bump=Step();
		W.Front.TravelRate=0.;
		W.Front.GapM=.17;
		W.Front.bContact=false;
		for (int32 I=0; I<Hz/5; ++I) Step();
		W.Front.bContact=true;
		W.Front.GapM=0.;
		const auto Land=Step();
		Expect(Bump.Large>.25f && Land.Large>Bump.Large,TEXT("compression versus touchdown"));
		Ride.bCrash=true;
		Ride.ImpactSerial++;
		Ride.ImpactMps=10.f;
		const auto Hit=Step();
		Expect(Hit.Large>.95f && Hit.Small>=.5f,TEXT("significant impact"));
		for (int32 I=0; I<Hz; ++I) Step();
		Expect(Silent(Step()),TEXT("no repeated collision"));
		++Ride.ImpactSerial;
		const auto Trim=Step(.35f);
		Expect(FMath::IsNearlyEqual(Trim.Large,Hit.Large*.35f),TEXT("user gain"));
		Expect(Silent(Step(0.f)) && Silent(Step()),TEXT("mute and stale impact rejection"));
		++Ride.ImpactSerial;
		Step();
		Mixer.Reset();
		Expect(Silent(Step()),TEXT("reset flush"));
		UE_LOG(LogTemp,Display,TEXT("RiderHapticsTest Hz=%d unit gain means idleL=%.3f revS=%.3f loadedS=%.3f accelL=%.3f overrunL=%.3f frontS=%.3f rearL=%.3f grassL=%.3f gravelS=%.3f lockS=%.3f spinL=%.3f peaks shiftS=%.3f bumpL=%.3f landingL=%.3f collisionL=%.3f trimL=%.3f"),
			Hz,Idle.Large,Free.Small,Loaded.Small,Drive.Large,Overrun.Large,FrontBrake.Small,RearBrake.Large,Grass.Large,Gravel.Small,Slide.Small,Spin.Large,ShiftHit.Small,Bump.Large,Land.Large,Hit.Large,Trim.Large);
	}
	UE_LOG(LogTemp,Display,TEXT("RiderHapticsTest %s checks=%d failures=%d"),Failures ? TEXT("FAILED") : TEXT("PASSED"),Checks,Failures);
}
#endif
