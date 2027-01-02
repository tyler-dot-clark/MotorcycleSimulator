#include "PlayerExperience.h"
#include "AssistedRide.h"
#include "AudioV2Settings.h"
#include "BikeVisuals.h"
#include "CountyMap.h"
#include "CountyDestinations.h"
#include "CountyGraphics.h"
#include "CountyClock.h"
#include "FireTower.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericApplication.h"
#include "Saddle.h"
#include "UnrealClient.h"
#include "Engine/GameViewportClient.h"
TSharedRef<SWidget> MakeGarageLoading();
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "RiderController.h"
#include "RideTuning.h"
#include "Engine/World.h"

namespace
{
	bool Option(const TCHAR* Name) { return FParse::Param(FCommandLine::Get(),Name); }
	bool Interactive()
	{
		if (Garage05::Test()) return true;
		if (!County::Enhanced() || !Option(TEXT("ManualRide")) || Option(TEXT("ControllerBench")) ||
			Option(TEXT("EngineBench")) || Option(TEXT("ClassicDynamics")) || Option(TEXT("Road18"))) return false;
#if WITH_DEV_AUTOMATION_TESTS
		if (Option(TEXT("SoundReview")) || Option(TEXT("WorksTest")) || Option(TEXT("RiderReview"))) return true;
#endif
		if ((Option(TEXT("ExperienceTest")) || Option(TEXT("AtlasTest")) || Option(TEXT("LiveTest"))) && Option(TEXT("CountyTest"))) return true;
		return !FApp::IsUnattended() && !Option(TEXT("CountyTest")) && !Option(TEXT("RideViews")) &&
			!Option(TEXT("ManualTest")) && !Option(TEXT("InputTest")) && !Option(TEXT("RideTest"));
	}
	bool StartKey(FKey Key)
	{
		if (Key.IsGamepadKey())
			return Key==EKeys::Gamepad_FaceButton_Bottom || Key==EKeys::Gamepad_FaceButton_Right ||
				Key==EKeys::Gamepad_FaceButton_Left || Key==EKeys::Gamepad_FaceButton_Top ||
				Key==EKeys::Gamepad_LeftShoulder || Key==EKeys::Gamepad_RightShoulder ||
				Key==EKeys::Gamepad_Special_Left || Key==EKeys::Gamepad_Special_Right ||
				Key==EKeys::Gamepad_DPad_Left || Key==EKeys::Gamepad_DPad_Right ||
				Key==EKeys::Gamepad_DPad_Up || Key==EKeys::Gamepad_DPad_Down;
		return Key==EKeys::LeftMouseButton || Key==EKeys::Enter || Key==EKeys::SpaceBar ||
			Key==EKeys::Escape || Key==EKeys::Tab || Key.ToString().Len()==1;
	}
	FKey MenuKey(FKey K)
	{
		if (K==EKeys::Gamepad_FaceButton_Bottom || K==EKeys::SpaceBar) return EKeys::Enter;
		if (K==EKeys::Gamepad_FaceButton_Right || K==EKeys::RightMouseButton) return EKeys::Escape;
		if (K==EKeys::Gamepad_DPad_Up || K==EKeys::W) return EKeys::Up;
		if (K==EKeys::Gamepad_DPad_Down || K==EKeys::S) return EKeys::Down;
		if (K==EKeys::Gamepad_DPad_Left || K==EKeys::A) return EKeys::Left;
		if (K==EKeys::Gamepad_DPad_Right || K==EKeys::D) return EKeys::Right;
		return K;
	}
}

bool FPlayerExperience::WantsTitle() { return Interactive() && (!FireTower::Enabled() || Garage05::On()) && !Option(TEXT("SkipTitle")); }

bool FPlayerExperience::WantsCockpitLoading()
{
	if (!FApp::IsGame() || !FApp::CanEverRender() || !Interactive() || WantsTitle()) return false;
#if WITH_DEV_AUTOMATION_TESTS
	if (Option(TEXT("CountyTest")) && Option(TEXT("CockpitLoadingCheck"))) return true;
#endif
	return !FApp::IsUnattended() && !Option(TEXT("CountyTest")) && !Option(TEXT("RideViews")) &&
		!Option(TEXT("SoundReview")) && !Option(TEXT("WorksTest")) && !Option(TEXT("RiderReview"));
}

