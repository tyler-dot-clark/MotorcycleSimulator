#include "PracticeGameMode.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "ExperienceLampTest.h"
#include "AfterDarkSettingsTest.h"
#include "PolishCockpitTest.h"
#include "PolishSettingsTest.h"
#include "CountyDisplay.h"
#include "SCountyGraphics.h"
#include "UnrealClient.h"
#include "ExperienceMenuTest.h"
#include "FlintMix.h"
#include "Framework/Application/SlateApplication.h"

namespace ExperienceVerification
{
	struct FRun
	{
		FExperienceLampTest Lamps;
		FExperienceMenuTest Menu;
		FPolishCockpitTest Cockpit;
		FAfterDarkSettingsTest AfterDark;
		bool bPassed=true,bDone=false;
		int32 Phase=0,Checks=0,Shift=0,StartIndex=0;
		uint64 Steps=0;
		double Wait=0.,Rpm=0.,Speed=0.;
		FTransform Pose;
		void Check(bool OK,const TCHAR* What)
		{
			++Checks;
			bPassed&=OK;
			if (!OK) UE_LOG(LogTemp,Error,TEXT("ExperienceTest phase=%d failed %s"),Phase,What);
		}
		void Finish()
		{
			bDone=true;
			UE_LOG(LogTemp,Display,TEXT("ExperienceTest %s checks=%d"),bPassed ? TEXT("PASSED") : TEXT("FAILED"),Checks);
			FPlatformMisc::RequestExit(false);
		}
		void Tick(UWorld& World,float Dt)
		{
			auto* PC=Cast<ARiderController>(World.GetFirstPlayerController());
			auto* Bike=PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
			if (bDone || !Bike || !PC->Experience || (Wait-=FMath::Min(Dt,.065f))>0.) return;
			auto& E=*PC->Experience;
			if (AfterDark.Enabled())
			{
				if (AfterDark.Tick(*PC,*Bike))
				{
					Check(AfterDark.bPassed,TEXT("After Dark settings"));
					Finish();
				}
				return;
			}
			const auto& Ride=Bike->GetRide();
			const auto& S=Ride.Shaft();
			const auto& C=Ride.GetCommands();
			const FKey Back=EKeys::Gamepad_Special_Left,Start=EKeys::Gamepad_Special_Right,L3=EKeys::Gamepad_LeftThumbstick;
			const FKey X=EKeys::Gamepad_FaceButton_Left,A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
			const FKey LB=EKeys::Gamepad_LeftShoulder,RT=EKeys::Gamepad_RightTriggerAxis,Up=EKeys::Gamepad_DPad_Up;
			const FKey Down=EKeys::Gamepad_DPad_Down,Right=EKeys::Gamepad_DPad_Right;
			auto Send=[&](FKey K,EInputEvent Type,float V){ PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Type,V)); };
			auto Press=[&](FKey K){ Send(K,IE_Pressed,1); };
			auto Release=[&](FKey K){ Send(K,IE_Released,0); };
			auto Tap=[&](FKey K){ Press(K); Release(K); };
			auto Chord=[&](FKey K){ Press(Back); Press(K); Release(Back); Release(K); };
			auto PanelKey=[](FKey K,bool Down)
			{
				const FKeyEvent Event(K,FModifierKeysState(),0,false,0,0);
				if (Down) FSlateApplication::Get().ProcessKeyDownEvent(Event);
				else FSlateApplication::Get().ProcessKeyUpEvent(Event);
			};
			auto Shot=[](const TCHAR* Name){ FScreenshotRequest::RequestScreenshot(Name,true,true); };
			auto Freeze=[&]()
			{
				Steps=Ride.Clock.Total.Executed; Rpm=S.Rpm; Speed=Ride.GetSignedSpeedKmh();
				Pose=Bike->GetActorTransform(); Shift=S.ShiftSteps;
				Tap(Start);
			};
			auto Frozen=[&]()
			{
				return E.Screen==FPlayerExperience::EScreen::Pause && Steps==Ride.Clock.Total.Executed &&
					Pose.Equals(Bike->GetActorTransform()) && S.ShiftSteps==Shift && S.Rpm==Rpm && Ride.GetSignedSpeedKmh()==Speed;
			};
			auto Go=[&](FName Id)
			{
				const int32 Target=E.Menu.IndexOf(Id);
				if(Target<0) { Check(false,*Id.ToString()); return; }
				const int32 Delta=Target-E.Menu.GetSelection();
				for(int32 N=0;N<FMath::Abs(Delta);++N) Tap(Delta<0 ? Up : Down);
				Check(E.Menu.SelectedId()==Id,*Id.ToString());
			};
			if(FParse::Param(FCommandLine::Get(),TEXT("FinishTest")))
			{
				const auto* Args=FCommandLine::Get();
				if(!FParse::Param(Args,TEXT("ExperienceTest")) || !FParse::Param(Args,TEXT("CountyTest")) ||
					!E.Enabled() || !E.Replica() || !PC->GetTuning())
				{
					Check(false,TEXT("FinishTest needs an interactive replica and disposable ExperienceTest storage"));
					return Finish();
				}
				if(E.IsTitle()) { if(E.Ready()) Tap(A); return; }
				if(Bike->IsLoadingCockpit() || FScreenshotRequest::IsScreenshotRequested()) return;
				const FString Path=FPaths::ProjectSavedDir()/TEXT("Automation/Player.json");
				auto& P=E.Settings;
				FPlayerPreferences Disk;
				auto Saved=[&](bool bIce)
				{
					return P.bIceFluo==bIce && FPaths::FileExists(Path) && Disk.Load() && Disk==P;
				};
				auto OpenFinish=[&](){ Go("Bike"); Tap(A); Go("Finish"); };
				Wait=.22;
				switch(Phase++)
				{
				case 0:
					if(FParse::Param(Args,TEXT("FinishView"))) Tap(EKeys::V);
					Wait=.70; // Let the camera, possession and pad polling settle.
					break;
				case 1:
					if(FParse::Param(Args,TEXT("ExperienceReload")))
					{
						Check(Saved(true),TEXT("Ice Fluo on next launch"));
						Freeze(); OpenFinish();
						Check(E.Menu.IsIcePreview() && Frozen(),TEXT("restored finish on menu entry"));
						return Finish();
					}
					Check(!P.bIceFluo,TEXT("fresh profile defaults to Graphite"));
					Freeze(); OpenFinish(); Tap(Right);
					Check(E.Menu.IsIcePreview() && !P.bIceFluo && Frozen(),TEXT("pad preview is isolated"));
					break;
				case 2:
					if(FParse::Param(Args,TEXT("FinishView")))
						FScreenshotRequest::RequestScreenshot(TEXT("Finish"),true,false);
					break;
				case 3:
				{
					Tap(B);
					Check(!E.Menu.IsIcePreview() && !P.bIceFluo && E.Menu.SelectedId()=="Bike",TEXT("cancel preview"));
					OpenFinish(); Tap(EKeys::Right); Tap(EKeys::Enter);
					Check(Saved(true),TEXT("keyboard confirm Ice Fluo"));
					auto Reset=P;
					Reset.ResetControls();
					Check(Reset.bIceFluo,TEXT("controls reset preserves finish"));
					Go("Revert"); Tap(A);
					Check(Saved(false),TEXT("restore Graphite at menu entry"));
					Go("Finish"); Tap(Right); Tap(A);
					Check(Saved(true),TEXT("pad confirm Ice Fluo"));
					{
						// Simulate a protected profile, without changing its permissions.
						TGuardValue<bool> Protected(E.bCanSave,false);
						Tap(EKeys::Left); Tap(A);
						Check(Saved(true) && E.Menu.IsIcePreview(),TEXT("refused save restores prior finish"));
					}
					Tap(EKeys::Left); Tap(A);
					Check(Saved(false),TEXT("confirm Graphite"));
					Tap(Right); Tap(A);
					Check(Saved(true) && Frozen(),TEXT("paused controls and final finish"));
					Tap(EKeys::Gamepad_DPad_Left); Tap(Start);
					Check(!E.IsOpen() && E.Menu.IsIcePreview() && Saved(true),TEXT("resume cancels preview"));
					if(!bPassed) return Finish();
					// Exercise older and malformed optional fields only in the automation profile.
					auto Legacy=P;
					Legacy.Master=.75f;
					Legacy.bIceFluo=false;
					FString Source;
					TSharedPtr<FJsonObject> Object;
					Check(Legacy.Save() && FFileHelper::LoadFileToString(Source,*Path) &&
						FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Source),Object) && Object.IsValid(),
						TEXT("read v1 automation profile"));
					if(bPassed)
					{
						auto Fallback=[&]()
						{
							FString Json;
							Disk=P;
							return FJsonSerializer::Serialize(Object.ToSharedRef(),TJsonWriterFactory<>::Create(&Json)) &&
								FFileHelper::SaveStringToFile(Json,*Path) && Disk.Load() && Disk==Legacy;
						};
						Object->RemoveField(TEXT("mt07Finish"));
						Check(Fallback(),TEXT("legacy v1 defaults finish only"));
						Object->SetStringField(TEXT("mt07Finish"),TEXT("unknown"));
						Check(Fallback(),TEXT("unknown finish preserves custom mix"));
						Object->SetBoolField(TEXT("mt07Finish"),true);
						Check(Fallback(),TEXT("wrong finish type preserves custom mix"));
					}
					Check(P.Save() && Saved(true),TEXT("restore isolated player file"));
					StartIndex=Bike->GetResetCount();
					Tap(Start); Go("Recover"); Tap(A);
					Wait=.65;
					break;
				}
				default:
					if(Bike->GetResetCount()==StartIndex && Phase<24) return;
					Check(Bike->GetResetCount()==StartIndex+1 && Saved(true),TEXT("recovery preserves finish"));
					UE_LOG(LogTemp,Display,TEXT("MT07 FinishTest selection=%d checks=%d"),P.bIceFluo,Checks);
					return Finish();
				}
				if(!bPassed) Finish();
				return;
			}
			if(FParse::Param(FCommandLine::Get(),TEXT("GraphicsSettingsTest")))
			{
				using namespace CountyGraphics;
				if(!Graphics01() || !FParse::Param(FCommandLine::Get(),TEXT("CountyTest")))
				{
					Check(false,TEXT("GraphicsSettingsTest requires Graphics01 and CountyTest"));
					return Finish();
				}
				if(E.IsTitle())
				{
					if(E.Ready()) Tap(A);
					return;
				}
				// Separate non-timed check. Let Slate lay out each page before capture.
				if (FParse::Param(FCommandLine::Get(),TEXT("GraphicsMenuViews")))
				{
					if (FScreenshotRequest::IsScreenshotRequested()) return;
					auto Page=[&](FName Id){ Go(Id); if (bPassed) Tap(A); };
					switch (Phase++)
					{
					case 0: Freeze(); Page("Graphics"); break;
					case 1: FScreenshotRequest::RequestScreenshot(TEXT("GraphicsMenu"),true,false); break;
					case 2: Page("Rendering"); break;
					case 3: FScreenshotRequest::RequestScreenshot(TEXT("RenderingMenu"),true,false); break;
					case 4: Tap(Start); Tap(EKeys::F5); break;
					case 5: FScreenshotRequest::RequestScreenshot(TEXT("GraphicsPanel"),true,false); break;
					case 6:
						if (auto Panel=PC->GetGraphicsPanel())
							Panel->OnPreviewKeyDown(FGeometry(),FKeyEvent(EKeys::Tab,FModifierKeysState(),0,false,0,0));
						else Check(false,TEXT("F5 panel visible"));
						break;
					case 7: FScreenshotRequest::RequestScreenshot(TEXT("GraphicsPanel2"),true,false); break;
					default: return Finish();
					}
					Wait=.35;
					return;
				}
				int32 SaveIndex=4;
				FParse::Value(FCommandLine::Get(),TEXT("GraphicsSavePreset="),SaveIndex);
				Check(FMath::IsWithinInclusive(SaveIndex,0,4),TEXT("preset index"));
				Check(VerifyFields(*Bike),TEXT("registry, migration and presets"));
				Check(Video::VerifyRollback(),TEXT("simulated display rejection, cancel and timeout"));
				if(!bPassed) return Finish();
				const auto Initial=Current();
				const auto Settings=E.Settings;
				auto Final=Initial;
				SetPreset(Final,SaveIndex==4 ? 2 : SaveIndex);
				if(SaveIndex==4)
				{
					Final.Sharpen=Final.Sharpen>50 ? 5 : 85;
					Final.Preset=4;
				}
				if(FParse::Param(FCommandLine::Get(),TEXT("CountyReloadGraphics")))
				{
					Check(Current()==Final && CheckState(),TEXT("cross-process graphics reload"));
					return Finish();
				}
				Check(Apply(Initial) && CheckState(),TEXT("initial profile save"));
				if(!bPassed) return Finish();
				Freeze();
				auto Page=[&](FName Id){Go(Id); if(bPassed) Tap(A);};
				Page("Graphics");
				Page("Rendering");
				Go("sharpen");
				Tap(Initial.Sharpen<100 ? Right : EKeys::Gamepad_DPad_Left);
				Check(E.Menu.GraphicsDraft()!=Initial && Current()==Initial,TEXT("draft isolation"));
				Tap(B); Page("Discard");
				Check(E.Menu.GraphicsDraft()==Initial && CheckState(),TEXT("discard"));
				if(!bPassed) return Finish();
				for(int32 Index : {0,1,2,3,2})
				{
					Page("Rendering"); Go("preset");
					for(int32 N=0;N<4 && E.Menu.GraphicsDraft().Preset!=Index;++N)
						Tap(E.Menu.GraphicsDraft().Preset<Index ? Right : EKeys::Gamepad_DPad_Left);
					Tap(B); Page("Apply");
					auto Expected=Initial;
					SetPreset(Expected,Index);
					Check(Current()==Expected && CheckState() && Frozen(),TEXT("pause preset apply and readback"));
					if(!bPassed) return Finish();
				}
				Tap(Start);
				Check(VerifyF5(*PC),TEXT("cross-panel edits and cancel"));
				Check(E.Settings==Settings,TEXT("graphics preserves audio and controls"));
				Check(Apply(Final) && Current()==Final && CheckState(),TEXT("final graphics save"));
				return Finish();
			}
			if(FParse::Param(FCommandLine::Get(),TEXT("PolishTest")))
			{
				if(!Phase)
				{
					if(!Cockpit.Tick(*PC,*Bike,Dt)) return;
					Check(Cockpit.bPassed,TEXT("cockpit"));
					Phase=1;
					Wait=.35;
					return;
				}
				auto Page=[&](FName Id){Go(Id); if(bPassed) Tap(A);};
				Wait=.18;
				switch(Phase++)
				{
				case 1: Check(VerifyPolishSettings(*PC,*Bike),TEXT("settings")); break;
				case 2:
					Freeze();
					Check(E.Menu.Ids()==TArray<FName>{"Resume","Recover","Home","Bike","Controls","Graphics","Audio","Title","Exit"},TEXT("pause order"));
					break;
				case 3: Shot(TEXT("PolishPause")); break;
				case 4: Page("Controls"); break;
				case 5: Shot(TEXT("PolishControls")); break;
				case 6: Page("Layout"); break;
				case 7: Shot(TEXT("PolishLayout")); break;
				case 8:
					Tap(A); Tap(Start);
					Check(!E.Menu.IsBinding() && E.Menu.SelectedId()=="ShiftUp" && Frozen(),TEXT("Start cancels capture"));
					Go("Keyboard"); break;
				case 9: Shot(TEXT("PolishKeyboard")); break;
				case 10:
					Check(E.Menu.FirstVisible()>0,TEXT("keyboard scrolled into view"));
					Tap(B); Go("Restore"); Go("Icons"); Page("Icons"); break;
				case 11: Shot(TEXT("PolishIcons")); break;
				case 12:
					Tap(B);
					Check(E.Menu.SelectedId()=="Icons" && E.Menu.FirstVisible()==1,TEXT("parent scroll retained"));
					Tap(B); Page("Bike"); Page("Drive"); Tap(Up); break;
				case 13: Shot(TEXT("PolishDrive")); break;
				case 14: Tap(B); Page("Clutch"); break;
				case 15: Shot(TEXT("PolishClutch")); break;
				case 16: Tap(B); Page("Helmet"); break;
				case 17: Shot(TEXT("PolishHelmet")); break;
				case 18:
					Tap(B); Page("Presets"); Page("Notes"); Tap(Start);
					Check(E.Menu.IsEditing() && Frozen(),TEXT("Start cannot escape notes"));
					break;
				case 19: Shot(TEXT("PolishNotes")); break;
				case 20: Tap(B); Tap(B); Tap(B); Page("Graphics"); Page("Rendering"); break;
				case 21: Shot(TEXT("PolishRendering")); break;
				case 22: Tap(B); Page("LowBeam"); Tap(Right); Tap(Start); break;
				case 23:
					Tap(Start);
					Check(E.Menu.IsConfirming() && Frozen(),TEXT("Start cannot confirm"));
					Shot(TEXT("PolishPending")); break;
				case 24: Tap(B); Tap(B); Page("Discard"); Tap(B); Page("Audio"); Page("EnvironmentMix"); Tap(A); break;
				case 25: Shot(TEXT("PolishEnvironment")); break;
				case 26: Tap(B); if(FAudioV2Settings::IsRequested()) Page("EngineMix"); break;
				case 27: Shot(TEXT("PolishEngine")); break;
				case 28: Check(Frozen(),TEXT("settings freeze")); Tap(Start); Tap(Back); Wait=.7; break;
				case 29: Shot(TEXT("PolishMap")); break;
				case 30:
					Tap(B); Check(!E.IsOpen(),TEXT("map closes"));
					Freeze(); Page("Graphics"); Page("LightAir"); Go("sun"); Press(Right); Wait=.65;
					break;
				case 31:
					Release(Right);
					Check(E.Menu.GraphicsDraft().Sun>=CountyGraphics::Current().Sun+10 && Frozen(),TEXT("held slider repeat"));
					Tap(B); Page("Discard"); Page("Benchmark"); Wait=.5;
					break;
				case 32:
					Check(E.Menu.SelectedId()=="Benchmark" && Frozen() && CountyGraphics::Current()==CountyGraphics::Defaults(),TEXT("advisory benchmark"));
					Page("Discard"); Tap(Start); Finish(); return;
				}
				if(!bPassed) Finish();
				return;
			}
			const bool Reload=FParse::Param(FCommandLine::Get(),TEXT("ExperienceReload"));
			Wait=.15;
			switch (Phase)
			{
			case 0:
				Check(E.IsTitle() && !E.Ready(),TEXT("startup"));
				Press(A);
				if (!Reload) Shot(TEXT("Ride21Loading"));
				Wait=1.15;
				break;
			case 1:
				Check(E.Ready() && E.IsTitle() && !Ride.Clock.Total.Executed,TEXT("initial clock"));
				Press(A); Send(A,IE_Repeat,1); Release(A);
				for (FKey Axis:{RT,EKeys::Gamepad_LeftTriggerAxis,EKeys::Gamepad_LeftX,EKeys::Gamepad_LeftY,
					EKeys::Gamepad_RightX,EKeys::Gamepad_RightY,EKeys::MouseX,EKeys::MouseY})
					for (float V:{.04f,1.f,0.f}) Send(Axis,IE_Axis,V);
				for (FKey K:{L3,EKeys::Gamepad_RightThumbstick,EKeys::MouseScrollUp,EKeys::MouseScrollDown,
					EKeys::Gamepad_LeftTrigger,EKeys::Gamepad_RightTrigger}) Tap(K);
				Check(E.IsTitle() && !PC->bHighBeam && !PC->bRearLook,TEXT("ignore held, sticks, clicks and triggers"));
				if (!Reload) Shot(TEXT("Ride21Title"));
				break;
			case 2:
				if (Reload)
				{
					if (FAudioV2Settings::IsRequested() && StartIndex==0)
					{
						FAudioV2Settings Expected;
						Expected.Exhaust=FAudioV2Settings::Get().Exhaust;
						Check(FMath::IsNearlyEqual(Expected.Exhaust,1.05f,1.e-6f),TEXT("cross-process exhaust step"));
						Check(FAudioV2Settings::Get()==Expected,TEXT("cross-process preview mix"));
						UE_LOG(LogTemp,Display,TEXT("ExperienceTest reload V2 exhaust=%.2f"),FAudioV2Settings::Get().Exhaust);
					}
					Check(FMath::IsNearlyEqual(E.Settings.Steering,1.05f) && FMath::IsNearlyEqual(E.Settings.Master,.95f),TEXT("cross-process controls and audio"));
					Check(FMath::IsNearlyEqual(E.Settings.Music,.25f) && FMath::IsNearlyEqual(E.Settings.Environment,.55f),TEXT("cross-process music and environment"));
					auto ExpectedMix=FlintMix::Defaults();
					ExpectedMix[static_cast<int32>(FlintMix::ELayer::Wind)]=.95f;
					Check(E.Settings.EnvironmentMix==ExpectedMix,TEXT("cross-process individual environment gains"));
					const FKey Starts[]={EKeys::LeftMouseButton,A,B,X,EKeys::Gamepad_FaceButton_Top,Start,Back,
						LB,EKeys::Gamepad_RightShoulder,Up,Down,EKeys::Gamepad_DPad_Left,Right,EKeys::Enter,EKeys::SpaceBar};
					if (!E.Ready()) { Wait=0.; return; }
					const int32 Resets=Bike->GetResetCount();
					Tap(Starts[StartIndex++]);
					Check(!E.IsOpen() && !PC->TurnSignal && !PC->Events.Pending() && !PC->bHighBeam &&
						Bike->GetResetCount()==Resets && !Bike->IsInspecting() && !S.Gear && !S.bRunning,TEXT("intentional title press consumed"));
					if (!bPassed) return Finish();
					if (StartIndex<UE_ARRAY_COUNT(Starts))
					{
						Phase=26;
						return;
					}
					UE_LOG(LogTemp,Display,TEXT("ExperienceTest reload steering=%.2f master=%.2f"),E.Settings.Steering,E.Settings.Master);
					return Finish();
				}
				Tap(X);
				Wait=.68;
				break;
			case 3:
				Check(!E.IsOpen() && !S.Gear && !S.Rpm && !C.RearBrake && !Bike->IsInspecting() && !PC->bHighBeam &&
					!Ride.GetSpeedKmh() && !PC->Events.Pending(),TEXT("consumed X / neutral off"));
				Shot(TEXT("Ride21Ride"));
				break;
			case 4:
				Wait=0.;
				if (!Menu.Tick(*PC,*Bike,Dt)) return;
				Check(Menu.bPassed,TEXT("menus"));
				break;
			case 5:
				Wait=0.;
				if (!Lamps.Tick(*PC,*Bike,Dt)) return;
				Check(Lamps.bPassed,TEXT("lamps"));
				break;
			case 6:
				Chord(X);
				Wait=.6;
				break;
			case 7:
				Check(S.bRunning && !E.IsOpen() && !Bike->IsInspecting(),TEXT("Back + X"));
				Press(LB); Press(Up);
				Wait=.4;
				break;
			case 8:
				Check(C.Clutch>.99f && C.RiderShift>.9f,TEXT("LB and weight"));
				Release(Up); Press(Down); Tap(B);
				Wait=0.;
				break;
			case 9:
				if (!S.ShiftSteps && PC->Events.Pending()) { Wait=0.; return; }
				Check(S.Gear==1 && S.ShiftSteps>0 && C.Clutch>.99f,TEXT("in shift"));
				Freeze();
				Wait=.36;
				break;
			case 10:
				Check(Frozen(),TEXT("shift frozen"));
				Release(LB); Release(Down);
				Tap(Start);
				break;
			case 11:
				Check(S.Gear==1 && !S.ShiftSteps && S.bNeedClutch && C.Throttle==0,TEXT("reacquire clutch"));
				Press(LB); Press(Down);
				Wait=.32;
				break;
			case 12:
				UE_LOG(LogTemp,Display,TEXT("Ride21 launch valid=%d clutch=%.3f shift=%.3f gate=%d running=%d"),C.bValid,C.Clutch,C.RiderShift,PC->IsAwaitingNeutral(),S.bRunning);
				Check(C.Clutch>.99f && C.RiderShift<-.9f,TEXT("pull + back"));
				Release(Down); Release(LB);
				Send(RT,IE_Axis,.32f);
				Wait=1.65;
				break;
			case 13:
				UE_LOG(LogTemp,Display,TEXT("ExperienceTest moving kmh=%.3f throttle=%.3f rpm=%.1f gear=%d"),Ride.GetSpeedKmh(),C.Throttle,S.Rpm,S.Gear);
				Check(Ride.GetSpeedKmh()>1 && C.Throttle>.1f && S.bRunning,TEXT("rolling under power"));
				Freeze();
				Wait=.4;
				break;
			case 14:
				Check(Frozen(),TEXT("moving pause"));
				Tap(Start);
				break;
			case 15:
				Check(!C.Throttle && PC->IsAwaitingNeutral(),TEXT("RT release gate"));
				Send(RT,IE_Axis,0);
				Press(Back);
				Check(!E.IsOpen(),TEXT("Back press"));
				Release(Back);
				Check(E.Screen==FPlayerExperience::EScreen::Map,TEXT("Back release"));
				Tap(Back); Tap(Start);
				Chord(B);
				break;
			case 16:
				Check(E.IsOpen() && S.bKilled && !S.bRunning && S.Gear==1 && PC->Events.Delivered[1]==1,TEXT("paused kill without shift"));
				Tap(Start); PC->HandlePadLoss();
				Check(E.Lost() && E.IsOpen(),TEXT("disconnect"));
				Send(RT,IE_Axis,.8f);
				Shot(TEXT("Ride21Disconnected"));
				break;
			case 17:
				Tap(EKeys::Escape);
				break;
			case 18:
				Check(!E.IsOpen() && !C.Throttle && PC->Events.NeedsArm(),TEXT("keyboard fallback, reconnect gate"));
				Send(RT,IE_Axis,0);
				break;
			case 19:
				Chord(X);
				break;
			case 20:
				Check(!PC->Events.NeedsArm() && !S.bRunning,TEXT("rearm only"));
				Tap(L3); Tap(Start); Go("Title"); Tap(A); Tap(Right); Tap(A);
				Check(E.IsTitle(),TEXT("title confirmed"));
				Wait=1.;
				break;
			case 21:
				Tap(EKeys::Enter);
				break;
			case 22:
				Check(!E.IsOpen() && !PC->bHighBeam && !S.Gear && !S.bRunning && !Ride.GetSpeedKmh(),TEXT("second session"));
				Tap(EKeys::F2);
				Check(PC->IsTuningOpen() && !E.IsOpen(),TEXT("F2 separate"));
				PanelKey(EKeys::K,true); PanelKey(EKeys::K,false);
				break;
			case 23:
				Check(S.bKilled && PC->Events.Delivered[3]==2,TEXT("F2 Slate kill"));
				PC->CloseTuning();
				Tap(EKeys::F5);
				Check(PC->IsGraphicsOpen() && !E.IsOpen(),TEXT("F5 separate"));
				PanelKey(Back,true); PanelKey(B,true); PanelKey(B,false); PanelKey(Back,false);
				break;
			case 24:
				Check(S.bKilled && PC->Events.Delivered[3]==3,TEXT("F5 Slate kill"));
				if (PC->IsGraphicsOpen()) PC->ToggleGraphics();
				break;
			case 25:
				Tap(Start); Go("Exit"); Tap(A); Tap(Right); Tap(A);
				Check(IsEngineExitRequested(),TEXT("confirmed exit"));
				return Finish();
			case 26:
				Check(!E.IsOpen() && !C.Throttle && !C.RearBrake && !C.FrontBrake && !C.Clutch &&
					!C.RiderShift && !Bike->GetResetCount(),TEXT("no first-frame commands"));
				Tap(Start); Go("Title"); Tap(A); Tap(Right); Tap(A);
				Check(E.IsTitle(),TEXT("new title cycle"));
				Phase=2;
				return;
			}
			++Phase;
		}
	};
}

void StartExperienceVerification(APracticeGameMode* Mode)
{
	auto Test=MakeShared<ExperienceVerification::FRun>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,Test](UWorld* World,ELevelTick,float Dt)
	{
		if (World==Mode->GetWorld()) Test->Tick(*World,Dt);
	});
}
#endif
