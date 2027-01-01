#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "CountyGraphics.h"
#include "Garage05.h"
#include "RideTuning.h"

class ARiderController;
class AHUD;
class UCanvas;

namespace RideMenuUI
{
	const TCHAR* Button(FKey Key);
}

enum class ERideChoice : uint8 { None, Resume, Survey, Recover, Home, Title, Exit };

struct FRideMenu
{
	void Reset(ARiderController& PC);
	ERideChoice Key(ARiderController& PC,FKey Key);
	void Tick();
	void Draw(ARiderController& PC,AHUD& HUD,UCanvas& Canvas,bool bPad,bool bLost);
	bool IsBinding() const { return bBinding; }
	bool IsEditing() const { return !Editing.IsNone(); }
	bool IsConfirming() const { return Prompt!=EPrompt::None; }
	bool IsIcePreview() const { return bIceDraft; }
	int32 GetSelection() const { return Active.Index(); }
	int32 FirstVisible() const { return Active.First; }
	FName SelectedId() const { return Active.Focus; }
	int32 IndexOf(FName Id) const { return Active.Find(Id); }
	TArray<FName> Ids() const;
	const CountyGraphics::FSettings& GraphicsDraft() const { return Draft; }
	int32 PreviewRow() const;
	void StopPreview() { bPreview=false; }

private:
	friend class FPlayerExperience;
	enum class EPage : uint8 { Main, Settings, Interface, Bike, Fields, Presets, Library, Import, Controls, Layout, Icons,
		Graphics, Display, Audio, EngineMix, EnvironmentMix };
	enum class EPrompt : uint8 { None, Home, Title, Exit, Restore, Swap, RestoreMix, RestoreEnvironment, Factory, Overwrite, Pending, VideoMode };
	enum class EKind : uint8 { Action, UI, Link, Control, Audio, Engine, Voice, Environment, Bind, Field, Graphic, Load, Import, Guide, Finish };
	struct FRow
	{
		FName Id;
		FString Label,Help;
		EKind Kind;
		int32 Item;
	};
	struct FScreen
	{
		EPage Page=EPage::Main;
		FString Title;
		TArray<FRow> Rows;
		FName Focus;
		int32 First=0;
		int32 Find(FName Id) const { return Rows.IndexOfByPredicate([Id](const FRow& R){return R.Id==Id;}); }
		int32 Index() const { return Find(Focus); }
		const FRow& Current() const { return Rows[Index()]; }
	};
	FScreen Active;
	TArray<FScreen> Parents;
	CountyGraphics::FSettings Draft;
	EPrompt Prompt=EPrompt::None;
	int32 SwapIndex=INDEX_NONE,Answer=0,BenchFrames=0;
	bool bBinding=false,bPreview=false,bResumePending=false,bBikeDirty=false;
	bool bLeaveAfterVideo=false;
	bool bIceAtEntry=false,bIceDraft=false;
	FString Error,Notice,Buffer;
	FName Editing;
	int32 Cursor=0,TextPage=0;
	bool bCaps=false;
	FVector2D LastMouse=FVector2D(-1,-1);
	Garage05::FFocus Motion;
	FBox2D GarageBounds{ForceInit};
	float Scale=1.f,Left=0.f,Top=0.f;
	static constexpr int32 Visible=10;
	static constexpr float RowStart=199,RowHeight=53;
	static constexpr int32 BackHit=-2,ResetHit=-3,EarlierHit=-4,LaterHit=-5,CharsPerPage=48;

	void Enter(ARiderController& PC,EPage Page);
	void Focus(ARiderController& PC,int32 Index);
	void PreviewFinish(ARiderController& PC,bool bIce);
	bool SaveFinish(ARiderController& PC,bool bIce);
	void Ask(EPrompt Question);
	void Adjust(ARiderController& PC,int32 Direction);
	bool ApplyGraphics(bool bLeaving=false);
	void RevertVideo();
	ERideChoice Leave(ARiderController& PC,bool bResume);
	ERideChoice Select(ARiderController& PC);
	ERideChoice Confirm(ARiderController& PC);
	float ListOffset() const;
	int32 Hit(FVector2D Mouse) const;
	static bool Adjustable(EKind Kind);
	FString Letter(int32 Cell) const;
	void Edit(ARiderController& PC,FKey Key);
	void FinishEdit(ARiderController& PC);
	FString Value(ARiderController& PC,const FRow& Row) const;
};
