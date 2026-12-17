#include "SRiderBench.h"
#include "RiderController.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/Text/STextBlock.h"

namespace RigUI
{
	const FLinearColor Ink(.008f,.016f,.027f,.99f), Tile(.023f,.041f,.062f), Soft(.55f,.68f,.78f);
	const FLinearColor Mint(.12f,.94f,.71f), Amber(1.f,.67f,.24f);
	const TCHAR* Axes[] = {TEXT("Steering"), TEXT("Throttle"), TEXT("Clutch"), TEXT("Front brake"), TEXT("Rear brake")};
	const TCHAR* Buttons[] = {TEXT("Shift up"), TEXT("Shift down"), TEXT("Starter"), TEXT("Kill")};
	TSharedRef<SWidget> Text(TFunction<FString()> Get, int32 Size=10, FLinearColor Color=FLinearColor::White)
	{
		return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle(Size >= 13 ? "Bold" : "Regular",Size))
			.Text_Lambda([Get]{return FText::FromString(Get());}).ColorAndOpacity(Color)
			.OverflowPolicy(ETextOverflowPolicy::Ellipsis);
	}
	TSharedRef<SWidget> Fixed(FString Value, int32 Size=10, FLinearColor Color=Soft)
	{
		return Text([Value]{return Value;},Size,Color);
	}
	TSharedRef<SWidget> Action(const TCHAR* Caption,TFunction<void()> Fn,bool bPrimary=false)
	{
		static const auto Normal = FButtonStyle().SetNormal(FSlateRoundedBoxBrush(FLinearColor(.052f,.09f,.125f),4.f))
			.SetHovered(FSlateRoundedBoxBrush(FLinearColor(.11f,.2f,.25f),4.f)).SetPressed(FSlateRoundedBoxBrush(Tile,4.f));
		static const auto Main = FButtonStyle().SetNormal(FSlateRoundedBoxBrush(Mint,4.f))
			.SetHovered(FSlateRoundedBoxBrush(FLinearColor(.45f,1.f,.86f),4.f)).SetPressed(FSlateRoundedBoxBrush(Amber,4.f));
		return SNew(SButton).Tag(FName(Caption)).ButtonStyle(bPrimary ? &Main : &Normal).ContentPadding(FMargin(9,6))
			.HAlign(HAlign_Center).VAlign(VAlign_Center)
			.OnClicked_Lambda([Fn]{Fn();return FReply::Handled();})[Fixed(Caption,10,bPrimary?Ink:FLinearColor::White)];
	}
	template<typename T> TSharedRef<SWidget> Number(TFunction<T()> Get,TFunction<void(T)> Set,T Min,T Max,T Step)
	{
		return SNew(SSpinBox<T>).MinValue(Min).MaxValue(Max).Delta(Step)
			.Value_Lambda([Get]{return Get();}).OnValueChanged_Lambda([Set](T V){ Set(V); });
	}
	void Cell(TSharedRef<SHorizontalBox> Row,float Width,TSharedRef<SWidget> Widget)
	{
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)
			[SNew(SBox).WidthOverride(Width)[Widget]];
	}
	TSharedRef<SWidget> Band(TSharedRef<SWidget> Contents)
	{
		return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(Tile).Padding(FMargin(10,7))[Contents];
	}
}

