#include "PracticeGameMode.h"
#include "FireTower.h"
#include "Saddle.h"

#include "AssistedRide.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineBench.h"
#include "FlintScene.h"
#include "CountyArt.h"
#include "CountyMap.h"
#include "County.h"
#include "MotorcyclePawn.h"
#include "RiderController.h"
#include "PlayerExperience.h"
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
				Water[I] = Project(FVector(Route.bValley ? 0. : FFlintScene::RiverX(Y), Y, 0));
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
	auto ClearIndicators = [&]()
	{
		FrontIndicator={};
		RearIndicator={};
	};
	if (!Bike || !Canvas || Bike->IsLoadingCockpit())
	{
		ClearIndicators();
		return;
	}
	const auto Player=Rider->Experience;
	if ((Player && Player->Draw(*this,*Canvas,*Bike)) || Rider->IsBenchOpen() || Rider->IsGraphicsOpen())
	{
		ClearIndicators();
		return;
	}
	const bool Pad=Player && Player->Enabled() && Player->IsPad();

#if WITH_DEV_AUTOMATION_TESTS
	if (const FNeutralBench* Bench = Bike->GetEngineBench())
	{
		ClearIndicators();
		DrawEngineBench(Bench->Engine.Read(), Rider->IsAwaitingNeutral(), Bench->Clock.DroppedSteps());
		return;
	}
#endif
	const auto& Ride = Bike->GetRide();
	bool bAftermath = Ride.IsCrashed() || Ride.IsStranded();
#if WITH_DEV_AUTOMATION_TESTS
	bAftermath |= Garage05::PreviewRecovery && Garage05::Test();
