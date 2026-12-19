#include "RideMenu.h"

#include "AudioV2Settings.h"
#include "CanvasItem.h"
#include "CountyGraphics.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "FlintMixMenu.h"
#include "GameFramework/HUD.h"
#include "MotorcyclePawn.h"
#include "PlayerExperience.h"
#include "RiderController.h"
#include "RideTuning.h"
#include "Styling/CoreStyle.h"

namespace RideMenuUI
{
	static constexpr const TCHAR* Main[]={
		TEXT("Resume Ride"), TEXT("Map"), TEXT("Recover Motorcycle"), TEXT("Return to Start"),
		TEXT("Motorcycle Settings"), TEXT("Controls"), TEXT("Display & Graphics"), TEXT("Audio"),
		TEXT("Quit to Title"), TEXT("Exit Game")
	};
	static constexpr const TCHAR* Action[]={
		TEXT("Shift up"), TEXT("Shift down"), TEXT("Rear brake"), TEXT("Clutch"),
		TEXT("Cycle camera"), TEXT("Recover motorcycle"), TEXT("Toggle high beam"), TEXT("Look back (hold)")
	};
	const TCHAR* Button(FKey K)
	{
		if(K==EKeys::Gamepad_LeftShoulder) return TEXT("LB");
		if(K==EKeys::Gamepad_RightShoulder) return TEXT("RB");
		if(K==EKeys::Gamepad_LeftThumbstick) return TEXT("L3");
		if(K==EKeys::Gamepad_RightThumbstick) return TEXT("R3");
		if(K==EKeys::Gamepad_FaceButton_Bottom) return TEXT("A");
		if(K==EKeys::Gamepad_FaceButton_Right) return TEXT("B");
		if(K==EKeys::Gamepad_FaceButton_Left) return TEXT("X");
		if(K==EKeys::Gamepad_FaceButton_Top) return TEXT("Y");
		return TEXT("-");
	}

	struct FBikeOption { const TCHAR* Key; const TCHAR* Label; };
	static constexpr FBikeOption BikeOptions[]={
		{TEXT("BalanceAssist"),TEXT("Balance assist")},
		{TEXT("IntentPerSecond"),TEXT("Steering response")},
		{TEXT("LeanDeg"),TEXT("Target lean")},
		{TEXT("BrakeApplySeconds"),TEXT("Button brake ramp")},
		{TEXT("ClutchReleaseSeconds"),TEXT("Keyboard clutch release")},
		{TEXT("HorizontalFovDeg"),TEXT("Helmet field of view")},
		{TEXT("CameraRollPercent"),TEXT("Follow lean")}
	};
	static const FTuningField* Field(const TSharedPtr<FRideTuning>& T,int32 I)
	{
		if(!T) return nullptr;
		return T->Fields().FindByPredicate([I](const FTuningField& F){ return F.Key==BikeOptions[I].Key; });
	}