TSharedRef<SWidget> SRiderBench::AxisRow(int32 I)
{
	using namespace RigUI;
	auto Row = SNew(SHorizontalBox);
	Cell(Row,94,Fixed(Axes[I],11,FLinearColor::White));
	Cell(Row,52,Number<int32>([this,I]{return Rig->Profile.Axes[I].Channel+1;},
		[this,I](int32 V){Rig->Profile.Axes[I].Channel=V-1;},0,8,1));
	Cell(Row,65,Text([this,I]{return Rig->Present(I)? FString::Printf(TEXT("%.4f"), Rig->RawAxis(I)) : FString(TEXT("--"));},10,Soft));
	Cell(Row,123,SNew(SProgressBar).Percent_Lambda([this,I]() -> TOptional<float>
		{return I==0 ? .5f+.5f*Rig->Output(I) : Rig->Output(I);}).FillColorAndOpacity(Mint));
	Cell(Row,67,Text([this,I]()->FString
	{
		if (Rig->Profile.Axes[I].Channel < 0) return TEXT("Off");
		if (!Rig->Present(I)) return TEXT("Missing");
		if (!Rig->Profile.Axes[I].Valid(I==0)) return TEXT("Set limits");
		return I==0 ? FString::Printf(TEXT("%+.1f deg"),Rig->Output(I)*Rig->Profile.SteeringDegrees) :
			FString::Printf(TEXT("%.1f%%"),100*Rig->Output(I));
	},10,Mint));
	for (int32 J=0; J<3; ++J)
	{
		if (I && J==1) { Cell(Row,90,Fixed(TEXT("     --"))); continue; }
		auto CaptureBox = SNew(SHorizontalBox);
		Cell(CaptureBox,41,Text([this,I,J]
		{
			const auto& A = Rig->Profile.Axes[I];
			return FString::Printf(TEXT("%.3f"),J==0 ? A.Low : J==1 ? A.Center : A.High);
		},9));
		CaptureBox->AddSlot().AutoWidth()[Action(TEXT("Set"),[this,I,J]{Capture(I,J);})];
		Cell(Row,90,CaptureBox);
	}
	Cell(Row,59,Number<int32>([this,I]{return FMath::RoundToInt(100*Rig->Profile.Axes[I].DeadZone);},
		[this,I](int32 V){Rig->Profile.Axes[I].DeadZone=V*.01f;},0,30,1));
	Cell(Row,67,Number<int32>([this,I]{return FMath::RoundToInt(Rig->Profile.Axes[I].FilterMs);},
		[this,I](int32 V){Rig->Profile.Axes[I].FilterMs=float(V);},0,100,1));
	Cell(Row,49,Action(TEXT("Flip"),[this,I]{auto& A=Rig->Profile.Axes[I];A.bInvert=!A.bInvert;}));
	Cell(Row,34,Text([this,I]{return Rig->Profile.Axes[I].bInvert?FString(TEXT("Rev")):FString(TEXT("Std"));},9,Soft));
	Row->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Action(TEXT("Reset row"),[this,I]
	{
		auto& A = Rig->Profile.Axes[I];
		const int32 Channel = A.Channel;
		A = FRiderAxis{};
		A.Channel = Channel;
	})];
	return Band(Row);
}

void SRiderBench::Capture(int32 I,int32 Which)
{
	if (!Rig->Present(I)) { Message=TEXT("Choose a connected channel before capturing."); return; }
	auto& A = Rig->Profile.Axes[I];
	(Which==0 ? A.Low : Which==1 ? A.Center : A.High) = Rig->RawAxis(I);
	Message = A.Valid(I==0) ? TEXT("Captured. Check released and full readings before saving.") :
		TEXT("Check the endpoints. Low < center < high for steering. Use Flip for reversed travel.");
}

void SRiderBench::Pulse(int32 I)
{
	const int32 B = Rig->Profile.Buttons[I];
	if (!Rig->bDemo || B<0 || B>=32) return;
	Rig->PreviewButtons(1u<<B);
	Rig->PreviewButtons(0);
}

TSharedRef<SWidget> SRiderBench::EventRow(int32 I)
{
	using namespace RigUI;
	auto Row = SNew(SHorizontalBox);
	Cell(Row,81,Fixed(Buttons[I],10,FLinearColor::White));
	Cell(Row,51,Number<int32>([this,I]{return Rig->Profile.Buttons[I]+1;},
		[this,I](int32 N){Rig->Profile.Buttons[I]=N-1; Rig->ResetMonitor();},0,32,1));
	Cell(Row,53,Text([this,I]()->FString
	{
		const int32 B = Rig->Profile.Buttons[I];
		if (B<0) return TEXT("Off");
		if (!(Rig->Raw.ButtonMask & (1u<<B))) return TEXT("Absent");
		return FString::Printf(TEXT("%s%u"), Rig->Previous & (1<<I) ? TEXT("ON ") : TEXT("x "),Rig->Presses[I]);
	},10,Mint));
	Row->AddSlot().AutoWidth()[SNew(SBox).IsEnabled_Lambda([this]{return Rig->bDemo;})
		[Action(TEXT("Tap"),[this,I]{Pulse(I);})]];
	return Band(Row);
}

void SRiderBench::Select(int32 Action)
{
	if (Action==0) Rig->Demo();
	else Rig->NextDevice(Action==1);
	Confirm.Reset();
	Message = Rig->bDemo ? TEXT("Drag the simulated channels below. No commands reach the bike.") :
		TEXT("Move one control at a time. Match the changing channel to a row. Use 0 for unbound.");
}

