#include "PracticeGameMode.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "CountyClock.h"
#include "CountyDestinations.h"
#include "CountyGraphics.h"
#include "CountyImagery.h"
#include "CountyMap.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "FlintCueWave.h"
#include "HAL/PlatformMemory.h"
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "PlayerExperience.h"
#include "RiderController.h"
#include "Slate/SceneViewport.h"
#include "UnrealClient.h"
#include "AtlasAudit.h"
#include "AtlasEndurance.h"
#include "AtlasReleaseTest.h"
#include "AtlasRejectTest.h"

// Rendered DX12 test. Only the detail shots and clamp probes fix the camera
// directly. All modal transitions, picking and fast travel use real input.
struct FAtlasVerification
{
	using V=FVector2D;
	int32 Phase=0,Checks=0,Resets=0;
	uint64 Steps=0;
	uint32 BeforeCue=0,Arrivals=0,Departures=0,Rejections=0,KillBase=0;
	float Wait=.05f;
	double ColdAt=0.,TimingAt=0.,BeforeScale=0.;
	TArray<double> Samples;
	V Anchor=V::ZeroVector,Before=V::ZeroVector;
	FTransform Original;
	bool bDone=false,bPassed=true;
	FAtlasAudit Audit;
	FAtlasEndurance Endurance;
	const bool bEndurance=FParse::Param(FCommandLine::Get(),TEXT("AtlasEndurance"));
	FAtlasReleaseTest ReleaseTest;
	FAtlasRejectTest RejectTest,WorksReject;
	const bool bAudit=FParse::Param(FCommandLine::Get(),TEXT("AtlasAudit"));
	const bool bLightStudy=FParse::Param(FCommandLine::Get(),TEXT("AtlasAfterDark"));
	int32 LightFrame=0;

