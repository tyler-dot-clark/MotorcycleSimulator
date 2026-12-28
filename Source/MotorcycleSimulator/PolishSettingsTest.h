#pragma once
#if WITH_DEV_AUTOMATION_TESTS

#include "AssistedRide.h"
#include "CountyGraphics.h"
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "PlayerExperience.h"
#include "RiderController.h"
#include "SRideTuning.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Input/SSlider.h"

namespace PolishSettingsTest
{
	inline TSharedPtr<SWidget> FindTagged(const TSharedRef<SWidget>& Root,FName Tag)
	{
		if (Root->GetTag()==Tag) return Root;
		auto* Children=Root->GetChildren();
		for (int32 I=0; I<Children->Num(); ++I)
			if (auto Found=FindTagged(Children->GetChildAt(I),Tag)) return Found;
		return nullptr;
	}

	inline bool Matches(const FTuningPreset& Left,const FTuningPreset& Right)
	{
		return Left.Name==Right.Name && Left.Notes==Right.Notes && Left.Values.OrderIndependentCompareEqual(Right.Values);
	}
}

// Exercise the real pause input path in a stopped, fresh CountyTest ride. Errors
// stop the sequence immediately so bad focus can never trigger another action.
inline bool VerifyPolishSettings(ARiderController& PC,AMotorcyclePawn& Bike)
{
	using namespace PolishSettingsTest;
	const auto T=PC.GetTuning();
	if (!FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) || !T ||
		!FPaths::IsUnderDirectory(T->Directory(),FPaths::ProjectSavedDir()/TEXT("Automation/Tuning")) ||
		!PC.Experience || PC.Experience->IsOpen() || T->Changes() || !T->List().IsEmpty())
	{
		UE_LOG(LogTemp,Error,TEXT("PolishSettings requires a fresh automated riding profile"));
		return false;
	}
	const auto& E=*PC.Experience;
	const auto& Menu=E.Menu;
	const auto Preferences=E.Settings;
	const auto Original=CountyGraphics::Current();
	const auto Factory=T->Current();
	const int32 Resets=Bike.GetResetCount();
	const auto Steps=Bike.GetRide().Clock.Total.Executed;
	const auto Pose=Bike.GetActorTransform();
	const FTuningStore Store(T->Directory(),T->GetSchema());
	auto Fail=[&](const TCHAR* Reason,FName Expected=NAME_None)
	{
		UE_LOG(LogTemp,Error,TEXT("PolishSettings FAIL %s expected=%s selected=%s screen=%d confirm=%d editing=%d status=%s"),
			Reason,*Expected.ToString(),*Menu.SelectedId().ToString(),int32(E.Screen),Menu.IsConfirming(),Menu.IsEditing(),*T->Message());
		return false;
	};
	if (!CountyGraphics::VerifyFields(Bike)) return Fail(TEXT("graphics registry or mirror schedule"));

	const FKey A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right,Y=EKeys::Gamepad_FaceButton_Top;
	const FKey Start=EKeys::Gamepad_Special_Right,Right=EKeys::Gamepad_DPad_Right,Left=EKeys::Gamepad_DPad_Left;
	auto Tap=[&](FKey Key)
	{
		PC.InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Pressed,1.f));
		PC.InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Released,0.f));
	};
	auto Focus=[&](FName Id)
	{
		if (E.Screen!=FPlayerExperience::EScreen::Pause || Menu.IsEditing() || Menu.IsConfirming() || Menu.IndexOf(Id)==INDEX_NONE)
			return Fail(TEXT("missing setting"),Id);
		for (int32 N=Menu.Ids().Num(); N>0 && Menu.SelectedId()!=Id; --N) Tap(EKeys::Gamepad_DPad_Down);
		return Menu.SelectedId()==Id || Fail(TEXT("unreachable setting"),Id);
	};
	auto Select=[&](FName Id)
	{
		if (!Focus(Id)) return false;
		Tap(A);
		return true;
	};
	auto Pause=[&]()
	{
		if (E.IsOpen()) return Fail(TEXT("expected ride"));
		Tap(Start);
		return (E.Screen==FPlayerExperience::EScreen::Pause && Menu.SelectedId()=="Resume") || Fail(TEXT("pause entry"));
	};

	if (!Pause() || !Select("Bike")) return false;
	struct FCategory { ETuningPage Page; FName Id; };
	const FCategory Categories[]={{ETuningPage::Drive,"Drive"},{ETuningPage::Clutch,"Clutch"},{ETuningPage::Wheels,"Wheels"},
		{ETuningPage::Road,"Road"},{ETuningPage::Handling,"Handling"},{ETuningPage::Helmet,"Helmet"}};
	TSet<FName> Tunables;
	const bool bHadSession=T->HasSession();
	for (const auto& Category : Categories)
	{
		const bool bEligible=(Category.Page!=ETuningPage::Road || T->UsesRoadModel()) &&
			T->Fields().ContainsByPredicate([&](const auto& F){return F.Page==Category.Page;});
		if ((Menu.IndexOf(Category.Id)!=INDEX_NONE)!=bEligible) return Fail(TEXT("bike category eligibility"),Category.Id);
		if (!bEligible) continue;
		if (!Select(Category.Id)) return false;
		int32 Count=0;
		for (const auto& F : T->Fields())
		{
			if (F.Page!=Category.Page) continue;
			const FName Id(*F.Key);
			if (Tunables.Contains(Id) || !Focus(Id)) return Fail(TEXT("tuning keys"),Id);
			Tunables.Add(Id);
			++Count;
			const float Before=T->Get(F.Key);
			const int32 Direction=F.ToDisplay(Before)+F.DisplayStep<=F.DisplayMax() ? 1 : -1;
			const float Target=FMath::RoundToFloat((F.ToDisplay(Before)+Direction*F.DisplayStep)*100.f)/100.f;
			Tap(Direction>0 ? Right : Left);
			if (T->Get(F.Key)==Before || !FMath::IsNearlyEqual(F.ToDisplay(T->Get(F.Key)),Target,.006f) || T->Changes()!=1)
				return Fail(TEXT("live adjustment and conversion"),Id);
			Tap(Y);
			if (!Matches(T->Current(),Factory)) return Fail(TEXT("per-field reset"),Id);
		}
		if (Menu.Ids().Num()!=Count) return Fail(TEXT("extra motorcycle rows"),Category.Id);
		Tap(B);
		if (Menu.SelectedId()!=Category.Id) return Fail(TEXT("motorcycle parent selection"),Category.Id);
	}
	if (T->UsesRoadModel() && Tunables.Num()!=T->Fields().Num()) return Fail(TEXT("missing tuning category"));
	if (T->HasSession()!=bHadSession) return Fail(TEXT("session written per edit"));
	UE_LOG(LogTemp,Display,TEXT("PolishSettings tuning keys=%d individual live edits, conversions and resets"),Tunables.Num());

	// Two independent categories, factory cancel and one entry snapshot.
	if (!Select("Drive") || !Focus("AccelerationMps2")) return false;
	Tap(Left); Tap(B);
	if (!Select("Helmet") || !Focus("HorizontalFovDeg")) return false;
	Tap(Right); Tap(B);
	const auto Edited=T->Current();
	if (T->Changes()!=2 || !Select("Factory") || !Menu.IsConfirming()) return Fail(TEXT("factory confirmation"));
	Tap(A);
	if (!Matches(T->Current(),Edited) || !Select("Revert") || !Matches(T->Current(),Factory))
		return Fail(TEXT("factory cancel or multi-category revert"));

	if (!Select("Drive") || !Focus("AccelerationMps2")) return false;
	Tap(Left); Tap(B);
	if (!Select("Presets") || !Select("Notes") || !Menu.IsEditing()) return Fail(TEXT("notes editor"));
	Tap(A); Tap(Y);
	if (T->Current().Notes!=TEXT("1") || !Select("Save")) return Fail(TEXT("controller notes"));
	auto Name=[&]() { Tap(A); Tap(Right); Tap(A); Tap(Y); };
	Name();
	const auto Saved=T->Current();
	FTuningPreset Disk;
	FString Error;
	if (Saved.Name!=TEXT("12") || !Store.Load(Saved.Name,Disk,Error) || !Matches(Saved,Disk))
		return Fail(TEXT("controller named save"));
	if (!Select("Notes")) return false;
	Tap(EKeys::K); Tap(EKeys::R); Tap(EKeys::W); Tap(EKeys::Enter);
	if (!T->Current().Notes.Equals(TEXT("1Krw"),ESearchCase::IgnoreCase) || PC.Events.Pending() || !Select("Save"))
		return Fail(TEXT("typing leaked to ride or interrupted notes"));
	Name();
	if (!Menu.IsConfirming()) return Fail(TEXT("overwrite prompt"));
	Tap(A);
	if (!Menu.IsEditing() || !Store.Load(Saved.Name,Disk,Error) || !Matches(Saved,Disk)) return Fail(TEXT("overwrite cancel"));
	Tap(Y); Tap(Right); Tap(A);
	const auto Replaced=T->Current();
	if (!Store.Load(Saved.Name,Disk,Error) || !Matches(Replaced,Disk) || Saved.Notes==Replaced.Notes)
		return Fail(TEXT("confirmed overwrite"));
	Tap(B);
	if (!Select("Factory")) return false;
	Tap(Right); Tap(A);
	if (!Matches(T->Current(),Factory) || E.Settings!=Preferences || CountyGraphics::Current()!=Original)
		return Fail(TEXT("bike-only factory reset"));
	if (!Select("Presets") || !Select("Library") || !Select("Preset.12") || !Matches(T->Current(),Replaced))
		return Fail(TEXT("named setup and notes reload"));
	Tap(Start);
	if (E.IsOpen() || !Store.LoadSession(Disk,Error) || !Matches(Replaced,Disk)) return Fail(TEXT("Start saves session"));

	// F2 has a separate Slate widget tree. Inspect the tagged live slider
	// and edit it with a centered click in local geometry, without cursor I/O.
	Tap(EKeys::F2);
	{
		const auto Panel=PC.GetTuningPanel();
		if (!Panel) return Fail(TEXT("F2 missing"));
		Panel->SlatePrepass(1.f);
		auto Slider=StaticCastSharedPtr<SSlider>(FindTagged(Panel.ToSharedRef(),"AccelerationMps2"));
		auto Notes=StaticCastSharedPtr<SMultiLineEditableTextBox>(FindTagged(Panel.ToSharedRef(),"SessionNotes"));
		const auto* Field=T->Fields().FindByPredicate([](const auto& F){return F.Key==TEXT("AccelerationMps2");});
		if (!Slider || !Notes || !Field || Notes->GetText().ToString()!=Replaced.Notes ||
			!FMath::IsNearlyEqual(Slider->GetValue(),Field->ToDisplay(Replaced.Values.FindChecked(Field->Key)),.001f))
			return Fail(TEXT("pause to F2"));
		const auto Geometry=FGeometry::MakeRoot(FVector2f(136.f,28.f),FSlateLayoutTransform());
		const FVector2D Center(68.,14.);
		const FPointerEvent Click(0,Center,Center,{EKeys::LeftMouseButton},EKeys::LeftMouseButton,0.f,FModifierKeysState());
		Slider->OnMouseButtonDown(Geometry,Click);
		Notes->SetText(FText::FromString(TEXT("From F2")));
	}
	Tap(EKeys::F2);
	const auto FromF2=T->Current();
	if (PC.IsTuningOpen() || FromF2.Notes!=TEXT("From F2") || FromF2.Values.OrderIndependentCompareEqual(Replaced.Values) ||
		!Store.LoadSession(Disk,Error) || !Matches(FromF2,Disk)) return Fail(TEXT("F2 edit and save"));
	if (!Pause() || !Select("Bike") || !Select("Drive") || !Focus("AccelerationMps2") || !Matches(FromF2,T->Current()))
		return Fail(TEXT("F2 to pause"));
	Tap(Y); Tap(B);
	if (!Select("Presets") || !Select("Session") || !Matches(FromF2,T->Current())) return Fail(TEXT("last session"));
	Tap(B);
	if (!Select("Factory")) return false;
	Tap(Right); Tap(A); Tap(B);
	if (!Matches(T->Current(),Factory) || !Store.LoadSession(Disk,Error) || !Matches(Disk,Factory))
		return Fail(TEXT("back saves bike changes"));
	UE_LOG(LogTemp,Display,TEXT("PolishSettings presets, notes, overwrite, Last Session, F2 round trip and reset isolation passed"));

	if (!Select("Graphics") || Menu.GraphicsDraft()!=Original) return Fail(TEXT("initial graphics"));
	using EGroup=CountyGraphics::EGroup;
	struct FGroup { EGroup Group; FName Id; };
	const FGroup Groups[]={{EGroup::LightAir,"LightAir"},{EGroup::Rendering,"Rendering"},
		{EGroup::LowBeam,"LowBeam"},{EGroup::HighBeam,"HighBeam"},
		{EGroup::Display,"Display"},{EGroup::Environment,"Environment"},
		{EGroup::Image,"Image"},{EGroup::RearView,"RearView"}};
	auto Expected=Original;
	TSet<FName> Keys;
	for (const auto& Group : Groups)
	{
		if (!CountyGraphics::Graphics01() && Group.Group>=EGroup::Display) continue;
		if (!Select(Group.Id)) return false;
		int32 Count=0;
		for (const auto& F : CountyGraphics::Fields())
		{
			if (F.Group!=Group.Group) continue;
			const FName Id(F.Key);
			if (Keys.Contains(Id) || !Focus(Id)) return Fail(TEXT("graphics keys"),Id);
			Keys.Add(Id);
			++Count;
			const bool bEnabled=CountyGraphics::DisabledReason(F,Expected).IsEmpty();
			const int32 Direction=F.Member==&CountyGraphics::FSettings::Preset && Expected.Preset>0 ? -1 : Expected.*F.Member<F.High ? 1 : -1;
			const bool bChanged=CountyGraphics::Adjust(Expected,F,Direction);
			Tap(Direction>0 ? Right : Left);
			if (bChanged!=bEnabled || Menu.GraphicsDraft()!=Expected || CountyGraphics::Current()!=Original)
				return Fail(TEXT("graphic adjustment or premature apply"),Id);
		}
		if (Menu.Ids().Num()!=Count) return Fail(TEXT("extra graphics rows"),Group.Id);
		Tap(B);
		if (Menu.SelectedId()!=Group.Id || Menu.GraphicsDraft()!=Expected) return Fail(TEXT("graphics draft lost"),Group.Id);
	}
	if (Keys.Num()!=CountyGraphics::Fields().Num()) return Fail(TEXT("missing graphics category"));
	Tap(B);
	if (!Menu.IsConfirming()) return Fail(TEXT("graphics back prompt"));
	Tap(A);
	if (Menu.IsConfirming() || Menu.GraphicsDraft()!=Expected || !Select("Discard") || Menu.GraphicsDraft()!=Original ||
		CountyGraphics::Current()!=Original) return Fail(TEXT("cancel then explicit discard"));

	if (!Select("LightAir") || !Focus("sun")) return false;
	Tap(Left); Tap(Start);
	if (!Menu.IsConfirming()) return Fail(TEXT("Start in graphics submenu"));
	Tap(B);
	if (Menu.IsConfirming() || Menu.GraphicsDraft().Sun!=Original.Sun-5) return Fail(TEXT("cancel Start"));
	Tap(Start); Tap(Right); Tap(Right); Tap(A);
	if (E.IsOpen() || CountyGraphics::Current()!=Original) return Fail(TEXT("Start and discard"));

	if (!Pause() || !Select("Graphics") || !Select("LightAir") || !Focus("sun")) return false;
	Tap(Left); Tap(Start); Tap(Right); Tap(A);
	Expected=Original;
	Expected.Sun-=5;
	if (E.IsOpen() || CountyGraphics::Current()!=Expected || !CountyGraphics::CheckState()) return Fail(TEXT("Start and save"));
	if (!CountyGraphics::VerifyF5(PC)) return Fail(TEXT("F5 override, cancel, reapply or edit"));
	Expected.Sun+=5;
	Expected.Periphery=1-Expected.Periphery;
	if (!Pause() || !Select("Graphics") || Menu.GraphicsDraft()!=Expected || !Select("Rendering") || !Focus("preset"))
		return Fail(TEXT("F5 to pause"));
	Tap(Left); Tap(Right); Tap(A);
	if (Menu.GraphicsDraft().Preset!=2 || Menu.GraphicsDraft().Mirrors!=3) return Fail(TEXT("Ultra re-selection"));
	Tap(B);
	if (!Select("LowBeam") || !Focus("lowGain")) return false;
	Tap(Right); Tap(B);
	if (!Select("Defaults") || Menu.GraphicsDraft()!=CountyGraphics::Defaults() || !Select("Apply") ||
		CountyGraphics::Current()!=Original || !CountyGraphics::CheckState() || E.Settings!=Preferences || !Matches(T->Current(),Factory))
		return Fail(TEXT("isolated graphics defaults and save"));
	Tap(Start);
	if (E.IsOpen() || PC.IsTuningOpen() || PC.IsGraphicsOpen() || PC.Events.Pending() || Bike.GetResetCount()!=Resets ||
		Bike.GetRide().Clock.Total.Executed!=Steps || !Pose.Equals(Bike.GetActorTransform()))
		return Fail(TEXT("input or movement during editing"));
	UE_LOG(LogTemp,Display,TEXT("PolishSettings graphics keys=%d pending Start/save/discard, cross-menu F5, Ultra and isolation passed"),Keys.Num());
	return true;
}
#endif