void SRiderBench::SetName(const FString& Name)
{
	ProfileName->SetText(FText::FromString(Name));
	Confirm.Reset();
}

void SRiderBench::Save()
{
	const FString Name=ProfileName->GetText().ToString();
	if (Confirm!=Name && FRiderProfile::List(Rig->Directory).Contains(Name))
	{
		Confirm=Name;
		Message=TEXT("Press Save again to replace this controller profile.");
		return;
	}
	Confirm.Reset();
	if (Rig->Profile.Save(Rig->Directory,Name,Message)) Message=TEXT("Saved controller profile  /  ")+Name;
}

void SRiderBench::Load()
{
	FRiderProfile Read;
	Confirm.Reset();
	const FString Name=ProfileName->GetText().ToString();
	if (!Read.Load(Rig->Directory,Name,Message)) return;
	if (Read.DeviceId!=Rig->Profile.DeviceId)
	{
		Message=TEXT("Profile belongs to a different device. Select its source first.");
		return;
	}
	Rig->Profile=Read;
	Rig->LastPoll=0.;
	Rig->ResetMonitor();
	Message=TEXT("Loaded  /  ")+Name;
}

void SRiderBench::Finish(bool bUsb)
{
	if (bUsb && !Rig->CanUse(Message)) return;
	if (Rider.IsValid()) Rider->CloseControls(bUsb);
}

FReply SRiderBench::OnPreviewKeyDown(const FGeometry&,const FKeyEvent& Event)
{
	if (Event.IsAltDown() || (Event.GetKey()!=EKeys::F4 && Event.GetKey()!=EKeys::Escape)) return FReply::Unhandled();
	Finish(false);
	return FReply::Handled();
}

