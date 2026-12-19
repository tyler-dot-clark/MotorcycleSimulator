#include "RideTuning.h"

#include "AssistedRide.h"
#include "Misc/Paths.h"
#include "MotorcyclePawn.h"
#include "RiderController.h"
#include "RideUnits.h"

FRideTuning::FRideTuning(AMotorcyclePawn& Bike, ARiderController& Controller, const FString& Root)
	: Owner(&Bike), Rider(&Controller), Folder(Root), Store(Root, Bike.GetRide().UsesBalance() ? ETuningSchema::BalanceV5 :
		Bike.GetRide().UsesWheels() ? ETuningSchema::WheelsV4 :
		Bike.GetRide().IsManual() ? ETuningSchema::ManualV3 :
		Bike.GetRide().IsMT07() ? ETuningSchema::MT07V2 : ETuningSchema::LegacyV1)
{
	auto& Ride = *Bike.Ride;
	// Actors can survive reassignment. Read EditDefaultsOnly data from the class templates,
	// including the pawn's authored component defaults, never the outgoing rider's tune.
	const auto& DefaultBike = *Bike.GetClass()->GetDefaultObject<AMotorcyclePawn>();
	const auto& DefaultRide = *DefaultBike.Ride;
	const auto& DefaultController = *Controller.GetClass()->GetDefaultObject<ARiderController>();
	using enum ETuningPage;
	if (Ride.IsMT07())
	{
		Bind(Drive, TEXT("AccelerationMps2"), TEXT("Acceleration limit"), TEXT("ft/s²"), TEXT("Caps acceleration when power is available."), Ride.DriveAcceleration, DefaultRide.DriveAcceleration, .1f, 12, .1f, 1.f, RideUnits::FeetPerMetre);
		Bind(Drive, TEXT("TopSpeedKmh"), TEXT("Speed limit"), TEXT("mph"), TEXT("Upper bound for practice runs."), Ride.CruiseSpeed, DefaultRide.CruiseSpeed, 3.6f, 230.4f, .1f, 3.6f, RideUnits::MphPerKmh);
		Bind(Drive, TEXT("ThrottlePerSecond"), TEXT("Throttle response"), TEXT("/s"), TEXT("Higher makes W engage and release faster."), Controller.ThrottleUnitsPerSecond, DefaultController.ThrottleUnitsPerSecond, .5f, 30, .5f);
		Bind(Drive, TEXT("RiderKg"), TEXT("Rider weight"), TEXT("lb"), TEXT("Include riding gear and luggage."), Ride.MT07.RiderKg, DefaultRide.MT07.RiderKg, 40, 160, 1, 1.f, 1.f / .45359237f);
		Bind(Drive, TEXT("DrivePercent"), TEXT("Drive torque"), TEXT("%"), TEXT("100% uses the reference engine curve."), Ride.MT07.DriveScale, DefaultRide.MT07.DriveScale, 50, 120, 1, 100);
		Bind(Drive, TEXT("CoastMps2"), TEXT("Extra coast drag"), TEXT("ft/s²"), TEXT("Adds slowdown on a closed throttle."), Ride.CoastDeceleration, DefaultRide.CoastDeceleration, 0, 3, .05f, 1.f, RideUnits::FeetPerMetre);
	}
	else
	{
		Bind(Drive, TEXT("AccelerationMps2"), TEXT("Acceleration"), TEXT("ft/s²"), TEXT("Higher gives a stronger launch."), Ride.DriveAcceleration, DefaultRide.DriveAcceleration, .1f, 8, .1f, 1.f, RideUnits::FeetPerMetre);
		Bind(Drive, TEXT("TopSpeedKmh"), TEXT("Top speed"), TEXT("mph"), TEXT("Speed the drive approaches at full throttle."), Ride.CruiseSpeed, DefaultRide.CruiseSpeed, 3.6f, 108, .1f, 3.6f, RideUnits::MphPerKmh);
		Bind(Drive, TEXT("ThrottlePerSecond"), TEXT("Throttle response"), TEXT("/s"), TEXT("Higher makes W engage and release faster."), Controller.ThrottleUnitsPerSecond, DefaultController.ThrottleUnitsPerSecond, .5f, 30, .5f);
		Bind(Drive, TEXT("TaperPercent"), TEXT("Power taper"), TEXT("%"), TEXT("Last part of the speed range where drive fades."), Ride.TaperFraction, DefaultRide.TaperFraction, 5, 80, 1, 100);
		Bind(Drive, TEXT("CoastMps2"), TEXT("Coast drag"), TEXT("ft/s²"), TEXT("Slowdown with all controls released."), Ride.CoastDeceleration, DefaultRide.CoastDeceleration, 0, 3, .05f, 1.f, RideUnits::FeetPerMetre);
	}
	Bind(Drive, TEXT("FrontBrakeMps2"), TEXT("Front brake"), TEXT("ft/s²"), Ride.UsesWheels() ? TEXT("Space demand. Limited by front grip.") : TEXT("Stopping strength on Space."), Ride.FrontDeceleration, DefaultRide.FrontDeceleration, .1f, 10, .1f, 1.f, RideUnits::FeetPerMetre);
	Bind(Drive, TEXT("RearBrakeMps2"), TEXT("Rear brake"), TEXT("ft/s²"), Ride.UsesWheels() ? TEXT("S demand. Limited by rear grip.") : TEXT("Stopping strength on S. Both brakes add up."), Ride.RearDeceleration, DefaultRide.RearDeceleration, .1f, 10, .1f, 1.f, RideUnits::FeetPerMetre);
	if (Ride.UsesBalance())
	{
		Bind(Drive, TEXT("BrakeApplySeconds"), TEXT("Brake key apply time"), TEXT("s"), TEXT("Time to build from zero to full brake pressure."), Controller.BrakeApplySeconds, DefaultController.BrakeApplySeconds, .1f, 1.5f, .01f);
		Bind(Drive, TEXT("BrakeReleaseSeconds"), TEXT("Brake key release time"), TEXT("s"), TEXT("Time to ease from full pressure to zero."), Controller.BrakeReleaseSeconds, DefaultController.BrakeReleaseSeconds, .08f, 1.5f, .01f);
		Bind(Drive, TEXT("TrailPressure"), TEXT("Trail brake pressure"), TEXT("%"), TEXT("Hold Shift with Space or S for light braking."), Controller.TrailPressure, DefaultController.TrailPressure, .05f, .6f, 1.f, 1.f, 100.f);
	}

	if (Ride.UsesWheels())
	{
		auto& W = Ride.Manual.WheelSetup;
		const auto& D = DefaultRide.Manual.WheelSetup;
		constexpr float LbFt2PerKgM2 = RideUnits::FeetPerMetre * RideUnits::FeetPerMetre / .45359237f;
		constexpr float LbfPerInPerNPerM = .0254f / 4.448221615f;
		Bind(Wheels, TEXT("Grip"), TEXT("Road grip"), TEXT("x"), TEXT("Try 0.35 for a low-grip run."), W.Grip, D.Grip, .2f, 1.5f, .01f);
		Bind(Wheels, TEXT("FrontFraction"), TEXT("Front weight"), TEXT("%"), TEXT("Share of weight on front tire at rest."), W.FrontFraction, D.FrontFraction, .4f, .6f, .5f, 1.f, 100.f);
		Bind(Wheels, TEXT("HeightM"), TEXT("Center of mass height"), TEXT("in"), TEXT("Higher transfers more load under braking."), W.HeightM, D.HeightM, .4f, .85f, .25f, 1.f, RideUnits::InchesPerCm * 100.f);
		Bind(Wheels, TEXT("FrontInertiaKgM2"), TEXT("Front wheel inertia"), TEXT("lb·ft²"), TEXT("Higher slows changes in wheel speed."), W.FrontInertia, D.FrontInertia, .3f, 1.5f, .25f, 1.f, LbFt2PerKgM2);
		Bind(Wheels, TEXT("RearInertiaKgM2"), TEXT("Rear wheel inertia"), TEXT("lb·ft²"), TEXT("Higher resists sudden spin under power."), W.RearInertia, D.RearInertia, .4f, 2.f, .25f, 1.f, LbFt2PerKgM2);
		Bind(Wheels, TEXT("FrontSpringNPerM"), TEXT("Front spring rate"), TEXT("lb/in"), TEXT("Higher reduces dive under braking."), W.FrontSpring, D.FrontSpring, 15000, 50000, 1, 1.f, LbfPerInPerNPerM);
		Bind(Wheels, TEXT("RearSpringNPerM"), TEXT("Rear spring rate"), TEXT("lb/in"), TEXT("Higher reduces squat under power."), W.RearSpring, D.RearSpring, 20000, 70000, 1, 1.f, LbfPerInPerNPerM);
		Bind(Wheels, TEXT("DampingRatio"), TEXT("Damping ratio"), TEXT("x"), TEXT("1.00 is critical damping."), W.DampingRatio, D.DampingRatio, .45f, 1.3f, .01f);
	}

	if (Ride.IsManual())
	{
		const auto& FactorySettings = DefaultRide.Manual.Settings;
		auto& Settings = Ride.Manual.Settings;
		// First bite always occurs at a higher pull percentage than full capacity.
		Bind(Clutch, TEXT("BitePullPercent"), TEXT("First bite"), TEXT("%"), TEXT("Higher bites sooner as you let go."), Settings.BitePull, FactorySettings.BitePull, 50, 95, 1, 100);
		Bind(Clutch, TEXT("FullPullPercent"), TEXT("Full capacity"), TEXT("%"), TEXT("Lower widens the friction zone."), Settings.FullPull, FactorySettings.FullPull, 5, 45, 1, 100);
		Bind(Clutch, TEXT("CapacityNm"), TEXT("Clutch torque limit"), TEXT("lb-ft"), TEXT("Maximum torque at the crank."), Settings.CapacityNm, FactorySettings.CapacityNm, 50, 160, .5f, 1.f, .73756215f);
		Bind(Clutch, TEXT("StallRpm"), TEXT("Stall threshold"), TEXT("rpm"), TEXT("Higher makes stalling easier."), Settings.StallRpm, FactorySettings.StallRpm, 400, 1000, 25);
		Bind(Clutch, TEXT("ClutchReleaseSeconds"), TEXT("Key release time"), TEXT("s"), TEXT("Time to release after letting go of C."), Controller.ClutchReleaseSeconds, DefaultController.ClutchReleaseSeconds, .08f, 4, .05f);
		Bind(Clutch, TEXT("EngineVolumePercent"), TEXT("Engine volume"), TEXT("%"), TEXT("Zero mutes the engine on this ride."), Ride.Volume, DefaultRide.Volume, 0, 100, 1, 100);
	}

	if (Ride.UsesBalance())
	{
		auto& B = Ride.Manual.Balance.Setup;
		const auto& D = DefaultRide.Manual.Balance.Setup;
		Bind(Handling, TEXT("BalanceAssist"), TEXT("Balance assist"), TEXT("%"), TEXT("100% uses a virtual rider. Zero gives raw torque."), B.BalanceAssist, D.BalanceAssist, 0, 1, 5, 1.f, 100.f);
		Bind(Handling, TEXT("LeanDeg"), TEXT("Lean request"), TEXT("°"), TEXT("Target lean with A or D held at speed."), B.LeanDeg, D.LeanDeg, 10, 43, .5f);
		Bind(Handling, TEXT("ParkingDeg"), TEXT("Parking steer"), TEXT("°"), TEXT("More bar travel for tighter low-speed turns."), B.ParkingDeg, D.ParkingDeg, 8, 30, .5f);
		Bind(Handling, TEXT("IntentPerSecond"), TEXT("Turn response"), TEXT("/s"), TEXT("Higher builds steering intent faster."), B.Response, D.Response, 2, 10, .25f);
		Bind(Handling, TEXT("ReturnPerSecond"), TEXT("Release response"), TEXT("/s"), TEXT("Higher clears intent faster on release."), B.Centering, D.Centering, 2, 10, .25f);
		Bind(Handling, TEXT("TorqueNm"), TEXT("Raw steering torque"), TEXT("lb-ft"), TEXT("Bar torque at full unassisted input."), B.TorqueNm, D.TorqueNm, 2, 18, .25f, 1.f, .73756215f);
		Bind(Handling, TEXT("Cornering"), TEXT("Tire cornering stiffness"), TEXT("/rad"), TEXT("Higher builds side force at smaller slip angles."), B.Cornering, D.Cornering, 7, 15, .25f);
		Bind(Handling, TEXT("RollDamping"), TEXT("Roll damping"), TEXT("/s"), TEXT("Higher resists rapid lean changes."), B.RollDamping, D.RollDamping, 1, 4, .1f);

		// All v5 rides share a profile. Keep the road values intact on comparison rides.
		auto& W = Ride.Manual.WheelSetup;
		const auto& Factory = DefaultRide.Manual.WheelSetup;
		constexpr float InchPerM = RideUnits::InchesPerCm * 100.f;
		constexpr float LbFt2PerKgM2 = RideUnits::FeetPerMetre * RideUnits::FeetPerMetre / .45359237f;
		Bind(Road, TEXT("Roughness"), TEXT("Road texture"), TEXT("%"), TEXT("Zero removes small bumps, keeping hills."), W.Roughness, Factory.Roughness, 0, 2, 5, 1.f, 100.f);
		Bind(Road, TEXT("LooseGrip"), TEXT("Loose surface grip"), TEXT("%"), TEXT("Scales grip on gravel and grass."), W.LooseGrip, Factory.LooseGrip, .5f, 1.3f, 1, 1.f, 100.f);
		Bind(Road, TEXT("Rebound"), TEXT("Rebound damping"), TEXT("x"), TEXT("Higher slows suspension extension."), W.Rebound, Factory.Rebound, .6f, 1.8f, .05f);
		Bind(Road, TEXT("Breakaway"), TEXT("Sliding grip"), TEXT("%"), TEXT("Grip retained in a sustained slide."), W.Breakaway, Factory.Breakaway, .55f, 1.f, 1, 1.f, 100.f);
		Bind(Road, TEXT("RelaxationM"), TEXT("Tire relaxation length"), TEXT("in"), TEXT("Higher delays the buildup of side force."), B.RelaxationM, D.RelaxationM, .03f, .45f, .1f, 1.f, InchPerM);
		Bind(Road, TEXT("TrailM"), TEXT("Steering trail"), TEXT("in"), TEXT("More trail increases self-alignment."), B.TrailM, D.TrailM, .04f, .14f, .05f, 1.f, InchPerM);
		Bind(Road, TEXT("RakeDeg"), TEXT("Rake from vertical"), TEXT("°"), TEXT("Sets the angle of the steering axis."), B.RakeDeg, D.RakeDeg, 18, 34, .1f);
		Bind(Road, TEXT("SteeringInertia"), TEXT("Steering inertia"), TEXT("lb·ft²"), TEXT("Higher resists changes in bar speed."), B.SteeringInertia, D.SteeringInertia, .08f, .26f, .05f, 1.f, LbFt2PerKgM2);
	}
	else
	{
		Bind(Handling, TEXT("TurnRadiusM"), Ride.IsMT07() ? TEXT("Base turning radius") : TEXT("Turning radius"), TEXT("ft"), TEXT("Lower for tighter low-speed turns."), Ride.TurnRadius, DefaultRide.TurnRadius, 2, 30, .1f, 1.f, RideUnits::FeetPerMetre);
		Bind(Handling, TEXT("YawLimitDegPerSec"), TEXT("Turn rate limit"), TEXT("°/s"), TEXT("Higher allows sharper turns at speed."), Ride.MaxYawRate, DefaultRide.MaxYawRate, 10, 90, 1);
		if (Ride.IsMT07())
		{
			Bind(Handling, TEXT("SteeringPerSecond"), TEXT("Steering response"), TEXT("/s"), TEXT("Higher turns the bars in faster."), Ride.Steering.Response, DefaultRide.Steering.Response, .5f, 30, .5f);
			Bind(Handling, TEXT("CenteringPerSecond"), TEXT("Return to center"), TEXT("/s"), TEXT("Lower for a slower return on release."), Ride.Steering.Centering, DefaultRide.Steering.Centering, .5f, 30, .25f);
			Bind(Handling, TEXT("ParkingBoostPercent"), TEXT("Parking boost"), TEXT("%"), TEXT("Higher tightens low-speed turns."), Ride.Steering.ParkingBoost, DefaultRide.Steering.ParkingBoost, 0, 60, 1, 100);
			Bind(Handling, TEXT("SteeringFadeKmh"), TEXT("Steering fade range"), TEXT("mph"), TEXT("Lower softens steering sooner above 8 mph."), Ride.Steering.FadeSpeedMps, DefaultRide.Steering.FadeSpeedMps, 3.6f, 72, .5f, 3.6f, RideUnits::MphPerKmh);
		}
		else
		{
			Bind(Handling, TEXT("SteeringPerSecond"), TEXT("Steering response"), TEXT("/s"), TEXT("Higher makes A and D react faster."), Controller.SteerUnitsPerSecond, DefaultController.SteerUnitsPerSecond, .5f, 30, .5f);
		}
		Bind(Handling, TEXT("LeanLimitDeg"), TEXT("Maximum lean"), TEXT("°"), TEXT("Visual bank only. Zero keeps the bike upright."), Ride.MaxLean, DefaultRide.MaxLean, 0, 25, .5f);
		Bind(Handling, TEXT("LeanResponsePerSec"), TEXT("Lean response"), TEXT("/s"), TEXT("Higher banks and straightens more quickly."), Ride.LeanResponsePerSecond, DefaultRide.LeanResponsePerSecond, 1, 20, .5f);
		Bind(Handling, TEXT("BarAngleDeg"), TEXT("Handlebar travel"), TEXT("°"), TEXT("Visual steering angle at full input."), Bike.BarAngle, DefaultBike.BarAngle, 0, 30, .5f);
	}

	Bind(Helmet, TEXT("HorizontalFovDeg"), TEXT("Field of view"), TEXT("°"), TEXT("Higher shows more of the cockpit."), Bike.HorizontalFOV, DefaultBike.HorizontalFOV, 65, 115, 1);
	Bind(Helmet, TEXT("EyeHeightCm"), TEXT("Eye height"), TEXT("in"), TEXT("Height above the pavement."), Bike.EyeHeight, DefaultBike.EyeHeight, 115, 185, .25f, 1.f, RideUnits::InchesPerCm);
	Bind(Helmet, TEXT("EyeForwardCm"), TEXT("Fore / aft position"), TEXT("in"), TEXT("More negative moves your head back."), Bike.EyeForward, DefaultBike.EyeForward, -65, 0, .25f, 1.f, RideUnits::InchesPerCm);
	Bind(Helmet, TEXT("CameraPitchDeg"), TEXT("Resting pitch"), TEXT("°"), TEXT("More negative looks down at the tank."), Bike.ViewPitch, DefaultBike.ViewPitch, -30, 0, .5f);
	Bind(Helmet, TEXT("CameraRollPercent"), TEXT("Follow lean"), TEXT("%"), TEXT("Zero keeps the horizon level."), Bike.RollFraction, DefaultBike.RollFraction, 0, 100, 1, 100);
	Bind(Helmet, TEXT("LookYawDeg"), TEXT("Side look range"), TEXT("°"), TEXT("How far you can look left and right."), Bike.LookYawLimit, DefaultBike.LookYawLimit, 0, 110, 1);
	Bind(Helmet, TEXT("LookPitchDeg"), TEXT("Vertical look range"), TEXT("°"), TEXT("Up and down range from resting pitch."), Bike.LookPitchLimit, DefaultBike.LookPitchLimit, 0, 45, 1);
	Bind(Helmet, TEXT("LookResponsePerSec"), TEXT("Look response"), TEXT("/s"), TEXT("Higher centers your view faster."), Bike.LookResponse, DefaultBike.LookResponse, 1, 20, .5f);

	Baseline.Name = TEXT("Factory");
	Apply(Baseline);
	if (Store.HasSession() && !RestoreSession())
	{
		UE_LOG(LogTemp, Warning, TEXT("Tuning session preserved: %s"), *Status);
	}
	AtOpen = Active;
}

