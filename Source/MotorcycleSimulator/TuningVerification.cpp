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
		enum class EPhase { Settle, Launch, Open, Inspect, SliderClick, Edit, Resume, Neutral, Reset, Restart, Drive, Done };
		EPhase Phase = EPhase::Settle;
		double Time = 0.;
		int32 Failures = 0;
		bool bMT07 = false;
		FVector Start = FVector::ZeroVector;
		FVector Frozen = FVector::ZeroVector;
		float FrozenSpeed = 0.f;
		float MeasuredAcceleration = 0.f;
		float PreviousSpeed = 0.f;
		FString Screenshot;
		FTuningPreset Expected;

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

		void CheckUnits(FRideTuning& Tune)
		{
			auto Edit = [&](const TCHAR* Key, float Display, float Stored)
			{
				const auto* Field = Tune.Fields().FindByPredicate([&](const FTuningField& F) { return F.Key == Key; });
				if (!Field) { Check(false, Key); return; }
				Tune.SetDisplay(*Field, Display);
				Check(FMath::IsNearlyEqual(Tune.Get(Key), Stored, .0001f)
					&& FMath::IsNearlyEqual(Field->ToDisplay(Tune.Get(Key)), Display, .005f), Key);
			};
			if (bMT07)
			{
				Check(Tune.Get(TEXT("RiderKg")) == 82.f && Tune.Get(TEXT("DrivePercent")) == 100.f, TEXT("MT-07 load defaults"));
				Edit(TEXT("RiderKg"), 200.f, 90.718474f);
				Edit(TEXT("DrivePercent"), 85.f, 85.f);
			}
			Edit(TEXT("TopSpeedKmh"), 60.f, 96.56064f);
			Edit(TEXT("TurnRadiusM"), 20.f, 6.096f);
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
			const FTuningStore Other(Tune.Directory(), bMT07 ? ETuningSchema::LegacyV1 : ETuningSchema::MT07V2);
			Check(Other.Save(Invalid, false, Error) && !Tune.Load(Invalid.Name)
				&& Tune.Current().Values.OrderIndependentCompareEqual(Expected.Values), TEXT("incompatible model rejection"));
			const FString Broken = Tune.Directory() / TEXT("Presets/Broken.json");
			Check(FFileHelper::SaveStringToFile(TEXT("{"), *Broken, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
				&IFileManager::Get(), FILEWRITE_NoReplaceExisting), TEXT("create malformed fixture"));
			Check(!Tune.Load(TEXT("Broken")) && Tune.Current().Values.OrderIndependentCompareEqual(Expected.Values)
				&& Tune.Current().Notes == Expected.Notes && Tune.Current().Name == Name, TEXT("malformed load changed tune"));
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

			switch (Phase)
			{
			case EPhase::Settle:
				if (Time >= 1.)
				{
					bMT07 = !FParse::Param(FCommandLine::Get(), TEXT("LegacyRide"));
					Check(Bike->GetRide().IsMT07() == bMT07 && (Tune.GetSchema() == ETuningSchema::MT07V2) == bMT07,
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
					Key(EKeys::W, true);
					Next(EPhase::Launch);
				}
				break;
			case EPhase::Launch:
				if (Speed >= 8.f)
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
				Next(EPhase::Inspect);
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
					Check(Bike->GetResetCount() == 0 && Speed < FrozenSpeed && Speed > FrozenSpeed - (bMT07 ? 1.8f : 1.f)
						&& FMath::IsNearlyEqual(Camera->FieldOfView, 80.f) && FMath::IsNearlyZero(Bike->GetActorRotation().Yaw),
						TEXT("expected unsteered coasting with new FOV"));
					FTuningPreset Session;
					FString Error;
					const FTuningStore Other(Tune.Directory(), bMT07 ? ETuningSchema::LegacyV1 : ETuningSchema::MT07V2);
					Check(!Other.LoadSession(Session, Error), TEXT("incompatible session rejection"));
					Check(FTuningStore(Tune.Directory(), Tune.GetSchema()).LoadSession(Session, Error)
						&& Session.Values.OrderIndependentCompareEqual(Expected.Values)
						&& Session.Name == Expected.Name && Session.Notes == Expected.Notes, TEXT("last session roundtrip"));
					Tune.Factory();
					{
						const FRideTuning Reloaded(*Bike, *PC, Tune.Directory());
						Check(!Reloaded.HasError() && Reloaded.Changes() == 3 &&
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
					Key(EKeys::R, true);
					Next(EPhase::Restart);
				}
				break;
			case EPhase::Restart:
				Key(EKeys::R, false);
				Check(Bike->GetResetCount() == 1 && Speed == 0.f && Here.Equals(Start, .1)
					&& Tune.Current().Values.OrderIndependentCompareEqual(Expected.Values)
					&& Tune.Current().Notes == Expected.Notes, TEXT("R reset altered tuning"));
				Next(EPhase::Drive);
				break;
			case EPhase::Drive:
				if (Time >= .2 && Time - Dt < .2) Key(EKeys::W, true);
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