void FPlayerExperience::Init(ARiderController& Owner)
{
	PC=&Owner;
	bEnabled=Interactive() && PC->GetWorld()->GetMapName().EndsWith(TEXT("FlintBend"));
	if (!bEnabled) return;
	if (!Option(TEXT("AtlasTest")) && (!Option(TEXT("ExperienceTest")) || Option(TEXT("ExperienceReload"))))
	{
		bCanSave=Settings.Load();
		if (!bCanSave) UE_LOG(LogTemp,Warning,TEXT("Player settings unsupported or damaged. Defaults active, original file protected."));
	}
	if (Garage05::On())
	{
		Garage05::Options().Load();
		Survey.Load(); // Prime the contour worker while the world loads.
		if (WantsTitle() && PC->GetWorld()->GetGameViewport())
		{
			GarageCover=MakeGarageLoading();
			PC->GetWorld()->GetGameViewport()->AddViewportWidgetContent(GarageCover.ToSharedRef(),MAX_int32);
		}
		bPad=FSlateApplication::IsInitialized() && FSlateApplication::Get().GetPlatformApplication()->IsGamepadAttached();
	}
	if (WantsTitle()) Screen=EScreen::Title;
	InitCues();
	UE_LOG(LogTemp,Display,TEXT("Flint County player startup title=%d"),int32(IsTitle()));
}

UBikeVisuals* FPlayerExperience::Replica() const
{
	APawn* Pawn=PC ? PC->GetPawn() : nullptr;
	auto* Visual=Pawn ? Pawn->FindComponentByClass<UBikeVisuals>() : nullptr;
	return Visual && Visual->HasReplica() ? Visual : nullptr;
}

bool FPlayerExperience::CommitFinish(bool bIce)
{
	if (Settings.bIceFluo==bIce) return true;
	auto Next=Settings;
	Next.bIceFluo=bIce;
	if (!bCanSave || !Next.Save()) return false;
	Settings=MoveTemp(Next);
	bDirty=false; // The atomic write also included any outstanding audio or controls.
	return true;
}

void FPlayerExperience::Save()
{
	if (bDirty && bCanSave && !Settings.Save()) UE_LOG(LogTemp,Warning,TEXT("Could not save player controls and audio"));
	bDirty=false;
}

void FPlayerExperience::UsingPad(bool bGamepad)
{
	if (bPad==bGamepad) return;
	bPad=bGamepad;
	if (IsOpen() && (!IsTitle() || Garage05::On())) PC->SetShowMouseCursor(!bPad);
}

void FPlayerExperience::Open(EScreen Next)
{
	Menu.StopPreview();
	Save();
	const auto Previous=Screen;
	Screen=Next;
	if (Next==EScreen::Map || Next==EScreen::Pause)
	{
		// FlushPressedKeys clears EnhancedInput levels. Keep a separate release
		// gate for drive keys still physically held as the ride disappears.
		for (const FKey& K : {EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::SpaceBar,EKeys::C,
			EKeys::T,EKeys::R,EKeys::X,EKeys::Z,EKeys::U,EKeys::J})
			if (PC->IsInputKeyDown(K)) Held.Add(K);
		bMapGate=true;
		if (Next==EScreen::Map) ArrivalSeconds=0.f;
	}
	Repeat=Stick=EKeys::Invalid;
	Direction=FVector2D::ZeroVector;
	bBack=bChord=false;
	Age=0.f;
	PC->ResetMenuInput();
	auto* Bike=CastChecked<AMotorcyclePawn>(PC->GetPawn());
	if (Next==EScreen::Title)
	{
		PC->ResetRideButtons();
		bReady=bSetup=false;
		Frames=0;
		CameraAge=0; GarageRow=0; GarageFocus={};
	}
	if (Previous==EScreen::Title && Next==EScreen::Ride)
	{
		CountyClock::Title(false);
		PC->ResetRideButtons();
		Bike->Park(false);
		Transition=.38f;
	}
	else Transition=0.f;
	if (Next==EScreen::Pause && Previous!=EScreen::Pause && !bFromPause) Menu.Reset(*PC);
	const bool bMenu=Next==EScreen::Pause || Next==EScreen::Map || (Garage05::On() && Next==EScreen::Title);
	PC->SetShowMouseCursor(bMenu && !bPad);
	if (bMenu)
		PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
	else
	{
		bLost=false;
		PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
	}
	UE_LOG(LogTemp,Display,TEXT("Flint County player screen=%d"),int32(Screen));
	if (Next==Previous || bAwaitingArrival) return;
	using C=FlintAtlasCues::ECue;
	if (Next==EScreen::Map) Play(C::MapOpen);
	else if (Previous==EScreen::Map) Play(C::MapClose);
	else if (Next==EScreen::Pause) Play(C::PauseIn);
	else if (Previous==EScreen::Title) Play(C::Choose);
	else if (Next==EScreen::Ride) Play(C::Resume);
	else if (Next==EScreen::Title) Play(C::Cancel);
}

