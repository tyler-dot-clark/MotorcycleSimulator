#pragma once
#if WITH_DEV_AUTOMATION_TESTS

#include "AudioV2Settings.h"
#include "CountyGraphics.h"
#include "CountyMap.h"
#include "Dom/JsonObject.h"
#include "FlintMixMenu.h"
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
		// Use the viewport's cached pointer, never the desktop cursor. Coordinates
		// are in the 1600 x 900 menu, independent of resolution and letterboxing.
		auto Click=[&](double MenuX,double MenuY)
		{
			auto* Client=PC.GetWorld()->GetGameViewport();
			auto* View=Client ? Client->GetGameViewport() : nullptr;
			if(!View || View->HasMouseCapture() || View->GetSizeXY().GetMin()<=0) return false;
			const auto Geometry=View->GetCachedGeometry();
			const FVector2D Size(View->GetSizeXY());
			const FVector2D Target=Size*.5+FVector2D(MenuX-800.,MenuY-450.)*FMath::Min(Size.X/1600.,Size.Y/900.);
			const auto Pos=Geometry.LocalToAbsolute(Target*FVector2D(Geometry.GetLocalSize())/Size);
			TSet<FKey> Keys;
			View->OnMouseMove(Geometry,FPointerEvent(0,Pos,Pos,Keys,EKeys::Invalid,0.f,FModifierKeysState()));
			float X=0.f,Y=0.f;
			if(!PC.GetMousePosition(X,Y) || FMath::Abs(X-Target.X)>=4 || FMath::Abs(Y-Target.Y)>=4) return false;
			Tap(EKeys::LeftMouseButton);
			return true;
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
		auto Go=[&](FName Id)
		{
			const int32 Target=E.Menu.IndexOf(Id);
			Check(Target>=0,TEXT("menu target exists"));
			if(Target<0) return;
			const int32 Delta=Target-E.Menu.GetSelection();
			Tap(Delta<0 ? Up : Down,FMath::Abs(Delta));
			Check(E.Menu.SelectedId()==Id,TEXT("stable focus"));
		};
		auto At=[&](FName Id){ return E.Screen==EScreen::Pause && E.Menu.SelectedId()==Id; };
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
			Check(P.Music==.30f,TEXT("factory music level is 30 percent"));
			PausedLocation=Bike.GetActorLocation();
			BeforeReset=Bike.GetResetCount();
			Tap(Start);
			Check(At("Resume") && E.IsPad(),TEXT("Start opens pause with controller prompts"));
			break;
		case 2:
			Shot(TEXT("Ride21Pause"));
			break;
		case 3:
			Axis(-.3f); Axis(-.58f);
			Check(At("Resume"),TEXT("stick drift ignored"));
			Axis(-.9f); Axis(-.44f); Axis(-.98f);
			Check(At("Recover"),TEXT("stick must recenter before another press"));
			Axis(0.f); Axis(.87f); Axis(0.f);
			Check(At("Resume"),TEXT("recenter re-arms stick"));
			Push(Down,true);
			Check(At("Recover"),TEXT("D-pad initial step"));
			Wait=.46f;
			break;
		case 4:
			Push(Down,false);
			Check(E.Menu.GetSelection()>=2,TEXT("D-pad hold repeats after delay"));
			Tap(Start);
			Tap(EKeys::Escape);
			Check(At("Resume") && !E.IsPad(),TEXT("Escape opens keyboard menu"));
			Tap(EKeys::MouseScrollDown);
			Check(At("Recover"),TEXT("mouse wheel down"));
			Tap(EKeys::MouseScrollUp);
			Check(At("Resume"),TEXT("mouse wheel up"));
			break;
		case 5:
		{
			const bool bPointer=Click(300,226);
			if(!bPointer) Tap(EKeys::Enter);
			Check(!E.IsOpen(),TEXT("Resume returns to ride"));
			Tap(EKeys::M);
			UE_LOG(LogTemp,Display,TEXT("Ride21 menu mouse hit=%s"),bPointer ? TEXT("exercised") : TEXT("skipped (no uncaptured viewport pointer)"));
			Check(E.Screen==EScreen::Map,TEXT("open map from ride"));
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
			Check(!E.IsOpen(),TEXT("Back returns directly to ride"));
			Tap(Start); Tap(B);
			Check(E.Screen==EScreen::Ride,TEXT("B resumes ride from main"));
			Push(Back,true);
			Check(E.Screen==EScreen::Ride,TEXT("Back press waits for release"));
			Push(Back,false);
			Check(E.Screen==EScreen::Map,TEXT("Back release opens map"));
			Tap(B);
			Check(E.Screen==EScreen::Ride,TEXT("B closes direct map"));
			Tap(Start); Go("Bike"); Tap(A);
			Check(At("Drive"),TEXT("motorcycle settings"));
			break;
		case 8:
			Shot(TEXT("Ride21Motorcycle"));
			break;
		case 9:
		{
			Go("Handling"); Tap(A); Go("BalanceAssist");
			const float Assist=T->Get(TEXT("BalanceAssist"));
			const bool bReduce=Assist>.5f;
			Tap(bReduce ? Left : Right);
			Check(!FMath::IsNearlyEqual(Assist,T->Get(TEXT("BalanceAssist"))),TEXT("modify balance assist"));
			Tap(bReduce ? Right : Left);
			Check(FMath::IsNearlyEqual(Assist,T->Get(TEXT("BalanceAssist"))),TEXT("restore balance assist"));
			Tap(B); Check(At("Handling"),TEXT("category restored")); Tap(B); Check(At("Bike"),TEXT("return from motorcycle"));
			Tap(Down); Tap(A);
			break;
		}
		case 10:
			Shot(TEXT("Ride21Controls"));
			break;
		case 11:
			Go("Layout"); Tap(A);
			Check(At("ShiftUp"),TEXT("layout entry"));
			break;
		case 12:
			Shot(TEXT("Ride21Layout"));
			break;
		case 13:
			Tap(A);
			Check(E.Menu.IsBinding(),TEXT("button capture"));
			Tap(Down);
			Check(E.Menu.IsBinding() && At("ShiftUp"),TEXT("reserved input rejected"));
			Tap(A);
			Check(!E.Menu.IsBinding() && P.Buttons==Defaults.Buttons,TEXT("conflict cannot silently overwrite"));
			Tap(B);
			Check(P.Buttons==Defaults.Buttons,TEXT("swap cancellation"));
			Tap(A); Tap(A); Tap(Right); Tap(A);
			Check(P.Buttons[0]==A && P.Buttons[2]==EKeys::Gamepad_RightShoulder,TEXT("confirmed swap"));
			Tap(B);
			Check(At("Layout"),TEXT("layout back"));
			Go("Restore"); Tap(A); Tap(Right); Tap(A);
			Check(P==Defaults,TEXT("restore controls"));
			Tap(Down); Tap(Right);
			Check(At("Steering") && FMath::IsNearlyEqual(P.Steering,1.05f),TEXT("wrap and adjust steering"));
			Tap(B); Check(At("Controls"),TEXT("return from controls"));
			Tap(Down); Tap(A);
			break;
		case 14:
			Shot(TEXT("Ride21Graphics"));
			break;
		case 15:
		{
			const auto Original=CountyGraphics::Current();
			Go("LightAir"); Tap(A); Tap(Right);
			Check(E.Menu.GraphicsDraft().Light!=Original.Light,TEXT("switch lighting"));
			Tap(Left); Tap(B); Check(E.Menu.GraphicsDraft()==Original,TEXT("restore draft"));
			Check(CountyGraphics::Current()==Original,TEXT("restore graphics"));
			Tap(B); Check(At("Graphics"),TEXT("return from graphics"));
			Tap(Down); Tap(A); Tap(Left);
			Check(FMath::IsNearlyEqual(P.Master,.95f),TEXT("master volume"));
			Tap(Down,3); Tap(Left);
			Check(FMath::IsNearlyEqual(P.Music,.25f),TEXT("lower menu music"));
			Tap(Down); Tap(Left);
			Check(FMath::IsNearlyEqual(P.Environment,.55f),TEXT("lower environment"));
			Tap(Up,4);
			Check(At("Master"),TEXT("return to master volume"));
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
			Go("EnvironmentMix"); Tap(A);
			const auto EngineMix=FAudioV2Settings::Get();
			Check(At("envWind") && P.EnvironmentMix==FlintMix::Defaults() && E.Menu.PreviewRow()==INDEX_NONE,
				TEXT("environment mix opens at unity with preview off"));
			Tap(Left,21);
			Check(P.EnvironmentMix[0]==0.f,TEXT("wind clamps at mute"));
			Tap(Right,41);
			Check(P.EnvironmentMix[0]==2.f,TEXT("wind clamps at 200 percent"));
			Tap(Left,20);
			auto Channels=Adjusted;
			for (int32 Row=0;Row<FlintMixMenu::ResetRow;++Row)
			{
				Tap(A);
				Check(Paused(Row) && E.Menu.PreviewRow()==Row,TEXT("preview selected layer"));
				Tap(Left,Row+1);
				Channels.EnvironmentMix[Row]=float((19-Row)/20.0);
				Check(P==Channels && E.Menu.PreviewRow()==Row,FlintMixMenu::Channels[Row].Label);
				Tap(A);
				Check(E.Menu.PreviewRow()==INDEX_NONE && P==Channels,TEXT("stop without changing gain"));
				Tap(A); Tap(Down);
				Check(Paused(Row+1) && E.Menu.PreviewRow()==INDEX_NONE,TEXT("changing row stops preview"));
			}
			auto ControlsReset=P;
			ControlsReset.ResetControls();
			Check(ControlsReset.Music==P.Music && ControlsReset.Environment==P.Environment && ControlsReset.Master==P.Master &&
				ControlsReset.EnvironmentMix==P.EnvironmentMix,
				TEXT("controls reset preserves sound mix"));
			Tap(A); Tap(A);
			Check(P==Channels && Paused(FlintMixMenu::ResetRow),TEXT("environment restore defaults to cancel"));
			Tap(A); Tap(Right); Tap(A);
			Check(P==Adjusted && FAudioV2Settings::Get()==EngineMix,TEXT("restore only environment channels"));
			Tap(Down); Tap(Left); Tap(A);
			Check(At("envWind") && E.Menu.PreviewRow()==0 && P.EnvironmentMix[0]==.95f,TEXT("preview adjusted wind"));
			break;
		}
		case 16:
			Shot(TEXT("Ride21EnvironmentMix"));
			break;
		case 17:
		{
			const auto Saved=P;
			Tap(B);
			Check(At("EnvironmentMix") && E.Menu.PreviewRow()==INDEX_NONE,
				TEXT("back stops preview and returns to environment mix row"));
			Tap(EKeys::Enter); Tap(EKeys::Down); Tap(EKeys::Enter);
			Check(!E.IsPad() && At("envPavement") && E.EnvironmentPreviewRow()==1 && P==Saved,TEXT("keyboard preview"));
			Tap(EKeys::Right);
			Check(E.EnvironmentPreviewRow()==1 && P.EnvironmentMix[1]==1.05f,TEXT("keyboard adjusts live preview"));
			Tap(EKeys::Left); Tap(EKeys::Enter);
			Check(E.EnvironmentPreviewRow()==INDEX_NONE && P==Saved,TEXT("keyboard stops preview"));
			const bool bPointer=Click(387,278);
			UE_LOG(LogTemp,Display,TEXT("Ride21 environment mouse hit=%s"),bPointer ? TEXT("exercised") : TEXT("skipped (no uncaptured viewport pointer)"));
			if(bPointer)
			{
				Check(E.EnvironmentPreviewRow()==1 && P==Saved,TEXT("click preview leaves gain unchanged"));
				Check(Click(448,278) && P.EnvironmentMix[1]==.95f && E.EnvironmentPreviewRow()==1,TEXT("left arrow while previewing"));
				Check(Click(632,278) && P==Saved && E.EnvironmentPreviewRow()==1,TEXT("right arrow while previewing"));
				Check(Click(387,278) && E.EnvironmentPreviewRow()==INDEX_NONE && P==Saved,TEXT("click stop"));
				Check(Click(387,226) && E.EnvironmentPreviewRow()==0 && P==Saved,TEXT("click preview on a different row"));
				Tap(EKeys::MouseScrollDown);
				Check(At("envPavement") && E.EnvironmentPreviewRow()==INDEX_NONE,TEXT("mouse wheel stops preview"));
			}
			Tap(EKeys::Enter);
			Check(E.EnvironmentPreviewRow()==1,TEXT("preview before focus loss"));
			E.LostFocus();
			Check(At("envPavement") && E.EnvironmentPreviewRow()==INDEX_NONE && P==Saved,TEXT("focus loss stops preview"));
			Tap(EKeys::Enter); Tap(EKeys::Escape);
			Check(At("EnvironmentMix") && E.EnvironmentPreviewRow()==INDEX_NONE,TEXT("Escape stops preview"));
			Tap(A); Tap(A);
			Check(E.EnvironmentPreviewRow()==0,TEXT("preview before disconnect"));
			E.Disconnected();
			Check(E.Lost() && At("envWind") && E.EnvironmentPreviewRow()==INDEX_NONE && P==Saved,TEXT("disconnect stops preview"));
			Tap(EKeys::Escape); Tap(EKeys::Escape); Tap(EKeys::Escape);
			Check(E.Screen==EScreen::Ride && !E.Lost(),TEXT("keyboard resumes after disconnect"));
			Tap(Start); Go("Audio"); Tap(A); Go("EnvironmentMix"); Tap(A); Tap(A);
			Check(E.EnvironmentPreviewRow()==0,TEXT("preview before direct resume"));
			Tap(Start);
			Check(E.Screen==EScreen::Ride && E.Menu.PreviewRow()==INDEX_NONE && P==Saved,TEXT("Start stops preview on direct resume"));
			Tap(Start); Go("Audio"); Tap(A);
			Check(At("Master"),TEXT("return to master volume after environment mix"));
			break;
		}
		case 18:
			Shot(TEXT("Ride21Audio"));
			if(FAudioV2Settings::IsRequested()) break;
			Step+=2;
			break;
		case 19:
			{
				const auto Original=P;
				Go("EngineMix"); Tap(A); Tap(Up); Tap(A); Tap(Right); Tap(A);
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
				Check(At("exhaust") && P==Original,TEXT("mix edits separate from user profile"));
				Check(FMath::IsNearlyEqual(FAudioV2Settings::Get().Exhaust,1.05f,1.e-6f),
					TEXT("exhaust step to 105 percent"));
				break;
			}
		case 20:
			Shot(TEXT("Ride21AudioV2"));
			break;
		case 21:
			if(FAudioV2Settings::IsRequested()) { Tap(B); Check(At("EngineMix"),TEXT("return from engine mix")); }
			Tap(B); Check(At("Audio"),TEXT("return from audio"));
			Go("Home"); Tap(A); Tap(A);
			Check(At("Home"),TEXT("return home defaults to cancel"));
			Check(PausedLocation.Equals(Bike.GetActorLocation(),.1f),TEXT("no movement during settings"));
			Tap(Up); Tap(A);
			Check(E.Screen==EScreen::Ride,TEXT("first recovery resumes"));
			break;
		case 22:
			Check(Bike.GetResetCount()==BeforeReset+1,TEXT("first recovery executed once"));
			Tap(Start); Go("Recover"); Tap(A);
			break;
		case 23:
			Check(Bike.GetResetCount()==BeforeReset+2,TEXT("second recovery executed once"));
			Tap(Start); Go("Home"); Tap(A); Tap(Right); Tap(A);
			break;
		case 24:
		{
			Check(Bike.GetResetCount()==BeforeReset+3 && Bike.GetActorLocation().Equals(FCounty::Get().Spawn(0,25.).GetLocation(),5.),TEXT("confirmed home reset"));
			Check(Bike.CameraIndex()==0 && E.Screen==EScreen::Ride,TEXT("helmet ride restored"));
			FPlayerPreferences Disk;
			Check(Disk.Load() && Disk==P && FMath::IsNearlyEqual(P.Steering,1.05f) && FMath::IsNearlyEqual(P.Master,.95f),TEXT("saved preferences read back"));
			// Exercise older v1 profiles using only the automation file.
			const FString Profile=FPaths::ProjectSavedDir()/TEXT("Automation/Player.json");
			FString Json;
			TSharedPtr<FJsonObject> Legacy;
			if (FFileHelper::LoadFileToString(Json,*Profile) &&
				FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Legacy) && Legacy.IsValid())
			{
				auto WriteProfile=[&]()
				{
					Json.Reset();
					return FJsonSerializer::Serialize(Legacy.ToSharedRef(),TJsonWriterFactory<>::Create(&Json)) &&
						FFileHelper::SaveStringToFile(Json,*Profile);
				};
				Legacy->RemoveField(TEXT("music"));
				auto Expected=P;
				Expected.Music=.30f;
				Check(WriteProfile() && Disk.Load() && Disk==Expected,TEXT("legacy mix defaults only music"));
				Legacy->SetNumberField(TEXT("music"),P.Music);
				for (const auto& Channel:FlintMixMenu::Channels) Legacy->RemoveField(Channel.Key);
				Expected=P;
				Expected.EnvironmentMix=FlintMix::Defaults();
				Check(WriteProfile() && Disk.Load() && Disk==Expected,TEXT("legacy profile defaults only environment channels"));
				Legacy->SetNumberField(TEXT("envWind"),0.);
				Expected.EnvironmentMix[0]=0.f;
				Check(WriteProfile() && Disk.Load() && Disk==Expected,TEXT("partial environment mix preserves mute"));
				Legacy->SetNumberField(TEXT("envWind"),2.1);
				Check(WriteProfile() && !Disk.Load() && Disk==Expected,TEXT("reject invalid gain without changing settings"));
				Legacy->SetStringField(TEXT("envWind"),TEXT("1.0"));
				Check(WriteProfile() && !Disk.Load() && Disk==Expected,TEXT("reject nonnumeric gain without changing settings"));
				for (int32 Row=0;Row<FlintMixMenu::ResetRow;++Row)
					Expected.EnvironmentMix[Row]=float(Row)/4.f;
				Check(Expected.Save() && Disk.Load() && Disk==Expected,TEXT("round trip all nine distinct gains"));
				// Explicit levels, including the previous default and mute, take precedence.
				Expected=P;
				for (float SavedLevel : {0.f,.30f,.80f})
				{
					Expected.Music=SavedLevel;
					Check(Expected.Save() && Disk.Load() && Disk==Expected,TEXT("preserve explicit music setting"));
				}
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
