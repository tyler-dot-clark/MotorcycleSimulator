#pragma once
#include "Widgets/SCompoundWidget.h"
#include "RiderRig.h"

class ARiderController;
class SEditableTextBox;

class SRiderBench : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SRiderBench) {}
		SLATE_ARGUMENT(TSharedPtr<FRiderRig>, Rig)
		SLATE_ARGUMENT(ARiderController*, Rider)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnPreviewKeyDown(const FGeometry&, const FKeyEvent& Event) override;
	void Save();
	void Load();
	void SetName(const FString& Name);
	void Pulse(int32 Index);

private:
	TSharedRef<SWidget> AxisRow(int32 I);
	TSharedRef<SWidget> EventRow(int32 I);
	void Select(int32 Action);
	void Capture(int32 I, int32 Which);
	void Finish(bool bUsb);
	TWeakObjectPtr<ARiderController> Rider;
	TSharedPtr<FRiderRig> Rig;
	TSharedPtr<SEditableTextBox> ProfileName;
	FString Message;
	FString Confirm;
};