void FPlayerExperience::TravelApplied()
{
	// A request can precede the actual pawn reset by a frame. Keep the score
	// in the map and the old world silent until the new pose is authoritative.
	if (!bAwaitingArrival) return;
	bAwaitingArrival=false;
	if (!WorldAudible()) return;
	Play(FlintAtlasCues::ECue::Arrive);
	UpdateMenuMusic();
}

void FPlayerExperience::Disconnected()
{
	// A removed device cannot send releases. A new device's first poll will
	// establish its own held state, while explicit ignition rearm stays required.
	Held.Reset();
	LostFocus();
	if (Garage05::On()) { UsingPad(false); if (IsOpen()) return; }
	if (IsTitle() || !bEnabled || PC->IsTuningOpen() || PC->IsGraphicsOpen() || PC->IsBenchOpen()) return;
	bLost=true;
	Open(EScreen::Pause);
	UsingPad(false);
}

void FPlayerExperience::LostFocus()
{
	Menu.StopPreview();
	// XInput can continue polling while unfocused. Forget navigation without
	// interpreting a focus flush as physical release of a ride button.
	for (auto It=Held.CreateIterator();It;++It)
		if (!IsRideButton(*It)) It.RemoveCurrent();
	if (Screen==EScreen::Map && Garage05::On()) Survey.Clear();
	if (Screen==EScreen::Map)
		if (auto* Atlas=PC->GetCountyMap()) Atlas->ClearInput();
	Repeat=Stick=EKeys::Invalid;
	Direction=FVector2D::ZeroVector;
	bBack=bChord=false;
}

void FPlayerExperience::OpenMap()
{
	if (Garage05::On())
	{
		if (Screen!=EScreen::Pause && Screen!=EScreen::Ride) return;
		bFromPause=Screen==EScreen::Pause;
		Open(EScreen::Map);
		Survey.Begin(*PC);
		return;
	}
	if (!PC->GetCountyMap() || Screen!=EScreen::Ride) return;
	Open(EScreen::Map);
	PC->GetCountyMap()->Begin(*PC,bPad);
}

bool FPlayerExperience::IsRideButton(const FKey& Key) const
{
	return Settings.Buttons.Contains(Key) || Key==EKeys::Gamepad_DPad_Up || Key==EKeys::Gamepad_DPad_Down;
}

void FPlayerExperience::ObserveBlockedPad(const FKey& Key,bool bDown)
{
	if (!bDown) Held.Remove(Key);
	else if (IsRideButton(Key))
	{
		Held.Add(Key);
		bMapGate=true;
	}
}

bool FPlayerExperience::WaitingForMapRelease() const
{
	if (!bMapGate || Held.IsEmpty()) return false;
	for (const FKey& K : Held)
		if (K==EKeys::W || K==EKeys::A || K==EKeys::S || K==EKeys::D || K==EKeys::SpaceBar ||
			K==EKeys::C || K==EKeys::T || K==EKeys::R || K==EKeys::X || K==EKeys::Z || K==EKeys::U ||
			K==EKeys::J || IsRideButton(K)) return true;
	return false;
}

