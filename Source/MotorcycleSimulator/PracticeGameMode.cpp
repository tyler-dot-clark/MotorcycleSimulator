#include "PracticeGameMode.h"

#include "AssistedRide.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineBench.h"
#include "FlintScene.h"
#include "MotorcyclePawn.h"
#include "RiderController.h"
#include "RideTuning.h"

namespace FlintHUD
{
	// Cache a lightweight projection of the immutable course at HUD resolution.
	// +X points right and +Y down, so heading and river retain their relative orientation.
	struct FMap
	{
		static constexpr int32 Segments = 120;
		static constexpr int32 RiverSegments = 36;
		FVector2D Center;
		double Scale;
		FVector2D Track[Segments+1];
		FVector2D Water[RiverSegments+1];
		TArray<FVector2D> Stops;

		FVector2D Project(const FVector& WorldMetres) const
		{
			return FVector2D(122.,88.) + (FVector2D(WorldMetres)-Center)*Scale;
		}

		explicit FMap(const FFlintRoute& Route)
		{
			FBox2D Bounds(ForceInit);
			for (const FFlintPoint& P : Route.Road) Bounds += FVector2D(P.P);
			Center = Bounds.GetCenter();
			Scale = FMath::Min(202./Bounds.GetSize().X, 94./Bounds.GetSize().Y);
			for (int32 I=0; I<=Segments; ++I)
				Track[I] = Project(Route.At(Route.Length*I/Segments).P);
			for (int32 I=0; I<=RiverSegments; ++I)
			{
				const double Y = Center.Y + (double(I)/RiverSegments-.5)*110./Scale;
				Water[I] = Project(FVector(FFlintScene::RiverX(Y), Y, 0));
			}
			for (double D : Route.Stations) Stops.Add(Project(Route.At(D).P));
		}
	};
}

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
	const bool bFlint = Bike->IsFlint();
	float SpeedScale = 1.5f;
	if (bFlint)
	{
		float W = 0, H = 0;
		GetTextSize(TEXT("888"), W, H, GEngine->GetLargeFont());
		if (W > 0 && H > 0) SpeedScale = FMath::Min(55.f/W, 39.f/H);
	}
	DrawText(FString::FromInt(Ride.GetDisplaySpeedMph()), White, 40*S, 28*S, GEngine->GetLargeFont(), SpeedScale*S);
	Label(TEXT("mph"), 100, 49, White);
	if (Ride.IsMT07())
	{
		Label(Ride.IsManual() ? TEXT("MT-07   /   MANUAL") : TEXT("MT-07   /   ASSIST"), 145, 34, Mint, .88f);
		const FString Gear = Ride.GetGear() ? FString::Printf(TEXT("G%d"), Ride.GetGear()) : TEXT("N");
		Label(FString::Printf(TEXT("%s    %d RPM"), *Gear, FMath::RoundToInt(Ride.GetRpm())),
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

	if (Ride.IsManual() && !Rider->IsTuningOpen())
	{
		const auto& Shaft = Ride.Shaft();
		const auto& Setup = Ride.Setup();
		const float Y = Canvas->SizeY/S - 150.f;
		const float X = 40.f;
		const FLinearColor Pale(.57f,.71f,.79f);
		const FLinearColor Coral(1.f,.28f,.18f);
		const bool bStop = !Shaft.bRunning && !Shaft.CrankSteps;
		const TCHAR* Status = Shaft.CrankSteps ? TEXT("STARTING") : bStop ? (Shaft.bStalled ? TEXT("STALLED") : TEXT("ENGINE OFF")) :
			Shaft.bNeedClutch ? TEXT("INHIBITED") : !Shaft.Gear ? TEXT("NEUTRAL") : Shaft.ShiftSteps ? TEXT("SHIFTING") :
			Shaft.bCut ? TEXT("RPM CUT") : Shaft.bLocked ? TEXT("LOCKED") : Shaft.CapacityNm > 0. ? TEXT("SLIPPING") : TEXT("OPEN");
		const FLinearColor Accent = Shaft.bStalled || Shaft.bKilled ? Coral : (Shaft.bNeedClutch || Shaft.bCut || Shaft.SlipJ>0.) ? Amber : Mint;
		DrawRect(Dark,24*S,Y*S,244*S,126*S);
		DrawRect(Accent,24*S,Y*S,4*S,126*S);
		Label(Status,X,Y+10,Accent,1.f);
		Label(FString::Printf(TEXT("Pull  %3.0f%%"),Input.Clutch*100),175,Y+10,White,.95f);
		DrawRect(FLinearColor(.12f,.19f,.24f),X*S,(Y+38)*S,210*S,7*S);
		DrawRect(FLinearColor(.04f,.54f,.40f),(X+210*(1-Setup.BitePull))*S,(Y+38)*S,
			210*(Setup.BitePull-Setup.FullPull)*S,7*S);
		const bool bHolding = Rider->IsHoldingClutchRelease() && Input.bValid && !Ride.IsBlocked();
		const float Pointer = X+210*(1-Input.Clutch);
		if (bHolding)
		{
			DrawRect(Amber,(Pointer-4)*S,(Y+33)*S,3*S,17*S);
			DrawRect(Amber,(Pointer+1)*S,(Y+33)*S,3*S,17*S);
		}
		else DrawRect(White,(Pointer-1.5f)*S,(Y+34)*S,3*S,15*S);
		Label(TEXT("Pulled"),X,Y+51,Pale,.8f);
		Label(TEXT("Friction zone"),110,Y+51,Mint,.8f);
		Label(TEXT("Released"),205,Y+51,Pale,.8f);
		const TCHAR* Hint = Ride.IsBlocked() ? TEXT("R   Recover motorcycle") :
			Rider->Events.NeedsArm() ? TEXT("Release all, tap I to rearm") :
			Rider->IsAwaitingNeutral() ? TEXT("Release all controls") :
			bStop ? (Shaft.Gear ? TEXT("Hold C, tap I to start") : TEXT("Tap I to start engine")) :
			Shaft.CrankSteps ? (Shaft.Gear ? TEXT("Keep clutch pulled") : TEXT("Cranking in neutral")) :
			Shaft.bNeedClutch ? TEXT("Pull clutch to reconnect") :
			!Shaft.Gear ? TEXT("Hold C, tap Q for first") :
			!Ride.GetDisplaySpeedMph() ? TEXT("Hold T and release C") : TEXT("C   Clutch       E / Q   Shift");
		Label(Hint,X,Y+76,White,.95f);
		const bool bExplain = !Rider->HasUsbClutch() && Rider->ShowClutchHint() && !bHolding;
		const TCHAR* Cue = Rider->HasUsbClutch() ? TEXT("USB clutch    /    Lever control") :
			bHolding ? TEXT("X HELD    /    Let go to resume") :
			bExplain ? TEXT("Hold X as you release C") : TEXT("T   Light throttle    X   Pause release");
		Label(Cue,X,Y+99,bHolding || bExplain ? Amber : Pale,.86f);
	}

	FString Prompt = TEXT("01   Right turn");
	bool bRouteWarning = false;
	if (bFlint)
	{
		const FFlintRoute& Route = FFlintRoute::Get();
		const double D = Bike->RouteMetres();
		const int32 Sector = Route.Sector(D);
		const bool bReverse = FVector::DotProduct(Route.At(D).T, Bike->GetActorForwardVector()) < -.35;
		bRouteWarning = Bike->OffRoute() || bReverse;
		Prompt = FString::Printf(TEXT("%02d / %02d    %s"), Sector+1, Route.Stations.Num(), Route.Name(Sector));
		if (bReverse) Prompt = TEXT("Reverse direction   /   R  Align");
		if (Bike->OffRoute()) Prompt = TEXT("Off route   /   R  Recover");

		if (!Rider->IsTuningOpen() && Canvas->SizeX > 560*S)
		{
			static const FlintHUD::FMap Map(Route);
			const float X = Canvas->SizeX/S - 268.f;
			constexpr float Y = 24.f;
			const FLinearColor Shore(.035f,.18f,.24f);
			const FLinearColor Water(.10f,.48f,.72f);
			const FLinearColor Muted(.57f,.71f,.79f);
			const FLinearColor Outline(.023f,.047f,.065f);
			constexpr double Mile = 1609.344;
			auto Stroke = [&](FVector2D A, FVector2D B, FLinearColor Color, float Width)
			{
				DrawLine(float(X+A.X)*S, float(Y+A.Y)*S, float(X+B.X)*S, float(Y+B.Y)*S, Color, Width*S);
			};
			auto Marker = [&](FVector2D P, FLinearColor Color, float Size)
			{
				DrawRect(Color, float(X+P.X-Size*.5)*S, float(Y+P.Y-Size*.5)*S, Size*S, Size*S);
			};
			DrawRect(Dark, X*S, Y*S, 244*S, 218*S);
			Label(TEXT("FLINT BEND"), X+14, Y+8, Mint, .96f);
			Label(FString::Printf(TEXT("LAP  %02d"), Bike->Laps()+1), X+168, Y+8, White, .96f);
			for (int32 Pass=0; Pass<2; ++Pass)
			{
				for (int32 I=0; I<Map.RiverSegments; ++I)
					Stroke(Map.Water[I], Map.Water[I+1], Pass ? Water : Shore, Pass ? 2.f : 5.f);
			}
			for (int32 I=0; I<Map.Segments; ++I)
				Stroke(Map.Track[I], Map.Track[I+1], Outline, 8.f);
			for (int32 I=0; I<Map.Segments; ++I)
				Stroke(Map.Track[I], Map.Track[I+1], I*Route.Length < D*Map.Segments ? Mint : Muted, 3.f);
			for (int32 I=0; I<Map.Stops.Num(); ++I)
			{
				Marker(Map.Stops[I], Outline, 7.f);
				Marker(Map.Stops[I], I==0 ? Amber : White, 4.f);
			}

			const FVector2D Dot = Map.Project(Bike->GetActorLocation()/100.);
			const FVector2D Heading(Bike->GetActorForwardVector());
			const FVector2D Cross(-Heading.Y, Heading.X);
			for (int32 Pass=0; Pass<2; ++Pass)
			{
				const FLinearColor Color = Pass ? Amber : Outline;
				for (double Side : {-1.,1.})
					Stroke(Dot+Heading*10., Dot-Heading*4.+Cross*(Side*6.), Color, Pass ? 3.f : 6.f);
				Marker(Dot, Color, Pass ? 6.f : 9.f);
			}

			const int32 Next = (Sector+1)%Route.Stations.Num();
			const double Remaining = (Next ? Route.Stations[Next] : Route.Length) - D;
			DrawRect(Shore, (X+14)*S, (Y+148)*S, 216*S, 2*S);
			DrawRect(Mint, (X+14)*S, (Y+148)*S, float(216.*D/Route.Length)*S, 2*S);
			Label(FString::Printf(TEXT("%.2f   /   %.2f mi"), D/Mile, Route.Length/Mile), X+14, Y+155, White, .9f);
			Label(FString::Printf(TEXT("%.0f%%"), 100.*D/Route.Length), X+183, Y+155, White, .9f);
			Label(FString::Printf(TEXT("Next    %s"), Route.Name(Next)), X+14, Y+174, Muted, .88f);
			Label(FString::Printf(TEXT("%.2f mi"), Remaining/Mile), X+168, Y+174, Mint, .9f);
			Label(TEXT("N  Next     Home  Start     R  Recover"), X+14, Y+194, White, .83f);
		}
	}
	else switch (Bike->GetStage())
	{
	case ECourseStage::LeftGate: Prompt = TEXT("02   Left turn"); break;
	case ECourseStage::StopBox: Prompt = TEXT("03   Stop in amber box"); break;
	case ECourseStage::Hit: Prompt = TEXT("On target   /   R to retry"); break;
	case ECourseStage::Miss: Prompt = TEXT("Outside box   /   R to retry"); break;
	default: break;
	}
	if (Bike->IsInspecting()) Prompt = TEXT("V   Next view     /     R   Reset");
	if (Ride.IsBlocked() && !Bike->OffRoute()) Prompt = TEXT("Blocked   /   R to reset");
	if (Rider->IsAwaitingNeutral() && !Rider->IsTuningOpen()) Prompt = TEXT("Release all controls");
	if (Rider->Events.NeedsArm()) Prompt = TEXT("Release controls, then tap I");
	if (Rider->UsbLost()) Prompt = TEXT("USB lost   /   F4 to reconnect");
	DrawRect(Dark, 24*S, 119*S, 244*S, 36*S);
	Label(Prompt, 40, 127, bRouteWarning || Ride.IsBlocked() || (Rider->IsAwaitingNeutral() && !Rider->IsTuningOpen()) ? Amber : White);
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
			Label(Ride.IsManual() ? FString::Printf(TEXT("Clutch %+.1f lb-ft    Slip %.0f rpm"),
				Ride.Shaft().ClutchNm*.737562, FMath::Abs(Ride.Shaft().SlipRadSec)*30./UE_DOUBLE_PI) :
				Input.bMeasuredBars ? FString::Printf(TEXT("Bar input   %+.1f deg"), Input.BarDegrees) :
				TEXT("Requests only   /   auto shifts"), 40, 367, Mint, .9f);
		}
		if (Tune->HasError() && !Rider->IsTuningOpen())
		{
			DrawRect(Dark, 24*S, 402*S, 244*S, 34*S);
			Label(TEXT("F2   Check preset error"), 40, 410, Amber);
		}
	}
}