void SRiderBench::Construct(const FArguments& Args)
{
	using namespace RigUI;
	Rig=Args._Rig;
	Rider=Args._Rider;
	Message = TEXT("Bike paused. Drag the demo sliders or scan for a USB controller. Channel 0 means unbound.");
	auto Stack=SNew(SVerticalBox);
	auto Add=[&](TSharedRef<SWidget> Widget,float Gap=6)
	{
		Stack->AddSlot().AutoHeight().Padding(0,Gap,0,0)[Widget];
	};
	auto Top=SNew(SHorizontalBox);
	Top->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Fixed(TEXT("Controller bench"),21,FLinearColor::White)];
	Cell(Top,87,Action(TEXT("Demo"),[this]{Select(0);}));
	Cell(Top,100,Action(TEXT("Scan USB"),[this]{Select(1);}));
	Cell(Top,110,Action(TEXT("Next device"),[this]{Select(2);}));
	Cell(Top,144,Action(TEXT("Keys / pad    F4"),[this]{Finish(false);}));
	Cell(Top,130,Action(TEXT("Ride with USB"),[this]{Finish(true);},true));
	Add(Top,0);
	auto Source=SNew(SHorizontalBox);
	Source->AddSlot().FillWidth(1)[Text([this]{return Rig->Status();},11,Mint)];
	Cell(Source,310,Text([this]()->FString
	{
		if (!Rig->bLive) return TEXT("OFFLINE    /    Drive inhibited");
		if (Rig->bDemo) return FString::Printf(TEXT("PAUSED    /    Demo    /    Conflicts %u"),Rig->Conflicts);
		return FString::Printf(TEXT("PAUSED    /    Last poll %.0f ms    /    Conflicts %u"),
			1000.*(FPlatformTime::Seconds()-Rig->LastPoll),Rig->Conflicts);
	},10,Soft));
	Add(Source);
	auto Test=SNew(SHorizontalBox);
	for (int32 I=0;I<8;++I)
	{
		auto Col=SNew(SVerticalBox);
		Col->AddSlot().AutoHeight()[Text([this,I]()->FString
		{
			return (Rig->Raw.AxisMask & (1<<I)) ? FString::Printf(TEXT("A%d    %.3f"),I+1,Rig->Raw.Axes[I]) :
				FString::Printf(TEXT("A%d    --"),I+1);
		},10,Soft)];
		Col->AddSlot().AutoHeight().Padding(0,5,0,0)[SNew(SSlider).Tag(FName(*FString::Printf(TEXT("DemoAxis%d"),I+1)))
			.IsEnabled_Lambda([this]{return Rig->bDemo;})
			.Value_Lambda([this,I]{return Rig->Raw.Axes[I];})
			.OnValueChanged_Lambda([this,I](float V){if(Rig->bDemo) Rig->Raw.Axes[I]=V;})];
		Test->AddSlot().FillWidth(1).Padding(8,1)[Col];
	}
	Add(Band(Test),12);
	auto Header=SNew(SHorizontalBox);
	const float Widths[]={94,52,65,123,67,90,90,90,59,67,91};
	const TCHAR* Titles[]={TEXT("Control"),TEXT("Axis"),TEXT("Raw"),TEXT("Calibrated"),TEXT("Output"),
		TEXT("Low"),TEXT("Center"),TEXT("High"),TEXT("Dead %"),TEXT("Filter ms"),TEXT("Direction")};
	for (int32 I=0; I<11; ++I) Cell(Header,Widths[I],Fixed(Titles[I]));
	Add(SNew(SBox).Padding(FMargin(10,0))[Header],12);
	for (int32 I=0; I<5; ++I) Add(AxisRow(I),3);
	auto Limits=SNew(SHorizontalBox);
	Cell(Limits,150,Fixed(TEXT("Bar limit  /  deg per side")));
	Cell(Limits,65,Number<float>([this]{return Rig->Profile.SteeringDegrees;},
		[this](float V){ Rig->Profile.SteeringDegrees=V; },1.f,90.f,1.f));
	Limits->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Fixed(TEXT("Set each limit at its raw position. Use Flip if reversed. Steering also needs a center point."))];
	Add(Limits,8);
	auto ButtonHeader=SNew(SHorizontalBox);
	ButtonHeader->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Text([this]
	{
		FString Held;
		for (int32 I=0; I<32; ++I) if (Rig->Raw.Buttons & (1u<<I)) Held+=FString::Printf(TEXT(" %d"),I+1);
		return FString::Printf(TEXT("Switches    /    Last button   %s     •     Held buttons  "),
			Rig->LastButton ? *FString::FromInt(Rig->LastButton) : TEXT("--")) +
			(Held.IsEmpty()?FString(TEXT("none")):Held);
	},11)];
	ButtonHeader->AddSlot().AutoWidth()[Action(TEXT("Clear counts"),[this]{Rig->ResetMonitor();})];
	Add(ButtonHeader,9);
	auto Switches=SNew(SHorizontalBox);
	for (int32 I=0;I<4;++I) Switches->AddSlot().FillWidth(1).Padding(0,0,5,0)[EventRow(I)];
	Add(Switches);
	auto Store=SNew(SHorizontalBox);
	Cell(Store,121,Fixed(TEXT("Device profile"),11,FLinearColor::White));
	Cell(Store,245,SAssignNew(ProfileName,SEditableTextBox).HintText(FText::FromString(TEXT("Profile name")))
		.OnTextChanged_Lambda([this](const FText&){Confirm.Reset();}));
	Cell(Store,114,Action(TEXT("Next saved"),[this]
	{
		const auto Names=FRiderProfile::List(Rig->Directory);
		if (!Names.Num()) { Message=TEXT("No saved profiles yet."); return; }
		SetName(Names[(Names.IndexOfByKey(ProfileName->GetText().ToString())+1)%Names.Num()]);
		Message=TEXT("Press Load to apply the displayed profile.");
	}));
	Cell(Store,80,Action(TEXT("Load"),[this]{Load();}));
	Cell(Store,80,Action(TEXT("Save"),[this]{Save();},true));
	Store->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Fixed(TEXT("Rearm after closing    /    Release all, then tap I"))];
	Add(Band(Store),15);
	Add(Text([this]{return Message;},11,Amber),10);
	Add(Fixed(TEXT("USB replaces assigned axes only. Clutch and shift requests are recorded. The assisted bike still shifts automatically.")),6);
	Add(Band(SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Fixed(TEXT("FIRST CONNECTION     /     One knob and two switches"),10,Mint)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)[Fixed(TEXT("Scan USB. Turn the knob and enter its moving axis number on the Clutch row. Leave unused assignments at 0."))]
		+ SVerticalBox::Slot().AutoHeight().Padding(0,3,0,0)[Fixed(TEXT("Press each switch and enter its Last button number for Shift up or Shift down. Save a profile. Use F3 in the ride to see requests."))]
	),12);
	ChildSlot[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[SNew(SBox).WidthOverride(1220).HeightOverride(744).Padding(12)
		[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Ink).Padding(24)[Stack]]]];
}