void FPlayerExperience::Navigate(FKey Key,bool bRepeating)
{
	if (Screen!=EScreen::Pause || bExit) return;
	const auto Before=Settings;
	const auto Page=Menu.Active.Page;
	const auto Prompt=Menu.Prompt;
	const FName Row=Menu.SelectedId();
	const int32 Confirm=Menu.Answer;
	const bool Binding=Menu.bBinding,Editing=Menu.IsEditing();
	const auto Display=Menu.Draft;
	const bool bIcePreview=Menu.IsIcePreview();
	const auto Mix=FAudioV2Settings::Get();
	const auto Tuning=Page==FRideMenu::EPage::Fields ? PC->GetTuning() : nullptr;
	const auto Values=Tuning ? Tuning->Current().Values : TMap<FString,float>();
	const bool bPreviewing=Menu.PreviewRow()!=INDEX_NONE;
	const ERideChoice Choice=Menu.Key(*PC,Key);
	if (bTitlePanel && (Choice==ERideChoice::Resume || (Menu.Active.Page==FRideMenu::EPage::Main && !Menu.IsConfirming() && Choice==ERideChoice::None)))
	{
		Save(); bTitlePanel=false; Screen=EScreen::Title;
		Repeat=Stick=EKeys::Invalid; Direction=FVector2D::ZeroVector;
		Play(FlintAtlasCues::ECue::Cancel); return;
	}
	if (Page!=Menu.Active.Page || Prompt!=Menu.Prompt || Editing!=Menu.IsEditing() || Binding!=Menu.bBinding)
		Repeat=EKeys::Invalid;
	if (Settings!=Before && Settings.bIceFluo==Before.bIceFluo) { bDirty=true; SaveIn=.25f; }
	// A held direction may adjust values, but only the initial press sounds.
	// Screen changes (including opening Map) play once in Open().
	if (Choice==ERideChoice::None && !bRepeating && !bPreviewing && Menu.PreviewRow()==INDEX_NONE)
	{
		using C=FlintAtlasCues::ECue;
		if (!Menu.Error.IsEmpty()) Play(C::Reject);
		else if (Menu.Active.Page!=Page || Menu.Prompt!=Prompt || Binding!=Menu.bBinding)
		{
			const bool Back=Key==EKeys::Escape || (Page!=Menu.Active.Page && Menu.Active.Page==FRideMenu::EPage::Main) ||
				(Prompt!=FRideMenu::EPrompt::None && !Confirm && Settings==Before && Mix==FAudioV2Settings::Get()) ||
				(Binding && Menu.Prompt==FRideMenu::EPrompt::None);
			Play(Back ? C::Cancel : C::Choose);
		}
		else if ((Page==FRideMenu::EPage::Interface && (Key==EKeys::Left || Key==EKeys::Right || Key==EKeys::Enter)) || Row!=Menu.SelectedId() || Confirm!=Menu.Answer || Settings!=Before || bIcePreview!=Menu.IsIcePreview() ||
			Display!=Menu.Draft || Mix!=FAudioV2Settings::Get() ||
			(Tuning && !Values.OrderIndependentCompareEqual(Tuning->Current().Values))) Play(C::Step);
	}
	switch (Choice)
	{
	case ERideChoice::Survey: OpenMap(); break;
	case ERideChoice::Recover: CastChecked<AMotorcyclePawn>(PC->GetPawn())->RequestRecovery(); Open(EScreen::Ride); break;
	case ERideChoice::Home: CastChecked<AMotorcyclePawn>(PC->GetPawn())->RequestStation(true); Open(EScreen::Ride); break;
	case ERideChoice::Resume: Open(EScreen::Ride); break;
	case ERideChoice::Title: Open(EScreen::Title); break;
	case ERideChoice::Exit: Save(); bExit=true; FPlatformMisc::RequestExit(false); break;
	default: break;
	}
}

