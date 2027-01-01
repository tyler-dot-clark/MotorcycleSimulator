#include "RideMenu.h"

#include "AudioV2Settings.h"
#include "BikeVisuals.h"
#include "CountyArt.h"
#include "WheelIndicators.h"
#include "CountyGraphics.h"
#include "CountyDisplay.h"
#include "FireTower.h"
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
	// Design units shared by the renderer and pointer hit testing.
	struct FCard
	{
		float Step, Height, Start, End, Back;
		explicit FCard(int32 Rows)
		{
			Step=50.f+.2f*(Garage05::Options().Text-100);
			Height=156.f+Rows*Step;
			Start=(900.f-Height)*.5f;
			End=Start+Height;
			Back=End-39.f;
		}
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
	static constexpr const TCHAR* PadIds[]={TEXT("Steering"),TEXT("Curve"),TEXT("StickDead"),TEXT("LookDead"),TEXT("Look"),TEXT("Invert"),TEXT("Clutch"),TEXT("Vibration")};
	static constexpr const TCHAR* SoundIds[]={TEXT("Master"),TEXT("Motor"),TEXT("Interface"),TEXT("Music"),TEXT("Environment")};
	static constexpr const TCHAR* BindIds[]={TEXT("ShiftUp"),TEXT("ShiftDown"),TEXT("RearBrake"),TEXT("PullClutch"),TEXT("Camera"),TEXT("Recovery"),TEXT("Beam"),TEXT("RearLook")};
	static_assert(UE_ARRAY_COUNT(PadIds)==UE_ARRAY_COUNT(Controls) && UE_ARRAY_COUNT(SoundIds)==UE_ARRAY_COUNT(Mix) && UE_ARRAY_COUNT(BindIds)==UE_ARRAY_COUNT(Action));
	static FString Units(const FTuningField& F,float V)
	{
		return FString::Printf(TEXT("%.2f %s"),F.ToDisplay(V),*F.Unit);
	}
}

void FRideMenu::Reset(ARiderController& PC)
{
	if(Prompt==EPrompt::VideoMode) RevertVideo();
	*this=FRideMenu{};
	Enter(PC,EPage::Main);
}

TArray<FName> FRideMenu::Ids() const
{
	TArray<FName> Result;
	for(const FRow& R:Active.Rows) Result.Add(R.Id);
	return Result;
}

void FRideMenu::Enter(ARiderController& PC,EPage Page)
{
	using namespace RideMenuUI;
	using enum EKind;
	FScreen Next;
	Next.Page=Page;
	Next.Title=Page==EPage::Main ? TEXT("Ride paused") : Active.Current().Label;
	const auto T=PC.GetTuning();
	auto Add=[&](FName Id,const FString& Label,const FString& Help=FString(),EKind Kind=EKind::Action,int32 Item=0)
	{
		check(Next.Find(Id)==INDEX_NONE);
		Next.Rows.Add(FRow{Id,Label,Help,Kind,Item});
	};
	auto LinkTo=[&](FName Id,const TCHAR* Label,EPage Target,const TCHAR* Help)
	{
		Add(Id,Label,Help,Link,int32(Target));
	};
	switch(Page)
	{
	case EPage::Settings:
		LinkTo("Interface",TEXT("Interface"),EPage::Interface,TEXT(""));
		LinkTo("Controls",TEXT("Controls"),EPage::Controls,TEXT(""));
		LinkTo("Graphics",TEXT("Display & graphics"),EPage::Graphics,TEXT(""));
		LinkTo("Audio",TEXT("Audio"),EPage::Audio,TEXT(""));
		break;
	case EPage::Interface:
		Add("Motion",TEXT("Reduced motion"),TEXT(""),UI,0);
		Add("Contrast",TEXT("High contrast"),TEXT(""),UI,1);
		Add("Size",TEXT("Text scale"),TEXT(""),UI,2);
		Add("Pad",TEXT("Map button icons"),TEXT(""),UI,3);
		break;
	case EPage::Main:
		if (Garage05::On())
		{
			Add("Resume",TEXT("Resume"));
			Add("Survey",TEXT("Map"));
			Add("Home",TEXT("Return to start"));
			LinkTo("Bike",TEXT("Motorcycle"),EPage::Bike,TEXT(""));
			LinkTo("Settings",TEXT("Settings"),EPage::Settings,TEXT(""));
			Add("Title",TEXT("Main menu"));
			Add("Exit",TEXT("Exit"));
			break;
		}
		Add("Resume",TEXT("Resume Ride"));
		Add("Recover",TEXT("Recover Motorcycle"));
		Add("Home",TEXT("Return to Start"));
		LinkTo("Bike",TEXT("Motorcycle Settings"),EPage::Bike,TEXT(""));
		LinkTo("Controls",TEXT("Controls"),EPage::Controls,TEXT(""));
		LinkTo("Graphics",TEXT("Display & Graphics"),EPage::Graphics,TEXT(""));
		LinkTo("Audio",TEXT("Audio"),EPage::Audio,TEXT(""));
		if(!FireTower::Enabled()) Add("Title",TEXT("Quit to Title"));
		Add("Exit",TEXT("Exit Game"));
		break;
	case EPage::Bike:
		if(!T) { Error=TEXT("Motorcycle settings unavailable."); return; }
		T->BeginEdit();
		bBikeDirty=false;
		bIceDraft=bIceAtEntry=PC.Experience->Settings.bIceFluo;
		{
			auto Category=[&](FName Id,const TCHAR* Label,ETuningPage Group,const TCHAR* Help)
			{
				if(Group==ETuningPage::Road && !T->UsesRoadModel()) return;
				if(T->Fields().ContainsByPredicate([Group](const FTuningField& F){return F.Page==Group;}))
					Add(Id,Label,Help,Link,int32(Group));
			};
			Category("Drive",TEXT("Drive & Brakes"),ETuningPage::Drive,TEXT("Set engine response, rider weight and brake pressure."));
			Category("Clutch",TEXT("Clutch"),ETuningPage::Clutch,TEXT("Shape the friction zone and lever response."));
			Category("Wheels",TEXT("Wheels"),ETuningPage::Wheels,TEXT("Tune grip, springs and weight distribution."));
			Category("Road",TEXT("Road"),ETuningPage::Road,TEXT("Adjust road contact while stopped. Compare tires in F3."));
			Category("Handling",TEXT("Handling"),ETuningPage::Handling,TEXT("Fine-tune steering, lean and balance assistance."));
			Category("Helmet",TEXT("Helmet"),ETuningPage::Helmet,TEXT("Preview your riding position and field of view."));
		}
		if(PC.Experience->Replica()) Add("Finish",TEXT("Finish"),TEXT(""),Finish);
		LinkTo("Presets",TEXT("Presets"),EPage::Presets,TEXT("Keep a named setup, edit notes or bring back a previous ride."));
		Add("Revert",TEXT("Revert Changes"),TEXT("Restore all values and notes from when you opened Motorcycle Settings."));
		Add("Factory",TEXT("Restore Factory Settings"),TEXT("Reset the motorcycle only. Named presets are kept."));
		break;
	case EPage::Fields:
		for(int32 I=0;I<T->Fields().Num();++I)
		{
			const auto& F=T->Fields()[I];
			if(int32(F.Page)==Active.Current().Item) Add(FName(*F.Key),F.Label,F.Help,Field,I);
		}
		break;
	case EPage::Presets:
		Add("Save",TEXT("Save Named Preset"),TEXT("Name a copy of this setup and its notes."));
		LinkTo("Library",TEXT("Load Preset"),EPage::Library,TEXT("Browse saved setups. Revert Changes restores the setup at entry."));
		Add("Session",TEXT("Last Session"),TEXT("Restore the last setup saved on this device."));
		Add("Notes",TEXT("Session Notes"),TEXT("Write a note about the current setup."));
		if(T->HasPreviousSession() || !T->PreviousPresets().IsEmpty())
			LinkTo("Import",TEXT("Import Older Setup"),EPage::Import,TEXT("Bring in a compatible older setup. New fields start at factory values."));
		break;
	case EPage::Library:
	case EPage::Import:
		if(Page==EPage::Import && T->HasPreviousSession()) Add("Older",TEXT("Previous session"),TEXT("Import the older session."),Import,1);
		for(const FString& Name:Page==EPage::Library ? T->List() : T->PreviousPresets())
			Add(FName(*(TEXT("Preset.")+Name)),Name,TEXT("Load these settings and notes."),Page==EPage::Library ? Load : Import);
		if(Next.Rows.IsEmpty()){Notice=TEXT("No saved presets yet."); return;}
		break;
	case EPage::Graphics:
		Draft=CountyGraphics::Current();
		if(CountyGraphics::Graphics01())
		{
			using Group=CountyGraphics::EGroup;
			Add("Rendering",TEXT("Rendering"),TEXT("Choose a preset or customize smoothing, resolution scale and texture detail."),Link,int32(Group::Rendering));
			Add("Display",TEXT("Display"),TEXT("Choose the window size, frame limit and synchronization."),Link,int32(Group::Display));
			Add("Environment",TEXT("Environment"),TEXT("Adjust shadows, surface reflections and landscape detail."),Link,int32(Group::Environment));
			Add("Image",TEXT("Image & Motion"),TEXT("Tune exposure, bloom and motion effects."),Link,int32(Group::Image));
			Add("RearView",TEXT("Mirrors"),TEXT("Choose the image detail and refresh rate for both rear cameras."),Link,int32(Group::RearView));
			Add("LightAir",TEXT("Light & Air"),TEXT("Set the starting light, cycle, cloud shade and breeze."),Link,int32(Group::LightAir));
		}
		else
		{
			Add("LightAir",TEXT("Light & Air"),TEXT("Change the time of day, atmosphere and exposure."),Link,int32(CountyGraphics::EGroup::LightAir));
			Add("Rendering",TEXT("Rendering"),TEXT("Adjust image quality, vegetation distance and mirror refresh."),Link,int32(CountyGraphics::EGroup::Rendering));
		}
		Add("LowBeam",TEXT("Low Beam"),TEXT("Adjust dipped beam intensity, width and cutoff."),Link,int32(CountyGraphics::EGroup::LowBeam));
		Add("HighBeam",TEXT("High Beam"),TEXT("Set the reach and direction of the high beam."),Link,int32(CountyGraphics::EGroup::HighBeam));
		Add("Benchmark",TEXT("Benchmark"),TEXT("Test this device. Review the recommended preset before applying."));
		Add("Defaults",TEXT("Defaults"),TEXT("Stage the recommended defaults for your device."));
		Add("Apply",TEXT("Apply & Save"),TEXT("Apply your draft and remember it for future rides."));
		Add("Discard",TEXT("Discard Changes"),TEXT("Drop the draft and keep the active display settings."));
		break;
	case EPage::Display:
		for(int32 I=0;I<CountyGraphics::Fields().Num();++I)
		{
			const auto& F=CountyGraphics::Fields()[I];
			if(int32(F.Group)==Active.Current().Item) Add(F.Key,F.Label,F.Help,Graphic,I);
		}
		break;
	case EPage::Controls:
		for(int32 I=0;I<int32(UE_ARRAY_COUNT(Controls));++I) Add(PadIds[I],Controls[I].Label,ControlHelp[I],Control,I);
		LinkTo("Layout",TEXT("Button Layout"),EPage::Layout,TEXT("Review riding, map and menu controls, or reassign buttons."));
		LinkTo("Icons",TEXT("Wheel Indicators"),EPage::Icons,TEXT("Learn the symbols for tire lock, spin and lift."));
		Add("Restore",TEXT("Restore Controls"),ControlHelp[9]);
		break;
	case EPage::Icons:
		Add("Lock",TEXT("Wheel lock"),TEXT("The highlighted wheel is sliding under braking."),Guide);
		Add("Spin",TEXT("Wheel spin"),TEXT("Rotation arcs mean the wheel is spinning faster than the road."),Guide);
		Add("Lift",TEXT("Wheel lift"),TEXT("An upward arrow and a gap mean the wheel has left the road."),Guide);
		break;
	case EPage::Layout:
		for(int32 I=0;I<int32(UE_ARRAY_COUNT(BindIds));++I) Add(BindIds[I],RideMenuUI::Action[I],TEXT(""),Bind,I);
		if(Garage05::On() || !FireTower::Enabled()) Add("MapGuide",TEXT("Map"),TEXT(""),Guide);
		Add("Menus",TEXT("Menus"),TEXT(""),Guide);
		Add("Keyboard",TEXT("Keyboard   /   Riding"),TEXT(""),Guide);
		Add("KeysMap",FireTower::Enabled() && !Garage05::On() ? TEXT("Keyboard   /   Menus") : TEXT("Keyboard   /   Map & Menus"),TEXT(""),Guide);
		break;
	case EPage::Audio:
		for(int32 I=0;I<int32(UE_ARRAY_COUNT(Mix));++I) Add(SoundIds[I],Mix[I].Label,MixHelp[I],Audio,I);
		LinkTo("EnvironmentMix",TEXT("Environment mix"),EPage::EnvironmentMix,TEXT("Preview and balance individual sounds from the county."));
		if(FAudioV2Settings::IsRequested()) LinkTo("EngineMix",TEXT("Engine mix"),EPage::EngineMix,TEXT("Choose your engine sound and adjust its layers."));
		break;
	case EPage::EnvironmentMix:
		for(int32 I=0;I<FlintMixMenu::ResetRow;++I)
		{
			const auto& C=FlintMixMenu::Channels[I];
			Add(C.Key,C.Label,C.Help,Environment,I);
		}
		Add("ResetEnvironment",TEXT("Restore Environment Mix"),TEXT("Reset these nine channels only."));
		break;
	case EPage::EngineMix:
		Add("Voice",TEXT("Engine sound"),TEXT("Choose Original or use the custom engine layers below."),Voice);
		for(int32 I=0;I<AudioV2Menu::ResetRow-1;++I)
		{
			const auto& C=AudioV2Menu::Channels[I];
			Add(C.Key,C.Label,C.Help,Engine,I);
		}
		Add("ResetEngine",TEXT("Restore Engine Mix"),TEXT("Restore the custom sound and its six levels."));
		break;
	}
	if(Page!=EPage::Main) Parents.Add(MoveTemp(Active));
	Active=MoveTemp(Next);
	Focus(PC,0);
}

