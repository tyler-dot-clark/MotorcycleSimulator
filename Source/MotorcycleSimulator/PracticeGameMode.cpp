#include "PracticeGameMode.h"

#include "AssistedRide.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "MotorcyclePawn.h"
#include "RiderController.h"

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
	DrawText(FString::FromInt(FMath::RoundToInt(Ride.GetSpeedKmh())), White, 40*S, 28*S, GEngine->GetLargeFont(), 1.5f*S);
	Label(TEXT("km/h"), 100, 49, White);
	Label(TEXT("ASSIST ON"), 166, 48, Mint);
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
	if (Ride.IsBlocked()) Prompt = TEXT("Blocked   /   R to reset");
	if (Rider->IsAwaitingNeutral()) Prompt = TEXT("Release all controls");
	DrawRect(Dark, 24*S, 119*S, 244*S, 36*S);
	Label(Prompt, 40, 127, Ride.IsBlocked() || Rider->IsAwaitingNeutral() ? Amber : White);
}
