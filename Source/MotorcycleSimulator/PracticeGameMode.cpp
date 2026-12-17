#include "PracticeGameMode.h"

#include "AssistedRide.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineBench.h"
#include "MotorcyclePawn.h"
#include "RiderController.h"
#include "RideTuning.h"

APracticeGameMode::APracticeGameMode()
{
	DefaultPawnClass = AMotorcyclePawn::StaticClass();
	PlayerControllerClass = ARiderController::StaticClass();
	HUDClass = APracticeHUD::StaticClass();
}

void APracticeHUD::DrawHUD()
{
	Super::DrawHUD();
	const auto* Rider = Cast<ARiderController>(PlayerOwner);
	const auto* Bike = Rider ? Cast<AMotorcyclePawn>(Rider->GetPawn()) : nullptr;
	if (!Bike || !Canvas)
	{
		return;
	}
	if (Rider->IsBenchOpen()) return;

#if WITH_DEV_AUTOMATION_TESTS
	if (const FNeutralBench* Bench = Bike->GetEngineBench())
	{
		DrawEngineBench(Bench->Engine.Read(), Rider->IsAwaitingNeutral(), Bench->Clock.Dropped);
		return;
	}
#endif
	const auto& Ride = Bike->GetRide();
	const auto& Input = Ride.GetCommands();
	const float S = FMath::Clamp(Canvas->SizeX / 1440.f, .75f, 2.f);
	const FLinearColor Dark(.008f, .017f, .028f, .91f);
	const FLinearColor Mint(.10f, .95f, .72f);
	const FLinearColor Amber(1.f, .57f, .11f);
	const FLinearColor White(.94f, .97f, 1.f);
	auto Label = [&](const FString& Text, float X, float Y, FLinearColor Ink, float Scale = 1.f)
	{
		DrawText(Text, Ink, X*S, Y*S, GEngine->GetMediumFont(), Scale*S);
	};

	DrawRect(Dark, 24*S, 24*S, 244*S, 90*S);
	DrawRect(Mint, 24*S, 24*S, 4*S, 90*S);
	DrawText(FString::FromInt(Ride.GetDisplaySpeedMph()), White, 40*S, 28*S, GEngine->GetLargeFont(), 1.5f*S);
	Label(TEXT("mph"), 100, 49, White);
	if (Ride.IsMT07())
	{
		Label(TEXT("MT-07   /   ASSIST"), 145, 34, Mint, .88f);
		Label(FString::Printf(TEXT("G%d    %d RPM"), Ride.GetGear(), FMath::RoundToInt(Ride.GetRpm())),
			145, 51, Ride.GetRpm() >= 8500.f ? Amber : White, .9f);
	}
	else Label(TEXT("ASSIST ON"), 166, 48, Mint);
	auto Meter = [&](const TCHAR* Name, float X, float Value, FLinearColor Ink)
	{
		Label(Name, X, 77, White, .85f);
		DrawRect(FLinearColor(.13f,.18f,.22f), X*S, 99*S, 60*S, 4*S);
		DrawRect(Ink, X*S, 99*S, 60*S*Value, 4*S);
	};
	Meter(TEXT("DRIVE"), 40, Input.Throttle, Mint);
	Meter(TEXT("FRONT"), 115, Input.FrontBrake, Amber);
	Meter(TEXT("REAR"), 190, Input.RearBrake, Amber);

	const TCHAR* Prompt = TEXT("01   Right turn");
	switch (Bike->GetStage())
	{
	case ECourseStage::LeftGate: Prompt = TEXT("02   Left turn"); break;
	case ECourseStage::StopBox: Prompt = TEXT("03   Stop in amber box"); break;
	case ECourseStage::Hit: Prompt = TEXT("On target   /   R to retry"); break;
	case ECourseStage::Miss: Prompt = TEXT("Outside box   /   R to retry"); break;
	default: break;
	}
	if (Bike->IsInspecting()) Prompt = TEXT("V   Next view     /     R   Reset");
	if (Ride.IsBlocked()) Prompt = TEXT("Blocked   /   R to reset");
	if (Rider->IsAwaitingNeutral() && !Rider->IsTuningOpen()) Prompt = TEXT("Release all controls");
	if (Rider->Events.NeedsArm()) Prompt = TEXT("Release controls, then tap I");
	if (Rider->UsbLost()) Prompt = TEXT("USB lost   /   F4 to reconnect");
	DrawRect(Dark, 24*S, 119*S, 244*S, 36*S);
	Label(Prompt, 40, 127, Ride.IsBlocked() || (Rider->IsAwaitingNeutral() && !Rider->IsTuningOpen()) ? Amber : White);
	if (const auto Tune = Rider->GetTuning())
	{
		DrawRect(Dark, 24*S, 160*S, 244*S, 32*S);
		Label(Rider->IsTuningOpen() ? TEXT("PAUSED     /     F2   Resume") : TEXT("F2 Tune    F3 Data    F4 Inputs    V View"), 35, 167, Mint, .85f);
		if (Rider->ShowTelemetry())
		{
			DrawRect(Dark, 24*S, 197*S, 244*S, 200*S);
			Label(TEXT("RIDE DATA"), 40, 207, Mint);
			Label(FString::Printf(TEXT("Bars     %+.2f     Lean   %+.1f°"), Ride.GetAppliedSteer(), Ride.GetLeanDegrees()), 40, 231, White);
			Label(FString::Printf(TEXT("Throttle   %.0f%%       FPS   %.0f"), 100.f * Input.Throttle, 1.f / FMath::Max(.0001f, GetWorld()->GetDeltaSeconds())), 40, 254, White);
			Label(FString::Printf(TEXT("Front   %.0f%%       Rear   %.0f%%"), Input.FrontBrake * 100.f, Input.RearBrake * 100.f), 40, 277, White);
			Label(FString::Printf(TEXT("Resets   %d       Hitches   %d"), Bike->GetResetCount(), Ride.GetDroppedFrames()), 40, 300, White);
			Label(FString::Printf(TEXT("%s   Clutch %.0f%%   %s"), Rider->UsingUsb() ? TEXT("USB") : TEXT("Keys / pad"),
				Input.Clutch * 100, Input.bValid ? TEXT("READY") : TEXT("LOCK")), 40, 325, Mint, .9f);
			const uint32* D = Rider->Events.Delivered;
			Label(FString::Printf(TEXT("Up %u    Down %u    Start %u    Cut %u"), D[0], D[1], D[2], D[3]), 40, 346, White, .82f);
			Label(Input.bMeasuredBars ? FString::Printf(TEXT("Bar input   %+.1f deg"), Input.BarDegrees) :
				TEXT("Requests only   /   auto shifts"), 40, 367, Mint, .9f);
		}
		if (Tune->HasError() && !Rider->IsTuningOpen())
		{
			DrawRect(Dark, 24*S, 402*S, 244*S, 34*S);
			Label(TEXT("F2   Check preset error"), 40, 410, Amber);
		}
	}
}