void FRideTuning::Bind(ETuningPage Page, const TCHAR* Key, const TCHAR* Label, const TCHAR* Unit, const TCHAR* Help,
	float& Target, float FactoryValue, float Min, float Max, float DisplayStep, float Scale, float DisplayScale)
{
	Options.Add(FTuningField{Page, Key, Label, Unit, Help, Min, Max, DisplayStep, DisplayScale});
	Bindings.Add(Key, FBinding{&Target, Scale});
	Baseline.Values.Add(Key, FMath::Clamp(FMath::RoundToFloat(FactoryValue * Scale * 100.f) / 100.f, Min, Max));
}

bool FRideTuning::IsBound() const
{
	return Owner.IsValid() && Rider.IsValid() && Rider->GetPawn() == Owner.Get();
}

bool FRideTuning::UsesRoadModel() const
{
	return Owner.IsValid() && Owner->GetRide().UsesRoadModel();
}

bool FRideTuning::Report(bool bOk, const FString& Text)
{
	bError = !bOk;
	Status = Text;
	return bOk;
}

void FRideTuning::BeginEdit()
{
	AtOpen = Active;
	if (!bError) Status.Reset();
}

void FRideTuning::Set(const FString& Key, float Value)
{
	const auto* Field = Options.FindByPredicate([&](const FTuningField& Item) { return Item.Key == Key; });
	if (!Field || !FMath::IsFinite(Value) || !IsBound()) return;
	const auto& Binding = Bindings.FindChecked(Key);
	Value = FMath::Clamp(Value, Field->Min, Field->Max);
	Active.Values.FindChecked(Key) = Value;
	*Binding.Target = Value / Binding.Scale;
	Owner->PreviewTuning();
	Report(true, TEXT(""));
}

