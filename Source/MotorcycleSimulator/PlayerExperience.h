#pragma once
#include "PlayerPreferences.h"
#include "RideMenu.h"

class AHUD;
class UCanvas;
class ARiderController;
class AMotorcyclePawn;
struct FInputKeyEventArgs;

class FPlayerExperience
{
public:
	FPlayerPreferences Settings;
	FRideMenu Menu;
	enum class EScreen : uint8 { Ride, Title, Pause, Map };
	EScreen Screen=EScreen::Ride;
	void Init(ARiderController& Owner);
	void Tick(float DeltaSeconds);
	bool Input(const FInputKeyEventArgs& Event);
	bool IsOpen() const { return Screen!=EScreen::Ride; }
	bool IsTitle() const { return Screen==EScreen::Title; }
	bool Enabled() const { return bEnabled; }
	bool IsPad() const { return bPad; }
	bool Ready() const { return bReady; }
	bool Lost() const { return bLost; }
	void UsingPad(bool bGamepad);
	void Disconnected();
	void LostFocus();
	void ObserveBlockedPad(const FKey& Key,bool bDown);
	void Shutdown();
	void OpenMap();
	bool WaitingForMapRelease() const;
	bool Draw(AHUD& HUD,UCanvas& Canvas,const AMotorcyclePawn& Bike);
	void DrawOverlay(AHUD& HUD,UCanvas& Canvas,const AMotorcyclePawn& Bike);
	static bool WantsTitle();
private:
	ARiderController* PC=nullptr;
	bool bEnabled=false,bPad=false,bReady=false,bLost=false,bBack=false,bChord=false,bFromMenu=false;
	bool bSetup=false,bDirty=false,bIntro=false,bExit=false,bCanSave=true;
	int32 Frames=0,OldLight=0;
	float Age=0.f,Delay=0.f,Transition=0.f,Hint=0.f,SaveIn=0.f;
	float ArrivalSeconds=0.f;
	FString Arrival;
	bool bMapGate=false;
	TSet<FKey> Held;
	bool IsRideButton(const FKey& Key) const;
	FKey Repeat,Stick;
	FVector2D Direction=FVector2D::ZeroVector;
	void UpdateAmbience();
	TWeakObjectPtr<class UAudioComponent> Ambient;
	void Open(EScreen Next);
	void Navigate(FKey Key);
	void Play(bool bAccept);
	void Save();
	void Title(AMotorcyclePawn& Bike,float Dt);
};
