#include "PlayerExperience.h"
#include "AssistedRide.h"
#include "CountyMap.h"
#include "CountyDestinations.h"
#include "CountyGraphics.h"
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "RiderController.h"
#include "Engine/World.h"

namespace
{
	bool Option(const TCHAR* Name) { return FParse::Param(FCommandLine::Get(),Name); }
	bool Interactive()
	{
		if (!County::Enhanced() || !Option(TEXT("ManualRide")) || Option(TEXT("ControllerBench")) ||
			Option(TEXT("EngineBench")) || Option(TEXT("ClassicDynamics")) || Option(TEXT("Road18"))) return false;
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

bool FPlayerExperience::WantsTitle() { return Interactive() && !Option(TEXT("SkipTitle")); }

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
	if (WantsTitle()) Screen=EScreen::Title;
	UE_LOG(LogTemp,Display,TEXT("Flint County player startup title=%d"),int32(IsTitle()));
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
	if (IsOpen() && !IsTitle()) PC->SetShowMouseCursor(!bPad);
}

void FPlayerExperience::Open(EScreen Next)
{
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
	}
	if (Previous==EScreen::Title && Next==EScreen::Ride)
	{
		CountyGraphics::PreviewLight(OldLight);
		PC->ResetRideButtons();
		Bike->Park(false);
		Hint=bIntro ? 0.f : 7.f;
		bIntro=true;
		Transition=.38f;
	}
	else Transition=0.f;
	if (Next==EScreen::Pause && Previous!=EScreen::Map) Menu.Reset();
	const bool bMenu=Next==EScreen::Pause || Next==EScreen::Map;
	PC->SetShowMouseCursor(bMenu && !bPad);
	if (bMenu)
		PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
	else
	{
		bLost=false;
		PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
	}
	UE_LOG(LogTemp,Display,TEXT("Flint County player screen=%d"),int32(Screen));
}

void FPlayerExperience::Disconnected()
{
	// A removed device cannot send releases. A new device's first poll will
	// establish its own held state, while explicit ignition rearm stays required.
	Held.Reset();
	LostFocus();
	if (IsTitle() || !bEnabled || PC->IsTuningOpen() || PC->IsGraphicsOpen() || PC->IsBenchOpen()) return;
	bLost=true;
	Menu.Reset();
	Open(EScreen::Pause);
	UsingPad(false);
}

void FPlayerExperience::LostFocus()
{
	// XInput can continue polling while unfocused. Forget navigation without
	// interpreting a focus flush as physical release of a ride button.
	for (auto It=Held.CreateIterator();It;++It)
		if (!IsRideButton(*It)) It.RemoveCurrent();
	if (Screen==EScreen::Map)
		if (auto* Atlas=PC->GetCountyMap()) Atlas->ClearInput();
	Repeat=Stick=EKeys::Invalid;
	Direction=FVector2D::ZeroVector;
	bBack=bChord=false;
}