void FRideTuning::SetDisplay(const FTuningField& Field, float Value, bool bSnap)
{
	if (!FMath::IsFinite(Value)) return;
	// Use the exact preset bounds at the ends of the slider, even off the display grid.
	if (Value <= Field.DisplayMin()) return Set(Field.Key, Field.Min);
	if (Value >= Field.DisplayMax()) return Set(Field.Key, Field.Max);
	if (bSnap) Value = FMath::GridSnap(Value, Field.DisplayStep);

	// Round the displayed number only. Recommitting it must not perturb a loaded preset.
	auto Rounded = [](float V) { return FMath::RoundToFloat(V * 100.f) / 100.f; };
	Value = Rounded(Value);
	if (Value == Rounded(Field.ToDisplay(Get(Field.Key)))) return;
	if (Value == Rounded(Field.DisplayMax())) return Set(Field.Key, Field.Max);
	if (Value == Rounded(Field.DisplayMin())) return Set(Field.Key, Field.Min);
	if (Value == Rounded(Field.ToDisplay(Default(Field.Key)))) return Reset(Field.Key);
	Set(Field.Key, Value / Field.DisplayScale);
}

void FRideTuning::Reset(const FString& Key)
{
	Set(Key, Default(Key));
}

void FRideTuning::SetNotes(const FString& Text)
{
	Active.Notes = Text.Left(4096);
}