bool FPlayerExperience::Input(const FInputKeyEventArgs& Event)
{
	const FKey K=Event.Key;
	const bool Down=Event.Event==IE_Pressed;
	if (Event.Event==IE_Released)
	{
		Held.Remove(K);
		if (Screen==EScreen::Ride && Held.IsEmpty()) bMapGate=false;
	}
	// The lightweight County launchers share map input, but have no title or pause.
	if (!bEnabled && Screen!=EScreen::Map) return Down && Held.Contains(K);
	if (Garage05::On() && IsOpen())
	{
		if ((K==EKeys::MouseX || K==EKeys::MouseY) && FMath::Abs(Event.AmountDepressed)>1.f) UsingPad(false);
		if (Screen==EScreen::Map)
		{
			if (Down && Held.Contains(K)) return true;
			if (Down && K!=EKeys::MouseScrollUp && K!=EKeys::MouseScrollDown) Held.Add(K);
			if (Survey.Input(*PC,Event)) CloseSurvey();
			return true;
		}
		if (IsTitle())
		{
			if (!bReady) return true;
			if (K==EKeys::Gamepad_LeftX && Event.Event==IE_Axis)
			{
				if (FMath::Abs(Event.AmountDepressed)<.32) Stick=EKeys::Invalid;
				else if (!Stick.IsValid() && FMath::Abs(Event.AmountDepressed)>.61)
				{
					Stick=Event.AmountDepressed>0 ? EKeys::Right : EKeys::Left; GarageAction(Stick);
				}
			}
			if (Down && !Held.Contains(K)) { Held.Add(K); GarageAction(MenuKey(K)); }
			return true;
		}
	}
	if (Event.Event==IE_Axis)
	{
		if (Screen!=EScreen::Pause && Screen!=EScreen::Map) return IsOpen();
		if ((K==EKeys::MouseX || K==EKeys::MouseY) && FMath::Abs(Event.AmountDepressed)>1.f) UsingPad(false);
		if (Screen==EScreen::Map)
		{
			PC->GetCountyMap()->Input(*PC,Event);
			return true;
		}
		if (K!=EKeys::Gamepad_LeftX && K!=EKeys::Gamepad_LeftY) return true;
		(K==EKeys::Gamepad_LeftX ? Direction.X : Direction.Y)=Event.AmountDepressed;
		const double Peak=FMath::Max(FMath::Abs(Direction.X),FMath::Abs(Direction.Y));
		if (Peak<.32)
		{
			if (Repeat==Stick) Repeat=EKeys::Invalid;
			Stick=EKeys::Invalid;
		}
		else if (!Stick.IsValid() && Peak>.61 && !Menu.IsBinding())
		{
			Stick=FMath::Abs(Direction.X)>FMath::Abs(Direction.Y) ? (Direction.X>0 ? EKeys::Right : EKeys::Left)
				: (Direction.Y>0 ? EKeys::Up : EKeys::Down);
			Repeat=Stick;
			Delay=.38f;
			Navigate(Stick);
		}
		return true;
	}
	if (Event.Event==IE_Released)
	{
		if (Repeat==MenuKey(K)) Repeat=EKeys::Invalid;
		if (IsOpen() && !IsTitle())
		{
			if (Screen==EScreen::Map) PC->GetCountyMap()->Input(*PC,Event);
			if (K==EKeys::K || K==EKeys::Gamepad_FaceButton_Right) PC->Events.Buttons(0,FPlatformTime::Seconds());
			if (K==EKeys::Gamepad_Special_Left)
			{
				if (bBack && !bChord && Screen==EScreen::Map)
				{
					auto& Atlas=*PC->GetCountyMap();
					const bool Confirm=Atlas.bConfirm;
					if (Atlas.Back(true)) Open(EScreen::Ride);
					else if (Confirm && !Atlas.bConfirm) Play(FlintAtlasCues::ECue::Cancel);
				}
				bBack=bChord=false;
			}
			return true;
		}
	}
	if (!Down) return IsOpen();
	if (IsOpen() && Held.Contains(K)) return true;
	if (IsOpen() && K!=EKeys::MouseScrollUp && K!=EKeys::MouseScrollDown) Held.Add(K);
	if (IsTitle())
	{
		if (bReady && StartKey(K)) Open(EScreen::Ride);
		return true;
	}
	if (Screen==EScreen::Ride)
	{
		if (K!=EKeys::Escape && K!=EKeys::Gamepad_Special_Right)
		{
			if (Held.Contains(K)) return true;
			return false;
		}
		Held.Add(K);
		Open(EScreen::Pause);
		return true;
	}
	if (K==EKeys::Gamepad_Special_Left) { bBack=true; return true; }
	if (bBack && K==EKeys::Gamepad_FaceButton_Left) { bChord=true; return true; }
	if ((K==EKeys::K && !(Screen==EScreen::Pause && Menu.IsEditing())) || (bBack && K==EKeys::Gamepad_FaceButton_Right))
	{
		bChord|=bBack;
		PC->Events.Buttons(8,FPlatformTime::Seconds());
		return true;
	}
	if (Screen==EScreen::Map)
	{
		if (bBack) { bChord=true; return true; }
		if (PC->GetCountyMap()->Input(*PC,Event)) Open(EScreen::Ride);
		return true;
	}
	const FKey Normal=Menu.IsEditing() && !K.IsGamepadKey() && K!=EKeys::RightMouseButton ? K : MenuKey(K);
	if (Menu.IsBinding()) Navigate(K);
	else if (Normal==EKeys::Left || Normal==EKeys::Right || Normal==EKeys::Up || Normal==EKeys::Down)
	{
		Repeat=Normal;
		Delay=.38f;
		Navigate(Normal);
	}
	else if (Menu.IsEditing() && K==EKeys::Gamepad_FaceButton_Bottom) Navigate(K);
	else Navigate(Normal);
	return true;
}