void FRideMenu::PreviewFinish(ARiderController& PC,bool bIce)
{
	bIceDraft=bIce;
	if(auto* Visual=PC.Experience->Replica()) Visual->SetIceFluo(bIce);
}

bool FRideMenu::SaveFinish(ARiderController& PC,bool bIce)
{
	const bool Saved=PC.Experience->CommitFinish(bIce);
	PreviewFinish(PC,PC.Experience->Settings.bIceFluo);
	if(!Saved) Error=TEXT("Could not save the finish. Previous finish restored.");
	return Saved;
}

void FRideMenu::Focus(ARiderController& PC,int32 Index)
{
	StopPreview();
	if(Active.Focus=="Finish" && bIceDraft!=PC.Experience->Settings.bIceFluo)
		PreviewFinish(PC,PC.Experience->Settings.bIceFluo);
	Active.Focus=Active.Rows[Index].Id;
	Active.First=FMath::Clamp(Active.First,Index-Visible+1,Index);
}

int32 FRideMenu::PreviewRow() const
{
	return bPreview && !IsConfirming() ? Active.Current().Item : INDEX_NONE;
}

bool FRideMenu::Adjustable(EKind Kind)
{
	return Kind==EKind::UI || Kind==EKind::Audio || Kind==EKind::Control || Kind==EKind::Engine || Kind==EKind::Voice ||
		Kind==EKind::Environment || Kind==EKind::Graphic || Kind==EKind::Field || Kind==EKind::Finish;
}

void FRideMenu::Tick()
{
	if(Prompt==EPrompt::VideoMode && !CountyGraphics::Video::Seconds()) RevertVideo();
	if(BenchFrames && --BenchFrames==0) Notice=CountyGraphics::Benchmark(Draft);
}

void FRideMenu::Adjust(ARiderController& PC,int32 Direction)
{
	using namespace RideMenuUI;
	const auto& R=Active.Current();
	auto& P=PC.Experience->Settings;
	const int32 I=R.Item;
	auto Level=[Direction](float& V,int32 Limit=40)
	{
		V=float(FMath::Clamp(FMath::RoundToInt(V*20.f)+Direction,0,Limit)/20.0);
	};
	switch(R.Kind)
	{
	case EKind::UI:
	{
		auto& O=Garage05::Options();
		if (I==0) O.Reduced=!O.Reduced;
		if (I==1) O.Contrast=!O.Contrast;
		if (I==2) O.Text=FMath::Clamp(O.Text+Direction*5,90,125);
		if (I==3) O.Pad=1-O.Pad;
		O.Save(); break;
	}
	case EKind::Finish:
		if(bIceDraft!=(Direction>0)) PreviewFinish(PC,Direction>0);
		break;
	case EKind::Field:
		{
			const auto T=PC.GetTuning();
			const auto& F=T->Fields()[I];
			T->SetDisplay(F,F.ToDisplay(T->Get(F.Key))+Direction*F.DisplayStep);
			bBikeDirty=true;
		}
		break;
	case EKind::Graphic:
		CountyGraphics::Adjust(Draft,CountyGraphics::Fields()[I],Direction);
		break;
	case EKind::Environment: Level(P.EnvironmentMix[I]); break;
	case EKind::Voice:
	case EKind::Engine:
		{
			auto Next=FAudioV2Settings::Get();
			if(R.Kind==EKind::Voice) Next.bEnabled=!Next.bEnabled;
			else Level(Next.*AudioV2Menu::Channels[I].Member);
			if(!Next.Save()) Error=TEXT("Could not save the engine mix. Previous values retained.");
		}
		break;
	case EKind::Audio: Level(P.*Mix[I].Member,20); break;
	case EKind::Control:
		{
			const auto& L=Controls[I];
			if(!L.Member) P.bInvert=!P.bInvert;
			else P.*L.Member=FMath::Clamp(P.*L.Member+L.Step*Direction,L.Min,L.Max);
		}
		break;
	default: break;
	}
}

void FRideMenu::RevertVideo()
{
	CountyGraphics::Video::Revert(Draft);
	Prompt=EPrompt::None;
	Notice=TEXT("Previous display restored. Other changes remain in the draft.");
}

bool FRideMenu::ApplyGraphics(bool bLeaving)
{
	if(CountyGraphics::Video::Changed(Draft))
	{
		if(CountyGraphics::Video::Preview(Draft))
		{
			bLeaveAfterVideo=bLeaving;
			Ask(EPrompt::VideoMode);
		}
		else Error=TEXT("This display mode is unavailable. Choose another size.");
		return false;
	}
	if(CountyGraphics::Apply(Draft))
	{
		Draft=CountyGraphics::Current();
		Notice=TEXT("Display settings saved.");
		return true;
	}
	Error=TEXT("Could not save. Your previous display settings are still active.");
	return false;
}