int32 FRideTuning::Changes() const
{
	int32 Count = 0;
	for (const auto& Pair : Active.Values)
	{
		if (!FMath::IsNearlyEqual(Pair.Value, Default(Pair.Key))) ++Count;
	}
	return Count;
}

bool FRideTuning::Apply(const FTuningPreset& Preset)
{
	// Upgrade only complete old profiles in memory. Validate every key and value below.
	FTuningPreset Candidate = Preset;
	// Earlier balance profiles and validated wheel imports lack all three digital brake controls.
	if (GetSchema() == ETuningSchema::BalanceV5 && Candidate.Values.Num() == 38)
	{
		for (const TCHAR* Key : {TEXT("BrakeApplySeconds"), TEXT("BrakeReleaseSeconds"), TEXT("TrailPressure")})
		{
			if (Candidate.Values.Contains(Key)) return Report(false, TEXT("Incomplete balance preset. Settings unchanged."));
			Candidate.Values.Add(Key, Default(Key));
		}
	}
	if (GetSchema() == ETuningSchema::BalanceV5 && Candidate.Values.Num() == 41)
	{
		for (const auto& Field : Options)
		{
			if (Field.Page != ETuningPage::Road) continue;
			if (Candidate.Values.Contains(Field.Key)) return Report(false, TEXT("Incomplete road preset. Settings unchanged."));
			Candidate.Values.Add(Field.Key, Default(Field.Key));
		}
	}
	// The original 22-field MT-07 v2 snapshot predates the steering assist controls.
	if (GetSchema() == ETuningSchema::MT07V2 && Candidate.Values.Num() == 22)
	{
		for (const TCHAR* Key : {TEXT("CenteringPerSecond"), TEXT("ParkingBoostPercent"), TEXT("SteeringFadeKmh")})
		{
			if (!Candidate.Values.Contains(Key)) Candidate.Values.Add(Key, Default(Key));
		}
	}
	if (!IsBound() || Candidate.Values.Num() != Options.Num())
	{
		return Report(false, TEXT("Incompatible preset. Settings unchanged."));
	}
	// Validate the entire snapshot before changing any live parameters.
	for (const auto& Field : Options)
	{
		const float* Val = Candidate.Values.Find(Field.Key);
		if (!Val || !FMath::IsFinite(*Val) || *Val < Field.Min || *Val > Field.Max)
		{
			return Report(false, TEXT("Missing or out of range: ") + Field.Label);
		}
	}
	Active = MoveTemp(Candidate);
	for (const auto& Pair : Bindings)
	{
		*Pair.Value.Target = Get(Pair.Key) / Pair.Value.Scale;
	}
	Owner->PreviewTuning();
	return true;
}