	struct FLevel
	{
		const TCHAR* Label;
		float FPlayerPreferences::* Member;
		float Min,Max,Step;
		const TCHAR* Unit;
	};
	static constexpr FLevel Controls[]={
		{TEXT("Steering sensitivity"),&FPlayerPreferences::Steering,.3f,1.5f,.05f,TEXT("x")},
		{TEXT("Steering curve"),&FPlayerPreferences::Curve,.5f,3.f,.1f,TEXT("x")},
		{TEXT("Steering dead zone"),&FPlayerPreferences::StickDead,.05f,.4f,.01f,TEXT("%")},
		{TEXT("Look dead zone"),&FPlayerPreferences::LookDead,.05f,.4f,.01f,TEXT("%")},
		{TEXT("Look sensitivity"),&FPlayerPreferences::Look,.25f,2.f,.05f,TEXT("x")},
		{TEXT("Invert vertical look"),nullptr,0,1,1,TEXT("")},
		{TEXT("Clutch release time"),&FPlayerPreferences::Clutch,.08f,4.f,.05f,TEXT(" s")},
		{TEXT("Vibration"),&FPlayerPreferences::Vibration,0,1,.05f,TEXT("%")}
	};
	static constexpr const TCHAR* ControlHelp[]={
		TEXT("Adjust how strongly the left stick steers the motorcycle."),
		TEXT("Above 1.0, small stick movements give finer steering control."),
		TEXT("Increase if the motorcycle turns while the left stick rests."),
		TEXT("Increase if the camera drifts while the right stick rests."),
		TEXT("Set how quickly the view moves when you use the right stick."),
		TEXT("When enabled, pushing the stick up looks down."),
		TEXT("Set how long it takes to release the clutch on the gamepad."),
		TEXT("Engine, shifts and wheel slip on supported gamepads. Set to zero for off."),
		TEXT("Reassign face buttons, bumpers and stick clicks."),
		TEXT("Restore gamepad response and button assignments. Audio is unchanged.")
	};
	static constexpr FLevel Mix[]={
		{TEXT("Master volume"),&FPlayerPreferences::Master,0,1,.05f,TEXT("%")},
		{TEXT("Engine"),&FPlayerPreferences::Motor,0,1,.05f,TEXT("%")},
		{TEXT("Menu sounds"),&FPlayerPreferences::Interface,0,1,.05f,TEXT("%")},
		{TEXT("Music"),&FPlayerPreferences::Music,0,1,.05f,TEXT("%")},
		{TEXT("Environment"),&FPlayerPreferences::Environment,0,1,.05f,TEXT("%")}
	};
	static constexpr const TCHAR* MixHelp[]={
		TEXT("Adjust all sound levels together."), TEXT("Set the motorcycle engine volume."),
		TEXT("Control navigation and selection sounds."),
		TEXT("Set music volume on the title screen, pause menu and map."),
		TEXT("Set the volume of the surroundings and road sounds.")
	};
	static_assert(UE_ARRAY_COUNT(Mix)==UE_ARRAY_COUNT(MixHelp));
	int32 EnvironmentMixRow() { return int32(UE_ARRAY_COUNT(Mix)); }
	int32 EngineMixRow() { return EnvironmentMixRow()+1; }
	using FGraphics=CountyGraphics::FSettings;
	struct FDisplay
	{
		const TCHAR* Label;
		int32 FGraphics::* Member;
		int32 Min,Max,Step;
		const TCHAR* Help;
	};
	static constexpr FDisplay Display[]={
		{TEXT("Lighting"),&FGraphics::Light,0,1,1,TEXT("Change the light without leaving your ride.")},
		{TEXT("Quality preset"),&FGraphics::Preset,0,3,1,TEXT("Balance detail against frame rate.")},
		{TEXT("Anti-aliasing"),&FGraphics::AA,0,1,1,TEXT("TSR can improve detail below native resolution.")},
		{TEXT("Render scale"),&FGraphics::Scale,67,120,5,TEXT("100% renders the world at native resolution.")},
		{TEXT("Grass distance"),&FGraphics::Grass,0,3,1,TEXT("Set how far the grass stays visible.")},
		{TEXT("Tree distance"),&FGraphics::Trees,0,3,1,TEXT("Set the draw distance for foliage.")},
		{TEXT("Shadows"),&FGraphics::Shadows,0,3,1,TEXT("Choose how much shadow detail to draw.")},
		{TEXT("Mirror refresh"),&FGraphics::Mirrors,0,3,1,TEXT("Higher rates make rear views smoother.")},
		{TEXT("Exposure"),&FGraphics::Exposure,-10,10,1,TEXT("Adjust brightness in tenths of a stop.")},
		{TEXT("Sun intensity"),&FGraphics::Sun,50,150,5,TEXT("Change the strength of direct sunlight.")}
	};
	static bool Supported(int32 I)
	{
		return (I!=2 || CountyGraphics::SupportsTSR()) && (I!=7 || CountyGraphics::HasMirrors());
	}
	static FString Quality(const FGraphics& G,int32 I)
	{
		static constexpr const TCHAR* Presets[]={TEXT("Performance"),TEXT("High"),TEXT("Ultra"),TEXT("Cinematic"),TEXT("Custom")};
		static constexpr const TCHAR* Rates[]={TEXT("10 Hz"),TEXT("15 Hz"),TEXT("20 Hz"),TEXT("30 Hz")};
		switch(I)
		{
		case 0: return G.Light ? TEXT("Golden Hour") : TEXT("Daylight");
		case 2: return G.AA ? TEXT("TSR") : TEXT("TAA");
		case 3: return FString::FromInt(G.Scale)+TEXT("%");
		case 7: return CountyGraphics::HasMirrors() ? Rates[G.Mirrors] : TEXT("Off");
		case 8: return FString::Printf(TEXT("%+.1f EV"),G.Exposure*.1);
		case 9: return FString::FromInt(G.Sun)+TEXT("%");
		default: return Presets[G.*Display[I].Member];
		}
	}
	static constexpr float RowStart=199.f,RowHeight=53.f;
	static constexpr float PreviewLeft=344.f,PreviewWidth=86.f;
	static_assert(FlintMixMenu::ResetRow+1<=10, "Environment mix must fit the pause menu.");
	static constexpr int32 BackHit=-2;
}

void FRideMenu::Reset()
{
	*this=FRideMenu{};
}

int32 FRideMenu::PreviewRow() const
{
	return bPreview && Page==EPage::EnvironmentMix && Prompt==EPrompt::None && CanAdjust(Selected)
		? Selected : INDEX_NONE;
}

