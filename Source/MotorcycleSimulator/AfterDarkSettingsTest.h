#pragma once
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "CountyClock.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "PlayerExperience.h"
#include "RiderController.h"
#include "SCountyGraphics.h"

// Run only via the isolated CountyTest profile. The driver relaunches from
// two saved presets after each has advanced into another part of the day.
struct FAfterDarkSettingsTest
{
	int32 Expected=INDEX_NONE, Phase=0, Resets=0;
	double PausedHour=0.;
	bool bPassed=false;
	FAfterDarkSettingsTest()
	{
		if (FParse::Param(FCommandLine::Get(),TEXT("CountyTest")))
			FParse::Value(FCommandLine::Get(),TEXT("AfterDarkSettings="),Expected);
	}
	bool Enabled() const { return Expected>=0 && Expected<4; }

	bool Tick(ARiderController& PC,AMotorcyclePawn& Bike)
	{
		using namespace CountyGraphics;
		const auto& E=*PC.Experience;
		const auto& Menu=E.Menu;
		auto* World=PC.GetWorld();
		const auto Hour=[&]{return CountyClock::Hour(World);};
		auto Fail=[&](const TCHAR* Reason)
		{
			UE_LOG(LogTemp,Error,TEXT("AfterDarkSettings %s phase=%d preset=%d cycle=%d hour=%.5f row=%s"),
				Reason,Phase,Current().Light,Current().Cycle,Hour(),*Menu.SelectedId().ToString());
			return true;
		};
		const auto Tap=[&](FKey K)
		{
			PC.InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.f));
			PC.InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Released,0.f));
		};
		const FKey A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
		const FKey Start=EKeys::Gamepad_Special_Right,Right=EKeys::Gamepad_DPad_Right,Down=EKeys::Gamepad_DPad_Down;
		const auto Select=[&](FName Id)
		{
			if (Menu.IndexOf(Id)<0) return false;
			for (int32 N=Menu.Ids().Num(); N>0 && Menu.SelectedId()!=Id; --N) Tap(Down);
			if (Menu.SelectedId()!=Id) return false;
			Tap(A);
			return true;
		};
		const auto LightAir=[&]{ return Select("Graphics") && Select("LightAir") && Menu.SelectedId()=="light"; };
		const auto Save=[&]{ Tap(B); return Select("Apply") && CheckState(); };
		const auto PanelKey=[&](FKey K)
		{
			if (auto Panel=PC.GetGraphicsPanel()) Panel->OnPreviewKeyDown(FGeometry(),FKeyEvent(K,FModifierKeysState(),0,false,0,0));
		};
		if (Phase==0)
		{
			if (!E.IsTitle()) return Fail(TEXT("title missing"));
			if (!E.Ready()) return false;
			if (Current().Light!=Expected || Current().Cycle!=int32(Expected>=2) ||
				Hour()!=CountyClock::StartHours[Expected] || !VerifyTimeProfiles()) return Fail(TEXT("title or migration"));
			Tap(A);
			if (E.IsOpen() || Hour()!=CountyClock::StartHours[Expected] || (Expected>=2 && !CheckState()))
				return Fail(TEXT("start or reload"));
			UE_LOG(LogTemp,Display,TEXT("AfterDarkSettings started preset=%d cycle=%d hour=%.2f"),Expected,Current().Cycle,Hour());
			++Phase;
			return false;
		}
		if (Phase==1)
		{
			if ((Hour()>CountyClock::StartHours[Expected])!=(Expected>=2)) return Fail(TEXT("first ride tick"));
			if (Expected==3 || FParse::Param(FCommandLine::Get(),TEXT("CountyDaylight")) ||
				FParse::Param(FCommandLine::Get(),TEXT("GoldenHour")))
			{
				bPassed=true;
				return true;
			}
			const auto Pose=Bike.GetActorTransform();
			const auto Steps=Bike.GetRide().Clock.Total.Executed;
			if (!Expected)
			{
				// First use the actual pause menu and D-pad, then drive the Slate panel.
				for (bool bPanel : {false,true})
				{
					Tap(bPanel ? EKeys::F5 : Start);
					if (bPanel && !PC.IsGraphicsOpen()) return Fail(TEXT("F5"));
					for (int32 Cycle : {0,1})
					for (int32 Id : {2,0,1,3})
					{
						if (!bPanel && !Select("Graphics")) return Fail(TEXT("graphics"));
						if (!bPanel && !Select("LightAir")) return Fail(TEXT("light and air"));
						auto Draft=[&]{return bPanel ? PC.GetGraphicsPanel()->PendingSettings() : Menu.GraphicsDraft();};
						const auto Key=[&](FKey K){if (bPanel) PanelKey(K); else Tap(K);};
						const auto Before=Current();
						for (int32 I=0; I<4 && Draft().Light!=Id; ++I) Key(bPanel ? EKeys::Right : Right);
						Key(bPanel ? EKeys::Down : Down);
						if (Draft().Cycle!=Cycle) Key(bPanel ? EKeys::Left : Right);
						if (Draft().Light!=Id || Draft().Cycle!=Cycle || Current()!=Before) return Fail(TEXT("draft"));
						if (bPanel) { Key(EKeys::Up); Key(EKeys::Enter); }
						else
						{
							if (!Save()) return Fail(TEXT("apply"));
							Tap(B);
						}
						if (Current().Light!=Id || Current().Cycle!=Cycle || Hour()!=CountyClock::StartHours[Id] || !CheckState())
							return Fail(TEXT("committed time and profile"));
					}
					Tap(bPanel ? EKeys::F5 : Start);
					if (PC.IsGraphicsOpen() || E.IsOpen()) return Fail(TEXT("close"));
				}
				UE_LOG(LogTemp,Display,TEXT("AfterDarkSettings 16 preset/cycle combinations passed"));
			}
			const int32 SaveId=Expected==0 ? 2 : 3;
			Tap(Start);
			if (!LightAir()) return Fail(TEXT("reopen"));
			for (int32 I=0; I<4 && Menu.GraphicsDraft().Light!=SaveId; ++I) Tap(Right);
			if (!Save() || Current().Light!=SaveId || !Current().Cycle) return Fail(TEXT("preset change"));
			Tap(Start);
			CountyClock::Seek(World,SaveId==2 ? 15.25 : 5.75);
			PausedHour=Hour();
			Tap(EKeys::F5);
			PanelKey(Right); PanelKey(Down); PanelKey(Right); PanelKey(B);
			if (PC.IsGraphicsOpen() || Hour()!=PausedHour || !CheckState()) return Fail(TEXT("F5 cancel"));
			Tap(Start);
			if (!LightAir()) return Fail(TEXT("pause reopen"));
			Tap(Right); Tap(Down); Tap(Right); Tap(B);
			if (!Select("Discard") || Menu.GraphicsDraft()!=Current() || Hour()!=PausedHour ||
				!Select("LightAir")) return Fail(TEXT("discard"));
			const int32 BeforeSun=Current().Sun;
			Tap(Down); Tap(Down); Tap(Right);
			if (Menu.SelectedId()!="sun" || !Save() || Hour()!=PausedHour || Current().Sun!=BeforeSun+5 ||
				!Pose.Equals(Bike.GetActorTransform()) || Steps!=Bike.GetRide().Clock.Total.Executed)
				return Fail(TEXT("unrelated apply or bike movement"));
			++Phase;
			return false;
		}
		if (Phase==2)
		{
			if (!E.IsOpen() || Hour()!=PausedHour) return Fail(TEXT("pause"));
			Tap(Start);
			++Phase;
			return false;
		}
		if (Phase==3)
		{
			if (E.IsOpen() || Hour()<=PausedHour || !CheckState()) return Fail(TEXT("resume"));
			PausedHour=Hour();
			Tap(EKeys::M);
			++Phase;
			return false;
		}
		if (Phase==4)
		{
			if (!PC.IsMapOpen() || Hour()!=PausedHour) return Fail(TEXT("map freeze"));
			Tap(EKeys::M);
			Resets=Bike.GetResetCount();
			if (E.IsOpen() || !Bike.RequestTravel(TEXT("canoe-landing"))) return Fail(TEXT("travel request"));
			++Phase;
			return false;
		}
		if (Phase==5)
		{
			if (Bike.HasPendingTravel() || Bike.GetResetCount()!=Resets+1 || Hour()!=PausedHour)
				return Fail(TEXT("travel changed phase"));
			Tap(Start);
			if (!Select("Recover") || E.IsOpen()) return Fail(TEXT("recovery request"));
			++Phase;
			return false;
		}
		if (Bike.GetResetCount()!=Resets+2 || !FMath::IsNearlyEqual(Hour(),PausedHour+World->GetDeltaSeconds()/CountyClock::HourSeconds,1.e-6))
			return Fail(TEXT("recovery reset or skipped clock"));
		UE_LOG(LogTemp,Display,TEXT("AfterDarkSettings map and travel held %.5f, recovered at %.5f"),PausedHour,Hour());
		UE_LOG(LogTemp,Display,TEXT("AfterDarkSettings live hour=%.4f saved preset=%d cycle=%d"),Hour(),Current().Light,Current().Cycle);
		bPassed=true;
		return true;
	}
};
#endif