void FRideTuning::Revert()
{
	if (Apply(AtOpen)) Report(true, TEXT("Restored settings from when you opened this panel."));
}

void FRideTuning::Factory()
{
	if (Apply(Baseline)) Report(true, TEXT("Factory settings restored. Named presets are unchanged."));
}

bool FRideTuning::Save(const FString& Name, bool bOverwrite)
{
	FTuningPreset Copy = Active;
	Copy.Name = Name;
	FString Error;
	if (!Store.Save(Copy, bOverwrite, Error)) return Report(false, Error);
	Active.Name = Name;
	return Report(true, TEXT("Saved preset: ") + Name);
}

bool FRideTuning::Load(const FString& Name)
{
	FTuningPreset Preset;
	FString Error;
	if (!Store.Load(Name, Preset, Error)) return Report(false, Error);
	return Apply(Preset) && Report(true, TEXT("Loaded preset: ") + Name);
}

FTuningStore FRideTuning::PreviousStore() const
{
	const FString Root = FPaths::GetPath(Folder);
	return GetSchema() == ETuningSchema::BalanceV5
		? FTuningStore(Root / TEXT("Wheels"), ETuningSchema::WheelsV4)
		: FTuningStore(Root / TEXT("Manual"), ETuningSchema::ManualV3);
}