int32 FRideMenu::Count() const
{
	using namespace RideMenuUI;
	switch(Page)
	{
	case EPage::Main: return UE_ARRAY_COUNT(Main);
	case EPage::Bike: return UE_ARRAY_COUNT(BikeOptions);
	case EPage::Controls: return UE_ARRAY_COUNT(Controls)+2;
	case EPage::Graphics: return UE_ARRAY_COUNT(Display);
	case EPage::Audio:
		return EngineMixRow()+(FAudioV2Settings::IsRequested() ? 1 : 0);
	case EPage::EnvironmentMix:
		return FlintMixMenu::ResetRow+1;
	case EPage::EngineMix:
		return AudioV2Menu::ResetRow+1;
	case EPage::Layout: return UE_ARRAY_COUNT(Action);
	}
	return 0;
}

bool FRideMenu::CanAdjust(int32 Row) const
{
	using namespace RideMenuUI;
	if(Page==EPage::Audio) return Row<EnvironmentMixRow();
	if(Page==EPage::EnvironmentMix) return Row>=0 && Row<FlintMixMenu::ResetRow;
	if(Page==EPage::Controls) return Row<int32(UE_ARRAY_COUNT(Controls));
	if(Page==EPage::EngineMix) return Row<Count()-1;
	return Page==EPage::Bike || Page==EPage::Graphics;
}

void FRideMenu::Adjust(ARiderController& PC,int32 Direction)
{
	using namespace RideMenuUI;
	if(!CanAdjust(Selected)) return;
	auto& P=PC.Experience->Settings;
	if(Page==EPage::Bike)
	{
		const auto T=PC.GetTuning();
		if(const auto* F=Field(T,Selected))
		{
			const float Value=F->ToDisplay(T->Get(F->Key));
			T->SetDisplay(*F,Value+F->DisplayStep*Direction);
			if(!T->SaveSession()) Error=TEXT("Could not save the ride setup.");
		}
	}
	else if(Page==EPage::Graphics && Supported(Selected))
	{
		auto G=CountyGraphics::Current();
		const auto& D=Display[Selected];
		int32& Target=G.*D.Member;
		if(Selected==1)
			CountyGraphics::SetPreset(G,Target==4 && Direction>0 ? 0 : Target+Direction);
		else
		{
			Target=D.Max==1 ? 1-Target : FMath::Clamp(Target+Direction*D.Step,D.Min,D.Max);
			if(Selected>=2 && Selected<=7 && G!=CountyGraphics::Current()) G.Preset=4;
		}
		if(G!=CountyGraphics::Current() && !CountyGraphics::Apply(G)) Error=TEXT("Could not save these graphics settings.");
	}
	else if(Page==EPage::EnvironmentMix)
	{
		float& V=P.EnvironmentMix[Selected];
		V=float(FMath::Clamp(FMath::RoundToInt(V*20.f)+Direction,0,40)/20.0);
	}
	else if(Page==EPage::EngineMix)
	{
		auto Next=FAudioV2Settings::Get();
		if(!Selected) Next.bEnabled=!Next.bEnabled;
		else
		{
			float& V=Next.*AudioV2Menu::Channels[Selected-1].Member;
			// Round once to float after scaling the integer step. Optimized
			// Win64 builds can replace /20.f with a rounded float reciprocal.
			V=float(FMath::Clamp(FMath::RoundToInt(V*20.f)+Direction,0,40)/20.0);
		}
		if(!Next.Save()) Error=TEXT("Could not save the engine mix. Previous values retained.");
	}
	else if(Page==EPage::Audio || Page==EPage::Controls)
	{
		const auto& L=Page==EPage::Audio ? Mix[Selected] : Controls[Selected];
		if(!L.Member) P.bInvert=!P.bInvert;
		else if(Page==EPage::Audio)
			P.*L.Member=float(FMath::Clamp(FMath::RoundToInt(P.*L.Member*20.f)+Direction,0,20)/20.0);
		else P.*L.Member=FMath::Clamp(P.*L.Member+L.Step*Direction,L.Min,L.Max);
	}
}

