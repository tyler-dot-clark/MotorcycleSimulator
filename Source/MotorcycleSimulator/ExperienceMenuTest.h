#pragma once
#if WITH_DEV_AUTOMATION_TESTS

#include "AudioV2Settings.h"
#include "CountyGraphics.h"
#include "CountyMap.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "PlayerExperience.h"
#include "RideTuning.h"
#include "RiderController.h"
#include "Slate/SceneViewport.h"
#include "UnrealClient.h"

// Rendered ExperienceTest phase. Drive the controller's actual input path and
// allow the selected page to render before requesting each viewport capture.
struct FExperienceMenuTest
{
	bool bPassed=true;
	int32 Step=0,Checks=0,BeforeReset=0;
	float Wait=.2f;
	FVector PausedLocation=FVector::ZeroVector;
	FPlayerPreferences Defaults;

	void Check(bool bOK,const TCHAR* What)
	{
		++Checks;
		if(bOK) return;
		bPassed=false;
		UE_LOG(LogTemp,Error,TEXT("Ride21 menu FAIL step=%d %s"),Step,What);
	}

	bool Tick(ARiderController& PC,AMotorcyclePawn& Bike,float Dt)
	{
		Wait-=FMath::Clamp(Dt,.0f,.065f);
		if(Wait>0.f) return false;
		Wait=.24f;
		auto& E=*PC.Experience;
		auto& P=E.Settings;
		using EScreen=FPlayerExperience::EScreen;
		auto Push=[&](FKey K,bool bDown)
		{
			PC.InputKey(FInputKeyEventArgs::CreateSimulated(K,bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f));
		};
		auto Tap=[&](FKey K,int32 Times=1)
		{
			for(int32 I=0; I<Times; ++I) { Push(K,true); Push(K,false); }
		};
		auto Axis=[&](float V)
		{
			PC.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_LeftY,IE_Axis,V));
		};
		auto Shot=[](const TCHAR* Name)
		{
			FScreenshotRequest::RequestScreenshot(Name,true,true);
		};
		auto Paused=[&](int32 Row)
		{
			return E.Screen==EScreen::Pause && E.Menu.GetSelection()==Row;
		};
		const FKey A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
		const FKey Down=EKeys::Gamepad_DPad_Down,Up=EKeys::Gamepad_DPad_Up;
		const FKey Left=EKeys::Gamepad_DPad_Left,Right=EKeys::Gamepad_DPad_Right;
		const FKey Start=EKeys::Gamepad_Special_Right,Back=EKeys::Gamepad_Special_Left;
		const auto T=PC.GetTuning();
		const auto* Atlas=PC.GetCountyMap();
		if(!Atlas || !T || !T->Current().Values.Contains(TEXT("BalanceAssist")))
		{
			Check(false,TEXT("expected isolated county map and tuning"));
			return true;
		}
		switch(++Step)
		{
		case 1:
			Check(E.Screen==EScreen::Ride && P==Defaults,TEXT("stationary ride with default controls"));
			PausedLocation=Bike.GetActorLocation();
			BeforeReset=Bike.GetResetCount();
			Tap(Start);
			Check(Paused(0) && E.IsPad(),TEXT("Start opens pause with controller prompts"));
			break;
		case 2:
			Shot(TEXT("Ride21Pause"));
			break;
		case 3:
			Axis(-.3f); Axis(-.58f);
			Check(Paused(0),TEXT("stick drift ignored"));
			Axis(-.9f); Axis(-.44f); Axis(-.98f);
			Check(Paused(1),TEXT("stick must recenter before another press"));
			Axis(0.f); Axis(.87f); Axis(0.f);
			Check(Paused(0),TEXT("recenter re-arms stick"));
			Push(Down,true);
			Check(Paused(1),TEXT("D-pad initial step"));
			Wait=.46f;
			break;
		case 4:
			Push(Down,false);
			Check(E.Menu.GetSelection()>=2,TEXT("D-pad hold repeats after delay"));
			Tap(Start);
			Tap(EKeys::Escape);
			Check(Paused(0) && !E.IsPad(),TEXT("Escape opens keyboard menu"));
			Tap(EKeys::MouseScrollDown);
			Check(Paused(1),TEXT("mouse wheel down"));
			Tap(EKeys::MouseScrollUp);
			Check(Paused(0),TEXT("mouse wheel up"));
			break;
		case 5:
		{
			// Only move the test viewport's cached pointer, never the desktop cursor.
			auto* Client=PC.GetWorld()->GetGameViewport();
			auto* View=Client ? Client->GetGameViewport() : nullptr;
			bool bPointer=false;
			if(View && !View->HasMouseCapture() && View->GetSizeXY().GetMin()>0)
			{
				const auto Geometry=View->GetCachedGeometry();
				const FVector2D Size(View->GetSizeXY());
				// Aim at (300, 278) on the 1600 x 900 menu, including any letterboxing.
				const FVector2D Target=Size*.5+FVector2D(-500,-172)*FMath::Min(Size.X/1600.,Size.Y/900.);
				const auto Pos=Geometry.LocalToAbsolute(Target*FVector2D(Geometry.GetLocalSize())/Size);
				TSet<FKey> Keys;
				View->OnMouseMove(Geometry,FPointerEvent(0,Pos,Pos,Keys,EKeys::Invalid,0.f,FModifierKeysState()));
				float X=0.f,Y=0.f;
				bPointer=PC.GetMousePosition(X,Y) && FMath::Abs(X-Target.X)<4 && FMath::Abs(Y-Target.Y)<4;
			}
			if(bPointer) Tap(EKeys::LeftMouseButton);
			else { Tap(EKeys::Down); Tap(EKeys::Enter); }
			UE_LOG(LogTemp,Display,TEXT("Ride21 menu mouse hit=%s"),bPointer ? TEXT("exercised") : TEXT("skipped (no uncaptured viewport pointer)"));
			Check(E.Screen==EScreen::Map,TEXT("open map from pause"));
			Tap(EKeys::G);
			Check(Atlas->Selected==INDEX_NONE,TEXT("no route shortcut"));
			Tap(A);
			Check(Atlas->Selected!=INDEX_NONE && !Atlas->bConfirm,TEXT("focus nearby place"));
			break;
		}
		case 6:
			Shot(TEXT("Ride21Map"));
			break;
		case 7:
			Tap(Back);
			Check(Paused(1),TEXT("Back returns to selected menu row"));
			Tap(B);
			Check(E.Screen==EScreen::Ride,TEXT("B resumes ride from main"));
			Push(Back,true);
			Check(E.Screen==EScreen::Ride,TEXT("Back press waits for release"));
			Push(Back,false);
			Check(E.Screen==EScreen::Map,TEXT("Back release opens map"));
			Tap(B);
			Check(E.Screen==EScreen::Ride,TEXT("B closes direct map"));
			Tap(Start); Tap(Down,4); Tap(A);
			Check(Paused(0),TEXT("motorcycle settings"));
			break;
		case 8:
			Shot(TEXT("Ride21Motorcycle"));
			break;
		case 9:
		{
			const float Assist=T->Get(TEXT("BalanceAssist"));
			const bool bReduce=Assist>.5f;
			Tap(bReduce ? Left : Right);
			Check(!FMath::IsNearlyEqual(Assist,T->Get(TEXT("BalanceAssist"))),TEXT("modify balance assist"));
			Tap(bReduce ? Right : Left);
			Check(FMath::IsNearlyEqual(Assist,T->Get(TEXT("BalanceAssist"))),TEXT("restore balance assist"));
			Tap(B); Check(Paused(4),TEXT("return from motorcycle"));
			Tap(Down); Tap(A);
			break;
		}
		case 10:
			Shot(TEXT("Ride21Controls"));
			break;
		case 11:
			Tap(Down,8); Tap(A);
			Check(Paused(0),TEXT("layout entry"));
			break;
		case 12:
			Shot(TEXT("Ride21Layout"));
			break;
		case 13:
			Tap(A);
			Check(E.Menu.IsBinding(),TEXT("button capture"));
			Tap(Down);
			Check(E.Menu.IsBinding() && Paused(0),TEXT("reserved input rejected"));
			Tap(A);
			Check(!E.Menu.IsBinding() && P.Buttons==Defaults.Buttons,TEXT("conflict cannot silently overwrite"));
			Tap(B);
			Check(P.Buttons==Defaults.Buttons,TEXT("swap cancellation"));
			Tap(A); Tap(A); Tap(Right); Tap(A);
			Check(P.Buttons[0]==A && P.Buttons[2]==EKeys::Gamepad_RightShoulder,TEXT("confirmed swap"));
			Tap(B);
			Check(Paused(8),TEXT("layout back"));
			Tap(Down); Tap(A); Tap(Right); Tap(A);
			Check(P==Defaults,TEXT("restore controls"));
			Tap(Down); Tap(Right);
			Check(Paused(0) && FMath::IsNearlyEqual(P.Steering,1.05f),TEXT("wrap and adjust steering"));
			Tap(B); Check(Paused(5),TEXT("return from controls"));
			Tap(Down); Tap(A);
			break;
		case 14:
			Shot(TEXT("Ride21Graphics"));
			break;
		case 15:
		{
			const auto Original=CountyGraphics::Current();
			Tap(Right);
			Check(CountyGraphics::Current().Light!=Original.Light,TEXT("switch lighting"));
			Tap(Left);
			Check(CountyGraphics::Current()==Original,TEXT("restore graphics"));
			Tap(B); Check(Paused(6),TEXT("return from graphics"));
			Tap(Down); Tap(A); Tap(Left);
			Check(FMath::IsNearlyEqual(P.Master,.95f),TEXT("master volume"));
			Tap(Down,3); Tap(Left);
			Check(FMath::IsNearlyEqual(P.Music,.75f),TEXT("lower menu music"));
			Tap(Down); Tap(Left);
			Check(FMath::IsNearlyEqual(P.Environment,.55f),TEXT("lower environment"));
			Tap(Up,4);
			Check(Paused(0),TEXT("return to master volume"));
			const auto Adjusted=P;
			constexpr float FPlayerPreferences::* Levels[]={&FPlayerPreferences::Master,&FPlayerPreferences::Motor,
				&FPlayerPreferences::Interface,&FPlayerPreferences::Music,&FPlayerPreferences::Environment};
			for (int32 Row=0;Row<5;++Row)
			{
				if (Row) Tap(Down);
				Tap(Left,21);
				Check(Paused(Row) && P.*Levels[Row]==0.f,TEXT("exact audio mute"));
				Tap(Right,FMath::RoundToInt(Adjusted.*Levels[Row]*20.f));
			}
			Tap(Up,4);
			Check(P==Adjusted,TEXT("independent group restoration"));
			auto ControlsReset=P;
			ControlsReset.ResetControls();
			Check(ControlsReset.Music==P.Music && ControlsReset.Environment==P.Environment && ControlsReset.Master==P.Master,
				TEXT("controls reset preserves sound mix"));
			break;
		}
		case 16:
			Shot(TEXT("Ride21Audio"));
			if(FAudioV2Settings::IsRequested()) break;
			Step+=2;
			break;
		case 17:
			{
				const auto Original=P;
				Tap(Down,RideMenuUI::EngineMixRow()); Tap(A); Tap(Up); Tap(A); Tap(Right); Tap(A);
				Check(FAudioV2Settings::Get()==FAudioV2Settings{},TEXT("preview mix defaults"));
				Tap(Down); Tap(A);
				Check(!FAudioV2Settings::Get().bEnabled,TEXT("original voice"));
				Tap(Left);
				Check(FAudioV2Settings::Get().bEnabled,TEXT("preview voice"));
				FAudioV2Settings Expected;
				for(const auto& Channel:AudioV2Menu::Channels)
				{
					Tap(Down); Tap(Left);
					Expected.*Channel.Member=.95f;
					Check(FAudioV2Settings::Get()==Expected,Channel.Label);
				}
				Tap(Down); Tap(A); Tap(B);
				Check(FAudioV2Settings::Get()==Expected,TEXT("cancel preview reset"));
				Tap(A); Tap(Right); Tap(A);
				Check(FAudioV2Settings::Get()==FAudioV2Settings{},TEXT("confirm preview reset"));
				Tap(Down,2); Tap(Right);
				Check(Paused(1) && P==Original,TEXT("mix edits separate from user profile"));
				Check(FMath::IsNearlyEqual(FAudioV2Settings::Get().Exhaust,1.05f,1.e-6f),
					TEXT("exhaust step to 105 percent"));
				break;
			}
		case 18:
			Shot(TEXT("Ride21AudioV2"));
			break;
		case 19:
			if(FAudioV2Settings::IsRequested()) { Tap(B); Check(Paused(RideMenuUI::EngineMixRow()),TEXT("return from engine mix")); }
			Tap(B); Check(Paused(7),TEXT("return from audio"));
			Tap(Up,4); Tap(A); Tap(A);
			Check(Paused(3),TEXT("return home defaults to cancel"));
			Check(PausedLocation.Equals(Bike.GetActorLocation(),.1f),TEXT("no movement during settings"));
			Tap(Up); Tap(A);
			Check(E.Screen==EScreen::Ride,TEXT("first recovery resumes"));
			break;
		case 20:
			Check(Bike.GetResetCount()==BeforeReset+1,TEXT("first recovery executed once"));
			Tap(Start); Tap(Down,2); Tap(A);
			break;
		case 21:
			Check(Bike.GetResetCount()==BeforeReset+2,TEXT("second recovery executed once"));
			Tap(Start); Tap(Down,3); Tap(A); Tap(Right); Tap(A);
			break;
		case 22:
		{
			Check(Bike.GetResetCount()==BeforeReset+3 && Bike.GetActorLocation().Equals(FCounty::Get().Spawn(0,25.).GetLocation(),5.),TEXT("confirmed home reset"));
			Check(Bike.CameraIndex()==0 && E.Screen==EScreen::Ride,TEXT("helmet ride restored"));
			FPlayerPreferences Disk;
			Check(Disk.Load() && Disk==P && FMath::IsNearlyEqual(P.Steering,1.05f) && FMath::IsNearlyEqual(P.Master,.95f),TEXT("saved preferences read back"));
			// Exercise the pre-music v1 format using only the automation profile.
			const FString Profile=FPaths::ProjectSavedDir()/TEXT("Automation/Player.json");
			FString Json;
			TSharedPtr<FJsonObject> Legacy;
			if (FFileHelper::LoadFileToString(Json,*Profile) &&
				FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Legacy) && Legacy.IsValid())
			{
				Legacy->RemoveField(TEXT("music"));
				Json.Reset();
				auto Expected=P;
				Expected.Music=.8f;
				Check(FJsonSerializer::Serialize(Legacy.ToSharedRef(),TJsonWriterFactory<>::Create(&Json)) &&
					FFileHelper::SaveStringToFile(Json,*Profile) && Disk.Load() && Disk==Expected,TEXT("legacy mix defaults only music"));
				Check(P.Save() && Disk.Load() && Disk==P,TEXT("restore automation profile"));
			}
			else Check(false,TEXT("read automation profile"));
			UE_LOG(LogTemp,Display,TEXT("Ride21 menu %s checks=%d resets=%d steering=%.2f master=%.2f"),
				bPassed ? TEXT("PASS") : TEXT("FAIL"),Checks,Bike.GetResetCount()-BeforeReset,P.Steering,P.Master);
			return true;
		}
		default: return true;
		}
		return false;
	}
};
#endif