void FPlayerExperience::OpenMap()
{
	if (!PC->GetCountyMap() || (Screen!=EScreen::Ride && Screen!=EScreen::Pause)) return;
	bFromMenu=Screen==EScreen::Pause;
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

void FPlayerExperience::Navigate(FKey Key)
{
	if (Screen!=EScreen::Pause || bExit) return;
	const auto Before=Settings;
	const ERideChoice Choice=Menu.Key(*PC,Key);
	if (Settings!=Before) { bDirty=true; SaveIn=.25f; }
	Play(Key==EKeys::Enter || Key==EKeys::LeftMouseButton);
	switch (Choice)
	{
	case ERideChoice::Recover: CastChecked<AMotorcyclePawn>(PC->GetPawn())->RequestRecovery(); Open(EScreen::Ride); break;
	case ERideChoice::Home: CastChecked<AMotorcyclePawn>(PC->GetPawn())->RequestStation(true); Open(EScreen::Ride); break;
	case ERideChoice::Map: OpenMap(); break;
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
			if (K==EKeys::K || (bChord && K==EKeys::Gamepad_FaceButton_Right)) PC->Events.Buttons(0,FPlatformTime::Seconds());
			if (K==EKeys::Gamepad_Special_Left)
			{
				if (bBack && !bChord && Screen==EScreen::Map && PC->GetCountyMap()->Back(true))
					Open(bFromMenu ? EScreen::Pause : EScreen::Ride);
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
		if (bReady && StartKey(K)) { Play(true); Open(EScreen::Ride); }
		return true;
	}
	if (Screen==EScreen::Ride)
	{
		if (K!=EKeys::Escape && K!=EKeys::Gamepad_Special_Right)
		{
			if (Held.Contains(K)) return true;
			if (K==EKeys::H || K==EKeys::I || K==EKeys::Gamepad_FaceButton_Left) Hint=0.f;
			return false;
		}
		Held.Add(K);
		Open(EScreen::Pause);
		Play(true);
		return true;
	}
	if (K==EKeys::Gamepad_Special_Left) { bBack=true; return true; }
	if (K==EKeys::K || (bBack && K==EKeys::Gamepad_FaceButton_Right))
	{
		bChord|=bBack;
		PC->Events.Buttons(8,FPlatformTime::Seconds());
		return true;
	}
	if (Screen==EScreen::Map)
	{
		if (bBack) { bChord=true; return true; }
		if (PC->GetCountyMap()->Input(*PC,Event)) Open(bFromMenu ? EScreen::Pause : EScreen::Ride);
		return true;
	}
	if (K==EKeys::Gamepad_Special_Right && !Menu.IsBinding()) { Open(EScreen::Ride); Play(true); return true; }
	const FKey Normal=MenuKey(K);
	if (Menu.IsBinding()) Navigate(K);
	else if (Normal==EKeys::Left || Normal==EKeys::Right || Normal==EKeys::Up || Normal==EKeys::Down)
	{
		Repeat=Normal;
		Delay=.38f;
		Navigate(Normal);
	}
	else if (Normal==EKeys::Enter || Normal==EKeys::Escape || K==EKeys::LeftMouseButton ||
		K==EKeys::MouseScrollUp || K==EKeys::MouseScrollDown) Navigate(Normal);
	return true;
}

void FPlayerExperience::Title(AMotorcyclePawn& Bike,float Dt)
{
	if (!bSetup)
	{
		bSetup=true;
		PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
		OldLight=CountyGraphics::Current().Light;
		CountyGraphics::PreviewLight(1);
		Bike.Park(true);
	}
	Bike.Dolly(Age);
	// Let the initial input poll, sky recapture and temporal history settle.
	if (!bReady && ++Frames>=8 && Age>=.4f)
	{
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
	Dt=FMath::Clamp(Dt,0.f,.065f);
	Age+=Dt;
	Transition=FMath::Max(0.f,Transition-Dt);
	ArrivalSeconds=FMath::Max(0.f,ArrivalSeconds-Dt);
	if (bDirty && (SaveIn-=Dt)<=0.f) Save();
	if (IsTitle()) Title(*Bike,Dt);
	if (!IsOpen()) Hint=FMath::Max(0.f,Hint-Dt);
	if (!FApp::IsUnattended() && !FApp::HasFocus())
	{
		if (Repeat.IsValid() || bBack || !Held.IsEmpty() || Screen==EScreen::Map) LostFocus();
		return;
	}
	if (Screen==EScreen::Map)
	{
		auto* Atlas=PC->GetCountyMap();
		if (Atlas->Advance(*PC,Dt))
		{
			const auto& Destination=CountyDestinations()[Atlas->Selected];
			Arrival=Destination.Name+TEXT("   /   ")+Destination.Road;
			ArrivalSeconds=3.4f;
			Hint=0.f;
			Open(EScreen::Ride);
			Transition=.38f;
		}
	}
	if (Screen==EScreen::Pause && Repeat.IsValid() && (Delay-=Dt)<=0.f)
	{
		if (!Menu.IsBinding()) Navigate(Repeat);
		Delay=.12f;
	}
	if (bEnabled) UpdateAmbience();
}
