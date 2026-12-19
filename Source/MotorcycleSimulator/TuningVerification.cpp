#include "PracticeGameMode.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssistedRide.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "MotorcyclePawn.h"
#include "RideTuning.h"
#include "RiderController.h"
#include "SRideTuning.h"
#include "TuningStore.h"
#include "UnrealClient.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Input/SSlider.h"

namespace
{
	constexpr const TCHAR* DigitalBrakeFields[] = {TEXT("BrakeApplySeconds"), TEXT("BrakeReleaseSeconds"), TEXT("TrailPressure")};

	TSharedPtr<SWidget> FindControl(const TSharedRef<SWidget>& Root, FName Tag)
	{
		if (Root->GetTag() == Tag) return Root;
		FChildren* Children = Root->GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			if (auto Found = FindControl(Children->GetChildAt(Index), Tag)) return Found;
		}
		return nullptr;
	}

	// -TuningTest uses a fresh tuning directory. No writes to rider presets.
	struct FTuningVerification
	{
		enum class EPhase { Settle, Pull, First, Launch, Open, Handling, Clutch, Wheels, Road, ReturnToDrive, Inspect, SliderClick, Edit, Resume, Neutral, Reset, Restart, Rearm, Drive, Done };
		EPhase Phase = EPhase::Settle;
		double Time = 0.;
		int32 Failures = 0;
		bool bMT07 = false;
		bool bManual = false;
		bool bWheels = false;
		bool bBalance = false;
		FVector Start = FVector::ZeroVector;
		FVector Frozen = FVector::ZeroVector;
		float FrozenSpeed = 0.f;
		double FrozenJ = 0., FrozenRear = 0.;
		float MeasuredAcceleration = 0.f;
		float PreviousSpeed = 0.f;
		FString Screenshot;
		FString HandlingScreenshot;
		FString ClutchScreenshot;
		FString WheelsScreenshot;
		FString RoadScreenshot;
		FTuningPreset Expected;
		FTuningPreset InitialFactory;

		void Check(bool bOk, const TCHAR* Message)
		{
			if (!bOk)
			{
				++Failures;
				UE_LOG(LogTemp, Error, TEXT("TuningTest FAIL %s phase=%d t=%.3f"), Message, int32(Phase), Time);
			}
		}

		void Next(EPhase NewPhase)
		{
			Time = 0.;
			Phase = NewPhase;
		}

		void Finish()
		{
			Next(EPhase::Done);
			UE_LOG(LogTemp, Display, TEXT("TuningTest %s failures=%d"), Failures ? TEXT("FAILED") : TEXT("PASSED"), Failures);
			FPlatformMisc::RequestExitWithStatus(false, Failures ? 1 : 0);
		}

		void SelectTab(ARiderController& PC, FName Tab)
		{
			auto Panel = PC.GetTuningPanel();
			if (!Panel) { Check(false, TEXT("missing tuning panel")); return; }
			auto Button = StaticCastSharedPtr<SButton>(FindControl(Panel.ToSharedRef(), Tab));
			Check(Button.IsValid(), TEXT("missing tuning tab"));
			if (Button) Button->SimulateClick();
		}

		void ClickAcceleration(ARiderController& PC)
		{
			auto Panel = PC.GetTuningPanel();
			if (!Panel) { Check(false, TEXT("missing Slate panel")); return; }
			auto Slider = StaticCastSharedPtr<SSlider>(FindControl(Panel.ToSharedRef(), TEXT("AccelerationMps2")));
			if (!Slider) { Check(false, TEXT("missing acceleration slider")); return; }
			Check(FMath::IsNearlyEqual(Slider->GetValue(), bMT07 ? 29.52756f : 11.811f, .001f), TEXT("factory acceleration in ft/s²"));
			const FGeometry Geometry = Slider->GetCachedGeometry();
			const FVector2D Center = Geometry.LocalToAbsolute(Geometry.GetLocalSize() * .5f);
			const FPointerEvent Click(0, Center, Center, {EKeys::LeftMouseButton}, EKeys::LeftMouseButton, 0.f, FModifierKeysState());
			Slider->OnMouseButtonDown(Geometry, Click);
		}

		void CheckWidgets(ARiderController& PC, FRideTuning& Tune)
		{
			auto Panel = PC.GetTuningPanel();
			if (!Panel) { Check(false, TEXT("missing Slate panel")); return; }
			auto Find = [&](FName Tag) { return FindControl(Panel.ToSharedRef(), Tag); };
			auto Slider = StaticCastSharedPtr<SSlider>(Find(TEXT("AccelerationMps2")));
			auto Name = StaticCastSharedPtr<SEditableTextBox>(Find(TEXT("PresetName")));
			auto Note = StaticCastSharedPtr<SMultiLineEditableTextBox>(Find(TEXT("SessionNotes")));
			auto Save = StaticCastSharedPtr<SButton>(Find(TEXT("SavePreset")));
			if (!Slider || !Name || !Note || !Save) { Check(false, TEXT("missing tuning fields")); return; }

			const float Acceleration = Tune.Get(TEXT("AccelerationMps2"));
			Check(FMath::IsNearlyEqual(Acceleration, bMT07 ? 6.03504f : 4.05384f, .0001f)
				&& FMath::IsNearlyEqual(Slider->GetValue(), bMT07 ? 19.8f : 13.3f, .001f), TEXT("slider midpoint in ft/s²"));
			Check(Find(TEXT("RiderKg")).IsValid() == bMT07 && Find(TEXT("DrivePercent")).IsValid() == bMT07
				&& Find(TEXT("TaperPercent")).IsValid() != bMT07, TEXT("drive fields for selected bike"));
			for (const TCHAR* Key : DigitalBrakeFields)
				Check(Find(Key).IsValid() == bBalance, TEXT("digital brake fields for selected bike"));
			Name->SetText(FText::FromString(TEXT("Widget test")));
			Note->SetText(FText::FromString(TEXT("Adjusted in panel")));
			Save->SimulateClick();
			Check(Tune.Current().Name == TEXT("Widget test") && Tune.Current().Notes == TEXT("Adjusted in panel"), TEXT("Save preset button"));
			Note->SetText(FText::FromString(TEXT("Updated note")));
			Save->SimulateClick();
			Check(Tune.HasError(), TEXT("overwrite confirmation"));
			Save->SimulateClick();
			Check(!Tune.HasError() && Tune.Load(TEXT("Widget test")) && Tune.Current().Notes == TEXT("Updated note"), TEXT("overwrite button"));

			for (FName Tab : {FName(TEXT("Handling")), FName(TEXT("Helmet")), FName(TEXT("Presets"))})
			{
				auto Button = StaticCastSharedPtr<SButton>(Find(Tab));
				Check(Button.IsValid(), TEXT("tab not found"));
				if (Button) Button->SimulateClick();
			}
			Tune.Revert();
		}

		void CheckSteeringUpgrade(FRideTuning& Tune)
		{
			const FTuningStore Store(Tune.Directory(), Tune.GetSchema());
			FTuningPreset Old = Tune.Current();
			Old.Name = TEXT("Earlier MT07");
			Old.Notes = TEXT("Steering at five");
			Old.Values.Remove(TEXT("ParkingBoostPercent"));
			Old.Values.Remove(TEXT("CenteringPerSecond"));
			Old.Values.Remove(TEXT("SteeringFadeKmh"));
			auto Defaults = Old.Values;
			Defaults.FindChecked(TEXT("SteeringPerSecond")) = 10.f;
			Old.Values.FindChecked(TEXT("SteeringPerSecond")) = 5.f;
			Old.Values.FindChecked(TEXT("BarAngleDeg")) = 14.f;
			FString Error;
			Check(Old.Values.Num() == 22 && Store.Save(Old, false, Error) && Store.SaveSession(Old, Defaults, Error),
				TEXT("old MT-07 fixtures"));
			auto Upgraded = [&]()
			{
				return Tune.Get(TEXT("SteeringPerSecond")) == 5.f && Tune.Get(TEXT("BarAngleDeg")) == 14.f
					&& Tune.Get(TEXT("CenteringPerSecond")) == 4.f && Tune.Get(TEXT("ParkingBoostPercent")) == 25.f
					&& Tune.Get(TEXT("SteeringFadeKmh")) == 18.f && Tune.Current().Notes == Old.Notes;
			};
			Tune.Set(TEXT("CenteringPerSecond"), 9.f);
			Check(Tune.Load(Old.Name) && Upgraded(), TEXT("old MT-07 named preset"));
			Tune.Factory();
			Tune.Set(TEXT("ParkingBoostPercent"), 40.f);
			Check(Tune.RestoreSession() && Upgraded(), TEXT("old MT-07 session"));
			const auto Previous = Tune.Current().Values;
			Old.Name = TEXT("Partial upgrade");
			Old.Values.Add(TEXT("SteeringFadeKmh"), 36.f);
			Check(Store.Save(Old, false, Error) && !Tune.Load(Old.Name)
				&& Tune.Current().Values.OrderIndependentCompareEqual(Previous), TEXT("partial upgrade rejected"));
			Tune.Revert();
		}

		void CheckBalanceUpgrade(FRideTuning& Tune)
		{
			const FTuningStore Store(Tune.Directory(), Tune.GetSchema());
			FTuningPreset Old = InitialFactory;
			Old.Name = TEXT("Earlier balance");
			Old.Notes = TEXT("Preserve the lean setup");
			for (const auto& Field : Tune.Fields())
				if (Field.Page == ETuningPage::Road) Old.Values.Remove(Field.Key);
			FTuningPreset Trail = Old;
			for (const TCHAR* Key : DigitalBrakeFields) Old.Values.Remove(Key);
			const auto Defaults = Old.Values;
			Old.Values.FindChecked(TEXT("LeanDeg")) = 26.f;
			FString Error;
			Check(Old.Values.Num() == 38 && Store.Save(Old, false, Error) && Store.SaveSession(Old, Defaults, Error),
				TEXT("old v5 fixtures"));
			auto Matches = [&]()
			{
				return Tune.Current().Values.Num() == 49 && Tune.Changes() == 1 && Tune.Get(TEXT("LeanDeg")) == 26.f
					&& Tune.Current().Notes == Old.Notes && Tune.Get(TEXT("BrakeApplySeconds")) == .45f
					&& Tune.Get(TEXT("BrakeReleaseSeconds")) == .40f && Tune.Get(TEXT("TrailPressure")) == .25f;
			};
			Tune.Set(TEXT("TrailPressure"), .5f);
			Check(Tune.Load(Old.Name) && Matches(), TEXT("old v5 named preset migration"));
			Tune.Set(TEXT("BrakeApplySeconds"), 1.f);
			Check(Tune.RestoreSession() && Matches(), TEXT("old v5 session migration"));
			FTuningPreset Source;
			Check(Store.Load(Old.Name, Source, Error) && Source.Values.OrderIndependentCompareEqual(Old.Values)
				&& Store.LoadSession(Source, Error) && Source.Values.OrderIndependentCompareEqual(Old.Values),
				TEXT("old v5 migration only in memory"));
			const auto Previous = Tune.Current().Values;
			Old.Name = TEXT("Incomplete brake upgrade");
			Old.Values.Add(TEXT("TrailPressure"), .5f);
			Check(Store.Save(Old, false, Error) && !Tune.Load(Old.Name)
				&& Tune.Current().Values.OrderIndependentCompareEqual(Previous), TEXT("partial v5 brake upgrade rejected"));
			Old.Name = TEXT("Missing prior setting");
			Old.Values.Remove(TEXT("LeanDeg"));
			Check(Store.Save(Old, false, Error) && !Tune.Load(Old.Name)
				&& Tune.Current().Values.OrderIndependentCompareEqual(Previous), TEXT("mixed 38-field shape rejected"));
			Trail.Name = TEXT("Trail braking setup");
			const auto TrailDefaults = Trail.Values;
			Trail.Values.FindChecked(TEXT("TrailPressure")) = .32f;
			Check(Trail.Values.Num() == 41 && Store.Save(Trail, false, Error) && Store.SaveSession(Trail, TrailDefaults, Error),
				TEXT("trail v5 fixtures"));
			Tune.Set(TEXT("Roughness"), 0.f);
			Check(Tune.Load(Trail.Name) && Tune.Changes() == 1 && Tune.Get(TEXT("TrailPressure")) == .32f
				&& Tune.Get(TEXT("Roughness")) == 1.f, TEXT("trail v5 preset with road defaults"));
			const auto Upgraded = Tune.Current().Values;
			Tune.Set(TEXT("TrailM"), .05f);
			Check(Tune.RestoreSession() && Tune.Current().Values.OrderIndependentCompareEqual(Upgraded)
				&& Store.LoadSession(Source, Error) && Source.Values.OrderIndependentCompareEqual(Trail.Values),
				TEXT("trail v5 session migration in memory"));
			Trail.Name = TEXT("Partial road fields");
			Trail.Values.Add(TEXT("TrailM"), .11f);
			Check(Store.Save(Trail, false, Error) && !Tune.Load(Trail.Name)
				&& Tune.Current().Values.OrderIndependentCompareEqual(Upgraded), TEXT("partial road upgrade rejected"));
			Trail.Name = TEXT("Mixed road fields");
			Trail.Values.Remove(TEXT("Grip"));
			Check(Store.Save(Trail, false, Error) && !Tune.Load(Trail.Name)
				&& Tune.Current().Values.OrderIndependentCompareEqual(Upgraded), TEXT("mixed 41-field shape rejected"));
			Tune.Revert();
		}

		void CheckPreviousImport(FRideTuning& Tune)
		{
			const FString PreviousPath = FPaths::GetPath(Tune.Directory()) / (bBalance ? TEXT("Wheels") : TEXT("Manual"));
			const FTuningStore Old(PreviousPath, bBalance ? ETuningSchema::WheelsV4 : ETuningSchema::ManualV3);
			FTuningPreset Classic = InitialFactory;
			Classic.Name = TEXT("Classic setup");
			Classic.Notes = TEXT("Copied from previous ride");
			for (const auto& F : Tune.Fields())
				if (F.Page == ETuningPage::Road || F.Page == (bBalance ? ETuningPage::Handling : ETuningPage::Wheels)) Classic.Values.Remove(F.Key);
			if (bBalance)
			{
				for (const TCHAR* Key : DigitalBrakeFields) Classic.Values.Remove(Key);
				Classic.Values.Add(TEXT("TurnRadiusM"), 6.f);
				Classic.Values.Add(TEXT("YawLimitDegPerSec"), 48.f);
				Classic.Values.Add(TEXT("SteeringPerSecond"), 5.f);
				Classic.Values.Add(TEXT("CenteringPerSecond"), 5.f);
				Classic.Values.Add(TEXT("ParkingBoostPercent"), 35.f);
				Classic.Values.Add(TEXT("SteeringFadeKmh"), 18.f);
				Classic.Values.Add(TEXT("LeanLimitDeg"), 18.f);
				Classic.Values.Add(TEXT("LeanResponsePerSec"), 9.f);
				Classic.Values.Add(TEXT("BarAngleDeg"), 14.f);
			}
			const auto Defaults = Classic.Values;
			Classic.Values.FindChecked(TEXT("SteeringPerSecond")) = 4.25f;
			if (bBalance) Classic.Values.FindChecked(TEXT("Grip")) = .7f;
			FString Error;
			Check(Classic.Values.Num() == (bBalance ? 39 : 31) && Old.Save(Classic, false, Error) && Old.SaveSession(Classic, Defaults, Error)
				&& Tune.HasPreviousSession() && Tune.PreviousPresets().Contains(Classic.Name), TEXT("previous import fixtures"));
			const FString Session = PreviousPath / TEXT("LastSession.json");
			const FString Named = PreviousPath / TEXT("Presets/Classic setup.json");
			TArray<uint8> SessionBytes, NamedBytes, After;
			Check(FFileHelper::LoadFileToArray(SessionBytes, *Session) && FFileHelper::LoadFileToArray(NamedBytes, *Named),
				TEXT("read original previous fixtures"));
			Tune.Set(TEXT("Grip"), .35f);
			if (bBalance)
			{
				Tune.Set(TEXT("BalanceAssist"), 0.f);
				Tune.Set(TEXT("TrailPressure"), .5f);
			}
			Check(Tune.ImportPrevious() && Tune.Get(TEXT("Grip")) == (bBalance ? .7f : Tune.Default(TEXT("Grip")))
				&& (bBalance ? Tune.Get(TEXT("BalanceAssist")) == 1.f : Tune.Get(TEXT("SteeringPerSecond")) == 4.25f)
				&& Tune.Changes() == 1, TEXT("previous session import"));
			Tune.Factory();
			Check(Tune.ImportPrevious(Classic.Name) && Tune.Current().Notes == Classic.Notes && Tune.Changes() == 1
				&& Tune.Save(Classic.Name) && Tune.SaveSession(), TEXT("previous named import saved separately"));
			Check(FFileHelper::LoadFileToArray(After, *Session) && After == SessionBytes
				&& FFileHelper::LoadFileToArray(After, *Named) && After == NamedBytes, TEXT("previous files intact"));
			const auto Imported = Tune.Current().Values;
			if (bBalance)
			{
				FTuningPreset Bad = Classic;
				Bad.Name = TEXT("Bad steering");
				Bad.Values.FindChecked(TEXT("SteeringPerSecond")) = -1.f;
				Check(Old.Save(Bad, false, Error) && !Tune.ImportPrevious(Bad.Name)
					&& Tune.Current().Values.OrderIndependentCompareEqual(Imported), TEXT("invalid retired setting rejected"));
				Bad = Classic;
				Bad.Name = TEXT("Foreign handling");
				Bad.Values.Add(TEXT("BalanceAssist"), 0.f);
				Check(Old.Save(Bad, false, Error) && !Tune.ImportPrevious(Bad.Name)
					&& Tune.Current().Values.OrderIndependentCompareEqual(Imported), TEXT("extra v5 field rejected"));
				Bad = Classic;
				Bad.Name = TEXT("Foreign brake controls");
				for (const TCHAR* Key : DigitalBrakeFields) Bad.Values.Add(Key, .5f);
				Check(Old.Save(Bad, false, Error) && !Tune.ImportPrevious(Bad.Name)
					&& Tune.Current().Values.OrderIndependentCompareEqual(Imported), TEXT("v4 with all v5 brake fields rejected"));
			}
			Classic.Name = TEXT("Incomplete");
			Classic.Values.Remove(TEXT("TopSpeedKmh"));
			Check(Old.Save(Classic, false, Error) && !Tune.ImportPrevious(Classic.Name)
				&& Tune.Current().Values.OrderIndependentCompareEqual(Imported), TEXT("partial previous import rejected"));
			FTuningPreset Partial = Tune.Current();
			Partial.Name = TEXT("Missing wheel inertia");
			Partial.Values.Remove(TEXT("RearInertiaKgM2"));
			Check(FTuningStore(Tune.Directory(), Tune.GetSchema()).Save(Partial, false, Error) && !Tune.Load(Partial.Name)
				&& Tune.Current().Values.OrderIndependentCompareEqual(Imported), TEXT("partial wheel preset rejected"));
			Tune.Revert();
		}

		void CheckUnits(FRideTuning& Tune)
		{
			auto Edit = [&](const TCHAR* Key, float Display, float Stored, float Tolerance = .0001f)
			{
				const auto* Field = Tune.Fields().FindByPredicate([&](const FTuningField& F) { return F.Key == Key; });
				if (!Field) { Check(false, Key); return; }
				Tune.SetDisplay(*Field, Display);
				Check(FMath::IsNearlyEqual(Tune.Get(Key), Stored, Tolerance)
					&& FMath::IsNearlyEqual(Field->ToDisplay(Tune.Get(Key)), Display, .005f), Key);
			};
			if (bMT07)
			{
				Check(Tune.Get(TEXT("RiderKg")) == 82.f && Tune.Get(TEXT("DrivePercent")) == 100.f, TEXT("MT-07 load defaults"));
				Edit(TEXT("RiderKg"), 200.f, 90.718474f);
				Edit(TEXT("DrivePercent"), 85.f, 85.f);
				if (bBalance)
				{
					Edit(TEXT("BrakeApplySeconds"), .72f, .72f);
					Edit(TEXT("BrakeReleaseSeconds"), .26f, .26f);
					Edit(TEXT("TrailPressure"), 36.f, .36f);
					Edit(TEXT("BalanceAssist"), 75.f, .75f);
					Edit(TEXT("LeanDeg"), 29.f, 29.f);
					Edit(TEXT("ParkingDeg"), 16.f, 16.f);
					Edit(TEXT("IntentPerSecond"), 4.f, 4.f);
					Edit(TEXT("ReturnPerSecond"), 3.5f, 3.5f);
					Edit(TEXT("TorqueNm"), 7.f, 9.490726f);
					Edit(TEXT("Cornering"), 8.f, 8.f);
					Edit(TEXT("RollDamping"), 2.f, 2.f);
					Edit(TEXT("Roughness"), 50.f, .5f);
					Edit(TEXT("LooseGrip"), 95.f, .95f);
					Edit(TEXT("Rebound"), 1.2f, 1.2f);
					Edit(TEXT("Breakaway"), 70.f, .7f);
					Edit(TEXT("RelaxationM"), 10.f, .254f);
					Edit(TEXT("TrailM"), 4.f, .1016f);
					Edit(TEXT("RakeDeg"), 26.f, 26.f);
					Edit(TEXT("SteeringInertia"), 3.f, .1264204f);
				}
				else
				{
					Edit(TEXT("CenteringPerSecond"), 3.25f, 3.25f);
					Edit(TEXT("SteeringFadeKmh"), 12.f, 19.312128f);
					Edit(TEXT("ParkingBoostPercent"), 35.f, 35.f);
				}
			}
			if (bManual)
			{
				Check(Tune.Fields().Num() == (bBalance ? 49 : bWheels ? 39 : 31) && Tune.Get(TEXT("BitePullPercent")) == 75.f
					&& Tune.Get(TEXT("FullPullPercent")) == 25.f, TEXT("manual factory friction zone"));
				Edit(TEXT("BitePullPercent"), 67.f, 67.f);
				Edit(TEXT("FullPullPercent"), 30.f, 30.f);
				Edit(TEXT("CapacityNm"), 70.f, 94.90726f);
				Edit(TEXT("StallRpm"), 600.f, 600.f);
				Edit(TEXT("ClutchReleaseSeconds"), .47f, .47f);
				Edit(TEXT("EngineVolumePercent"), 0.f, 0.f);
				Tune.Set(TEXT("BitePullPercent"), 0.f);
				Tune.Set(TEXT("FullPullPercent"), 100.f);
				Check(Tune.Get(TEXT("BitePullPercent")) == 50.f && Tune.Get(TEXT("FullPullPercent")) == 45.f,
					TEXT("manual engagement bounds preserve lever order"));
			}
			if (bWheels)
			{
				Edit(TEXT("Grip"), .35f, .35f);
				Edit(TEXT("FrontFraction"), 51.f, .51f);
				Edit(TEXT("HeightM"), 20.f, .508f);
				Edit(TEXT("FrontInertiaKgM2"), 15.f, .632102f);
				Edit(TEXT("RearInertiaKgM2"), 20.f, .842802f);
				Edit(TEXT("FrontSpringNPerM"), 160.f, 28020.294f, .01f);
				Edit(TEXT("RearSpringNPerM"), 220.f, 38527.904f, .01f);
				Edit(TEXT("DampingRatio"), .95f, .95f);
			}
			Edit(TEXT("TopSpeedKmh"), 60.f, 96.56064f);
			if (!bBalance) Edit(TEXT("TurnRadiusM"), 20.f, 6.096f);
			Edit(TEXT("EyeHeightCm"), 58.f, 147.32f);
			Edit(TEXT("EyeForwardCm"), -12.25f, -31.115f);
			Edit(TEXT("FrontBrakeMps2"), 15.f, 4.572f);
			Edit(TEXT("RearBrakeMps2"), 10.f, 3.048f);
			Edit(TEXT("CoastMps2"), 1.f, .3048f);
			const auto Edited = Tune.Current().Values;
			Check(Tune.Save(TEXT("US units")), TEXT("save converted edits"));
			Tune.Factory();
			Check(Tune.Load(TEXT("US units")) && Tune.Current().Values.OrderIndependentCompareEqual(Edited),
				TEXT("converted settings round trip"));

			Tune.Set(TEXT("AccelerationMps2"), 7.f);
			Edit(TEXT("AccelerationMps2"), 22.97f, 7.f);
			const float SpeedBound = bMT07 ? 230.4f : 108.f;
			Edit(TEXT("TopSpeedKmh"), bMT07 ? 143.16f : 67.11f, SpeedBound);
			Check(Tune.Save(TEXT("Upper bound")), TEXT("save speed limit"));
			Tune.Factory();
			Check(Tune.Load(TEXT("Upper bound")) && Tune.Get(TEXT("TopSpeedKmh")) == SpeedBound
				&& Tune.Get(TEXT("AccelerationMps2")) == 7.f, TEXT("preset precision at speed limit"));
			Tune.Revert();
		}

		void CheckPresets(FRideTuning& Tune)
		{
			if (Tune.GetSchema() == ETuningSchema::MT07V2) CheckSteeringUpgrade(Tune);
			if (bBalance) CheckBalanceUpgrade(Tune);
			if (bWheels) CheckPreviousImport(Tune);
			CheckUnits(Tune);
			const FTuningPreset Factory = Tune.Current();
			Tune.Set(TEXT("AccelerationMps2"), 2.f);
			Tune.SetNotes(TEXT("Discard"));
			Tune.Revert();
			Check(Tune.Current().Values.OrderIndependentCompareEqual(Factory.Values)
				&& Tune.Current().Notes == Factory.Notes, TEXT("revert on open"));

			Tune.Set(TEXT("AccelerationMps2"), 2.f);
			Tune.Set(TEXT("TopSpeedKmh"), 21.6f);
			Tune.Set(TEXT("HorizontalFovDeg"), 80.f);
			if (bManual)
			{
				Tune.Set(TEXT("ClutchReleaseSeconds"), .9f);
				Tune.Set(TEXT("EngineVolumePercent"), 27.f);
				Tune.Set(TEXT("BitePullPercent"), 82.f);
				if (bWheels) Tune.Set(TEXT("Grip"), .85f);
				if (bBalance)
				{
					Tune.Set(TEXT("LeanDeg"), 28.f);
					Tune.Set(TEXT("TrailPressure"), .32f);
				}
			}
			const FString Name = TEXT("Slow loop");
			const FString Notes = TEXT("Run 1\nReduced speed, \"wide\" turn.");
			Tune.SetNotes(Notes);
			Check(!Tune.Save(TEXT("bad/name")) && !Tune.Save(TEXT("Factory")), TEXT("reserved or unsafe name accepted"));
			Check(Tune.Save(Name), TEXT("initial save"));
			if (Failures) return;
			Tune.SetNotes(TEXT("Do not overwrite"));
			Check(!Tune.Save(Name) && Tune.Load(Name) && Tune.Current().Notes == Notes, TEXT("overwrite protection"));
			Tune.SetNotes(Notes + TEXT(" Run 2"));
			Check(Tune.Save(Name, true), TEXT("confirmed overwrite"));

			Tune.Factory();
			Check(Tune.Current().Values.OrderIndependentCompareEqual(Factory.Values)
				&& Tune.Current().Notes == Factory.Notes, TEXT("restore factory"));
			Check(Tune.Load(Name) && Tune.Current().Notes == Notes + TEXT(" Run 2")
				&& FMath::IsNearlyEqual(Tune.Get(TEXT("AccelerationMps2")), 2.f)
				&& FMath::IsNearlyEqual(Tune.Get(TEXT("TopSpeedKmh")), 21.6f)
				&& FMath::IsNearlyEqual(Tune.Get(TEXT("HorizontalFovDeg")), 80.f), TEXT("load settings and notes"));
			Expected = Tune.Current();

			FTuningPreset Invalid = Expected;
			Invalid.Name = TEXT("OutOfRange");
			Invalid.Values.FindChecked(TEXT("AccelerationMps2")) = -100.f;
			FString Error;
			Check(FTuningStore(Tune.Directory(), Tune.GetSchema()).Save(Invalid, false, Error) && !Tune.Load(Invalid.Name),
				TEXT("out-of-range preset rejection"));
			// A matching key set with a foreign schema must be refused before applying any field.
			Invalid = Expected;
			Invalid.Name = TEXT("Wrong model");
			Invalid.Values.FindChecked(TEXT("HorizontalFovDeg")) = 100.f;
			const FTuningStore Other(Tune.Directory(), bMT07 && !bManual ? ETuningSchema::LegacyV1 : ETuningSchema::MT07V2);
			Check(Other.Save(Invalid, false, Error) && !Tune.Load(Invalid.Name)
				&& Tune.Current().Values.OrderIndependentCompareEqual(Expected.Values), TEXT("incompatible model rejection"));
			const FString Broken = Tune.Directory() / TEXT("Presets/Broken.json");
			Check(FFileHelper::SaveStringToFile(TEXT("{"), *Broken, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
				&IFileManager::Get(), FILEWRITE_NoReplaceExisting), TEXT("create malformed fixture"));
			Check(!Tune.Load(TEXT("Broken")) && Tune.Current().Values.OrderIndependentCompareEqual(Expected.Values)
				&& Tune.Current().Notes == Expected.Notes && Tune.Current().Name == Name, TEXT("malformed load changed tune"));
		}

		void CheckLegacyFiles(AMotorcyclePawn& Bike, ARiderController& PC, const FString& Directory)
		{
			// A fixed v1 document, independent of today's writer and defaults. Only the rolling
			// snapshot carries a later edit to the throttle and its own notes.
			const FString Folder = Directory / TEXT("V1 fixtures");
			const FString NamedPath = Folder / TEXT("Presets/Old ride.json");
			const FString SessionPath = Folder / TEXT("LastSession.json");
			const FString Values = TEXT(R"({"AccelerationMps2":7,"TopSpeedKmh":108,"ThrottlePerSecond":9,)")
				TEXT(R"("TaperPercent":20,"CoastMps2":0.45,"FrontBrakeMps2":4.5,"RearBrakeMps2":2.8,)")
				TEXT(R"("TurnRadiusM":6,"YawLimitDegPerSec":48,"SteeringPerSecond":10,"LeanLimitDeg":18,)")
				TEXT(R"("LeanResponsePerSec":9,"BarAngleDeg":12,"HorizontalFovDeg":90,"EyeHeightCm":145,)")
				TEXT(R"("EyeForwardCm":-32,"CameraPitchDeg":-13,"CameraRollPercent":35,"LookYawDeg":65,)")
				TEXT(R"("LookPitchDeg":20,"LookResponsePerSec":8})");
			const FString Header = TEXT(R"({"Version":1,"SavedUtc":"2026-01-01T00:00:00Z","Name":"Old ride",)");
			const FString Named = Header + TEXT(R"("Notes":"Named v1","Values":)") + Values + TEXT("}");
			const FString Session = Header + TEXT(R"("Notes":"Later v1","Values":)")
				+ Values.Replace(TEXT("\"ThrottlePerSecond\":9"), TEXT("\"ThrottlePerSecond\":3"))
				+ TEXT(",\"Defaults\":") + Values.Replace(TEXT("\"AccelerationMps2\":7"), TEXT("\"AccelerationMps2\":3.6"))
					.Replace(TEXT("\"TopSpeedKmh\":108"), TEXT("\"TopSpeedKmh\":50.4"))
				+ TEXT(R"(,"Changed":{"AccelerationMps2":7,"TopSpeedKmh":108,"ThrottlePerSecond":3}})");
			auto Write = [](const FString& Path, const FString& Text)
			{
				return IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true)
					&& FFileHelper::SaveStringToFile(Text, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
						&IFileManager::Get(), FILEWRITE_NoReplaceExisting);
			};
			auto Intact = [](const FString& Path, const FString& Text)
			{
				TArray<uint8> Bytes;
				const FTCHARToUTF8 Original(*Text);
				return FFileHelper::LoadFileToArray(Bytes, *Path) && Bytes.Num() == Original.Length()
					&& FMemory::Memcmp(Bytes.GetData(), Original.Get(), Bytes.Num()) == 0;
			};
			Check(Write(NamedPath, Named) && Write(SessionPath, Session), TEXT("independent v1 fixtures"));
			if (Failures) return;
			FRideTuning Loaded(Bike, PC, Folder);
			auto Matches = [&](float Throttle, const TCHAR* Notes)
			{
				auto ExpectedValues = InitialFactory.Values;
				ExpectedValues.Add(TEXT("AccelerationMps2"), 7.f);
				ExpectedValues.Add(TEXT("TopSpeedKmh"), 108.f);
				ExpectedValues.Add(TEXT("ThrottlePerSecond"), Throttle);
				return Loaded.Current().Name == TEXT("Old ride") && Loaded.Current().Notes == Notes
					&& Loaded.Current().Values.OrderIndependentCompareEqual(ExpectedValues);
			};
			Check(!Loaded.HasError() && Matches(3.f, TEXT("Later v1")), TEXT("v1 session restore"));
			Check(Loaded.Load(TEXT("Old ride")) && Matches(9.f, TEXT("Named v1")), TEXT("v1 named restore"));
			Check(Loaded.RestoreSession() && Matches(3.f, TEXT("Later v1")), TEXT("v1 reload after named"));
			Check(Intact(NamedPath, Named) && Intact(SessionPath, Session), TEXT("v1 source bytes changed"));

			for (const FString& Unsafe : {FString(TEXT("{")), Session.Replace(TEXT("\"Version\":1"), TEXT("\"Version\":99")),
				Session.Replace(TEXT("\"TopSpeedKmh\":50.4"), TEXT("\"UnknownField\":50.4"))})
			{
				const FString BadFolder = Folder / FGuid::NewGuid().ToString();
				const FString BadPath = BadFolder / TEXT("LastSession.json");
				Check(Write(BadPath, Unsafe), TEXT("invalid session fixture"));
				FRideTuning Protected(Bike, PC, BadFolder);
				Check(Protected.HasError() && Protected.Current().Values.OrderIndependentCompareEqual(InitialFactory.Values)
					&& !Protected.SaveSession() && Intact(BadPath, Unsafe), TEXT("invalid session protected"));
			}
			UE_LOG(LogTemp, Display, TEXT("TuningTest v1 named and rolling checks, malformed, future and mismatched sessions, failures=%d"), Failures);
		}

		void CheckRepossess(AMotorcyclePawn& Bike, ARiderController& PC)
		{
			const auto Outgoing = PC.GetTuning();
			Outgoing->Set(TEXT("ThrottlePerSecond"), 2.f);
			const TCHAR* Response = bBalance ? TEXT("IntentPerSecond") : TEXT("SteeringPerSecond");
			Outgoing->Set(Response, 3.f);
			Outgoing->Set(TEXT("EyeHeightCm"), 130.f);
			Check(Outgoing->Changes() >= 3, TEXT("repossess setup"));
			PC.UnPossess();
			PC.Possess(&Bike);
			const auto Fresh = PC.GetTuning();
			// Each test possession gets a new empty directory, without an autosave to mask stale fields.
			if (!Fresh || PC.GetPawn() != &Bike || Outgoing->Directory() == Fresh->Directory())
			{
				Check(false, TEXT("new isolated possession"));
				return;
			}
			Check(Fresh->Current().Values.OrderIndependentCompareEqual(InitialFactory.Values), TEXT("factory after repossession"));
			Fresh->Set(TEXT("ThrottlePerSecond"), 1.f);
			Fresh->Factory();
			Check(Fresh->Current().Values.OrderIndependentCompareEqual(InitialFactory.Values)
				&& FMath::IsNearlyEqual(Bike.FindComponentByClass<UCameraComponent>()->FieldOfView, InitialFactory.Values.FindChecked(TEXT("HorizontalFovDeg"))),
				TEXT("factory command after repossession"));
			UE_LOG(LogTemp, Display, TEXT("TuningTest repossessed throttle=%.2f steering=%.2f unchanged=%d"),
				Fresh->Default(TEXT("ThrottlePerSecond")), Fresh->Default(Response),
				int32(Fresh->Current().Values.OrderIndependentCompareEqual(InitialFactory.Values)));
			if (!bMT07 && !Failures) CheckLegacyFiles(Bike, PC, Fresh->Directory());
		}

		void Tick(UWorld* World, float Dt)
		{
			if (Phase == EPhase::Done) return;
			if (Failures)
			{
				Finish();
				return;
			}
			Time += Dt;
			auto* PC = Cast<ARiderController>(World->GetFirstPlayerController());
			auto* Bike = PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
			auto* Camera = Bike ? Bike->FindComponentByClass<UCameraComponent>() : nullptr;
			if (!PC || !Camera || !PC->GetTuning() || Time > 8)
			{
				Check(false, TEXT("missing camera, possession, tuning or timeout"));
				Finish();
				return;
			}

			auto Key = [PC](FKey K, bool bDown)
			{
				PC->InputKey(FInputKeyEventArgs::CreateSimulated(K, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f));
			};
			auto MenuKeys = [&](bool bDown)
			{
				for (const FKey& K : {EKeys::W, EKeys::D, EKeys::S, EKeys::SpaceBar, EKeys::R, EKeys::Right}) Key(K, bDown);
			};

			FRideTuning& Tune = *PC->GetTuning();
			const FVector Here = Bike->GetActorLocation();
			const float Speed = Bike->GetRide().GetSpeedKmh();
			const auto& Input = Bike->GetRide().GetCommands();
			const auto RollingJ = [&]()
			{
				const auto& Wheels = Bike->GetRide().Wheels();
				return .5 * (265. * FMath::Square(Speed/3.6) + .55 * FMath::Square(Wheels.Front.Omega)
					+ .75 * FMath::Square(Wheels.Rear.Omega));
			};

			switch (Phase)
			{
			case EPhase::Settle:
				if (Time >= 1.)
				{
					bMT07 = !FParse::Param(FCommandLine::Get(), TEXT("LegacyRide"));
					bManual = FParse::Param(FCommandLine::Get(), TEXT("ManualRide"));
					bWheels = FParse::Param(FCommandLine::Get(), TEXT("WheelRide"));
					bBalance = FParse::Param(FCommandLine::Get(), TEXT("BalanceRide"));
					InitialFactory = Tune.Current();
					Check(Bike->GetRide().IsMT07() == bMT07 && Bike->GetRide().IsManual() == bManual
						&& Bike->GetRide().UsesWheels() == bWheels
						&& Bike->GetRide().UsesBalance() == bBalance
						&& Tune.GetSchema() == (bBalance ? ETuningSchema::BalanceV5 : bWheels ? ETuningSchema::WheelsV4 : bManual ? ETuningSchema::ManualV3 :
							bMT07 ? ETuningSchema::MT07V2 : ETuningSchema::LegacyV1),
						TEXT("requested powertrain and tuning schema"));
					UE_LOG(LogTemp, Display, TEXT("TuningTest schema=%d fields=%d"), int32(Tune.GetSchema()), Tune.Fields().Num());
					Check(FPaths::IsUnderDirectory(Tune.Directory(), FPaths::ProjectSavedDir() / TEXT("Automation/Tuning"))
						&& !Tune.HasSession() && Tune.List().IsEmpty(), TEXT("requires isolated test directory"));
					Key(EKeys::F3, true);
					Key(EKeys::F3, false);
					Check(PC->ShowTelemetry(), TEXT("F3 enable telemetry"));
					Key(EKeys::F3, true);
					Key(EKeys::F3, false);
					Check(!PC->ShowTelemetry(), TEXT("F3 disable telemetry"));
					Start = Here;
					if (bManual)
					{
						Check(FPaths::GetCleanFilename(Tune.Directory()) == (bBalance ? TEXT("Balance") : bWheels ? TEXT("Wheels") : TEXT("Manual")),
							TEXT("manual profile isolation"));
						Check(!Bike->GetRide().Shaft().bRunning && Bike->GetRide().Shaft().Rpm == 0., TEXT("manual lot engine off"));
						Key(EKeys::I, true);
						Key(EKeys::I, false);
						Key(EKeys::C, true);
						Next(EPhase::Pull);
						break;
					}
					Key(EKeys::W, true);
					Next(EPhase::Launch);
				}
				break;
			case EPhase::Pull:
				if (Time >= .45)
				{
					Check(Bike->GetRide().Shaft().bRunning, TEXT("manual engine started"));
					Key(EKeys::Q, true);
					Key(EKeys::Q, false);
					Next(EPhase::First);
				}
				break;
			case EPhase::First:
				if (Time >= .3)
				{
					Check(Bike->GetRide().GetGear() == 1 && Speed == 0.f, TEXT("first selected with clutch open"));
					Key(EKeys::C, false);
					Key(EKeys::W, true);
					Next(Bike->GetResetCount() == 0 ? EPhase::Launch : EPhase::Drive);
				}
				break;
			case EPhase::Launch:
				if (Speed >= (bManual ? 18.f : 8.f))
				{
					Key(EKeys::W, false);
					Key(EKeys::F2, true);
					Next(EPhase::Open);
				}
				break;
			case EPhase::Open:
				Key(EKeys::F2, false);
				Check(PC->IsTuningOpen() && Speed > 0.f, TEXT("F2 open in motion"));
				Frozen = Here;
				FrozenSpeed = Speed;
				FrozenJ = RollingJ();
				FrozenRear = Bike->GetRide().Wheels().Rear.Omega;
				if (FApp::CanEverRender())
				{
					SelectTab(*PC, TEXT("Handling"));
					Next(EPhase::Handling);
				}
				else Next(EPhase::Inspect);
				break;
			case EPhase::Handling:
				if (Time >= .25)
				{
					auto Panel = PC->GetTuningPanel();
					Check(Panel && FindControl(Panel.ToSharedRef(), TEXT("Clutch")).IsValid() == bManual, TEXT("manual clutch tab"));
					Check(Panel && FindControl(Panel.ToSharedRef(), TEXT("Wheels")).IsValid() == bWheels, TEXT("wheel ride tab"));
					Check(Panel && FindControl(Panel.ToSharedRef(), TEXT("Road")).IsValid() == Bike->GetRide().UsesRoadModel(), TEXT("road dynamics tab"));
					for (const TCHAR* Field : {TEXT("CenteringPerSecond"), TEXT("ParkingBoostPercent"), TEXT("SteeringFadeKmh")})
					{
						Check(Panel && FindControl(Panel.ToSharedRef(), Field).IsValid() == (bMT07 && !bBalance), TEXT("steering fields for selected model"));
					}
					for (const auto& Field : Tune.Fields())
					{
						if (Field.Page == ETuningPage::Handling)
							Check(Panel && FindControl(Panel.ToSharedRef(), FName(*Field.Key)).IsValid(), TEXT("handling tab control"));
					}
					FScreenshotRequest::RequestScreenshot(TEXT("TuningHandling"), true, true);
					HandlingScreenshot = FScreenshotRequest::GetFilename();
					Next(bManual ? EPhase::Clutch : EPhase::ReturnToDrive);
				}
				break;
			case EPhase::Clutch:
				if (Time <= Dt) SelectTab(*PC, TEXT("Clutch"));
				if (Time >= .25)
				{
					auto Panel = PC->GetTuningPanel();
					for (const auto& Field : Tune.Fields())
					{
						if (Field.Page == ETuningPage::Clutch)
							Check(Panel && FindControl(Panel.ToSharedRef(), FName(*Field.Key)).IsValid(), TEXT("clutch tab control"));
					}
					FScreenshotRequest::RequestScreenshot(TEXT("TuningClutch"), true, true);
					ClutchScreenshot = FScreenshotRequest::GetFilename();
					Next(bWheels ? EPhase::Wheels : EPhase::ReturnToDrive);
				}
				break;
			case EPhase::Wheels:
				if (Time <= Dt) SelectTab(*PC, TEXT("Wheels"));
				if (Time >= .25)
				{
					auto Panel = PC->GetTuningPanel();
					for (const auto& Field : Tune.Fields())
					{
						if (Field.Page == ETuningPage::Wheels)
							Check(Panel && FindControl(Panel.ToSharedRef(), FName(*Field.Key)).IsValid(), TEXT("wheel tab control"));
					}
					FScreenshotRequest::RequestScreenshot(TEXT("TuningWheels"), true, true);
					WheelsScreenshot = FScreenshotRequest::GetFilename();
					Next(Tune.UsesRoadModel() ? EPhase::Road : EPhase::ReturnToDrive);
				}
				break;
			case EPhase::Road:
				if (Time <= Dt) SelectTab(*PC, TEXT("Road"));
				if (Time >= .25)
				{
					auto Panel = PC->GetTuningPanel();
					for (const auto& Field : Tune.Fields())
					{
						if (Field.Page == ETuningPage::Road)
							Check(Panel && FindControl(Panel.ToSharedRef(), FName(*Field.Key)).IsValid(), TEXT("road tab control"));
					}
					FScreenshotRequest::RequestScreenshot(TEXT("TuningRoad"), true, true);
					RoadScreenshot = FScreenshotRequest::GetFilename();
					Next(EPhase::ReturnToDrive);
				}
				break;
			case EPhase::ReturnToDrive:
				if (Time >= .25)
				{
					Check(IFileManager::Get().FileSize(*HandlingScreenshot) > 0, TEXT("handling screenshot"));
					if (bManual) Check(IFileManager::Get().FileSize(*ClutchScreenshot) > 0, TEXT("clutch screenshot"));
					if (bWheels) Check(IFileManager::Get().FileSize(*WheelsScreenshot) > 0, TEXT("wheels screenshot"));
					if (Tune.UsesRoadModel()) Check(IFileManager::Get().FileSize(*RoadScreenshot) > 0, TEXT("road screenshot"));
					SelectTab(*PC, TEXT("Drive & brakes"));
					Next(EPhase::Inspect);
				}
				break;
			case EPhase::Inspect:
				if (Time >= .5)
				{
					if (FApp::CanEverRender())
					{
						FScreenshotRequest::RequestScreenshot(TEXT("TuningMenu"), true, true);
						Screenshot = FScreenshotRequest::GetFilename();
					}
					MenuKeys(true);
					Next(EPhase::SliderClick);
				}
				break;
			case EPhase::SliderClick:
				if (Time >= .25)
				{
					if (FApp::CanEverRender()) ClickAcceleration(*PC);
					// Give Slate a frame to refresh the slider's bound value before reading it.
					Next(EPhase::Edit);
				}
				break;
			case EPhase::Edit:
				if (Time >= .25)
				{
					UE_LOG(LogTemp, Display, TEXT("TuningTest frozenSpeedKmh=%.2f driftCm=%.3f capture=%s"),
						FrozenSpeed, FVector::Dist(Here, Frozen), *Screenshot);
					Check(PC->IsTuningOpen() && Here.Equals(Frozen, .01) && Speed == FrozenSpeed
						&& Bike->GetResetCount() == 0, TEXT("movement or reset in menu"));
					if (bWheels) Check(RollingJ() == FrozenJ, TEXT("wheel motion while paused"));
					if (FApp::CanEverRender()) Check(IFileManager::Get().FileSize(*Screenshot) > 0, TEXT("menu screenshot"));
					if (!Failures && FApp::CanEverRender()) CheckWidgets(*PC, Tune);
					if (!Failures) CheckPresets(Tune);
					Key(EKeys::F2, true);
					Next(EPhase::Resume);
				}
				break;
			case EPhase::Resume:
				Key(EKeys::F2, false);
				Check(!PC->IsTuningOpen() && Bike->GetResetCount() == 0 && Input.Throttle == 0.f
					&& Input.FrontBrake == 0.f && Input.RearBrake == 0.f && Input.Steer == 0.f && Input.LookYaw == 0.f,
					TEXT("F2 close or input leaked"));
				Next(EPhase::Neutral);
				break;
			case EPhase::Neutral:
				if (Time >= .25)
				{
					// A spinning rear can accelerate the body after the clutch opens.
					// Require falling combined kinetic energy and convergence to rolling.
					if (bWheels)
					{
						const auto& Rear = Bike->GetRide().Wheels().Rear;
						UE_LOG(LogTemp, Display, TEXT("TuningTest coast kmh=%.3f->%.3f rearRadSec=%.2f->%.2f energyJ=%.1f->%.1f"),
							FrozenSpeed,Speed,FrozenRear,Rear.Omega,FrozenJ,RollingJ());
						Check(FrozenRear*.31 > FrozenSpeed/3.6 && Rear.Omega < FrozenRear &&
							FMath::Abs(Rear.Slip) < .01 && RollingJ() < FrozenJ, TEXT("free wheel coast energy"));
					}
					Check(Bike->GetResetCount() == 0 && (bWheels || Speed < FrozenSpeed) && Speed > FrozenSpeed - (bMT07 ? 1.8f : 1.f)
						&& FMath::IsNearlyEqual(Camera->FieldOfView, 80.f) && FMath::IsNearlyZero(Bike->GetActorRotation().Yaw),
						TEXT("expected unsteered coasting with new FOV"));
					if (bManual)
					{
						const auto& Ride = Bike->GetRide();
						if (bWheels) Check(FMath::IsNearlyEqual(Ride.WheelSetup().Grip, .85f), TEXT("live road grip applied"));
						if (bBalance) Check(Ride.BalanceSetup().LeanDeg == 28.f, TEXT("live lean target applied"));
						Check(Ride.Shaft().bNeedClutch && Ride.Shaft().ClutchNm == 0. &&
							FMath::IsNearlyEqual(Ride.Setup().BitePull, .82f) && FMath::IsNearlyEqual(Ride.AudioVolume(), .27f),
							TEXT("in-gear resume must hold drive open and apply clutch and audio edits"));
					}
					FTuningPreset Session;
					FString Error;
					const FTuningStore Other(Tune.Directory(), bMT07 && !bManual ? ETuningSchema::LegacyV1 : ETuningSchema::MT07V2);
					Check(!Other.LoadSession(Session, Error), TEXT("incompatible session rejection"));
					Check(FTuningStore(Tune.Directory(), Tune.GetSchema()).LoadSession(Session, Error)
						&& Session.Values.OrderIndependentCompareEqual(Expected.Values)
						&& Session.Name == Expected.Name && Session.Notes == Expected.Notes, TEXT("last session roundtrip"));
					Tune.Factory();
					{
						const FRideTuning Reloaded(*Bike, *PC, Tune.Directory());
						Check(!Reloaded.HasError() && Reloaded.Changes() == (bBalance ? 9 : bWheels ? 7 : bManual ? 6 : 3) &&
							Reloaded.Current().Values.OrderIndependentCompareEqual(Expected.Values) &&
							Reloaded.Current().Notes == Expected.Notes && FMath::IsNearlyEqual(Camera->FieldOfView, 80.f),
							TEXT("automatic startup restore"));
					}
					Check(Tune.RestoreSession() && Tune.Current().Values.OrderIndependentCompareEqual(Expected.Values)
						&& Tune.Current().Notes == Expected.Notes, TEXT("restore session after factory reset"));
					MenuKeys(false);
					Next(EPhase::Reset);
				}
				break;
			case EPhase::Reset:
				if (Time >= .25)
				{
					Check(!PC->IsAwaitingNeutral(), TEXT("input rearm"));
					// County recovers in the last safe lane. A lot resets to its start.
					if (Bike->IsCounty())
					{
						const auto& HereOnRoad=Bike->CountyPosition();
						Check(HereOnRoad.bValid && HereOnRoad.Node==INDEX_NONE && !HereOnRoad.bLot,
							TEXT("expected a lane before recovery"));
						Start=FCounty::Get().Spawn(HereOnRoad.Edge,HereOnRoad.D,HereOnRoad.Direction).GetLocation();
					}
					Key(EKeys::R, true);
					Next(EPhase::Restart);
				}
				break;
			case EPhase::Restart:
				Key(EKeys::R, false);
				Check(Bike->GetResetCount() == 1 && Speed == 0.f && Here.Equals(Start, .1), TEXT("reset pose or speed"));
				Check(Tune.Current().Values.OrderIndependentCompareEqual(Expected.Values)
					&& Tune.Current().Notes == Expected.Notes, TEXT("R reset altered tuning"));
				Next(bManual ? EPhase::Rearm : EPhase::Drive);
				break;
			case EPhase::Rearm:
				if (Time >= .25)
				{
					Key(EKeys::C, true);
					Next(EPhase::Pull);
				}
				break;
			case EPhase::Drive:
				if (!bManual && Time >= .2 && Time - Dt < .2) Key(EKeys::W, true);
				if (bManual && Time >= .45 && Time - Dt < .45)
				{
					UE_LOG(LogTemp, Display, TEXT("TuningTest manual lever=%.3f t=%.3f release=%.2f"),
						Input.Clutch, Time, Tune.Get(TEXT("ClutchReleaseSeconds")));
					Check(FMath::IsNearlyEqual(Input.Clutch, .5f, .09f), TEXT("restored 0.9 s key release at half travel"));
				}
				if (Time >= 1. && MeasuredAcceleration == 0.f)
				{
					MeasuredAcceleration = (Speed - PreviousSpeed) / (Dt * 3.6f);
				}
				PreviousSpeed = Speed;
				if (Time >= 6.)
				{
					Key(EKeys::W, false);
					UE_LOG(LogTemp, Display, TEXT("TuningTest accelMps2=%.3f topKmh=%.3f fovDeg=%.1f resets=%d"),
						MeasuredAcceleration, Speed, Camera->FieldOfView, Bike->GetResetCount());
					Check(Bike->GetResetCount() == 1 && FMath::IsNearlyEqual(MeasuredAcceleration, 2.f, .05f)
						&& FMath::IsNearlyEqual(Speed, 21.6f, .1f) && FMath::IsNearlyEqual(Camera->FieldOfView, 80.f),
						TEXT("measured tuned run"));
					if (!Failures) CheckRepossess(*Bike, *PC);
					Finish();
				}
				break;
			case EPhase::Done:
				break;
			}
		}
	};
}

void StartTuningVerification(APracticeGameMode* Mode)
{
	const TSharedRef<FTuningVerification> Test = MakeShared<FTuningVerification>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode, [Mode, Test](UWorld* World, ELevelTick, float Dt)
	{
		if (World == Mode->GetWorld()) Test->Tick(World, Dt);
	});
}
#endif