ERideChoice FRideMenu::Select(ARiderController& PC)
{
	auto& P=PC.Experience->Settings;
	if(Prompt!=EPrompt::None)
	{
		const auto Previous=Prompt;
		Prompt=EPrompt::None;
		if(!bConfirm) return ERideChoice::None;
		bConfirm=false;
		switch(Previous)
		{
		case EPrompt::Home: return ERideChoice::Home;
		case EPrompt::Title: return ERideChoice::Title;
		case EPrompt::Exit: return ERideChoice::Exit;
		case EPrompt::Restore: P.ResetControls(); break;
		case EPrompt::RestoreEnvironment: P.EnvironmentMix=FlintMix::Defaults(); break;
		case EPrompt::RestoreMix:
			if(!FAudioV2Settings{}.Save()) Error=TEXT("Could not restore the engine mix.");
			break;
		case EPrompt::Swap:
			if(P.Buttons.IsValidIndex(SwapIndex)) P.Buttons.Swap(Selected,SwapIndex);
			break;
		default: break;
		}
	}
	else if(Page==EPage::Main)
	{
		switch(Selected)
		{
		case 0: return ERideChoice::Resume;
		case 1: return ERideChoice::Map;
		case 2: return ERideChoice::Recover;
		case 3: Prompt=EPrompt::Home; break;
		case 4: Page=EPage::Bike; break;
		case 5: Page=EPage::Controls; break;
		case 6: Page=EPage::Graphics; break;
		case 7: Page=EPage::Audio; break;
		case 8: Prompt=EPrompt::Title; break;
		case 9: Prompt=EPrompt::Exit; break;
		}
		if(Page!=EPage::Main) Selected=0;
	}
	else if(Page==EPage::Controls && Selected==8)
	{
		Page=EPage::Layout;
		Selected=0;
	}
	else if(Page==EPage::Controls && Selected==9) Prompt=EPrompt::Restore;
	else if(Page==EPage::Audio && Selected==RideMenuUI::EnvironmentMixRow())
	{
		Page=EPage::EnvironmentMix;
		Selected=0;
	}
	else if(Page==EPage::EnvironmentMix)
	{
		if(CanAdjust(Selected)) bPreview=!bPreview;
		else
		{
			StopPreview();
			Prompt=EPrompt::RestoreEnvironment;
			bConfirm=false;
		}
	}
	else if(Page==EPage::Audio && Selected==RideMenuUI::EngineMixRow() && FAudioV2Settings::IsRequested())
	{
		Page=EPage::EngineMix;
		Selected=0;
	}
	else if(Page==EPage::EngineMix && Selected==AudioV2Menu::ResetRow) Prompt=EPrompt::RestoreMix;
	else if(Page==EPage::Layout) bBinding=true;
	else Adjust(PC,1);
	return ERideChoice::None;
}

int32 FRideMenu::Hit(FVector2D Mouse) const
{
	using namespace RideMenuUI;
	const float X=(Mouse.X-Left)/Scale,Y=(Mouse.Y-Top)/Scale;
	if(Prompt!=EPrompt::None)
	{
		if(Y>=488 && Y<=550)
		{
			if(X>=498 && X<=790) return 0;
			if(X>=810 && X<=1102) return 1;
		}
		return INDEX_NONE;
	}
	if(Y>=770 && Y<=833 && X>=98 && X<=288) return BackHit;
	if(X<94 || X>662 || Y<RowStart || Y>=RowStart+10*RowHeight) return INDEX_NONE;
	return FMath::FloorToInt((Y-RowStart)/RowHeight);
}

ERideChoice FRideMenu::Key(ARiderController& PC,FKey K)
{
	using namespace RideMenuUI;
	Error.Reset();
	Changed=FPlatformTime::Seconds();
	if(K==EKeys::LeftMouseButton)
	{
		float X=0,Y=0;
		if(!PC.GetMousePosition(X,Y)) return ERideChoice::None;
		LastMouse=FVector2D(X,Y);
		const int32 I=Hit(LastMouse);
		if(I==BackHit) K=EKeys::Escape;
		else if(!bBinding && I>=0 && I<Count())
		{
			K=EKeys::Enter;
			if(Prompt!=EPrompt::None) bConfirm=I==1;
			else
			{
				if(Selected!=I) StopPreview();
				Selected=I;
				const float LocalX=(X-Left)/Scale;
				if(CanAdjust(I))
				{
					// Enter toggles a preview here. The arrows still adjust its level.
					if(Page==EPage::EnvironmentMix)
					{
						if(LocalX<PreviewLeft || LocalX>PreviewLeft+PreviewWidth)
							K=LocalX<540 ? EKeys::Left : EKeys::Right;
					}
					else if(LocalX<540) K=EKeys::Left;
				}
			}
		}
		else return ERideChoice::None;
	}
	if(bBinding)
	{
		if(K==EKeys::Escape || K==EKeys::Gamepad_Special_Right) bBinding=false;
		else
		{
			SwapIndex=PC.Experience->Settings.Buttons.IndexOfByKey(K);
			if(SwapIndex!=INDEX_NONE)
			{
				bBinding=false;
				if(Selected!=SwapIndex) Prompt=EPrompt::Swap;
			}
			else Error=TEXT("Choose A, B, X, Y, LB, RB, L3 or R3.");
		}
		return ERideChoice::None;
	}
	if(K==EKeys::Escape)
	{
		StopPreview();
		if(Prompt!=EPrompt::None) { Prompt=EPrompt::None; bConfirm=false; }
		else if(Page==EPage::Main) return ERideChoice::Resume;
		else if(Page==EPage::Layout) { Page=EPage::Controls; Selected=8; }
		else if(Page==EPage::EnvironmentMix) { Page=EPage::Audio; Selected=RideMenuUI::EnvironmentMixRow(); }
		else if(Page==EPage::EngineMix) { Page=EPage::Audio; Selected=RideMenuUI::EngineMixRow(); }
		else
		{
			Selected=Page==EPage::Bike ? 4 : Page==EPage::Controls ? 5 : Page==EPage::Graphics ? 6 : 7;
			Page=EPage::Main;
		}
	}
	else if(K==EKeys::Enter) return Select(PC);
	else
	{
		const bool bUp=K==EKeys::Up || K==EKeys::MouseScrollUp;
		const bool bDown=K==EKeys::Down || K==EKeys::MouseScrollDown;
		if(Prompt!=EPrompt::None)
		{
			if(bDown || K==EKeys::Right) bConfirm=true;
			if(bUp || K==EKeys::Left) bConfirm=false;
		}
		else if(bUp || bDown)
		{
			StopPreview();
			Selected=(Selected+Count()+(bUp ? -1 : 1))%Count();
		}
		else if(K==EKeys::Left || K==EKeys::Right) Adjust(PC,K==EKeys::Left ? -1 : 1);
	}
	return ERideChoice::None;
}