#endif
	const bool bLive = Bike->IsCounty() && Ride.UsesCoupled();
	// In the live model a rider can still steer clear after glancing off a rail.
	const bool bStopped = Ride.IsBlocked() && !bLive;
	const bool bShowWheels = Ride.UsesWheels() && !Rider->HidePanels() && !Rider->IsTuningOpen() &&
		!Ride.IsBlocked() && !Ride.IsFallen() && !bAftermath;
	if (!bShowWheels || LastResetCount!=Bike->GetResetCount()) ClearIndicators();
	LastResetCount=Bike->GetResetCount();
	if (Rider->HidePanels() && !Rider->IsAwaitingNeutral() && !Rider->UsbLost() &&
		!Ride.IsFallen() && !bAftermath && !bStopped && (!Bike->OffRoute() || bLive))
	{
		if (Player) Player->DrawOverlay(*this,*Canvas,*Bike);
		return;
	}
	const auto& Input = Ride.GetCommands();
	const float WidthScale = Canvas->SizeX / 1440.f;
	const float S = FMath::Clamp(Ride.UsesBalance() ? FMath::Min(WidthScale,Canvas->SizeY/740.f) : WidthScale, .75f, 2.f);
	const FLinearColor Dark=Garage05::On()?FLinearColor::FromSRGBColor(FColor(20,36,38,243)):FLinearColor(.008f, .017f, .028f, .91f);
	const FLinearColor Mint=Garage05::On()?FLinearColor::FromSRGBColor(FColor(255,189,130)):FLinearColor(.10f, .95f, .72f);
	const FLinearColor Amber=Garage05::On()?FLinearColor::FromSRGBColor(FColor(255,134,78)):FLinearColor(1.f, .57f, .11f);
	const FLinearColor White=Garage05::On()?FLinearColor::FromSRGBColor(FColor(252,246,228)):FLinearColor(.94f, .97f, 1.f);
	auto Label = [&](const FString& Text, float X, float Y, FLinearColor Ink, float Scale = 1.f)
	{
		DrawText(Text, Ink, X*S, Y*S, GEngine->GetMediumFont(), Scale*S);
	};

	const TCHAR* RecoverKey = Pad ? RideMenuUI::Button(Player->Settings.Buttons[5]) : TEXT("R");
	if ((bAftermath || Ride.IsFallen()) && !Rider->IsTuningOpen())
	{
		CountyCartography::FArt Art(*Canvas,S);
		const float Left = .5f*Canvas->SizeX-122*S;
		const float Top = Canvas->SizeY-(Rider->ShowTelemetry() ? 152.f : Rider->UsbLost() ? 104.f : 60.f)*S;
		const bool bPitch = !bAftermath && Ride.UsesWheels() && Ride.Wheels().bPitchFall;
		const TCHAR* State=Ride.IsStranded() ? TEXT("Stranded") : bPitch ? TEXT("Pitch limit") : TEXT("Bike down");
		if(Garage05::On())
		{
			Garage05::RidingNotice(*Canvas,State,RecoverKey,TEXT("Recover"),Rider->ShowTelemetry() || Rider->UsbLost());
			if(!Rider->ShowTelemetry() && !Rider->UsbLost())return;
		}
		else
		{
			Art.Panel({Left,Top},{244*S,36*S},8*S,Dark);
			Art.Panel({Left+116*S,Top+6*S},{32*S,24*S},6*S,White);
			Art.Label(State,{Left+16*S,Top+18*S},12,Amber);
			Art.Label(RecoverKey,{Left+132*S,Top+18*S},11,CountyCartography::Ink,.5);
			Art.Label(TEXT("Recover"),{Left+158*S,Top+18*S},12,White);
		}
		if (Rider->HidePanels() && !Rider->UsbLost()) return;
	}
	const bool bFlint = Bike->IsFlint();
	if (Ride.UsesWheels() && !Rider->IsTuningOpen())
	{
		const auto& Wheels = Ride.Wheels();
		const auto& Front = Wheels.Front;
		const auto& Rear = Wheels.Rear;
		const FLinearColor Coral(1.f,.28f,.18f);
		const FLinearColor Pale(.57f,.71f,.79f);
		const FLinearColor Rail(.13f,.18f,.22f);
		const float Width = Canvas->SizeX/S;
		const float Height = Canvas->SizeY/S;
		if (bShowWheels && Width>=800.f)
		{
			const bool bInstruments = Rider->ShowTelemetry() || !Bike->IsCounty();
			const float Left=bInstruments ? 280.f : 24.f;
			const float Top=Height-(bInstruments ? 176.f : 84.f);
			const double Now=FPlatformTime::Seconds();
			auto Indicate=[&](bool bFront,const FWheelEnd& End,WheelIndicators::FIndicator& Icon)
			{
				auto Event=WheelIndicators::Read(End,Ride.UsesCoupled());
#if WITH_DEV_AUTOMATION_TESTS
				const auto Probe=bFront ? TestFront : TestRear;
				if (Probe!=WheelIndicators::EEvent::None) Event=Probe;
#endif
				const float Alpha=Icon.Update(Event,Now);
				if (Alpha>0.f)
					WheelIndicators::Draw(*Canvas,(Left+(bFront ? 106 : 0))*S,Top*S,S,bFront,Icon.Event,Alpha);
			};
			Indicate(false,Rear,RearIndicator);
			Indicate(true,Front,FrontIndicator);
		}

		if (Rider->ShowTelemetry() && bLive && Width >= 930.f)
		{
			const float Span = FMath::Min(558.f,Width-566.f);
			const float Left = (Width-Span)*.5f;
			const float Row = Height-106.f;
			const float TextScale = FMath::Min(.89f,Span/610.f);
			const auto& Pose = Bike->GetSafePose();
			const FVector P = Pose.GetLocation() * .01;
			DrawRect(Dark,Left*S,Row*S,Span*S,82*S);
			if(!Garage05::On()) DrawRect(Mint,Left*S,Row*S,3*S,82*S);
			Label(Ride.MotionDebug(),Left+14,Row+7,White,TextScale);
			Label(FString::Printf(TEXT("RECOVER    %.1f   %.1f   %.1f m      Heading   %.1f deg"),
				P.X,P.Y,P.Z,Pose.Rotator().Yaw),Left+14,Row+60,Mint,TextScale);
		}
		const float X = Width-268.f;
		// The inset uses its own aspect-fit scale, even when HUD scaling
		// reaches its cap at high resolutions.
		const float InsetScale = FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
		const float Y = Bike->IsCounty() ? 181.f*InsetScale/S+9.f : bFlint ? 247.f : 24.f;
		const bool bRoad = Ride.UsesRoadModel();
		const float TireHeight = bRoad ? 269.f : Ride.UsesBalance() ? 212.f : 193.f;
		if (Rider->ShowTelemetry() && Width > 560 && Height >= Y+TireHeight)
		{
			DrawRect(Dark,X*S,Y*S,244*S,TireHeight*S);
			Label(bRoad ? TEXT("ROAD CONTACT") : TEXT("TIRES"),X+14,Y+9,Mint);
			Label(FString::Printf(TEXT("Grip   %.2f"), Ride.WheelSetup().Grip),X+158,Y+9,White,.95f);
			const double Load = Front.LoadN+Rear.LoadN;
			const float Split = Load > 0. ? float(Front.LoadN/Load) : 0.f;
			auto Field = [&](const TCHAR* Text, float Row)
			{
				Label(Text,X+14,Y+Row,Pale,.87f);
			};
			Field(TEXT("Load    lbf"),49);
			Field(TEXT("Wheel rpm"),81);
			Field(TEXT("Slip"),100);
			Field(TEXT("Travel    in"),119);
			Field(TEXT("Grip used"),138);
			Field(TEXT("Contact"),167);
			if (bRoad)
			{
				Field(TEXT("Surface"),205);
				Field(TEXT("Grip factor"),224);
				Field(TEXT("Lift    in"),243);
			}
			DrawRect(Rail,(X+14)*S,(Y+69)*S,216*S,5*S);
			if (Load > 0.)
			{
				DrawRect(Mint,(X+14)*S,(Y+69)*S,216*Split*S,5*S);
				DrawRect(Amber,(X+14+216*Split)*S,(Y+69)*S,216*(1-Split)*S,5*S);
			}
			const auto Column = [&](const FWheelEnd& End, const TCHAR* Name, float Offset, FLinearColor Ink)
			{
				const float Left = X+Offset;
				const FLinearColor Limit = End.Usage >= .98 ? Coral : Ink;
				Label(Name,Left,Y+30,Ink,.88f);
				Label(FString::Printf(TEXT("%.0f"),End.LoadN*.224809),Left,Y+49,White);
				Label(FString::Printf(TEXT("%.0f"),End.Omega*30./UE_DOUBLE_PI),Left,Y+81,White,.92f);
				Label(FString::Printf(TEXT("%+.0f%%"),End.Slip*100.),Left,Y+100,White,.92f);
				Label(FString::Printf(TEXT("%+.2f"),End.CompressionM*100.*RideUnits::InchesPerCm),Left,Y+119,White,.92f);
				Label(FString::Printf(TEXT("%.0f%%"),End.Usage*100.),Left,Y+138,Limit,.92f);
				DrawRect(Rail,Left*S,(Y+157)*S,53*S,4*S);
				DrawRect(Limit,Left*S,(Y+157)*S,53*S*float(End.Usage),4*S);
				const TCHAR* State = WheelIndicators::Read(End,Ride.UsesCoupled())==WheelIndicators::EEvent::Lift ?
					TEXT("LIFT") : !End.bContact ? TEXT("OFF") : End.bLocked ? TEXT("LOCK") :
					End.bSpinning ? TEXT("SPIN") : TEXT("ON");
				Label(State,Left,Y+167,(!End.bContact || End.bLocked || End.bSpinning) ? Coral : White,.87f);
				if (bRoad)
				{
					const TCHAR* Surface = End.Surface == EWheelSurface::Grass ? TEXT("Grass") :
						End.Surface == EWheelSurface::Gravel ? TEXT("Gravel") : TEXT("Asphalt");
					Label(Surface,Left,Y+205,End.Surface == EWheelSurface::Asphalt ? White : Amber,.87f);
					Label(FString::Printf(TEXT("%.2fx"),End.SurfaceGrip),Left,Y+224,White,.87f);
					Label(FString::Printf(TEXT("%.2f"),End.GapM*100.*RideUnits::InchesPerCm),Left,Y+243,
						End.GapM > .005 ? Amber : White,.87f);
				}
			};
			Column(Front,TEXT("FRONT"),102,Mint);
			Column(Rear,TEXT("REAR"),177,Amber);
			if (Ride.UsesBalance())
			{
				const auto& State = Ride.Balance();
				Field(TEXT("Slip angle"),186);
				Label(FString::Printf(TEXT("%+.1f°"),FMath::RadiansToDegrees(State.FrontSlipRad)),X+102,Y+186,White,.92f);
				Label(FString::Printf(TEXT("%+.1f°"),FMath::RadiansToDegrees(State.RearSlipRad)),X+177,Y+186,White,.92f);
			}
		}

		const float Top = Y+TireHeight+5;
		if (Ride.UsesBalance() && Rider->ShowTelemetry() && Width > 560 && Height >= Top+206)
		{
			const auto& State = Ride.Balance();
			DrawRect(Dark,X*S,Top*S,244*S,206*S);
			Label(TEXT("BALANCE"),X+14,Top+10,Mint);
			Label(FString::Printf(TEXT("Assist   %.0f%%"),Ride.BalanceSetup().BalanceAssist*100.f),X+145,Top+10,White,.93f);
			// Signed rails share a centerline. Magnify small road-speed bar movements.
			const auto RailAngle = [&](const TCHAR* Name, float Row, double Angle, double Span, FLinearColor Ink)
			{
				const float Center = X+130;
				const float Mid = Top+Row+8;
				const float Offset = 48.f*float(FMath::Clamp(Angle/Span,-1.,1.));
				Label(Name,X+14,Top+Row,Ink,.9f);
				DrawRect(Rail,(Center-48)*S,(Mid-2)*S,96*S,4*S);
				DrawRect(Ink,(Center+FMath::Min(0.f,Offset))*S,(Mid-2)*S,FMath::Abs(Offset)*S,4*S);
				DrawRect(Pale,(Center-1)*S,(Mid-5)*S,2*S,10*S);
				DrawRect(Ink,(Center+Offset-2)*S,(Mid-4)*S,4*S,8*S);
				Label(FString::Printf(TEXT("%+.1f°"),Angle),X+186,Top+Row,White,.9f);
			};
			RailAngle(State.bMeasured ? TEXT("USB bars") : TEXT("Bars"),32,FMath::RadiansToDegrees(State.BarRad),10.,Mint);
			RailAngle(TEXT("Lean"),51,Ride.GetLeanDegrees(),55.,Amber);
			Label(FString::Printf(TEXT("Roll   %+.1f°/s"),FMath::RadiansToDegrees(State.RollRate)),X+14,Top+70,White,.9f);
			Label(FString::Printf(TEXT("Yaw   %+.1f°/s"),FMath::RadiansToDegrees(State.YawRate)),X+128,Top+70,White,.9f);
			if (Ride.UsesCoupled())
			{
				Label(FString::Printf(TEXT("Pitch   %+.1f°"),FMath::RadiansToDegrees(Wheels.PitchRad)),X+14,Top+89,White,.9f);
				const TCHAR* Direction = Wheels.RiderShift > 0. ? TEXT("Fwd") : TEXT("Back");
				Label(FMath::Abs(Wheels.RiderShift) < .005 ? FString(TEXT("Rider centered")) :
					FString::Printf(TEXT("Rider  %s %.0f%%"),Direction,100.*FMath::Abs(Wheels.RiderShift)),X+128,Top+89,Mint,.85f);
			}
			const float SideRow = Ride.UsesCoupled() ? 108.f : 89.f;
			Label(FString::Printf(TEXT("Side speed    %+.1f mph"),State.SideMps*3.6*RideUnits::MphPerKmh),X+14,Top+SideRow,White,.9f);
			DrawRect(Rail,(X+14)*S,(Top+SideRow+19)*S,216*S,S);
			const auto Moment = [&](const TCHAR* Name, float Row, double Nm)
			{
				Label(Name,X+14,Top+Row,Pale,.86f);
				Label(FString::Printf(TEXT("%+.1f lb-ft"),Nm*.737562),X+140,Top+Row,White,.9f);
			};
			Moment(TEXT("Rider steering"),SideRow+24,State.RiderNm);
			Moment(TEXT("Steering assist"),SideRow+41,State.AssistNm);
			Moment(TEXT("Roll support"),SideRow+58,State.SupportNm);
			if (bRoad) Moment(TEXT("Trail torque"),SideRow+75,State.TrailNm);
		}
	}

	// County keeps the riding view clear. F3 brings back the complete
	// instrument stack. Crash prompts and transient tire warnings stay live.
	if (Bike->IsCounty())
	{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		if (Saddle::Expansion02() && !Rider->IsTuningOpen() && Canvas->SizeX>930*S)
		{
			static const bool bReview=FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
				FParse::Param(FCommandLine::Get(),TEXT("ExpansionNavView"));
			if (Rider->ShowTelemetry() || bReview) FCountyMap::DrawDistrict(*Canvas,*Bike);
		}
#endif
		if (const auto* Atlas = Rider->GetCountyMap(); Atlas && !Rider->IsTuningOpen() &&
			!Rider->HidePanels() && Canvas->SizeX > 560*S)
			Atlas->Draw(*this,*Canvas,*Bike,false);

		if (!Rider->ShowTelemetry() || Rider->IsTuningOpen())
		{
			// Keep actionable input faults visible independently of the instruments.
			FString Notice;
			if (Rider->UsbLost()) Notice = TEXT("USB lost   /   F4 to reconnect");
			else if (!bAftermath && !Ride.IsFallen() && !Rider->IsTuningOpen())
			{
				if (Rider->Events.NeedsArm()) Notice = Garage05::On() ? (Pad ? TEXT("Release controls, then tap Back") : TEXT("Release controls, then tap I")) : (Pad ? TEXT("Release, then BACK + X") : TEXT("Release controls, then tap I"));
				else if (bStopped) Notice = FString::Printf(TEXT("Blocked    /    %s   Recover"),RecoverKey);
				else if (Rider->IsAwaitingNeutral()) Notice = TEXT("Release all controls");
				else if (const auto Tune = Rider->GetTuning(); Tune && Tune->HasError()) Notice = TEXT("F2   Check preset error");
			}
			if (!Notice.IsEmpty() && Garage05::On())
			{
				if (Rider->UsbLost()) Garage05::RidingNotice(*Canvas,TEXT("USB disconnected"),TEXT("F4"),TEXT("Reconnect"));
				else if (Rider->Events.NeedsArm()) Garage05::RidingNotice(*Canvas,TEXT("Release controls"),Pad?TEXT("Back"):TEXT("I"),TEXT("Rearm"));
				else if (bStopped) Garage05::RidingNotice(*Canvas,TEXT("Blocked"),RecoverKey,TEXT("Recover"));
				else Garage05::RidingNotice(*Canvas,Notice);
			}
			else if (!Notice.IsEmpty())
			{
				CountyCartography::FArt Art(*Canvas,S);
				const float Span=Art.Measure(Notice,12).X+32*S;
				Art.Panel({(Canvas->SizeX-Span)*.5,Canvas->SizeY-60*S},{Span,36*S},8*S,Dark);
				Art.Label(Notice,{Canvas->SizeX*.5,Canvas->SizeY-42*S},12,Amber,.5);
			}
			if (Player) Player->DrawOverlay(*this,*Canvas,*Bike);
			return;
		}
	}

	DrawRect(Dark, 24*S, 24*S, 244*S, 90*S);
	if(!Garage05::On()) DrawRect(Mint, 24*S, 24*S, 4*S, 90*S);
	float SpeedScale = 1.5f;
	if (bFlint)
	{
		float W = 0, H = 0;
		GetTextSize(TEXT("888"), W, H, GEngine->GetLargeFont());
		if (W > 0 && H > 0) SpeedScale = FMath::Min(55.f/W, 39.f/H);
	}
	DrawText(FString::FromInt(Ride.GetDisplaySpeedMph()), White, 40*S, 28*S, GEngine->GetLargeFont(), SpeedScale*S);
	Label(TEXT("mph"), 100, 49, White);
	if (Ride.GetSignedSpeedKmh() < -.01f) Label(TEXT("BACK"), 100, 32, Amber, .82f);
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
		if (Ride.UsesBalance())
		{
			Label(Name, X, 69, White, .78f);
			Label(FString::Printf(TEXT("%.0f%%"),100.f*Value), X, 82, Ink, .82f);
		}
		else Label(Name, X, 77, White, .85f);
		DrawRect(FLinearColor(.13f,.18f,.22f), X*S, 99*S, 60*S, 4*S);
		DrawRect(Ink, X*S, 99*S, 60*S*Value, 4*S);
	};
	Meter(TEXT("DRIVE"), 40, Input.Throttle, Mint);
	Meter(TEXT("FRONT"), 115, Input.FrontBrake, Amber);
	Meter(TEXT("REAR"), 190, Input.RearBrake, Amber);

	if (Ride.IsManual() && !Rider->IsTuningOpen() && !bAftermath)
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
			Shaft.bCut ? TEXT("RPM CUT") : Shaft.bLocked ? (Ride.UsesWheels() ? TEXT("CLUTCH LOCK") : TEXT("LOCKED")) :
			Shaft.CapacityNm > 0. ? TEXT("SLIPPING") : TEXT("OPEN");
		const FLinearColor Accent = Shaft.bStalled || Shaft.bKilled ? Coral : (Shaft.bNeedClutch || Shaft.bCut || Shaft.SlipJ>0.) ? Amber : Mint;
		DrawRect(Dark,24*S,Y*S,244*S,126*S);
		DrawRect(Accent,24*S,Y*S,4*S,126*S);
		Label(Status,X,Y+10,Accent,1.f);
		Label(FString::Printf(TEXT("Pull  %3.0f%%"),Input.Clutch*100),175,Y+10,White,.95f);
		DrawRect(FLinearColor(.12f,.19f,.24f),X*S,(Y+38)*S,210*S,7*S);
		DrawRect(FLinearColor(.04f,.54f,.40f),(X+210*(1-Setup.BitePull))*S,(Y+38)*S,
			210*(Setup.BitePull-Setup.FullPull)*S,7*S);
		const bool bHolding = Rider->IsHoldingClutchRelease() && Input.bValid && !Ride.IsBlocked() && !Ride.IsFallen();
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
		const TCHAR* Hint = Ride.IsFallen() ? TEXT("Bike down") :
			bStopped ? TEXT("Motorcycle blocked") :
			Rider->Events.NeedsArm() ? TEXT("Release all, tap I to rearm") :
			Rider->IsAwaitingNeutral() ? TEXT("Release all controls") :
			bStop ? (Shaft.Gear ? TEXT("In gear    /    Clutch required") : TEXT("Transmission in neutral")) :
			Shaft.CrankSteps ? (Shaft.Gear ? TEXT("Keep clutch pulled") : TEXT("Cranking in neutral")) :
			Shaft.bNeedClutch ? TEXT("Pull clutch to reconnect") :
			!Shaft.Gear ? TEXT("Hold C, tap Q for first") :
			!Ride.GetDisplaySpeedMph() ? TEXT("Hold T and release C") : TEXT("C   Clutch       E / Q   Shift");
		if (Pad)
		{
			if (Rider->Events.NeedsArm()) Hint=Garage05::On()?TEXT("Release, tap Back to rearm"):TEXT("Release, BACK + X to rearm");
			else if (!Ride.IsFallen() && !bStopped && !bStop && !Shaft.CrankSteps && !Shaft.bNeedClutch && !Rider->IsAwaitingNeutral())
				Hint=!Shaft.Gear ? TEXT("Pull clutch, downshift to first") : TEXT("RT   Throttle      LT   Front brake");
		}
		Label(Hint,X,Y+76,White,.95f);
		const bool bExplain = !Rider->HasUsbClutch() && Rider->ShowClutchHint() && !bHolding;
		const bool bRapid = Rider->IsRapidReleaseHeld() && Input.bValid && !Ride.IsBlocked() && !Ride.IsFallen();
		const TCHAR* Cue = Ride.IsFallen() ? TEXT("Release controls before reset") :
			Rider->HasUsbClutch() ? TEXT("USB clutch    /    Lever control") :
			bHolding ? TEXT("X HELD    /    Let go to resume") :
			bRapid ? TEXT("Z HELD    /    Rapid release") :
			bExplain ? TEXT("Hold X as you release C") :
			Ride.UsesCoupled() && Input.Clutch > 0.f ? TEXT("Release C    X Pause    Z Rapid") :
			TEXT("T   Light throttle    X   Pause release");
		if (Pad && !Rider->UsingUsb()) Cue=bStop ? (Garage05::On()?TEXT("Back    Start engine"):TEXT("RT   Throttle      LT   Front brake")) : TEXT("BACK + B    Stop engine");
		Label(Cue,X,Y+99,Ride.IsFallen() || bHolding || bRapid || bExplain ? Amber : Pale,.86f);
	}

	FString Prompt = TEXT("01   Right turn");
	bool bRouteWarning = false;
	if (Bike->IsCounty())
	{
		Prompt = Saddle::Enabled() ? *Saddle::Name() : FireTower::Enabled() ? TEXT("Forest Service Road 2") : TEXT("Flint County");
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		if (Saddle::Expansion02() && Bike->CountyPosition().bValid)
		{
			if (const auto* Piece=Saddle::ByRoad(Bike->CountyPosition().RoadId))
			{
				static const TCHAR* const Octants[]={TEXT("E"),TEXT("SE"),TEXT("S"),TEXT("SW"),TEXT("W"),TEXT("NW"),TEXT("N"),TEXT("NE")};
				const int32 Sector=FMath::RoundToInt(Bike->GetActorRotation().Yaw/45.) & 7;
				Prompt=Piece->Name+TEXT("   /   ")+Octants[Sector];
			}
		}
#endif
		if (const auto* Atlas = Rider->GetCountyMap()) Prompt = Atlas->Location(Bike->CountyPosition());
		bRouteWarning = Bike->OffRoute() && (!bLive || !Bike->CountyPosition().bValid);
		if (bRouteWarning) Prompt = bLive ? TEXT("Off pavement") : TEXT("Off road   /   R  Recover");
		if (Ride.IsAirborne()) Prompt = TEXT("Airborne");
	}
	else if (bFlint)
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
			Label(Route.bValley ? TEXT("FLINT VALLEY") : TEXT("FLINT BEND"), X+14, Y+8, Mint, .96f);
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
	if (Bike->IsInspecting()) Prompt = Pad ? TEXT("Exterior camera") : bLive ? TEXT("V   Next view") : TEXT("V   Next view     /     R   Reset");
	if (bStopped && !Bike->OffRoute()) Prompt = FString::Printf(TEXT("Blocked    /    %s   Recover"),RecoverKey);
	if (Pad && Bike->OffRoute() && !bLive) Prompt = FString::Printf(TEXT("Off road    /    %s   Recover"),RecoverKey);
	if (Rider->IsAwaitingNeutral() && !Rider->IsTuningOpen()) Prompt = TEXT("Release all controls");
	if (Rider->Events.NeedsArm()) Prompt = Garage05::On() ? (Pad ? TEXT("Release controls, then tap Back") : TEXT("Release controls, then tap I")) : (Pad ? TEXT("Release, then BACK + X") : TEXT("Release controls, then tap I"));
	if (bAftermath) Prompt = Pad ?
		FString::Printf(TEXT("RS   Look     /     %s   View"), RideMenuUI::Button(Player->Settings.Buttons[4])) :
		FString(TEXT("Arrows   Look     /     V   View"));
	if (Rider->UsbLost()) Prompt = TEXT("USB lost   /   F4 to reconnect");
	DrawRect(Dark, 24*S, 119*S, 244*S, 36*S);
	Label(Prompt, 40, 127, bRouteWarning || Ride.IsBlocked() || (Rider->IsAwaitingNeutral() && !Rider->IsTuningOpen()) ? Amber : White);
	if (const auto Tune = Rider->GetTuning())
	{
		DrawRect(Dark, 24*S, 160*S, 244*S, 32*S);
		const TCHAR* Keys=County::Enhanced() ? TEXT("F2 Tune   F3 Data   F4 USB   F5 Graphics   V View   H HUD") : TEXT("F2 Tune   F3 Data   F4 USB   V View   H HUD");
		const TCHAR* PadKeys=FireTower::Enabled() ? TEXT("START   Pause") : TEXT("START   Pause       BACK   Map");
		Label(Rider->IsTuningOpen() ? TEXT("PAUSED     /     F2   Resume") : Pad ? PadKeys : Keys, 35, 167, Mint, County::Enhanced() ? .70f : .82f);
		if (Rider->ShowTelemetry())
		{
			DrawRect(Dark, 24*S, 197*S, 244*S, 200*S);
			Label(TEXT("RIDE DATA"), 40, 207, Mint);
			if (Ride.UsesCoupled()) Label(TEXT("U Forward   J Back"), 137, 208, White, .8f);
			Label(Ride.UsesBalance() ?
				FString::Printf(TEXT("Bars   %+.2f°     Lean   %+.1f°"),FMath::RadiansToDegrees(Ride.Balance().BarRad),Ride.GetLeanDegrees()) :
				FString::Printf(TEXT("Bars     %+.2f     Lean   %+.1f°"), Ride.GetAppliedSteer(), Ride.GetLeanDegrees()), 40, 231, White);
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
			if (Ride.UsesBalance() && !Tune->HasError() && !Rider->IsTuningOpen() && Canvas->SizeY/S >= 735.f)
			{
				const auto& History = Ride.BrakeHistory();
				const FLinearColor Grid(.12f,.20f,.26f), Muted(.57f,.71f,.79f);
				DrawRect(Dark,24*S,402*S,244*S,172*S);
				Label(TEXT("BRAKING"),40,412,White,.95f);
				Label(TEXT("LAST 4 s"),193,412,Muted,.82f);
				Label(TEXT("Front"),40,434,Mint,.86f);
				Label(TEXT("Rear"),105,434,Amber,.86f);
				Label(TEXT("100%"),215,434,Muted,.8f);
				Label(TEXT("Lean"),40,506,White,.86f);
				Label(TEXT("55°"),229,506,Muted,.8f);
				for (int32 I=0; I<=4; ++I)
				{
					DrawRect(Grid,(40+53*I)*S,454*S,S,46*S);
					DrawRect(Grid,(40+53*I)*S,525*S,S,34*S);
				}
				for (int32 Y : {454,477,500,525,559})
					DrawRect(Grid,40*S,Y*S,212*S,S);
				for (int32 I=1; I<=FBrakeHistory::Intervals; ++I)
				{
					const auto& A = History.At(I-1);
					const auto& B = History.At(I);
					constexpr float Dx = 212.f/FBrakeHistory::Intervals;
					const float X = 40+I*Dx;
					auto Trace = [&](float From, float To, float Base, float Gain, FLinearColor Ink)
					{
						if (From || To) DrawLine((X-Dx)*S,(Base-From*Gain)*S,X*S,(Base-To*Gain)*S,Ink,1.6f*S);
					};
					Trace(A.Front,B.Front,500,46,Mint);
					Trace(A.Rear,B.Rear,500,46,Amber);
					Trace(FMath::Abs(A.LeanDeg),FMath::Abs(B.LeanDeg),559,34.f/55.f,White);
				}
			}
		}
		if (Tune->HasError() && !Rider->IsTuningOpen())
		{
			DrawRect(Dark, 24*S, 402*S, 244*S, 34*S);
			Label(TEXT("F2   Check preset error"), 40, 410, Amber);
		}
	}
	if (Player) Player->DrawOverlay(*this,*Canvas,*Bike);
}