void FRideMenu::Ask(EPrompt Question)
{
	StopPreview();
	Answer=0;
	Prompt=Question;
}

ERideChoice FRideMenu::Leave(ARiderController& PC,bool bResume)
{
	StopPreview();
	if(Active.Focus=="Finish" && bIceDraft!=PC.Experience->Settings.bIceFluo)
		PreviewFinish(PC,PC.Experience->Settings.bIceFluo);
	if((Active.Page==EPage::Graphics || (bResume && Active.Page==EPage::Display)) && Draft!=CountyGraphics::Current())
	{
		bResumePending=bResume;
		Ask(EPrompt::Pending);
		return ERideChoice::None;
	}
	if((bResume || Active.Page==EPage::Bike) && bBikeDirty)
	{
		bBikeDirty=false;
		if(!PC.GetTuning()->SaveSession())
		{
			Error=PC.GetTuning()->Message();
			return ERideChoice::None;
		}
	}
	if(bResume || Parents.IsEmpty()) return ERideChoice::Resume;
	Active=Parents.Pop();
	return ERideChoice::None;
}

ERideChoice FRideMenu::Confirm(ARiderController& PC)
{
	const auto Previous=Prompt;
	Prompt=EPrompt::None;
	const int32 Choice=Answer;
	Answer=0;
	if(!Choice)
	{
		if(Previous==EPrompt::VideoMode) RevertVideo();
		if(Previous==EPrompt::Overwrite) Editing="Save";
		return ERideChoice::None;
	}
	auto& P=PC.Experience->Settings;
	auto T=PC.GetTuning();
	switch(Previous)
	{
	case EPrompt::Home: return ERideChoice::Home;
	case EPrompt::Title: return ERideChoice::Title;
	case EPrompt::Exit: return ERideChoice::Exit;
	case EPrompt::Restore: P.ResetControls(); Notice=TEXT("Controls restored."); break;
	case EPrompt::RestoreEnvironment: P.EnvironmentMix=FlintMix::Defaults(); break;
	case EPrompt::RestoreMix:
		if(!FAudioV2Settings{}.Save()) Error=TEXT("Could not restore the engine mix.");
		break;
	case EPrompt::Swap:
		if(P.Buttons.IsValidIndex(SwapIndex)) P.Buttons.Swap(Active.Current().Item,SwapIndex);
		break;
	case EPrompt::Factory:
		T->Factory();
		bBikeDirty=true;
		Notice=T->Message();
		break;
	case EPrompt::Pending:
		if(Choice==1 && !ApplyGraphics(true)) break;
		Draft=CountyGraphics::Current();
		return Leave(PC,bResumePending);
	case EPrompt::VideoMode:
		if(!CountyGraphics::Video::Commit(Draft))
		{
			Error=TEXT("Could not confirm the display. Previous mode restored.");
			break;
		}
		Draft=CountyGraphics::Current();
		Notice=TEXT("Display settings saved.");
		if(bLeaveAfterVideo) return Leave(PC,bResumePending);
		break;
	case EPrompt::Overwrite:
		if(!T->Save(Buffer,true)) { Error=T->Message(); Editing="Save"; }
		else { Notice=T->Message(); bBikeDirty=true; }
		break;
	default: break;
	}
	return ERideChoice::None;
}

ERideChoice FRideMenu::Select(ARiderController& PC)
{
	if(IsConfirming()) return Confirm(PC);
	const auto T=PC.GetTuning();
	const auto& R=Active.Current();
	const FName Id=R.Id;
	if(R.Kind==EKind::Finish)
	{
		if(bIceDraft!=PC.Experience->Settings.bIceFluo && SaveFinish(PC,bIceDraft)) Notice=TEXT("Finish saved.");
	}
	else if(R.Kind==EKind::Link)
	{
		if(Active.Page==EPage::Bike && Id!="Presets") Enter(PC,EPage::Fields);
		else if(Active.Page==EPage::Graphics) Enter(PC,EPage::Display);
		else Enter(PC,EPage(R.Item));
	}
	else if(R.Kind==EKind::Bind) bBinding=true;
	else if(R.Kind==EKind::Environment) bPreview=!bPreview;
	else if(R.Kind==EKind::Graphic && CountyGraphics::Fields()[R.Item].Member==&CountyGraphics::FSettings::Preset)
	{
		if(CountyGraphics::ReapplyPreset(Draft)) Notice=TEXT("Preset values restored in draft.");
	}
	else if(Adjustable(R.Kind)) Adjust(PC,1);
	else if(Id=="Survey") return ERideChoice::Survey;
	else if(Id=="Resume") return ERideChoice::Resume;
	else if(Id=="Recover") return ERideChoice::Recover;
	else if(Id=="Home") Ask(EPrompt::Home);
	else if(Id=="Title") Ask(EPrompt::Title);
	else if(Id=="Exit") Ask(EPrompt::Exit);
	else if(Id=="Restore") Ask(EPrompt::Restore);
	else if(Id=="ResetEnvironment") Ask(EPrompt::RestoreEnvironment);
	else if(Id=="ResetEngine") Ask(EPrompt::RestoreMix);
	else if(Id=="Factory") Ask(EPrompt::Factory);
	else if(Id=="Defaults") Draft=CountyGraphics::Defaults();
	else if(Id=="Benchmark") { BenchFrames=3; Notice=TEXT("Benchmark running. This may take a few seconds."); }
	else if(Id=="Apply") ApplyGraphics();
	else if(Id=="Discard") { Draft=CountyGraphics::Current(); Notice=TEXT("Draft discarded."); }
	else if(Id=="Save" || Id=="Notes")
	{
		Editing=Id;
		Buffer=Id=="Notes" ? T->Current().Notes : FString();
		Cursor=TextPage=0;
		bCaps=true;
	}
	else if(Id=="Revert" || Id=="Session" || R.Kind==EKind::Load || R.Kind==EKind::Import)
	{
		if(Id=="Revert")
		{
			if(Active.Find("Finish")!=INDEX_NONE && bIceAtEntry!=PC.Experience->Settings.bIceFluo &&
				!SaveFinish(PC,bIceAtEntry)) return ERideChoice::None;
			T->Revert();
		}
		else if(Id=="Session") T->RestoreSession();
		else if(R.Kind==EKind::Load) T->Load(R.Label);
		else T->ImportPrevious(R.Item ? FString() : R.Label);
		if(T->HasError()) Error=T->Message();
		else { Notice=T->Message(); bBikeDirty=true; }
	}
	return ERideChoice::None;
}

FString FRideMenu::Letter(int32 Cell) const
{
	static const FString Keys=TEXT("1234567890QWERTYUIOPASDFGHJKL-ZXCVBNM_.,");
	static const TCHAR* Extra[]={TEXT("Aa"),TEXT("Space"),TEXT("Erase"),TEXT("Clear"),TEXT("Done")};
	if(Cell>=40) return Extra[Cell-40];
	const TCHAR Ch=Keys[Cell];
	return FString::Chr(bCaps ? Ch : FChar::ToLower(Ch));
}

void FRideMenu::FinishEdit(ARiderController& PC)
{
	auto T=PC.GetTuning();
	if(Editing=="Notes") { T->SetNotes(Buffer); Notice=TEXT("Notes updated."); }
	else
	{
		Buffer.TrimStartAndEndInline();
		if(T->List().ContainsByPredicate([this](const FString& N){return N.Equals(Buffer,ESearchCase::IgnoreCase);}))
		{
			Editing=NAME_None;
			Ask(EPrompt::Overwrite);
			return;
		}
		if(!T->Save(Buffer)) { Error=T->Message(); return; }
		Notice=T->Message();
	}
	bBikeDirty=true;
	Editing=NAME_None;
}

void FRideMenu::Edit(ARiderController& PC,FKey K)
{
	if(K==EKeys::Escape) { Editing=NAME_None; return; }
	if(K==EKeys::PageUp || K==EKeys::Gamepad_LeftShoulder || K==EKeys::MouseScrollUp)
	{
		TextPage=FMath::Min(TextPage+1,FMath::Max(0,(Buffer.Len()-1)/CharsPerPage));
		return;
	}
	if(K==EKeys::PageDown || K==EKeys::Gamepad_RightShoulder || K==EKeys::MouseScrollDown)
	{
		TextPage=FMath::Max(TextPage-1,0);
		return;
	}
	if(K==EKeys::Up || K==EKeys::Down)
	{
		const int32 Row=(Cursor/10+(K==EKeys::Up ? 4 : 1))%5;
		const int32 Col=Cursor>=40 ? (Cursor-40)*2 : Cursor%10;
		Cursor=Row*10+(Row==4 ? Col/2 : Col);
		return;
	}
	if(K==EKeys::Left || K==EKeys::Right)
	{
		const int32 Width=Cursor>=40 ? 5 : 10;
		Cursor=Cursor/10*10+(Cursor%10+Width+(K==EKeys::Left ? -1 : 1))%Width;
		return;
	}
	FString Add;
	if(K==EKeys::Enter || K==EKeys::Gamepad_FaceButton_Top) { FinishEdit(PC); return; }
	if(K==EKeys::Gamepad_FaceButton_Bottom)
	{
		if(Cursor==44) { FinishEdit(PC); return; }
		if(Cursor==43) { TextPage=0; Buffer.Reset(); return; }
		if(Cursor==42) K=EKeys::BackSpace;
		else if(Cursor==41) Add=TEXT(" ");
		else if(Cursor==40) { bCaps=!bCaps; return; }
		else Add=Letter(Cursor);
	}
	else if(K==EKeys::SpaceBar) Add=TEXT(" ");
	else if(K==EKeys::Hyphen) Add=TEXT("-");
	else if(K==EKeys::Period) Add=TEXT(".");
	else if(K==EKeys::Comma) Add=TEXT(",");
	else if(K==EKeys::LeftShift || K==EKeys::RightShift) { bCaps=!bCaps; return; }
	else if(K==EKeys::Gamepad_FaceButton_Left) K=EKeys::BackSpace;
	else
	{
		const FString Name=K.GetDisplayName().ToString();
		if(Name.Len()==1 && FChar::IsAlnum(Name[0])) Add=bCaps ? Name.ToUpper() : Name.ToLower();
	}
	if(K==EKeys::BackSpace) { TextPage=0; if(Buffer.Len()) Buffer.LeftChopInline(1); return; }
	if(Add.IsEmpty()) return;
	if(Editing=="Save" && (Add==TEXT(".") || Add==TEXT(","))) { Error=TEXT("Names allow letters, numbers, spaces, - and _."); return; }
	if(Buffer.Len()>=(Editing=="Save" ? 48 : 4096)) { Error=TEXT("Character limit reached."); return; }
	TextPage=0;
	Buffer+=Add;
	bCaps=false;
}