void FPlayerExperience::Title(AMotorcyclePawn& Bike,float Dt)
{
	if (!bSetup)
	{
		bSetup=true;
		if (Garage05::On())
		{
			PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
			PC->SetShowMouseCursor(!bPad);
		}
		else PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
		CountyClock::Title(true);
		Bike.Park(true);
	}
	if (Garage05::On())
	{
		if (!Garage05::Options().Reduced) CameraAge+=Dt;
		Bike.Dolly(CameraAge);
		float X=0,Y=0;
		if (!bPad && bReady && PC->GetMousePosition(X,Y))
		{
			const FVector2D Here(X,Y);
			if (GarageMouse.X>=0 && FVector2D::Distance(Here,GarageMouse)>1.) GarageAction(EKeys::MouseX);
			GarageMouse=Here;
		}
	}
	else Bike.Dolly(Age);
	// Let the initial input poll, sky recapture and temporal history settle.
	bool Scene=true;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	if (Garage05::On() && !bReady && Saddle::IsNetwork())
	{
		const FVector Position=Bike.GetActorLocation()*.01;
		Scene=Saddle::PinCells(Position,Position) && Saddle::ExpansionSettled() && !IsAsyncLoading();
		if (Frames == 2 && Garage05::Test() && !FParse::Param(FCommandLine::Get(), TEXT("GarageNoCaptures")))
			FScreenshotRequest::RequestScreenshot(TEXT("G00_Loading"), true, false);
	}
#endif
	if (!bReady && ++Frames>=8 && Age>=.4f && Scene)
	{
		if(GarageCover && PC->GetWorld()->GetGameViewport())
		{
			PC->GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(GarageCover.ToSharedRef());
			GarageCover.Reset();
		}
		bReady=true;
		Transition=.36f;
		UE_LOG(LogTemp,Display,TEXT("Flint County title ready"));
	}
}

void FPlayerExperience::Tick(float Dt)
{
	if (!bEnabled && Screen!=EScreen::Map && ArrivalSeconds<=0.f) return;
	auto* Bike=Cast<AMotorcyclePawn>(PC->GetPawn());
	if (!Bike || !Bike->HasActorBegunPlay()) return;
	// Possession can precede BeginPlay. Bind the saved finish once per ready pawn.
	if (bEnabled && FinishOwner.Get()!=Bike)
	{
		FinishOwner=Bike;
		if (auto* Visual=Replica())
		{
			Visual->SetIceFluo(Settings.bIceFluo);
			UE_LOG(LogTemp,Display,TEXT("MT07 finish on spawn %s"),Settings.bIceFluo ? TEXT("ice_fluo") : TEXT("graphite"));
		}
	}
	Dt=FMath::Clamp(Dt,0.f,.065f);
	Age+=Dt;
	Transition=FMath::Max(0.f,Transition-Dt);
	ArrivalSeconds=FMath::Max(0.f,ArrivalSeconds-Dt);
	if (bDirty && (SaveIn-=Dt)<=0.f) Save();
	if (IsTitle()) Title(*Bike,Dt);
	if (Garage05::Test()) GarageCheck(Dt);
	// Optional one-shot personal inspection. Later sessions keep the normal start.
	if (IsTitle() && bReady && !bReviewOpened && Option(TEXT("MotorWorksReview")))
	{
		bReviewOpened=true;
		Open(EScreen::Ride);
		const bool bAccepted=Bike->RequestTravel(TEXT("flint-river-motor-works"));
		UE_LOG(LogTemp,Display,TEXT("Motor Works inspection arrival accepted=%d"),int32(bAccepted));
	}
	UpdateCues();
	UpdateMenuMusic();
	if (!FApp::IsUnattended() && !FApp::HasFocus())
	{
		if (Repeat.IsValid() || bBack || !Held.IsEmpty() || Screen==EScreen::Map || Menu.PreviewRow()!=INDEX_NONE) LostFocus();
		return;
	}
	if (Screen==EScreen::Map && Garage05::On()) Survey.Tick(*PC,Dt);
	else if (Screen==EScreen::Map)
	{
		auto* Atlas=PC->GetCountyMap();
		if (Atlas->Advance(*PC,Dt))
		{
			const auto& Destination=CountyDestinations()[Atlas->Selected];
			Arrival=Destination.Name+TEXT("   /   ")+Destination.Road;
			ArrivalSeconds=3.4f;
			bAwaitingArrival=true;
			Open(EScreen::Ride);
			Transition=.38f;
		}
	}
	if (Screen==EScreen::Pause) Menu.Tick();
	if (Screen==EScreen::Pause && Repeat.IsValid() && (Delay-=Dt)<=0.f)
	{
		if (!Menu.IsBinding() && !Menu.IsConfirming()) Navigate(Repeat,true);
		Delay=.12f;
	}
}