	// Isolated views for matching backgrounds while preserving all normal atlas
	// tests, including genuine controller selection and travel on a separate run.
	void LightStudy(ARiderController& PC,AMotorcyclePawn& Bike,FCountyMap& Atlas)
	{
		static constexpr int32 Looks[]={2,0,1,3};
		static constexpr const TCHAR* Names[]={TEXT("Sunrise"),TEXT("Day"),TEXT("Golden"),TEXT("Night")};
		static constexpr const TCHAR* Views[]={TEXT("Inset"),TEXT("Area"),TEXT("Overview"),TEXT("Raw"),
			TEXT("Close"),TEXT("Works"),TEXT("TurnInset"),TEXT("TurnArea"),TEXT("Midnight")};
		const int32 Shot=LightFrame/2;
		if (Shot==21) return Finish();
		const int32 Look=FMath::Min(Shot/4,3),View=Shot-Look*4;
		const auto& Graph=FCounty::Get();
		const int32 Edge=Graph.FindEdge(View>=6 ? TEXT("KL") : TEXT("BK"));
		const bool Inset=View==0 || View==6;
		const auto& Sites=CountyDestinations();
		auto Tap=[&](FKey K)
		{
			PC.InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.f));
			PC.InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Released,0.f));
		};
		if (!(LightFrame%2))
		{
			Atlas.bReduced=true;
			if (Inset)
			{
				if (PC.IsMapOpen()) Tap(EKeys::M);
				CountyGraphics::PreviewLight(Looks[Look]);
				Bike.TestRide().Reset(Graph.Spawn(Edge,View==6 ? 45. : Graph.Edges[Edge].Length-45.));
			}
			else
			{
				if (!PC.IsMapOpen()) Tap(EKeys::Gamepad_Special_Left);
				if (Atlas.bOverlay!=(View!=3)) Tap(EKeys::O);
				if (View==1 || View==7) Atlas.SetTarget(V(320.,720.),Atlas.FitScale()*2.2);
				if (View==2 || View==8) Tap(EKeys::Gamepad_FaceButton_Left);
				if (View==4) Atlas.SetTarget(V(240.,658.),Atlas.MaxScale());
				if (View==5)
				{
					Tap(EKeys::Gamepad_FaceButton_Left);
					Tap(EKeys::Gamepad_LeftShoulder);
				}
				if (View==8) CountyClock::Seek(PC.GetWorld(),0.);
			}
			Wait=.95f;
		}
		else
		{
			Check(PC.IsMapOpen()!=Inset && Bike.CountyPosition().Edge==Edge,TEXT("KL junction and map state"));
			Check(CountyClock::Hour(PC.GetWorld())==(View==8 ? 0. : CountyClock::StartHours[Looks[Look]]),TEXT("atlas hour"));
			Check(Atlas.Imagery && Atlas.Imagery->Stats().bComplete,TEXT("all photographic tiles ready"));
			if (Inset)
				Check(Atlas.Imagery && Atlas.Imagery->MiniPixelsPerPixel()>=1.,TEXT("full detail inset"));
			else if (View==3)
				Check(!Atlas.bOverlay && Atlas.Pins.IsEmpty(),TEXT("raw registration lift"));
			else
			{
				for (int32 I:{2,6})
					Check(Atlas.Pins.IsValidIndex(I) && Atlas.Pins[I].X>0. && Atlas.Pick(Atlas.Pins[I])==I,TEXT("KL pin pick"));
				if (View==5)
					Check(Atlas.Card.bIsValid && Atlas.Selected==6 && Atlas.Imagery && Atlas.Imagery->Photo(Sites[6].Id),
						TEXT("workshop photo and focus"));
			}
			const FString Name=FString::Printf(TEXT("AtlasLight_%s_%s_"),Names[Look],Views[View]);
			UE_LOG(LogTemp,Display,TEXT("AtlasTest %s edge=%s hour=%.4f dark=%.3f"),
				*Name,*Graph.Edges[Edge].Id,CountyClock::Hour(PC.GetWorld()),CountyClock::Darkness(PC.GetWorld()));
			FScreenshotRequest::RequestScreenshot(Name,true,true);
			Wait=.12f;
		}
		if (!bPassed) return Finish();
		++LightFrame;
	}

	void Check(bool Passed,const TCHAR* Label)
	{
		++Checks;
		if (!Passed)
		{
			bPassed=false;
			UE_LOG(LogTemp,Error,TEXT("AtlasTest phase=%d failed %s"),Phase,Label);
		}
	}

	void Finish()
	{
		bDone=true;
		UE_LOG(LogTemp,Display,TEXT("AtlasTest %s checks=%d"),bPassed ? TEXT("PASSED") : TEXT("FAILED"),Checks);
		FPlatformMisc::RequestExit(false);
	}

	void Timing(const TCHAR* Label)
	{
		double Total=0.;
		for (double Ms:Samples) Total+=Ms;
		Samples.Sort();
		Check(!Samples.IsEmpty(),TEXT("wall clock samples"));
		if (!Samples.IsEmpty())
		{
			const int32 P95=FMath::FloorToInt(.95*(Samples.Num()-1));
			UE_LOG(LogTemp,Display,TEXT("AtlasTest %s frames=%d mean_ms=%.3f p95_ms=%.3f max_ms=%.3f"),
				Label,Samples.Num(),Total/Samples.Num(),Samples[P95],Samples.Last());
		}
		TimingAt=0.;
		Samples.Reset();
	}

	void Project(const FCountyMap& Atlas)
	{
		const auto& Graph=FCounty::Get();
		auto Lens=Atlas.View;
		int32 Bridges=0;
		auto Test=[&](V Point)
		{
			for (double Zoom:{Atlas.FitScale(),Atlas.FitScale()*2.2,Atlas.MaxScale()})
			{
				Lens.Scale=Zoom;
				Check(Lens.Unproject(Lens.Project(Point)).Equals(Point,1.e-6),TEXT("projection roundtrip"));
			}
		};
		for (const auto& Road:Graph.Edges)
		{
			if (!Road.bBridge) continue;
			++Bridges;
			for (const auto& P:Road.Samples)
				if (FMath::Abs(P.P.X)<2.) { Test(V(P.P)); break; }
		}
		Check(Bridges==4 && CountyDestinations().Num()==7 && CountyDestinations().Last().bWorkshop,
			TEXT("crossings, public aprons and workshop"));
		for (const auto& D:CountyDestinations()) Test(V(D.Point));
		for (const auto& Junction:Graph.Nodes) Test(V(Junction.P));
		V A(-1.,2.),B(Lens.Size.X+1.,2.);
		Check(Lens.Clip(A,B) && FMath::Abs(A.X)<.001 && FMath::Abs(B.X-Lens.Size.X)<.001,TEXT("viewport clipping"));
		A={-1.,-1.}; B={-1.,10.};
		Check(!Lens.Clip(A,B),TEXT("offscreen rejection"));
	}

	// Only the game viewport's cached test pointer is moved.
	bool Point(ARiderController& PC,V Target)
	{
		auto* Client=PC.GetWorld()->GetGameViewport();
		auto* View=Client ? Client->GetGameViewport() : nullptr;
		if (!View || View->HasMouseCapture() || View->GetSizeXY().GetMin()<1) return false;
		const auto Geometry=View->GetCachedGeometry();
		const auto Pos=Geometry.LocalToAbsolute(Target*V(Geometry.GetLocalSize())/V(View->GetSizeXY()));
		TSet<FKey> Keys;
		View->OnMouseMove(Geometry,FPointerEvent(0,Pos,Pos,Keys,EKeys::Invalid,0.f,FModifierKeysState()));
		float X=0,Y=0;
		return PC.GetMousePosition(X,Y) && (V(X,Y)-Target).Size()<4.;
	}

	void Tick(UWorld& World,float Dt)
	{
		if (bDone) return;
		// Simulate each poll of a held stick, including during tile refinement.
		if (Phase==22)
		{
			auto* Controller=World.GetFirstPlayerController();
			Controller->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_LeftX,IE_Axis,1.f));
		}
		const double Now=FPlatformTime::Seconds();
		if (TimingAt>0.) { Samples.Add(1000.*(Now-TimingAt)); TimingAt=Now; }
		if ((Wait-=FMath::Clamp(Dt,0.f,.065f))>0.f || FScreenshotRequest::IsScreenshotRequested()) return;
		auto* PC=Cast<ARiderController>(World.GetFirstPlayerController());
		auto* Bike=PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
		if (!Bike || !PC->Experience || !PC->GetCountyMap()) return;
		auto& E=*PC->Experience;
		auto& Atlas=*PC->GetCountyMap();
		const auto& Ride=Bike->GetRide();
		const auto& View=Atlas.View;
		const auto& Places=CountyDestinations();
		const auto& C=Ride.GetCommands();
		using Screen=FPlayerExperience::EScreen;
		const FKey Back=EKeys::Gamepad_Special_Left,Start=EKeys::Gamepad_Special_Right;
		const FKey A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
		const FKey X=EKeys::Gamepad_FaceButton_Left,Y=EKeys::Gamepad_FaceButton_Top;
		const FKey RB=EKeys::Gamepad_RightShoulder,LB=EKeys::Gamepad_LeftShoulder;
		const FKey RT=EKeys::Gamepad_RightTriggerAxis,LT=EKeys::Gamepad_LeftTriggerAxis;
		const FKey LX=EKeys::Gamepad_LeftX,LY=EKeys::Gamepad_LeftY;
		const FKey Left=EKeys::Gamepad_DPad_Left,Right=EKeys::Gamepad_DPad_Right;
		const FKey Down=EKeys::Gamepad_DPad_Down,Up=EKeys::Gamepad_DPad_Up;
		const FKey Mouse=EKeys::LeftMouseButton;
		auto Send=[&](FKey K,EInputEvent Type,float Value){PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Type,Value));};
		auto Press=[&](FKey K){ Send(K,IE_Pressed,1.f); };
		auto Release=[&](FKey K){ Send(K,IE_Released,0.f); };
		auto Axis=[&](FKey K,float Value){ Send(K,IE_Axis,Value); };
		auto Tap=[&](FKey K){ Press(K); Release(K); };
		using Sound=FlintAtlasCues::ECue;
		auto Cue=[&](Sound Expected)
		{
			Check(E.CueSerial==BeforeCue+1 && E.LastCue==Expected,TEXT("one matching accepted cue"));
			BeforeCue=E.CueSerial;
		};
		auto Quiet=[&](){ Check(E.CueSerial==BeforeCue,TEXT("no cue for a hold or unchanged action")); };
		auto Shot=[&](const TCHAR* Name)
		{
			const int32 Loaded=Atlas.Imagery ? Atlas.Imagery->Resident() : 0;
			const int32 Pending=Atlas.Imagery ? Atlas.Imagery->Pending() : 0;
			const auto Memory=FPlatformMemory::GetStats();
			UE_LOG(LogTemp,Display,TEXT("AtlasTest %s center=%s scale=%.4f loaded=%d pending=%d workingMiB=%.1f"),
				Name,*View.Center.ToString(),View.Scale,Loaded,Pending,Memory.UsedPhysical/1048576.);
			FScreenshotRequest::RequestScreenshot(Name,true,true);
		};
		auto Frozen=[&](){ return Ride.Clock.Total.Executed==Steps && Bike->GetActorTransform().Equals(Original,.1) &&
			Bike->GetResetCount()==Resets && !Bike->Laps(); };
		auto Pin=[&](int32 Index)
		{
			return Atlas.Pins.IsValidIndex(Index) && Atlas.Pins[Index].X>=0. && Atlas.Pick(Atlas.Pins[Index])==Index;
		};
		auto Move=[&](V Location){ Check(Point(*PC,Location),TEXT("test viewport pointer")); };
		const V Center=View.Size*.5;
		const double Scale=FMath::Min(View.Size.X/1600.,View.Size.Y/900.);
		const V WheelPoint=Center+V(95.,-60.)*Scale;
		Wait=.12f;
		switch (Phase)
		{
		case 0:
			if (E.IsTitle() && !E.Ready()) return;
			Check(VerifyFlintCues(),TEXT("bounded cue mix and mute"));
			if (E.IsTitle()) Tap(A);
			Check(E.Enabled() && E.Screen==Screen::Ride && Bike->IsCounty(),TEXT("player startup"));
			Wait=1.4f;
			break;
		case 1:
			Check(Atlas.Imagery && Atlas.Imagery->MiniPixelsPerPixel()>=1.,TEXT("full detail on initial inset"));
			Shot(TEXT("Atlas22Ride"));
			Wait=.5f;
			break;
		case 2:
			if (bLightStudy) return LightStudy(*PC,*Bike,Atlas);
			if (bEndurance)
			{
				Wait=0.f;
				if (!Endurance.Tick(*PC,*Bike)) return;
				Check(Endurance.bPassed,TEXT("endurance"));
				return Finish();
			}
			if (bAudit)
			{
				Wait=0.f;
				if (!Audit.Tick(*PC)) return;
				UE_LOG(LogTemp,Display,TEXT("AtlasAudit views=%d converged=%d"),Audit.Index,Audit.bPassed);
				Check(Audit.Index==27 && Audit.bPassed,TEXT("stationary atlas sweep"));
				return Finish();
			}
			Samples.Reserve(512);
			TimingAt=Now;
			Wait=2.2f;
			break;
		case 3:
			Timing(TEXT("warmed helmet"));
			Original=Bike->GetActorTransform();
			Resets=Bike->GetResetCount();
			Steps=Ride.Clock.Total.Executed;
			BeforeCue=E.CueSerial;
			Press(Back);
			Quiet();
			Check(E.Screen==Screen::Ride,TEXT("Back waits for release"));
			ColdAt=FPlatformTime::Seconds();
			Release(Back);
			Cue(Sound::MapOpen);
			Check(!E.WorldAudible(),TEXT("map hides world audio"));
			Check(PC->IsMapOpen() && E.IsPad(),TEXT("Back opens atlas"));
			Wait=0.f;
			break;
		case 4:
			if (!Atlas.Pins.Num() && Now-ColdAt<2.) return;
			UE_LOG(LogTemp,Display,TEXT("AtlasTest first atlas HUD frame observed_ms=%.3f"),1000.*(Now-ColdAt));
			Project(Atlas);
			Check(Frozen() && Pin(0),TEXT("mid zoom rider and store"));
			Before=View.Center;
			BeforeScale=View.Scale;
			PC->bReplayPadAxes=true;
			Axis(LX,.04f); Axis(LY,-.05f); Axis(LT,.03f);
			Wait=1.4f;
			break;
		case 5:
			Check(Before.Equals(View.Center,.01) && FMath::IsNearlyEqual(View.Scale,BeforeScale,1.e-6),TEXT("axis drift"));
			Axis(LX,0); Axis(LY,0); Axis(LT,0);
			PC->bReplayPadAxes=false;
			Shot(TEXT("Atlas22Medium"));
			break;
		case 6:
			Quiet();
			Tap(EKeys::O);
			Cue(Sound::Step);
			Check(!Atlas.bOverlay && !E.IsPad(),TEXT("raw imagery"));
			break;
		case 7:
			Check(Before.Equals(View.Center,.01) && FMath::IsNearlyEqual(View.Scale,BeforeScale,1.e-6),TEXT("registered imagery"));
			Shot(TEXT("Atlas22MediumRaw"));
			break;
		case 8:
			Tap(EKeys::O);
			Cue(Sound::Step);
			Tap(X);
			Cue(Sound::Recenter);
			Tap(X);
			Quiet();
			Wait=1.45f;
			break;
		case 9:
			Check(FMath::IsNearlyEqual(View.Scale,Atlas.FitScale(),.0001),TEXT("fit scale"));
			for (int32 I=0;I<Places.Num();++I)
			{
				Check(Pin(I),TEXT("overview pin picking"));
				Check(Atlas.Imagery && Atlas.Imagery->Photo(Places[I].Id),TEXT("postcard decoded"));
			}
			Shot(TEXT("Atlas22Overview"));
			Phase=42;
			return;
		case 42:
			Check(Pin(2) && Pin(6) && (Atlas.Pins[2]-Atlas.Pins[6]).Size()>48.*Scale,
				TEXT("separate KL hit areas at fit"));
			if (!bPassed) return Finish();
			Move(Atlas.Pins[2]); Tap(Mouse); Cue(Sound::Focus);
			Check(Atlas.Selected==2 && !Atlas.bConfirm,TEXT("overview Canoe Landing click"));
			Tap(EKeys::X); Cue(Sound::Recenter);
			Wait=.7f;
			break;
		case 43:
			Check(Pin(6) && FMath::IsNearlyEqual(View.Scale,Atlas.FitScale(),.001),TEXT("workshop at county fit"));
			if (!bPassed) return Finish();
			Move(Atlas.Pins[6]); Tap(Mouse); Cue(Sound::Focus);
			Check(Atlas.Selected==6 && !Atlas.bConfirm,TEXT("overview workshop click"));
			Wait=1.2f;
			break;
		case 44:
			Check(Pin(2) && Pin(6) && Atlas.Card.bIsValid && Frozen(),TEXT("both KL pins next to card"));
			Shot(TEXT("Atlas22WorksCard"));
			break;
		case 45:
			Tap(Down); Cue(Sound::Focus);
			Check(Atlas.Selected==2,TEXT("D-pad south to canoe rental"));
			Tap(Up); Cue(Sound::Focus);
			Check(Atlas.Selected==6,TEXT("D-pad north to workshop"));
			Tap(EKeys::Enter); Cue(Sound::Choose);
			Check(Atlas.bConfirm && !Atlas.bAccept,TEXT("workshop defaults to cancel"));
			Wait=.6f;
			break;
		case 46:
			Shot(TEXT("Atlas22WorksConfirm"));
			break;
		case 47:
			Tap(EKeys::Enter); Cue(Sound::Cancel);
			Check(Atlas.Selected==6 && !Atlas.bConfirm && Frozen(),TEXT("workshop canceled"));
			Tap(EKeys::Escape); Cue(Sound::Cancel);
			Tap(EKeys::O); Cue(Sound::Step);
			Atlas.SetTarget(V(Places[6].Point),Atlas.MaxScale());
			Wait=1.2f;
			break;
		case 48:
			Check(Atlas.Imagery && Atlas.Imagery->Stats().bComplete,TEXT("workshop tile detail"));
			Shot(TEXT("Atlas22WorksRaw"));
			break;
		case 49:
			Tap(EKeys::O); Cue(Sound::Step);
			Tap(EKeys::X); Cue(Sound::Recenter);
			Wait=1.3f;
			Phase=10;
			return;
		case 10:
			Tap(EKeys::G);
			Check(Atlas.Selected==INDEX_NONE && Atlas.bOverlay,TEXT("retired G"));
			Move(Center+V(48.,93.)*Scale);
			Tap(Mouse);
			Check(Atlas.Selected==INDEX_NONE,TEXT("empty click"));
			Move(Atlas.Pins[0]); Press(Mouse);
			Quiet();
			Release(Mouse);
			Cue(Sound::Focus);
			Check(Atlas.Selected==0 && !Atlas.bConfirm,TEXT("pointer focuses pin"));
			Wait=.85f;
			break;
		case 11:
			Check(Atlas.Action.bIsValid,TEXT("action area"));
			Move(Atlas.Action.GetCenter()); Tap(Mouse);
			Cue(Sound::Choose);
			Check(Atlas.bConfirm && !Atlas.bAccept,TEXT("pointer action defaults cancel"));
			break;
		case 12:
			Move(Atlas.Cancel.GetCenter()); Tap(Mouse);
			Cue(Sound::Cancel);
			Check(!Atlas.bConfirm && Atlas.Selected==0 && Frozen(),TEXT("pointer cancellation"));
			Tap(EKeys::Escape);
			Cue(Sound::Cancel);
			Move(WheelPoint);
			Anchor=View.Unproject(WheelPoint);
			BeforeScale=View.Scale;
			Tap(EKeys::MouseScrollUp);
			Wait=.65f;
			break;
		case 13:
			Check(View.Scale>BeforeScale && (View.Project(Anchor)-WheelPoint).Size()<4.,TEXT("pointer anchored zoom"));
			Move(Center); Press(Mouse);
			Before=View.Center;
			Move(Center+V(72.,20.)*Scale); Release(Mouse);
			Check(View.Center.X<Before.X-40.*Scale/View.Scale && Atlas.Selected==INDEX_NONE,TEXT("mouse drag pan"));
			Tap(EKeys::MouseScrollDown);
			Quiet();
			Tap(EKeys::F6);
			Cue(Sound::Step);
			Check(Atlas.bReduced,TEXT("reduced motion"));
			// At county fit on ultrawide there is no horizontal pan margin.
			BeforeScale=View.Scale;
			Tap(EKeys::Equals);
			Check(View.Scale>BeforeScale,TEXT("keyboard zoom in"));
			Before=View.Center;
			Tap(EKeys::Left); Tap(EKeys::Up);
			Check(View.Center.X<Before.X && View.Center.Y<Before.Y,TEXT("arrow pan"));
			Tap(EKeys::Right); Tap(EKeys::Down);
			Tap(EKeys::Hyphen);
			Quiet();
			Check(FMath::IsNearlyEqual(View.Scale,BeforeScale,.001),TEXT("keyboard zoom out"));
			Tap(EKeys::X); Tap(EKeys::Y);
			Check(View.Center.Equals(View.ToMetres(Original.GetLocation()),.01),TEXT("keyboard recenter"));
			Tap(EKeys::Gamepad_RightThumbstick);
			BeforeCue=E.CueSerial;
			Check(!Atlas.bReduced,TEXT("normal motion"));
			// Hold the simulated axes through both trigger tests without a
			// live controller publishing a conflicting sample mid-gesture.
			PC->bReplayPadAxes=true;
			Axis(RT,1.f); Axis(LX,.98f); Axis(LY,.62f);
			Before=View.Center; BeforeScale=View.Scale;
			Wait=.42f;
			break;
		case 14:
			UE_LOG(LogTemp,Display,TEXT("AtlasTest gesture delta=(%.2f,%.2f) zoom=%.3f to %.3f stick=(%.2f,%.2f) gas=%.2f conflicts=%d"),
				View.Center.X-Before.X,View.Center.Y-Before.Y,BeforeScale,View.Scale,Atlas.Stick.X,Atlas.Stick.Y,Atlas.Gas,PC->ReplaySteerConflicts);
			Check(View.Center.X>Before.X && View.Center.Y<Before.Y && View.Scale>BeforeScale,TEXT("trigger zoom and stick pan"));
			Axis(RT,0); Axis(LX,0); Axis(LY,0);
			BeforeScale=View.Scale;
			Axis(LT,1.f);
			Wait=.54f;
			break;
		case 15:
			Axis(LT,0);
			PC->bReplayPadAxes=false;
			Check(View.Scale<BeforeScale,TEXT("trigger zoom out"));
			Quiet();
			Tap(Y); Tap(A);
			Check(Atlas.Selected==0,TEXT("nearest focus"));
			Tap(Left);
			Check(Atlas.Selected==4,TEXT("directional west"));
			Tap(Right); Tap(Down); Tap(Up);
			Check(Atlas.Selected!=4,TEXT("directional east and vertical"));
			Tap(B);
			for (int32 I=0;I<Places.Num();++I)
			{
				Tap(RB);
				Check(E.LastCue==Sound::Focus,TEXT("bumper focus cue"));
				Check(Atlas.Selected==I,TEXT("bumper cycle"));
			}
			Tap(RB); Tap(LB);
			Check(Atlas.Selected==6,TEXT("bumper wrap"));
			Tap(B); Tap(EKeys::PageDown); Tap(EKeys::PageUp);
			Check(Atlas.Selected==6,TEXT("keyboard cycle"));
			Tap(B);
			Atlas.SetTarget(V(0.,0.),Atlas.MaxScale()*.72);
			Wait=1.45f;
			break;
		case 16:
			Shot(TEXT("Atlas22Bridge"));
			break;
		case 17:
			Atlas.SetTarget(V(Places[0].Point),Atlas.MaxScale());
			Wait=1.45f;
			break;
		case 18:
			Check(Pin(0) && FMath::IsNearlyEqual(View.Scale,Atlas.MaxScale(),.001),TEXT("max zoom lot pick"));
			Shot(TEXT("Atlas22Lot"));
			break;
		case 19:
			Tap(EKeys::O);
			break;
		case 20:
			Shot(TEXT("Atlas22Raw"));
			break;
		case 21:
		{
			Tap(EKeys::O);
			Tap(EKeys::F6);
			for (double Sign:{-1.,1.})
			{
				Atlas.SetTarget(V(Sign*1.e8,Sign*1.e8),Atlas.MaxScale()*10.);
				const V Edge=View.Unproject(Sign<0. ? V::ZeroVector : View.Size);
				Check(Edge.Equals(V(Sign*6144.,Sign*6144.),.005) && View.Scale==Atlas.MaxScale(),TEXT("world edge clamp"));
			}
			Atlas.SetTarget(V(-1650.,0.),Atlas.FitScale()*3.7);
			Tap(EKeys::F6);
			PC->bReplayPadAxes=true;
			Axis(LX,1.f);
			Before=View.Center;
			TimingAt=Now;
			// Stick pan speed scales with viewport height. Cover a full width even on ultrawide.
			Wait=FMath::Max(2.3f,float(View.Size.X/View.Size.Y/.94+.35));
			break;
		}
		case 22:
			Timing(TEXT("rapid pan"));
			Axis(LX,0);
			PC->bReplayPadAxes=false;
			UE_LOG(LogTemp,Display,TEXT("AtlasTest pan start=%.2f end=%.2f scale=%.3f frozen=%d steps=%lld"),Before.X,View.Center.X,View.Scale,Frozen(),int64(Ride.Clock.Total.Executed-Steps));
			Check(View.Center.X>Before.X+View.Size.X/View.Scale && Frozen(),TEXT("pan without simulation progress"));
			BeforeCue=E.CueSerial;
			Tap(EKeys::M);
			Cue(Sound::MapClose);
			Check(!E.IsOpen() && E.WorldAudible(),TEXT("map returns to ride"));
			Tap(Start); Cue(Sound::PauseIn);
			Check(E.Screen==Screen::Pause && E.Menu.SelectedId()==FName(TEXT("Resume")) &&
				!E.WorldAudible() && Frozen(),TEXT("pause opens on resume and hides world audio"));
			Tap(Left); Quiet();
			Tap(EKeys::M); Quiet();
			Phase=41;
			Wait=.24f;
			return;
		case 41:
			Check(E.Screen==Screen::Pause && !E.WorldAudible() && Frozen(),TEXT("M leaves pause frozen"));
			Tap(B);
			Cue(Sound::Resume);
			Check(!E.IsOpen() && E.WorldAudible() && Frozen(),TEXT("pause closes independently of atlas"));
			Press(EKeys::M);
			Cue(Sound::MapOpen);
			Check(PC->IsMapOpen() && !E.WorldAudible() && Frozen(),TEXT("M directly opens atlas"));
			Release(EKeys::M); Quiet();
			PC->bReplayPadAxes=true;
			Press(EKeys::W); Axis(RT,.95f); Axis(LT,.85f);
			Tap(EKeys::M);
			Cue(Sound::MapClose);
			Phase=23;
			return;
		case 23:
			Check(!E.IsOpen() && !C.Throttle && !C.FrontBrake && PC->IsAwaitingNeutral(),TEXT("zoom and throttle held on exit"));
			Axis(RT,0); Axis(LT,0);
			PC->bReplayPadAxes=false;
			break;
		case 24:
			Check(!C.Throttle && PC->IsAwaitingNeutral(),TEXT("keyboard still held"));
			Release(EKeys::W);
			break;
		case 25:
			Wait=0.f;
			if (!ReleaseTest.Tick(*PC,*Bike,Dt)) return;
			Check(ReleaseTest.bPassed,TEXT("input release regression"));
			Check(!PC->IsAwaitingNeutral() && !Ride.GetSpeedKmh(),TEXT("neutral restored"));
			Steps=Ride.Clock.Total.Executed;
			Tap(Back);
			E.Settings.Buttons.Swap(0,6); // remapped high beam, RB still cycles pins
			Tap(RB); Tap(RB);
			for (FKey K:{EKeys::Q,EKeys::E,EKeys::I,EKeys::V,EKeys::N,EKeys::Home,EKeys::R,
				EKeys::L,EKeys::Gamepad_LeftThumbstick,EKeys::Comma,EKeys::Period,EKeys::F2,EKeys::F5})
				Tap(K);
			E.Settings.Buttons.Swap(0,6);
			Check(Atlas.Selected==1 && !PC->bHighBeam && !PC->TurnSignal && !PC->Events.Pending() &&
				!Bike->IsInspecting() && !PC->IsTuningOpen() && !PC->IsGraphicsOpen(),TEXT("no action leaks after remap"));
			Wait=1.5f;
			break;
		case 26:
			Check(Atlas.Card.bIsValid && Pin(1) && !Atlas.Card.IsInside(Atlas.Pins[1]) && Frozen(),TEXT("unobstructed tower"));
			Shot(TEXT("Atlas22Card"));
			break;
		case 27:
			BeforeCue=E.CueSerial;
			Press(A);
			Cue(Sound::Choose);
			Check(Atlas.bConfirm && !Atlas.bAccept,TEXT("controller confirmation defaults cancel"));
			Tap(Left); Quiet();
			Tap(Right); Cue(Sound::Step);
			Tap(Right); Quiet();
			Press(A); Send(A,IE_Repeat,1.f); Release(A);
			Quiet();
			Check(Atlas.bConfirm && Atlas.bAccept && !Bike->HasPendingTravel(),TEXT("held A cannot accept"));
			Tap(Left); Cue(Sound::Step); Tap(A); Cue(Sound::Cancel);
			Check(!Atlas.bConfirm && Atlas.Selected==1 && Frozen(),TEXT("decline preserves original state"));
			Tap(EKeys::Enter); Tap(EKeys::Right); Tap(EKeys::Escape);
			Check(!Atlas.bConfirm && Atlas.Selected==1,TEXT("keyboard cancels modal"));
			Tap(A);
			break;
		case 28:
			Check(Atlas.Cancel.bIsValid && Atlas.Accept.bIsValid && !Atlas.bAccept,TEXT("confirmation geometry"));
			Shot(TEXT("Atlas22Confirm"));
			break;
		case 29:
			BeforeCue=E.CueSerial;
			KillBase=PC->Events.Delivered[3];
			Press(Back); Press(B); Release(B); Release(Back);
			break;
		case 30:
			Check(Atlas.bConfirm && Ride.Shaft().bKilled && PC->Events.Delivered[3]==KillBase+1 && Frozen(),TEXT("Back+B priority while confirming"));
			Press(Back); Press(B); Release(Back); Release(B);
			Phase=40;
			return;
		case 40:
			Check(Atlas.bConfirm && PC->Events.Delivered[3]==KillBase+2 && !PC->Events.Held() && Frozen(),
				TEXT("Back released before B while confirming"));
			Tap(EKeys::K);
			Phase=31;
			return;
		case 31:
			Quiet();
			Check(Atlas.bConfirm && PC->Events.Delivered[3]==KillBase+3 && Frozen(),TEXT("keyboard kill priority"));
			Tap(B); Tap(B);
			Check(PC->IsMapOpen() && Atlas.Selected==INDEX_NONE,TEXT("dismiss modal then card"));
			Tap(RB); Tap(RB); Tap(A);
			PC->HandlePadLoss();
			Check(E.Lost() && E.Screen==Screen::Pause && !Atlas.bConfirm && !Bike->HasPendingTravel(),TEXT("disconnect cancels confirmation"));
			Tap(EKeys::Escape);
			Tap(Back); Tap(RB); Tap(RB);
			Wait=1.4f;
			break;
		case 32:
			Check(Frozen() && Atlas.Selected==1,TEXT("selected tower after reconnect"));
			BeforeCue=E.CueSerial;
			Tap(A); Cue(Sound::Choose); Tap(Right); Cue(Sound::Step);
			Press(A); Cue(Sound::Travel); Press(LB); Quiet();
			Check(!E.WorldAudible(),TEXT("departure keeps world hidden"));
			Check(E.Screen==Screen::Map && !Atlas.bConfirm && !Bike->HasPendingTravel(),TEXT("departure easing"));
			Wait=.14f;
			Phase=38;
			return;
		case 38:
			Shot(TEXT("Atlas22Departure"));
			Wait=1.6f;
			Phase=33;
			return;
		case 33:
		{
			Cue(Sound::Arrive);
			Check(E.WorldAudible(),TEXT("arrival after reset restores audio"));
			const auto& Pos=Bike->CountyPosition();
			const double Error=(View.ToMetres(Bike->GetActorLocation())-V(Places[1].Point)).Size();
			UE_LOG(LogTemp,Display,TEXT("AtlasTest arrival id=%s error_m=%.4f gate=%d"),*Places[1].Id,Error,PC->IsAwaitingNeutral());
			Check(!E.IsOpen() && !Bike->HasPendingTravel() && Bike->GetResetCount()==Resets+1 && Error<.03 &&
				Pos.bLot && Pos.Edge==Places[1].Edge && !Ride.GetSpeedKmh() && !Ride.Shaft().bRunning &&
				!Ride.Shaft().Gear && !Bike->Laps() && !C.Throttle,TEXT("travel from map"));
			Shot(TEXT("Atlas22Arrival"));
			Check(!C.Clutch && !C.RearBrake && E.WaitingForMapRelease(),TEXT("held gamepad across travel"));
			Release(A); Release(LB);
			break;
		}
		case 34:
			Check(!E.WaitingForMapRelease(),TEXT("travel release gate clears"));
			Wait=1.5f;
			break;
		case 35:
			Check(Atlas.Imagery && Atlas.Imagery->MiniPixelsPerPixel()>=1.,TEXT("full detail after fast travel"));
			if (Atlas.Imagery)
				UE_LOG(LogTemp,Display,TEXT("AtlasTest inset texelsPerPixel=%.3f"),Atlas.Imagery->MiniPixelsPerPixel());
			Shot(TEXT("Atlas22Minimap"));
			break;
		case 36:
			TimingAt=Now;
			Wait=2.2f;
			break;
		case 37:
			Timing(TEXT("post-travel helmet"));
			Departures=E.CueEvents[int32(Sound::Travel)];
			Arrivals=E.CueEvents[int32(Sound::Arrive)];
			Rejections=E.CueEvents[int32(Sound::Reject)];
			Phase=39;
			Wait=.3f;
			return;
		case 39:
			Wait=0.f;
			if (!RejectTest.Tick(*PC,*Bike,Dt)) return;
			Check(E.CueEvents[int32(Sound::Travel)]==Departures+2 &&
				E.CueEvents[int32(Sound::Arrive)]==Arrivals+1 &&
				E.CueEvents[int32(Sound::Reject)]==Rejections+1 && E.LastCue==Sound::Arrive,
				TEXT("two travel attempts, one reject, one arrival"));
			UE_LOG(LogTemp,Display,TEXT("AtlasTest cues=%u travel=%u rejected=%u arrived=%u"),
				E.CueSerial,E.CueEvents[int32(Sound::Travel)],E.CueEvents[int32(Sound::Reject)],E.CueEvents[int32(Sound::Arrive)]);
			Checks+=ReleaseTest.Checks+RejectTest.Checks;
			bPassed &= RejectTest.bPassed;
			if (!bPassed) return Finish();
			Phase=50;
			Wait=.5f;
			return;
		case 50:
			Wait=0.f;
			if (!WorksReject.Tick(*PC,*Bike,Dt,6)) return;
			Checks+=WorksReject.Checks;
			bPassed &= WorksReject.bPassed;
			Check(E.CueEvents[int32(Sound::Travel)]==Departures+4 &&
				E.CueEvents[int32(Sound::Arrive)]==Arrivals+2 &&
				E.CueEvents[int32(Sound::Reject)]==Rejections+2 && E.LastCue==Sound::Arrive,
				TEXT("workshop rejected and retried with cues"));
			Wait=1.f;
			break;
		case 51:
			Check(Atlas.Imagery && Atlas.Imagery->MiniPixelsPerPixel()>=1. && Bike->CountyPosition().bWorks,
				TEXT("high detail workshop inset"));
			Shot(TEXT("Atlas22WorksMinimap"));
			break;
		case 52:
			return Finish();
		}
		if (!bPassed) return Finish();
		++Phase;
	}
};

void StartAtlasVerification(APracticeGameMode* Mode)
{
	auto Test=MakeShared<FAtlasVerification>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,Test](UWorld* World,ELevelTick,float Dt)
	{
		if (World==Mode->GetWorld()) Test->Tick(*World,Dt);
	});
}
#endif