float FRideMenu::ListOffset() const
{
	// Center a single 616-unit card on the 1600-unit canvas. Guides have a second column.
	return Garage05::On() && Active.Page!=EPage::Main && Active.Page!=EPage::Layout && Active.Page!=EPage::Icons
		? (1600.f-616.f)*.5f-70.f : 0.f;
}

int32 FRideMenu::Hit(FVector2D Mouse) const
{
	float X=(Mouse.X-Left)/Scale,Y=(Mouse.Y-Top)/Scale;
	if(IsEditing())
	{
		if(Y>=202 && Y<258 && X>=1030 && X<1200) return BackHit;
		if(Buffer.Len()>CharsPerPage && Y>=195 && Y<260 && X>=795 && X<1015) return X<905 ? EarlierHit : LaterHit;
		if(X<400 || X>=1200 || Y<386 || Y>=686) return INDEX_NONE;
		const int32 Row=int32((Y-386)/60);
		return Row*10+int32((X-400)/(Row==4 ? 160 : 80));
	}
	if(IsConfirming())
	{
		if(Y<488 || Y>550) return INDEX_NONE;
		const int32 N=Prompt==EPrompt::Pending ? 3 : 2;
		const float Start=800.f-156*N;
		const float Delta=X-Start;
		return Delta>=0 && Delta<312*N && FMath::Fmod(Delta,312.f)>=10 && FMath::Fmod(Delta,312.f)<302 ? int32(Delta/312) : INDEX_NONE;
	}
	if(Garage05::On() && Active.Page==EPage::Main)
		return GarageBounds.IsInside(Mouse) ? FMath::Clamp(int32((Mouse.Y-GarageBounds.Min.Y)*7/GarageBounds.GetSize().Y),0,6) : INDEX_NONE;
	if(Garage05::On())
	{
		X-=ListOffset();
		const RideMenuUI::FCard Card(FMath::Min(Visible,Active.Rows.Num()));
		if(FMath::Abs(Y-Card.Back)<=Card.Step*.5f)
		{
			if(X>=94 && X<310)return BackHit;
			if(Active.Page==EPage::Fields && X>=350 && X<=662)return ResetHit;
		}
		const int32 Slot=FMath::FloorToInt((Y-Card.Start-86.f)/Card.Step);
		if(X<94 || X>662 || Slot<0 || Slot>=Visible)return INDEX_NONE;
		return Active.Rows.IsValidIndex(Active.First+Slot)?Active.First+Slot:INDEX_NONE;
	}
	if(Y>=770 && Y<=833 && X>=98 && X<=288) return BackHit;
	if(Active.Page==EPage::Fields && Y>=770 && Y<=833 && X>=350 && X<=662) return ResetHit;
	if(X<94 || X>662 || Y<RowStart || Y>=RowStart+Visible*RowHeight) return INDEX_NONE;
	const int32 I=Active.First+FMath::FloorToInt((Y-RowStart)/RowHeight);
	return Active.Rows.IsValidIndex(I) ? I : INDEX_NONE;
}

ERideChoice FRideMenu::Key(ARiderController& PC,FKey K)
{
	if(BenchFrames) return ERideChoice::None;
	Error.Reset();
	Notice.Reset();
	if(K==EKeys::LeftMouseButton)
	{
		float X=0,Y=0;
		if(!PC.GetMousePosition(X,Y)) return ERideChoice::None;
		LastMouse=FVector2D(X,Y);
		const int32 I=Hit(LastMouse);
		if(I==BackHit) K=EKeys::Escape;
		else if(I==EarlierHit || I==LaterHit) K=I==EarlierHit ? EKeys::PageUp : EKeys::PageDown;
		else if(I==ResetHit) K=EKeys::R;
		else if(I<0 || bBinding) return ERideChoice::None;
		else if(IsEditing()) { Cursor=I; K=EKeys::Gamepad_FaceButton_Bottom; }
		else if(IsConfirming()) { Answer=I; K=EKeys::Enter; }
		else
		{
			if(I!=GetSelection()) Focus(PC,I);
			K=EKeys::Enter;
			const float LocalX=(X-Left)/Scale-ListOffset();
			const auto Kind=Active.Current().Kind;
			if(Adjustable(Kind) && !(Kind==EKind::Finish && LocalX>465 && LocalX<615) &&
				!(Kind==EKind::Environment && LocalX>=344 && LocalX<=430) &&
				!(Kind==EKind::Graphic && LocalX<430))
				K=LocalX<540 ? EKeys::Left : EKeys::Right;
		}
	}
	if(bBinding)
	{
		if(K==EKeys::Escape || K==EKeys::Gamepad_Special_Right || K==EKeys::RightMouseButton) bBinding=false;
		else
		{
			SwapIndex=PC.Experience->Settings.Buttons.IndexOfByKey(K);
			if(SwapIndex!=INDEX_NONE)
			{
				bBinding=false;
				if(Active.Current().Item!=SwapIndex) Ask(EPrompt::Swap);
			}
			else Error=TEXT("Choose A, B, X, Y, LB, RB, L3 or R3.");
		}
	}
	else if(IsEditing()) Edit(PC,K);
	else if(K==EKeys::Escape)
	{
		if(!IsConfirming()) return Leave(PC,false);
		Answer=0;
		return Confirm(PC);
	}
	else if(K==EKeys::Enter) return Select(PC);
	else
	{
		const bool bUp=K==EKeys::Up || K==EKeys::MouseScrollUp;
		const bool bDown=K==EKeys::Down || K==EKeys::MouseScrollDown;
		if(IsConfirming())
		{
			if(bDown || K==EKeys::Right) Answer=FMath::Min(Answer+1,Prompt==EPrompt::Pending ? 2 : 1);
			if(bUp || K==EKeys::Left) Answer=FMath::Max(Answer-1,0);
		}
		else if(K==EKeys::Gamepad_Special_Right) return Leave(PC,true);
		else if(bUp || bDown) Focus(PC,(GetSelection()+Active.Rows.Num()+(bUp ? -1 : 1))%Active.Rows.Num());
		else if(K==EKeys::Left || K==EKeys::Right) Adjust(PC,K==EKeys::Left ? -1 : 1);
		else if((K==EKeys::R || K==EKeys::Gamepad_FaceButton_Top) && Active.Page==EPage::Fields)
		{
			const auto T=PC.GetTuning();
			T->Reset(T->Fields()[Active.Current().Item].Key);
			bBikeDirty=true;
		}
	}
	return ERideChoice::None;
}

FString FRideMenu::Value(ARiderController& PC,const FRow& R) const
{
	using namespace RideMenuUI;
	auto Percent=[](float V){return FString::Printf(TEXT("%.0f%%"),100.f*V);};
	const auto& P=PC.Experience->Settings;
	const auto T=PC.GetTuning();
	const int32 I=R.Item;
	switch(R.Kind)
	{
	case EKind::UI:
	{
		const auto& O=Garage05::Options();
		if (I==2) return FString::Printf(TEXT("%d%%"),O.Text);
		if (I==3) return O.Pad ? TEXT("PlayStation") : TEXT("Standard");
		return (I==0 ? O.Reduced : O.Contrast) ? TEXT("On") : TEXT("Off");
	}
	case EKind::Finish: return bIceDraft ? TEXT("Ice Fluo") : TEXT("Graphite");
	case EKind::Field:
		{
			const auto& F=T->Fields()[I];
			return Units(F,T->Get(F.Key));
		}
	case EKind::Control:
		{
			const auto& L=Controls[I];
			if(!L.Member) return P.bInvert ? TEXT("On") : TEXT("Off");
			if(L.Unit[0]=='%') return Percent(P.*L.Member);
			return FString::Printf(TEXT("%.2f%s"),P.*L.Member,L.Unit);
		}
	case EKind::Bind: return Button(P.Buttons[I]);
	case EKind::Link:
		if(Active.Page==EPage::Graphics && CountyGraphics::Graphics01() && R.Id=="Rendering")
			return CountyGraphics::PresetName(Draft.Preset);
		return FString();
	case EKind::Graphic: return CountyGraphics::Readout(Draft,CountyGraphics::Fields()[I]);
	case EKind::Environment: return Percent(P.EnvironmentMix[I]);
	case EKind::Engine: return Percent(FAudioV2Settings::Get().*AudioV2Menu::Channels[I].Member);
	case EKind::Voice: return FAudioV2Settings::Get().bEnabled ? TEXT("Custom") : TEXT("Original");
	case EKind::Audio: return Percent(P.*Mix[I].Member);
	default: return FString();
	}
}