void FRideMenu::Draw(ARiderController& PC,AHUD& HUD,UCanvas& Canvas,bool bPad,bool bLost)
{
	using namespace RideMenuUI;
	const float W=Canvas.SizeX,H=Canvas.SizeY;
	if(W<=0 || H<=0) return;
	Scale=FMath::Min(W/1600.f,H/900.f);
	Left=(W-1600.f*Scale)*.5f;
	Top=(H-900.f*Scale)*.5f;
	const double Now=FPlatformTime::Seconds();
	float X=0,Y=0;
	if(PC.GetMousePosition(X,Y))
	{
		const FVector2D Mouse(X,Y);
		if(!bPad && !bBinding && !bLost && LastMouse.X>=0 && Mouse!=LastMouse)
		{
			const int32 I=Hit(Mouse);
			if(I>=0 && I<Count())
			{
				if(Prompt!=EPrompt::None) bConfirm=I==1;
				else if(Selected!=I) { StopPreview(); Selected=I; Changed=Now; Error.Reset(); }
			}
		}
		LastMouse=Mouse;
	}

	const auto& P=PC.Experience->Settings;
	const auto T=PC.GetTuning();
	const auto G=CountyGraphics::Current();
	const FLinearColor Navy(.008f,.025f,.04f),Panel(.007f,.021f,.034f,.94f),Mint(.12f,.9f,.72f),
		Ice(.94f,.99f,1),Dim(.52f,.67f,.73f),Amber(1,.58f,.14f),Rule(.31f,.51f,.56f,.32f);
	auto Box=[&](float A,float B,float Width,float Height,FLinearColor Ink)
	{
		HUD.DrawRect(Ink,Left+A*Scale,Top+B*Scale,Width*Scale,Height*Scale);
	};
	auto Line=[&](float A,float B,float C,float D,FLinearColor Ink,float Thick=2)
	{
		HUD.DrawLine(Left+A*Scale,Top+B*Scale,Left+C*Scale,Top+D*Scale,Ink,Thick*Scale);
	};
	auto Text=[&](const FString& S,float A,float B,float Pt,FLinearColor Ink,bool bBold=false,bool bCenter=false)
	{
		const auto Font=FCoreStyle::GetDefaultFontStyle(bBold ? TEXT("Bold") : TEXT("Regular"),
			FMath::Max(6,FMath::RoundToInt(Pt*Scale)));
		FCanvasTextItem Item(FVector2D(Left+A*Scale,Top+B*Scale),FText::FromString(S),Font,Ink);
		Item.Font=GEngine->GetMediumFont(); // Canvas also requires a runtime UFont for Slate glyphs.
		Item.bCentreX=bCenter;
		Item.bCentreY=true;
		Canvas.DrawItem(Item);
	};
	auto Chip=[&](const FString& Caption,float A,float B,float Width)
	{
		Box(A,B-15,Width,30,FLinearColor(.05f,.15f,.18f));
		Text(Caption,A+Width/2,B,12,Mint,true,true);
	};
	HUD.DrawRect(FLinearColor(.002f,.006f,.012f,.34f),0,0,W,H);
	Box(70,48,616,804,Panel);
	Box(70,48,105,4,Mint);
	// County ridge mark.
	Line(112,101,129,82,Mint,3);
	Line(129,82,148,101,Mint,3);
	Line(141,93,151,83,Mint,3);
	Line(151,83,167,101,Mint,3);
	Box(141,78,5,5,Amber);
	Text(TEXT("FLINT COUNTY     /     MT-07"),186,94,13,Mint,true);
	static constexpr const TCHAR* Headers[]={TEXT("Ride paused"),TEXT("Motorcycle settings"),TEXT("Controls"),
		TEXT("Display & graphics"),TEXT("Audio"),TEXT("Button layout"),TEXT("Engine mix"),TEXT("Environment mix")};
	Text(Headers[static_cast<int32>(Page)],109,148,31,Ice,true);
	Box(104,185,548,1,Rule);
	const float Pulse=1.f-FMath::Clamp(static_cast<float>(Now-Changed)/.17f,0.f,1.f);
	FString Detail,Title,Value;
	float Fill=-1;
	for(int32 I=0; I<Count(); ++I)
	{
		const bool bCurrent=I==Selected;
		const float B=RowStart+(I+.5f)*RowHeight;
		FString Label,Option,Help;
		bool bAdjust=false;
		float Fraction=-1;
		if(Page==EPage::Main) Label=Main[I];
		else if(Page==EPage::Layout)
		{
			Label=Action[I];
			Option=bCurrent && bBinding ? TEXT("Press button") : Button(P.Buttons[I]);
		}
		else if(Page==EPage::Controls && I>=8)
			Label=I==8 ? TEXT("Button layout") : TEXT("Restore default controls");
		else if(Page==EPage::Audio && I==EnvironmentMixRow())
		{
			Label=TEXT("Environment mix");
			Help=TEXT("Preview and adjust individual road and nature sounds.");
		}
		else if(Page==EPage::Audio && I==EngineMixRow())
		{
			Label=TEXT("Engine mix (V2)");
			Help=TEXT("Compare the original voice and your custom mix.");
		}
		else if(Page==EPage::EnvironmentMix)
		{
			bAdjust=CanAdjust(I);
			if(bAdjust)
			{
				const auto& Channel=FlintMixMenu::Channels[I];
				Label=Channel.Label;
				Help=Channel.Help;
				const float V=P.EnvironmentMix[I];
				Option=FString::Printf(TEXT("%.0f%%"),V*100.f);
				Fraction=V*.5f;
			}
			else
			{
				Label=TEXT("Restore default mix");
				Help=TEXT("Reset only the nine environment channels to 100%.");
			}
		}
		else if(Page==EPage::EngineMix)
		{
			const auto& Settings=FAudioV2Settings::Get();
			bAdjust=CanAdjust(I);
			if(I==0)
			{
				Label=TEXT("Engine sound");
				Option=Settings.bEnabled ? TEXT("Audio V2") : TEXT("Original");
				Help=TEXT("Switch voices while keeping your mix settings.");
			}
			else if(I==AudioV2Menu::ResetRow)
			{
				Label=TEXT("Restore default mix");
				Help=TEXT("Enable Audio V2 and reset its six gains to 100%.");
			}
			else
			{
				const auto& Channel=AudioV2Menu::Channels[I-1];
				Label=Channel.Label;
				Help=Channel.Help;
				const float V=Settings.*Channel.Member;
				Option=FString::Printf(TEXT("%.0f%%"),V*100.f);
				Fraction=V*.5f;
			}
		}
		else if(Page==EPage::Controls || Page==EPage::Audio)
		{
			bAdjust=true;
			const auto& L=Page==EPage::Controls ? Controls[I] : Mix[I];
			Label=L.Label;
			if(!L.Member) Option=P.bInvert ? TEXT("On") : TEXT("Off");
			else
			{
				const float V=P.*L.Member;
				Fraction=(V-L.Min)/(L.Max-L.Min);
				Option=L.Unit[0]=='%' ? FString::Printf(TEXT("%.0f%%"),V*100) : FString::Printf(TEXT("%.2f%s"),V,L.Unit);
			}
			if(Page==EPage::Audio) Help=MixHelp[I];
		}
		else if(Page==EPage::Graphics)
		{
			const auto& D=Display[I];
			Label=D.Label;
			Option=Quality(G,I);
			bAdjust=Supported(I);
			Help=bAdjust ? D.Help : TEXT("This option is unavailable in this session.");
			if(D.Max-D.Min>4) Fraction=float(G.*D.Member-D.Min)/(D.Max-D.Min);
		}
		else
		{
			Label=BikeOptions[I].Label;
			if(const auto* F=Field(T,I))
			{
				bAdjust=true;
				const float V=F->ToDisplay(T->Get(F->Key));
				Option=FString::SanitizeFloat(FMath::RoundToInt(V*100)/100.,0)+TEXT(" ")+F->Unit;
				Help=F->Help;
				Fraction=(V-F->DisplayMin())/(F->DisplayMax()-F->DisplayMin());
			}
			else { Option=TEXT("Unavailable"); Help=TEXT("Unavailable with this motorcycle setup."); }
		}
		if(bCurrent)
		{
			Box(94,B-24,568,48,FLinearColor::LerpUsingHSV(Mint,Ice,.28f*Pulse));
			Title=Label;
			Value=Option;
			Detail=Help;
			Fill=Fraction;
		}
		else if(Page==EPage::Main && (I==3 || I==7)) Box(110,B+26,538,1,Rule);
		const FLinearColor Ink=bCurrent ? Navy : Ice;
		const bool bChannel=Page==EPage::EnvironmentMix && bAdjust;
		Text(Label,117+(bCurrent ? 8-6*Pulse : 0),B,bChannel ? 14 : 15,Ink,bCurrent);
		if(bChannel) Chip(PreviewRow()==I ? TEXT("Stop") : TEXT("Preview"),PreviewLeft,B,PreviewWidth);
		if(!Option.IsEmpty()) Text(Option,540,B,14,bCurrent ? Navy : Mint,true,true);
		if(bAdjust)
		{
			Line(451,B-6,445,B,Ink); Line(445,B,451,B+6,Ink);
			Line(629,B-6,635,B,Ink); Line(635,B,629,B+6,Ink);
		}
		else if(Option.IsEmpty() && bCurrent)
		{
			Line(620,B,637,B,Ink); Line(630,B-7,637,B,Ink); Line(637,B,630,B+7,Ink);
		}
	}
	Box(104,757,548,1,Rule);
	Chip(bPad ? (bBinding ? TEXT("Start") : TEXT("B")) : TEXT("Esc"),110,799,57);
	Text(Page==EPage::Main ? TEXT("Resume") : bBinding ? TEXT("Cancel") : TEXT("Back"),179,799,14,Ice);
	if(!bBinding)
	{
		const bool bEdit=CanAdjust(Selected);
		Chip(bEdit ? (bPad ? TEXT("D-pad") : TEXT("<  >")) : (bPad ? TEXT("A") : TEXT("Enter")),319,799,72);
		Text(bEdit ? TEXT("Adjust") : Page==EPage::Layout ? TEXT("Reassign") : TEXT("Select"),404,799,14,Ice);
		if(Page==EPage::EnvironmentMix && bEdit)
		{
			Chip(bPad ? TEXT("A") : TEXT("Enter"),492,799,58);
			Text(PreviewRow()==INDEX_NONE ? TEXT("Preview") : TEXT("Stop"),562,799,14,Ice);
		}
	}
	if(Page==EPage::Main)
	{
		const auto* Bike=Cast<AMotorcyclePawn>(PC.GetPawn());
		if(Bike && Bike->IsCounty())
		{
			const auto& Edges=FCounty::Get().Edges;
			const int32 Index=Bike->CountyPosition().Edge;
			if(Bike->CountyPosition().bValid && Edges.IsValidIndex(Index))
			{
				Box(1060,725,470,127,Panel);
				Box(1060,725,5,127,Amber);
				Text(G.Light ? TEXT("GOLDEN HOUR") : TEXT("DAYLIGHT"),1096,761,13,Amber,true);
				Text(Edges[Index].Name,1096,807,21,Ice,true);
			}
		}
	}
	else if(Page==EPage::Controls || Page==EPage::Layout)
	{
		Box(728,166,802,568,Panel);
		Box(728,166,95,4,Amber);
		Text(TEXT("Xbox controller"),768,214,23,Ice,true);
		Text(TEXT("RIDING"),768,273,12,Dim,true);
		Text(TEXT("BUTTONS"),1152,273,12,Dim,true);
		static constexpr const TCHAR* FixedKeys[]={TEXT("RT"),TEXT("LT"),TEXT("LS"),TEXT("RS"),TEXT("Up / Down"),TEXT("Left / Right"),TEXT("Start"),TEXT("Back")};
		static constexpr const TCHAR* FixedLabels[]={TEXT("Throttle"),TEXT("Front brake"),TEXT("Steer"),TEXT("Look around"),TEXT("D-pad weight shift"),TEXT("D-pad turn signals"),TEXT("Pause or resume"),TEXT("Map on release")};
		for(int32 I=0; I<8; ++I)
		{
			const float B=313+I*40;
			Chip(FixedKeys[I],768,B,110);
			Text(FixedLabels[I],894,B,14,Ice);
			Chip(Button(P.Buttons[I]),1152,B,64);
			Text(Action[I],1232,B,14,Page==EPage::Layout && Selected==I ? Mint : Ice);
		}
		Box(768,625,720,1,Rule);
		Text(TEXT("HOLD BACK FIRST"),768,661,12,Amber,true);
		Chip(TEXT("X"),966,661,44); Text(TEXT("Ignition / rearm"),1022,661,14,Ice);
		Chip(TEXT("B"),1240,661,44); Text(TEXT("Kill engine"),1296,661,14,Ice);
		Text(bBinding ? TEXT("Press a face button, bumper or stick click. Choose the same button to cancel.") :
			Page==EPage::Layout ? TEXT("Reassign two buttons by swapping their actions. Back combinations stay fixed.") :
			ControlHelp[Selected],768,703,13,Dim);
	}
	else
	{
		Box(850,304,680,292,Panel);
		Box(850,304,94,4,Amber);
		const bool bEnvironment=Page==EPage::EnvironmentMix || (Page==EPage::Audio && Selected==EnvironmentMixRow());
		Text(Value.IsEmpty() ? (bEnvironment ? TEXT("ENVIRONMENT") : TEXT("AUDIO V2")) : Title,890,354,15,Amber,true);
		Text(Value.IsEmpty() ? Title : Value,890,411,32,Ice,true);
		if(Fill>=0)
		{
			Box(890,466,600,5,Rule);
			Box(890,466,FMath::Clamp(Fill,0.f,1.f)*600,5,Mint);
		}
		Text(Detail,890,508,15,Ice);
		const TCHAR* Hint=TEXT("Volume changes apply across rides.");
		if(Page==EPage::Bike) Hint=TEXT("Fine-tune your motorcycle with F2 while riding.");
		else if(Page==EPage::Graphics) Hint=TEXT("More graphics options are available with F5 while riding.");
		else if(bEnvironment && (P.Master==0.f || P.Environment==0.f))
			Hint=TEXT("Muted. Raise Master volume and Environment in Audio.");
		else if(Page==EPage::EnvironmentMix && CanAdjust(Selected))
		{
			if(Fill==0.f) Hint=TEXT("This channel is muted. Raise its level to hear it.");
			else if(PreviewRow()!=INDEX_NONE) Hint=TEXT("Preview looping. Change the level as you listen.");
			else Hint=TEXT("Preview one sound at a time. The default level is 100%.");
		}
		else if(Page==EPage::EngineMix)
			Hint=FAudioV2Settings::Get().bEnabled ? TEXT("Auto-saved locally. Resume to hear your mix.") :
				TEXT("Original voice selected. Enable Audio V2 to hear edits.");
		Text(Hint,890,552,13,Dim);
	}
	if(bLost || !Error.IsEmpty())
	{
		Box(728,48,802,86,Panel);
		Text(!Error.IsEmpty() ? Error : TEXT("Controller disconnected. Reconnect or press Esc to resume by keyboard."),
			758,91,15,Amber,true);
	}
	if(Prompt!=EPrompt::None)
	{
		HUD.DrawRect(FLinearColor(0,0,0,.66f),0,0,W,H);
		Box(455,305,690,290,Panel);
		Box(455,305,128,4,Amber);
		FString Question,Help,Confirm;
		switch(Prompt)
		{
		case EPrompt::Home:
			Question=TEXT("Return to start?"); Help=TEXT("Leave this location and reset at the trading post."); Confirm=TEXT("Return"); break;
		case EPrompt::Title:
			Question=TEXT("End this ride?"); Help=TEXT("Leave the motorcycle and return to the title screen."); Confirm=TEXT("Quit to title"); break;
		case EPrompt::Exit:
			Question=TEXT("Exit Flint County?"); Help=TEXT("End this ride and close the simulator."); Confirm=TEXT("Exit game"); break;
		case EPrompt::Restore:
			Question=TEXT("Restore controls?"); Help=TEXT("Replace all gamepad settings and button assignments."); Confirm=TEXT("Restore"); break;
		case EPrompt::RestoreMix:
			Question=TEXT("Restore default mix?"); Help=TEXT("Enable Audio V2 and reset its six gains to 100%."); Confirm=TEXT("Restore"); break;
		case EPrompt::RestoreEnvironment:
			Question=TEXT("Restore environment mix?"); Help=TEXT("Reset only the nine environment channels to 100%."); Confirm=TEXT("Restore"); break;
		case EPrompt::Swap:
			Question=TEXT("Swap two buttons?");
			Help=FString::Printf(TEXT("%s  %s     /     %s  %s"),Button(P.Buttons[SwapIndex]),Action[Selected],Button(P.Buttons[Selected]),Action[SwapIndex]);
			Confirm=TEXT("Swap"); break;
		default: break;
		}
		Text(Question,498,367,27,Ice,true);
		Text(Help,498,431,15,Dim);
		Box(498,488,292,62,bConfirm ? Rule : Mint);
		Box(810,488,292,62,bConfirm ? Amber : Rule);
		Text(TEXT("Cancel"),644,519,15,bConfirm ? Ice : Navy,true,true);
		Text(Confirm,956,519,15,bConfirm ? Navy : Ice,true,true);
		Text(bPad ? TEXT("D-pad to choose      A to select      B to cancel") : TEXT("Arrows to choose      Enter to select      Esc to cancel"),800,571,12,Dim,false,true);
	}
}