TArray<FString> FRideTuning::PreviousPresets() const
{
	return (GetSchema() == ETuningSchema::BalanceV5 || GetSchema() == ETuningSchema::WheelsV4) ? PreviousStore().List() : TArray<FString>{};
}

bool FRideTuning::HasPreviousSession() const
{
	return (GetSchema() == ETuningSchema::BalanceV5 || GetSchema() == ETuningSchema::WheelsV4) && PreviousStore().HasSession();
}

bool FRideTuning::ImportPrevious(const FString& Name)
{
	if (GetSchema() != ETuningSchema::BalanceV5 && GetSchema() != ETuningSchema::WheelsV4) return false;
	const FTuningStore Source = PreviousStore();
	FTuningPreset Copy;
	FString Error;
	if (!(Name.IsEmpty() ? Source.LoadSession(Copy, Error) : Source.Load(Name, Copy, Error)))
		return Report(false, Error);

	if (GetSchema() == ETuningSchema::BalanceV5)
	{
		if (Copy.Values.Num() != 39) return Report(false, TEXT("Incompatible wheel preset. Import canceled."));
		// Validate even the retired v4 fields. Their values have no v5 equivalent.
		struct FRetired { const TCHAR* Key; float Min, Max; };
		static constexpr FRetired Retired[] = {
			{TEXT("TurnRadiusM"), 2, 30}, {TEXT("YawLimitDegPerSec"), 10, 90},
			{TEXT("SteeringPerSecond"), .5f, 30}, {TEXT("CenteringPerSecond"), .5f, 30},
			{TEXT("ParkingBoostPercent"), 0, 60}, {TEXT("SteeringFadeKmh"), 3.6f, 72},
			{TEXT("LeanLimitDeg"), 0, 25}, {TEXT("LeanResponsePerSec"), 1, 20},
			{TEXT("BarAngleDeg"), 0, 30}
		};
		for (const auto& Field : Retired)
		{
			float Value;
			if (!Copy.Values.RemoveAndCopyValue(Field.Key, Value) || !FMath::IsFinite(Value) || Value < Field.Min || Value > Field.Max)
				return Report(false, TEXT("Invalid wheel handling settings. Import canceled."));
		}
		for (const auto& Field : Options)
		{
			if (Field.Page != ETuningPage::Handling) continue;
			if (Copy.Values.Contains(Field.Key)) return Report(false, TEXT("Unexpected balance setting in wheel preset."));
			Copy.Values.Add(Field.Key, Default(Field.Key));
		}
		return Apply(Copy) && Report(true, TEXT("Imported wheel setup with factory handling and brake key settings."));
	}

	// Only a complete manual snapshot may gain the new fields. Apply validates
	// all shared values before making any changes. Saves always target v4.
	for (const auto& Field : Options)
	{
		if (Field.Page != ETuningPage::Wheels) continue;
		if (Copy.Values.Contains(Field.Key)) return Report(false, TEXT("Unexpected wheel setting in manual preset."));
		Copy.Values.Add(Field.Key, Default(Field.Key));
	}
	return Apply(Copy) && Report(true, TEXT("Imported manual setup with factory wheel settings."));
}

bool FRideTuning::RestoreSession()
{
	FTuningPreset Preset;
	FString Error;
	// A file can change after startup. A failed explicit restore must also inhibit autosave.
	bProtectSession = Store.HasSession();
	if (!Store.LoadSession(Preset, Error)) return Report(false, Error);
	if (!Apply(Preset)) return false;
	bProtectSession = false;
	return Report(true, TEXT("Last session restored."));
}

bool FRideTuning::SaveSession()
{
	if (bProtectSession)
	{
		return Report(false, TEXT("Last session unreadable. Save a named preset to keep edits."));
	}
	FString Error;
	if (!Store.SaveSession(Active, Baseline.Values, Error)) return Report(false, Error);
	return Report(true, TEXT("Last session saved."));
}