void FRideMenu::Draw(ARiderController& PC,AHUD& HUD,UCanvas& Canvas,bool bPad,bool bLost)
{
	using namespace RideMenuUI;
	const float W=Canvas.SizeX,H=Canvas.SizeY;
	if(W<=0 || H<=0 || Active.Rows.IsEmpty()) return;
	Scale=FMath::Min(W/1600.f,H/900.f);
	Left=(W-1600.f*Scale)*.5f;
	Top=(H-900.f*Scale)*.5f;
	const bool Garage=Garage05::On();
	const FCard Card(FMath::Min(Active.Rows.Num(),Visible));
	if(Garage && Active.Page==EPage::Main)
	{
		const FVector2D Half=FVector2D(141.+.54*(Garage05::Options().Text-100),Card.Step*3.5)*Scale;
		GarageBounds=FBox2D(FVector2D(W,H)*.5-Half,FVector2D(W,H)*.5+Half);
	}
	float X=0,Y=0;
	if(PC.GetMousePosition(X,Y))
	{
		const FVector2D Mouse(X,Y);
		if(!bPad && !bBinding && !bLost && LastMouse.X>=0 && Mouse!=LastMouse)
		{
			const int32 I=Hit(Mouse);
			if(I>=0)
			{
				if(IsEditing()) Cursor=I;
				else if(IsConfirming()) Answer=I;
				else if(I!=GetSelection()) { Focus(PC,I); Notice.Reset(); Error.Reset(); }
			}
		}
		LastMouse=Mouse;
	}

	const auto& P=PC.Experience->Settings;
	const auto T=PC.GetTuning();
	const auto G=CountyGraphics::Current();
	const auto Page=Active.Page;
	const auto& R=Active.Current();
	const auto Id=R.Id;
	const auto Selected=GetSelection();
	FLinearColor Navy(.005f,.022f,.028f),Panel(.006f,.021f,.029f,.956f),Mint(.065f,.91f,.68f),
		Ice(.94f,.99f,1),Dim(.52f,.67f,.73f),Amber(1,.58f,.14f),Rule(.31f,.51f,.56f,.32f);
	if(Garage)
	{
		// One backdrop for the whole stack, independent of depth and selection.
		CountyCartography::FArt(Canvas,Scale).Box({0,0},{double(W),double(H)},FLinearColor(.002f,.006f,.008f,.54f));
		Panel=FLinearColor::FromSRGBColor(FColor(252,246,228));
		Ice=Garage05::Options().Contrast ? FLinearColor::Black : FLinearColor::FromSRGBColor(FColor(20,36,38));
		Mint=Amber=FLinearColor::FromSRGBColor(FColor(176,57,21));
		Dim=FLinearColor(.06f,.09f,.09f); Rule=FLinearColor(.04f,.06f,.05f,.16f);
		if(Page==EPage::Main && !IsConfirming())
		{
			using V=FVector2D;
			CountyCartography::FArt List(Canvas,Scale);
			const V Size=GarageBounds.GetSize(), Pad(18*List.S,18*List.S);
			const double Row=Size.Y/7.;
			List.Panel(GarageBounds.Min-Pad,Size+2.*Pad,16*Scale,Panel);
			for(int32 I=1;I<7;++I) List.Box(GarageBounds.Min+V(12*Scale,I*Row),V(Size.X-24*Scale,1.),Rule);
			List.Panel(GarageBounds.Min+V(0,Motion.Step(Selected,.188)*Row+2*Scale),V(Size.X,Row-4*Scale),8*Scale,FLinearColor::FromSRGBColor(FColor(252,99,45)));
			for(int32 I=0;I<7;++I)
				List.Label(Active.Rows[I].Label,GarageBounds.Min+V(Size.X*.5,(I+.5)*Row),.15*Garage05::Options().Text,Ice,.5);
			return;
		}
	}
	const auto SelectedFill=Garage05::On()?FLinearColor::FromSRGBColor(FColor(252,99,45)):Mint;
	if(Garage05::On()) Navy=Ice;
	CountyCartography::FArt Art(Canvas,Scale);
	float OffsetX=0.f;
	auto Pos=[&](double A,double B){return FVector2D(Left+(A+OffsetX)*Scale,Top+B*Scale);};
	auto Box=[&](float A,float B,float Width,float Height,FLinearColor Ink,float Radius=0)
	{
		if(Radius>0) Art.Panel(Pos(A,B),FVector2D(Width,Height)*Scale,Radius*Scale,Ink);
		else Art.Box(Pos(A,B),FVector2D(Width,Height)*Scale,Ink);
	};
	auto Line=[&](float A,float B,float C,float D,FLinearColor Ink,float Thick=2)
	{
		Art.Line(Pos(A,B),Pos(C,D),Thick*Scale,Ink);
	};
	auto Text=[&](const FString& S,float A,float B,float Pt,FLinearColor Ink,bool bBold=false,bool bCenter=false,float Limit=0)
	{
		const auto Style=bBold ? TEXT("Bold") : TEXT("Regular");
		if(Garage05::On()) Pt*=Garage05::Options().Text*.01f;
		if(Limit>0) Pt*=FMath::Min(1.,Limit*Scale/FMath::Max(1.,Art.Measure(S,Pt,Style).X));
		Art.Label(S,Pos(A,B),Pt,Ink,bCenter ? .5 : 0.,Style);
	};
	auto Chip=[&](const FString& Caption,float A,float B,float Width)
	{
		Box(A,B-16,Width,32,Garage05::On()?Rule:FLinearColor(.035f,.115f,.13f),6);
		Text(Caption,A+Width/2,B,12,Mint,true,true,Width-6);
	};
	auto Copy=[&](FString S,float A,float B,float Width,int32 Lines,FLinearColor Ink)
	{
		S.ReplaceInline(TEXT("\n"),TEXT(" "));
		S.ReplaceInline(TEXT("\r"),TEXT(" "));
		for(int32 I=0;I<Lines && !S.IsEmpty();++I)
		{
			int32 N=FMath::Min(S.Len(),100);
			while(N>1 && Art.Measure(S.Left(N),Garage?Garage05::Options().Text*.15:15.,TEXT("Regular")).X>Width*Scale) --N;
			if(N<S.Len())
			{
				int32 Space;
				if(S.Left(N).FindLastChar(' ',Space) && Space>0) N=Space;
			}
			Text(S.Left(N)+(I+1==Lines && N<S.Len() ? TEXT("...") : TEXT("")),A,B+29*I,15,Ink,false,false,Width);
			S.RightChopInline(N);
			S.TrimStartInline();
		}
	};

	if(!Garage || (!IsConfirming() && !IsEditing() && Page!=EPage::Main))
	{
		const bool bFinish=R.Kind==EKind::Finish;
		if(!Garage) HUD.DrawRect(FLinearColor(.002f,.006f,.012f,bFinish ? 0.f : Page==EPage::Fields ? .12f : .34f),0,0,W,H);
		const int32 Count=Active.Rows.Num();
		const float StartY=Garage?Card.Start+86.f:RowStart, Pitch=Garage?Card.Step:RowHeight;
		OffsetX=ListOffset();
		if(Garage)
		{
			Box(70,Card.Start,616,Card.Height,Panel,16);
			Text(Active.Title,110,Card.Start+43,25,Ice,true,false,Count>Visible?415:520);
			Box(110,Card.Start+75,536,1,Rule);
			const float Tail=StartY+Pitch*FMath::Min(Count,Visible);
			Box(110,Tail+6,536,1,Rule);
			if(Count>Visible)
			{
				Text(FString::Printf(TEXT("%d / %d"),Selected+1,Count),604,Card.Start+43,13,Dim,true,true,94);
				Box(672,StartY,3,Visible*Pitch,Rule);
				Box(672,StartY+Visible*Pitch*Active.First/Count,3,Visible*Pitch*Visible/Count,Mint);
			}
		}
		else
		{
			Box(70,48,616,804,Panel,16);
			Box(103,48,104,4,Mint);
			Line(112,101,129,82,Mint,3);
			Line(129,82,148,101,Mint,3);
			Line(141,93,151,83,Mint,3);
			Line(151,83,167,101,Mint,3);
			Box(141,78,5,5,Amber);
			FString Trail=Parents.IsEmpty() ? TEXT("FLINT COUNTY     /     MT-07") : TEXT("PAUSE");
			for(int32 I=1;I<Parents.Num();++I) Trail+=TEXT("   /   ")+Parents[I].Title.ToUpper();
			Text(Trail,186,94,13,Mint,true,false,464);
			Text(Active.Title,110,151,27,Ice,true,false,448);
			if(Count>Visible)
			{
				Text(FString::Printf(TEXT("%d / %d"),Selected+1,Count),604,154,13,Dim,true,true);
				Box(672,202,3,524,Rule);
				Box(672,202+524.f*Active.First/Count,3,524.f*Visible/Count,Mint);
			}
			Box(106,187,544,1,Rule);
		}
		for(int32 I=Active.First;I<FMath::Min(Count,Active.First+Visible);++I)
		{
			const auto& Row=Active.Rows[I];
			const bool Current=I==Selected;
			const float B=StartY+Pitch*(I-Active.First+.5f);
			const bool Channel=Row.Kind==EKind::Environment;
			const bool Graphic=Row.Kind==EKind::Graphic;
			const bool Disabled=Graphic && !CountyGraphics::DisabledReason(CountyGraphics::Fields()[Row.Item],Draft).IsEmpty();
			const auto Option=Value(PC,Row);
			const auto Ink=Current ? Navy : Disabled ? Dim : Ice;
			if(Current) Box(94,B-(Garage?Pitch*.5f-2:24),568,Garage?Pitch-4:48,SelectedFill,Garage?8:7);
			else if(Page==EPage::Main && (Row.Id=="Home" || Row.Id=="Audio")) Box(110,B+26,538,1,Rule);
			bool Modified=false;
			if(Row.Kind==EKind::Field)
			{
				const auto& F=T->Fields()[Row.Item];
				Modified=!FMath::IsNearlyEqual(T->Get(F.Key),T->Default(F.Key));
			}
			if(Graphic)
			{
				const auto Member=CountyGraphics::Fields()[Row.Item].Member;
				Modified=Draft.*Member!=G.*Member;
			}
			if(Row.Kind==EKind::Finish) Modified=bIceDraft!=P.bIceFluo;
			if(Modified) Art.Disc(Pos(106,B),3.2f*Scale,Current ? Navy : Amber);
			Text(Row.Label,118,B,Channel ? 14 : 15,Ink,Current,false,Channel ? 219 : Option.IsEmpty() ? 485 : 309);
			if(Garage && Row.Kind==EKind::Finish)
			{
				Box(364,B-10,38,20,FLinearColor::FromSRGBColor(bIceDraft?FColor(217,222,218):FColor(57,73,89)),4);
				Box(406,B-10,14,20,FLinearColor::FromSRGBColor(bIceDraft?FColor(252,53,21):FColor(16,19,24)),3);
			}
			if(Channel) Chip(PreviewRow()==Row.Item ? TEXT("Stop") : TEXT("Preview"),344,B,86);
			if(!Option.IsEmpty()) Text(Current && bBinding ? FString(TEXT("Press a button")) : Option,540,B,14,Current ? Navy : Disabled ? Dim : Mint,true,true,152);
			if(Adjustable(Row.Kind) && !Disabled)
			{
				Line(451,B-6,445,B,Ink); Line(445,B,451,B+6,Ink);
				Line(629,B-6,635,B,Ink); Line(635,B,629,B+6,Ink);
			}
			else if(Row.Kind==EKind::Link || (Current && Row.Kind==EKind::Action))
			{
				Line(629,B-7,636,B,Ink); Line(636,B,629,B+7,Ink);
			}
		}
		if(!Garage05::On())
		{
			Box(104,757,548,1,Rule);
			Chip(bPad ? (bBinding ? TEXT("Start") : TEXT("B")) : TEXT("Esc"),110,799,57);
			Text(Page==EPage::Main ? TEXT("Resume") : bBinding ? TEXT("Cancel") : TEXT("Back"),179,799,14,Ice);
			if(!bBinding && R.Kind!=EKind::Guide && (R.Kind!=EKind::Graphic || CountyGraphics::DisabledReason(CountyGraphics::Fields()[R.Item],Draft).IsEmpty()))
			{
				const bool Field=R.Kind==EKind::Field,Env=R.Kind==EKind::Environment;
				const bool PadAdjust=Adjustable(R.Kind);
				const FString OK=bPad ? TEXT("A") : TEXT("Enter");
				Chip(PadAdjust ? (bPad ? TEXT("D-pad") : TEXT("<  >")) : OK,Field ? 268 : 300,799,73);
				Text(PadAdjust ? TEXT("Adjust") : Page==EPage::Layout ? TEXT("Reassign") : TEXT("Select"),Field ? 352 : 384,799,14,Ice);
				if(Field || Env || bFinish)
				{
					Chip(Field ? (bPad ? TEXT("Y") : TEXT("R")) : OK,484,799,62);
					Text(Field ? TEXT("Reset") : bFinish ? TEXT("Save") : PreviewRow()==INDEX_NONE ? TEXT("Preview") : TEXT("Stop"),558,799,14,Ice);
				}
			}
		}
		else
		{
			Text(bBinding?TEXT("Cancel"):TEXT("Back"),118,Card.Back,15,Ice,true);
			// Values already live in their rows. Reserve the footer for state that is otherwise hidden.
			FString Status;
			if(R.Kind==EKind::Field)
			{
				const auto& F=T->Fields()[R.Item];
				Text(TEXT("Reset"),395,Card.Back,15,Ice,true);
				Text(TEXT("Factory  ")+Units(F,T->Default(F.Key)),548,Card.Back,13,Dim,false,true,176);
				if(F.Page==ETuningPage::Clutch)
				{
					const float Zone=T->Get(TEXT("BitePullPercent"))-T->Get(TEXT("FullPullPercent"));
					Text(FString::Printf(TEXT("Bite  %.1f%% / %.2f s"),Zone,Zone*.01f*T->Get(TEXT("ClutchReleaseSeconds"))),277,Card.Back,13,Dim,false,true,176);
				}
			}
			else if(bFinish && bIceDraft!=P.bIceFluo) Status=TEXT("Select to save finish");
			else if(Page==EPage::Presets) Status=T->Current().Name;
			else if(Page==EPage::Graphics || Page==EPage::Display)
			{
				if(R.Kind==EKind::Graphic) Status=CountyGraphics::DisabledReason(CountyGraphics::Fields()[R.Item],Draft);
				if(Status.IsEmpty() && Draft!=G) Status=TEXT("Unsaved changes");
			}
			else if(R.Kind==EKind::Environment && (P.Master==0 || P.Environment==0))
				Status=P.Master==0?TEXT("Master volume muted"):TEXT("Environment muted");
			else if(R.Kind==EKind::Engine && !FAudioV2Settings::Get().bEnabled) Status=TEXT("Custom mix off");
			if(!Status.IsEmpty()) Text(Status,447,Card.Back,14,Dim,false,true,390);
		}
		OffsetX=0.f;
		if(Page==EPage::Main)
		{
			const auto* Bike=Cast<AMotorcyclePawn>(PC.GetPawn());
			if(!Garage05::On() && Bike && Bike->IsCounty())
			{
				const auto& Edges=FCounty::Get().Edges;
				const int32 Index=Bike->CountyPosition().Edge;
				if(Bike->CountyPosition().bValid && Edges.IsValidIndex(Index))
				{
					Box(1060,725,470,127,Panel,12);
					Box(1060,743,5,91,Amber);
					Text(G.Cycle ? FString(TEXT("DAY / NIGHT CYCLE")) : FString(CountyGraphics::LightName(G.Light)).ToUpper(),1096,761,13,Amber,true);
					Text(Bike->AtMotorWorks() ? FString(TEXT("Flint River Motor Works")) : Edges[Index].Name,1096,807,21,Ice,true);
				}
			}
		}
		else if(!Garage && bFinish)
		{
			// Keep the motorcycle visible beneath a compact paint and wheel sample.

			Box(926,156,604,121,Panel,16);
			const auto Paint=bIceDraft ? FColor(217,222,218) : FColor(57,73,89);
			const auto Rim=bIceDraft ? FColor(252,53,21) : FColor(16,19,24);
			Box(960,186,75,61,FLinearColor::FromSRGBColor(Paint),7);
			Box(1042,186,25,61,FLinearColor::FromSRGBColor(Rim),5);
			Text(Value(PC,R),1090,197,21,Ice,true);
			Text(bIceDraft==P.bIceFluo ? TEXT("Cycle camera before pausing for a full view.") :
				TEXT("Preview only. Save before leaving this row."),1090,236,14,Mint,false,false,413);
		}
		else if(Page==EPage::Layout)
		{
			const bool Fixed=R.Kind==EKind::Bind;
			const int32 Lines=(Fixed || Id=="MapGuide")?8:Id=="Menus"?9:Id=="Keyboard"?13:12;
			const float GuideHeight=Garage?(Fixed?96.f:56.f)+Lines*40.f:697.f;
			const float GuideTop=Garage?(900.f-GuideHeight)*.5f:155.f;
			Box(728,GuideTop,802,GuideHeight,Panel,16);
			float YPos=GuideTop+(Garage?85.f:99.f);
			auto Pair=[&](const TCHAR* Keys,const TCHAR* Description)
			{
				Text(Keys,772,YPos,14,Mint,true,false,234);
				Text(Description,1020,YPos,15,Ice,false,false,460);
				YPos+=Garage?40:42;
			};
			if(Fixed) Text(TEXT("Fixed inputs"),772,GuideTop+42,16,Ice,true);
			else if(!Garage) Text(R.Label.ToUpper(),772,203,15,Amber,true);
			else YPos=GuideTop+48.f;
			if(R.Kind==EKind::Bind)
			{
				Pair(TEXT("Left stick"),TEXT("Steer"));
				Pair(TEXT("Right stick"),TEXT("Look around"));
				Pair(TEXT("RT   /   LT"),TEXT("Throttle   /   Front brake"));
				Pair(TEXT("D-pad up   /   down"),TEXT("Shift weight forward   /   back"));
				Pair(TEXT("D-pad left   /   right"),TEXT("Signal left / right. Tap again to cancel."));
				Pair(TEXT("Start"),TEXT("Pause"));
				if(Garage) Pair(TEXT("Tap Back"),TEXT("Start engine"));
				else
				{
					if(!FireTower::Enabled()) Pair(TEXT("Tap Back"),TEXT("Open the map on release"));
					Pair(TEXT("Hold Back, tap X"),TEXT("Start engine or rearm after releasing inputs"));
				}
				Pair(TEXT("Hold Back, tap B"),TEXT("Stop engine"));
				if(!Garage)
					Copy(TEXT("The physical X and B buttons keep these functions after a swap."),772,664,704,2,Dim);
			}
			else if(Id=="MapGuide" && Garage05::On())
			{
				Pair(TEXT("Pause   /   Map"),TEXT("Open Survey"));
				Pair(TEXT("Left stick"),TEXT("Pan or browse index results"));
				Pair(TEXT("LT   /   RT"),TEXT("Zoom out   /   in"));
				Pair(TEXT("Y   /   LB"),TEXT("Center on bike   /   toggle legend"));
				Pair(TEXT("X"),TEXT("Open index, then press again to search"));
				Pair(TEXT("D-pad"),TEXT("Change category or move between letters"));
				Pair(TEXT("A"),TEXT("Select a result or type a letter"));
				Pair(TEXT("B"),TEXT("Go back or close Survey"));
			}
			else if(Id=="MapGuide")
			{
				Pair(TEXT("Left stick"),TEXT("Pan the map"));
				Pair(TEXT("RT   /   LT"),TEXT("Zoom in   /   out"));
				Pair(TEXT("D-pad"),TEXT("Select a destination in that direction"));
				Pair(TEXT("LB   /   RB"),TEXT("Previous   /   next destination"));
				Pair(TEXT("X   /   Y"),TEXT("Fit county   /   recenter on motorcycle"));
				Pair(TEXT("R3"),TEXT("Toggle reduced motion"));
				Pair(TEXT("A"),TEXT("Choose destination"));
				Pair(TEXT("Left   /   right, A"),TEXT("Choose Cancel or Travel, then confirm"));
				Pair(TEXT("B"),TEXT("Cancel selection or close map"));
				Pair(TEXT("Tap Back"),TEXT("Close map"));
			}
			else if(Id=="Menus")
			{
				Pair(TEXT("D-pad or left stick"),TEXT("Navigate"));
				Pair(TEXT("Left   /   right"),TEXT("Adjust values. Hold to repeat."));
				Pair(TEXT("A"),TEXT("Select or toggle an environment preview"));
				Pair(TEXT("B"),TEXT("Back"));
				Pair(TEXT("Start"),TEXT("Resume outside prompts and text entry"));
				Pair(TEXT("Y"),TEXT("Reset a single motorcycle value"));
				Pair(TEXT("A on a binding"),TEXT("Press the new button and confirm the swap"));
				Pair(TEXT("Start while binding"),TEXT("Cancel the reassignment"));
				Pair(TEXT("A   /   X   /   Y"),TEXT("Type   /   erase   /   finish text"));
			}
			else if(Id=="Keyboard")
			{
				Pair(TEXT("I   /   K"),Garage05::On()?TEXT("Start engine   /   stop engine"):TEXT("Start or rearm   /   stop engine"));
				Pair(TEXT("W   /   T"),TEXT("Throttle   /   light throttle"));
				Pair(TEXT("A   /   D"),TEXT("Steer left   /   right"));
				Pair(TEXT("Space   /   S"),TEXT("Front   /   rear brake. Hold Shift for light braking."));
				Pair(TEXT("C"),TEXT("Hold clutch"));
				Pair(TEXT("X   /   Z"),TEXT("Pause clutch release   /   quick release"));
				Pair(TEXT("E   /   Q"),TEXT("Shift up   /   down"));
				Pair(TEXT("U   /   J"),TEXT("Shift weight forward   /   back"));
				Pair(TEXT("Arrows   /   V"),TEXT("Look around   /   cycle camera"));
				Pair(TEXT("L   /   comma, period"),TEXT("High beam   /   left and right signals"));
				if(FireTower::Enabled()) Pair(TEXT("R   /   Home"),TEXT("Recover   /   return to start"));
				else Pair(TEXT("R   /   N   /   Home"),TEXT("Recover   /   next station   /   return to start"));
				Pair(TEXT("H   /   F1"),TEXT("Show or hide HUD   /   restore lit view"));
				if(FireTower::Enabled() && !Garage05::On()) Pair(TEXT("Esc"),TEXT("Pause"));
				else Pair(TEXT("Esc   /   M"),TEXT("Pause   /   map"));
			}
			else
			{
				if(Garage05::On())
				{
					Pair(TEXT("M"),TEXT("Open or close Survey"));
					Pair(TEXT("Arrows   /   drag"),TEXT("Pan the map"));
					Pair(TEXT("+   /   -   /   wheel"),TEXT("Zoom in or out"));
					Pair(TEXT("Home   /   L"),TEXT("Center on bike   /   toggle legend"));
					Pair(TEXT("F"),TEXT("Open index, then type to search"));
					Pair(TEXT("Enter"),TEXT("Center on a result"));
				}
				else if(!FireTower::Enabled())
				{
					Pair(TEXT("M"),TEXT("Open or close map"));
					Pair(TEXT("Arrows   /   drag"),TEXT("Pan the map"));
					Pair(TEXT("+   /   -   /   wheel"),TEXT("Zoom in or out"));
					Pair(TEXT("PgUp   /   PgDn"),TEXT("Previous   /   next destination"));
					Pair(TEXT("X   /   Y"),TEXT("Fit county   /   recenter"));
					Pair(TEXT("F6   /   O"),TEXT("Reduced motion   /   overlay"));
					Pair(TEXT("Enter"),TEXT("Choose, then use left or right and confirm"));
				}
				Pair(TEXT("Esc   /   right click"),TEXT("Cancel or go back"));
				Pair(TEXT("Arrows or WASD"),TEXT("Move and adjust in menus"));
				Pair(TEXT("Enter   /   Space"),TEXT("Select or toggle an environment preview"));
				Pair(TEXT("R"),TEXT("Reset one motorcycle setting"));
				Pair(TEXT("F2   /   F3"),TEXT("Motorcycle tuning   /   telemetry"));
				Pair(TEXT("F4   /   F5"),TEXT("Hardware tools   /   graphics"));
			}
		}
		else if(Page==EPage::Icons)
		{
			const float Offset=Garage?(900.f-326.f)*.5f-320.f:0;
			Box(728,(Garage?320:180)+Offset,802,Garage?326:540,Panel,16);
			if(!Garage) Text(TEXT("ON THE ROAD"),775,230+Offset,14,Amber,true);
			if(!Garage) Text(R.Label,775,291+Offset,26,Ice,true);
			Copy(R.Help,775,350+Offset,700,2,Dim);
			const auto Event=Id=="Lock" ? WheelIndicators::EEvent::Lock : Id=="Spin" ? WheelIndicators::EEvent::Spin : WheelIndicators::EEvent::Lift;
			for(int32 I=0;I<2;++I)
			{
				const auto A=947+I*355;
				Art.Flush();
				WheelIndicators::Draw(Canvas,Left+(A-130)*Scale,Top+(428+Offset)*Scale,2.6f*Scale,!I,Event);
				Text(!I ? TEXT("Front") : TEXT("Rear"),A,627+Offset,16,Mint,true,true);
			}
		}
		else if(!Garage)
		{
			const bool Display=Page==EPage::Graphics || Page==EPage::Display;
			const bool Field=R.Kind==EKind::Field;
			const bool Helmet=Field && T->Fields()[R.Item].Page==ETuningPage::Helmet;
			const auto V=Value(PC,R);
			const bool Compact=Page==EPage::Controls || Page==EPage::Audio || Page==EPage::EngineMix ||
				Page==EPage::EnvironmentMix || Page==EPage::Library || Page==EPage::Import;
			const float Height=Helmet || Compact ? 327.f : 437.f;
			const float Base=Helmet ? 525.f : 465.f-Height*.5f;
			Box(728,Base,802,Height,Panel,16);
			Text(V.IsEmpty() ? *Active.Title.ToUpper() : *R.Label.ToUpper(),772,Base+48,14,Amber,true,false,700);
			Text(V.IsEmpty() ? R.Label : V,772,Base+108,28,Ice,true,false,700);
			FString Help=R.Help;
			float Fill=-1.f;
			FString Detail;
			if(Field)
			{
				const auto& F=T->Fields()[R.Item];
				Fill=(T->Get(F.Key)-F.Min)/(F.Max-F.Min);
				Detail=TEXT("Factory    ")+Units(F,T->Default(F.Key));
				if(F.Page==ETuningPage::Clutch)
				{
					const float Bite=T->Get(TEXT("BitePullPercent")),Full=T->Get(TEXT("FullPullPercent"));
					Box(772,Base+335,702,12,Rule);
					Box(772+(100-Bite)*7.02f,Base+335,(Bite-Full)*7.02f,12,Mint);
					Text(TEXT("Pulled"),772,Base+378,13,Dim);
					Text(FString::Printf(TEXT("Friction zone    %.1f%%    /    %.2f s"),Bite-Full,(Bite-Full)*.01f*T->Get(TEXT("ClutchReleaseSeconds"))),1123,Base+378,14,Mint,true,true);
					Text(TEXT("Released"),1392,Base+378,13,Dim);
				}
				else if(!Helmet) Text(F.Page==ETuningPage::Road ? TEXT("Adjust while stopped. Use F3 to compare tire response.") : TEXT("Changes preview live and save when leaving Motorcycle Settings."),772,Base+361,14,Dim);
			}
			if(Page==EPage::Bike || Page==EPage::Presets)
			{
				Detail=FString::Printf(TEXT("%s     /     %d changed from factory"),*T->Current().Name,T->Changes());
				if(Id=="Notes") Copy(T->Current().Notes.IsEmpty() ? TEXT("No notes yet.") : T->Current().Notes,772,Base+319,704,3,Dim);
				else Text(TEXT("Changes save when leaving Motorcycle Settings."),772,Base+359,14,Dim);
			}
			if(Display)
			{
				Detail=G==Draft ? TEXT("No pending changes") : TEXT("Pending changes    /    Apply & Save to keep them");
				Text(CountyGraphics::Adapter(),772,Base+370,14,Dim,true,false,700);
				if(R.Kind==EKind::Graphic)
				{
					const auto& F=CountyGraphics::Fields()[R.Item];
					Help=CountyGraphics::Description(Draft,F);
					if(F.Member==&CountyGraphics::FSettings::Preset && Draft.Preset!=4) Help+=bPad ? TEXT(" Press A to reapply.") : TEXT(" Press Enter to reapply.");
					else if(F.High-F.Low>4 && F.Member!=&CountyGraphics::FSettings::Resolution && F.Member!=&CountyGraphics::FSettings::FrameLimit)
						Fill=float(Draft.*F.Member-F.Low)/(F.High-F.Low);
					if(CountyGraphics::Graphics01() && Draft.*F.Member!=G.*F.Member)
						Detail=TEXT("Current    ")+CountyGraphics::Readout(G,F)+TEXT("      /      Apply & Save to keep changes");
				}
			}
			if(Page==EPage::Controls) Detail=TEXT("Saved automatically on this device.");
			if(Page==EPage::Audio) Detail=TEXT("Adjust levels here or open a mix to balance individual sounds.");
			if(R.Kind==EKind::Control || R.Kind==EKind::Audio)
			{
				const auto& L=R.Kind==EKind::Control ? Controls[R.Item] : Mix[R.Item];
				if(L.Member) Fill=(P.*L.Member-L.Min)/(L.Max-L.Min);
			}
			if(R.Kind==EKind::Environment)
			{
				Fill=P.EnvironmentMix[R.Item]*.5f;
				if(P.Master==0 || P.Environment==0) Detail=TEXT("Muted. Raise Master volume and Environment in Audio.");
				else if(Fill==0) Detail=TEXT("This channel is muted.");
				else Detail=bPreview ? TEXT("Preview looping. Adjust the level as you listen.") : TEXT("Preview one sound at a time. Default level    100%");
			}
			if(R.Kind==EKind::Voice) Detail=TEXT("Saved locally. Resume to hear your selection.");
			if(R.Kind==EKind::Engine)
			{
				Fill=FAudioV2Settings::Get().*AudioV2Menu::Channels[R.Item].Member*.5f;
				Detail=FAudioV2Settings::Get().bEnabled ? TEXT("Resume to hear your mix.") : TEXT("Choose Custom to hear your changes.");
			}
			Box(772,Base+164,702,Fill>=0 ? 5 : 1,Rule);
			if(Fill>0) Box(772,Base+164,702*Fill,5,Mint);
			Copy(Help,772,Base+210,702,2,Ice);
			Text(Detail,772,Base+281,14,Mint,true,false,700);
		}
	}
	if(!IsEditing() && (bLost || !Error.IsEmpty() || !Notice.IsEmpty()))
	{
		Box(Garage?399:728,Garage?16:48,802,Garage?62:86,Panel,12);
		const auto Message=!Error.IsEmpty() ? Error : !Notice.IsEmpty() ? Notice : FString(TEXT("Controller disconnected. Reconnect or use the keyboard."));
		Text(Message,Garage?429:758,Garage?47:91,15,!Error.IsEmpty() || bLost ? Amber : Mint,true,false,740);
	}
	if(IsEditing())
	{
		if(!Garage) Box(-Left/Scale,-Top/Scale,W/Scale,H/Scale,FLinearColor(0,0,0,.68f));
		Box(354,164,892,600,Panel,18);
		Text(Editing=="Save" ? TEXT("Name your preset") : TEXT("Session notes"),404,229,23,Ice,true);
		Chip(bPad ? TEXT("B   Cancel") : TEXT("Esc   Cancel"),1030,229,170);
		Box(401,267,798,96,Garage05::On()?Rule:Navy,8);
		if(Buffer.Len()>CharsPerPage)
		{
			Chip(bPad ? TEXT("LB   Prev") : TEXT("PgUp"),795,229,101);
			Chip(bPad ? TEXT("RB   Next") : TEXT("PgDn"),910,229,101);
		}
		const int32 End=Buffer.Len()-TextPage*CharsPerPage;
		const FString Slice=Buffer.Left(End).Right(CharsPerPage).Replace(TEXT("\r"),TEXT(" ")).Replace(TEXT("\n"),TEXT(" "));
		Text(Slice.Left(30)+(Slice.Len()<=30 && !TextPage ? TEXT("|") : TEXT("")),418,294,15,Mint,false,false,747);
		if(Slice.Len()>30) Text(Slice.Mid(30)+(TextPage ? TEXT("") : TEXT("|")),418,332,15,Mint,false,false,740);
		const FString Counter=TextPage ? FString::Printf(TEXT("%d - %d"),End-Slice.Len()+1,End) :
			FString::Printf(TEXT("%d / %d"),Buffer.Len(),Editing=="Save" ? 48 : 4096);
		Text(Counter,1126,333,11,Dim,true,true,102);
		for(int32 I=0;I<45;++I)
		{
			const int32 Size=I>=40 ? 160 : 80;
			const int32 A=400+I%10*Size,B=386+I/10*60;
			Box(A+3,B+3,Size-6,54,I==Cursor ? SelectedFill : Rule,6);
			Text(Letter(I),A+Size/2,B+30,16,I==Cursor ? Navy : Ice,true,true);
		}
		Text(!Error.IsEmpty() ? Error : bPad ? TEXT("A   Type      X   Erase      Y   Finish") : TEXT("Type or click to enter text      Shift   Case      Enter   Finish"),800,723,14,!Error.IsEmpty() ? Amber : Dim,true,true,800);
	}
	if(IsConfirming())
	{
		const int32 N=Prompt==EPrompt::Pending ? 3 : 2;
		const float Start=800.f-156*N;
		if(!Garage) Box(-Left/Scale,-Top/Scale,W/Scale,H/Scale,FLinearColor(0,0,0,.68f));
		FString Question,Help,Confirm;
		switch(Prompt)
		{
		case EPrompt::Home:
			Question=TEXT("Return to start?");
			Help=FireTower::Enabled() ? (Garage05::On() ? TEXT("Return to the original highway starting point.") : TEXT("Reset at the start of this mountain ride.")) : TEXT("Leave this location and reset at the trading post.");
			Confirm=TEXT("Return"); break;
		case EPrompt::Title:
			Question=TEXT("End this ride?"); Confirm=TEXT("Main menu"); break;
		case EPrompt::Exit:
			Question=TEXT("Exit the simulator?"); Confirm=TEXT("Exit"); break;
		case EPrompt::Restore:
			Question=TEXT("Restore controls?"); Help=TEXT("Replace all gamepad settings and button assignments."); Confirm=TEXT("Restore"); break;
		case EPrompt::RestoreMix:
			Question=TEXT("Restore default mix?"); Help=TEXT("Enable Custom and reset its six gains to 100%."); Confirm=TEXT("Restore"); break;
		case EPrompt::RestoreEnvironment:
			Question=TEXT("Restore environment mix?"); Help=TEXT("Reset only the nine environment channels to 100%."); Confirm=TEXT("Restore"); break;
		case EPrompt::Swap:
			Question=TEXT("Swap two buttons?");
			Help=FString::Printf(TEXT("%s  %s     /     %s  %s"),Button(P.Buttons[SwapIndex]),Action[R.Item],Button(P.Buttons[R.Item]),Action[SwapIndex]);
			Confirm=TEXT("Swap"); break;
		case EPrompt::Factory:
			Question=TEXT("Reset motorcycle?"); Help=TEXT("Restore factory settings and clear session notes."); Confirm=TEXT("Reset"); break;
		case EPrompt::Overwrite:
			Question=TEXT("Replace this preset?"); Help=Buffer; Confirm=TEXT("Overwrite"); break;
		case EPrompt::Pending:
			Question=TEXT("Keep display changes?"); Confirm=TEXT("Apply & Save"); break;
		case EPrompt::VideoMode:
			Question=TEXT("Keep this display mode?");
			Help=FString::Printf(TEXT("Reverting in %d seconds."),CountyGraphics::Video::Seconds());
			Confirm=TEXT("Keep & Save"); break;
		default: break;
		}
		const bool Brief=Help.IsEmpty();
		Box(Start-35,Brief?367:305,312*N+70,Brief?228:290,Panel,14);
		if(!Garage) Box(Start+10,Brief?367:305,128,4,Amber);
		Text(Question,Start+10,Brief?426:367,26,Ice,true,false,312*N-20);
		if(!Brief) Text(Help,Start+10,431,15,Dim,false,false,312*N-20);
		for(int32 I=0;I<N;++I)
		{
			const float A=Start+I*312+10;
			Box(A,488,292,62,I==Answer ? (Garage05::On()?SelectedFill:I?Amber:Mint) : Rule,7);
			Text(!I ? TEXT("Cancel") : I==1 ? *Confirm : TEXT("Discard"),A+146,519,15,I==Answer ? Navy : Ice,true,true);
		}
		Text(bPad ? TEXT("D-pad to choose      A to select      B to cancel") : TEXT("Arrows to choose      Enter to select      Esc to cancel"),800,571,12,Dim,false,true);
	}
}
