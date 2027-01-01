#pragma once
#include "PlayerPreferences.h"
#include "RideMenu.h"
#include "Garage05.h"
#include "FlintAtlasCues.h"

class AHUD;
class UCanvas;
class ARiderController;
class AMotorcyclePawn;
class UBikeVisuals;
struct FInputKeyEventArgs;
#if WITH_DEV_AUTOMATION_TESTS
namespace ExperienceVerification { struct FRun; }
#endif

class FPlayerExperience
{
public:
	FPlayerPreferences Settings;
	FRideMenu Menu;
	UBikeVisuals* Replica() const;
	bool CommitFinish(bool bIce);
	enum class EScreen : uint8 { Ride, Title, Pause, Map };
	EScreen Screen=EScreen::Ride;
	void Init(ARiderController& Owner);
	void Tick(float DeltaSeconds);
	bool Input(const FInputKeyEventArgs& Event);
	bool IsOpen() const { return Screen!=EScreen::Ride; }
	bool WorldAudible() const { return Screen==EScreen::Ride && !bAwaitingArrival; }
	int32 EnvironmentPreviewRow() const { return Screen==EScreen::Pause ? Menu.PreviewRow() : INDEX_NONE; }
	void TravelApplied();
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
	static bool WantsCockpitLoading();
private:
	friend struct FCountyMap;
	friend struct Garage05::FSurvey;
	Garage05::FSurvey Survey;
	Garage05::FFocus GarageFocus;
	FVector2D GarageMouse{-1.,-1.};
	int32 GarageRow=0;
	bool bTitlePanel=false,bFromPause=false;
	float CameraAge=0.f;
	TSharedPtr<class SWidget> GarageCover;
	void GarageAction(FKey K);
	void DrawGarage(UCanvas& Canvas);
	void GarageCheck(float Dt);
	void CloseSurvey();
#if WITH_DEV_AUTOMATION_TESTS
	friend struct FAtlasVerification;
	friend struct ExperienceVerification::FRun;
	uint32 CueSerial=0;
	uint32 CueEvents[int32(FlintAtlasCues::ECue::Resume)+1]={};
	FlintAtlasCues::ECue LastCue=FlintAtlasCues::ECue::Step;
#endif
	bool bAwaitingArrival=false;
	bool bReviewOpened=false;
	TSharedPtr<struct FFlintCueSession> Cues;
	void InitCues();
	void Play(FlintAtlasCues::ECue Sound);
	void UpdateCues();
	ARiderController* PC=nullptr;
	TWeakObjectPtr<AMotorcyclePawn> FinishOwner;
	bool bEnabled=false,bPad=false,bReady=false,bLost=false,bBack=false,bChord=false;
	bool bSetup=false,bDirty=false,bExit=false,bCanSave=true;
	int32 Frames=0;
	float Age=0.f,Delay=0.f,Transition=0.f,SaveIn=0.f;
	float ArrivalSeconds=0.f;
	FString Arrival;
	bool bMapGate=false;
	TSet<FKey> Held;
	bool IsRideButton(const FKey& Key) const;
	FKey Repeat,Stick;
	FVector2D Direction=FVector2D::ZeroVector;
	TSharedPtr<struct FFlintMenuSession> MenuMusic;
	void UpdateMenuMusic();
	void Open(EScreen Next);
	void Navigate(FKey Key,bool bRepeating=false);
	void Save();
	void Title(AMotorcyclePawn& Bike,float Dt);
};
