#pragma once

#include "RideTuning.h"
#include "Widgets/SCompoundWidget.h"

class SBox;
class SEditableTextBox;
class SMultiLineEditableTextBox;

class SRideTuning : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SRideTuning) {}
		SLATE_ARGUMENT(TSharedPtr<FRideTuning>, Model)
		SLATE_ARGUMENT(ARiderController*, Rider)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override;

private:
	TSharedRef<SWidget> MakeRow(const FTuningField& Field);
	TSharedRef<SWidget> Button(const FString& Label, TFunction<void()> Action, bool bPrimary = false);
	void ShowPage(ETuningPage Page);
	void ShowPresets();
	void RefreshText();
	void SaveNamed();
	void Resume();

	TSharedPtr<FRideTuning> Model;
	TWeakObjectPtr<ARiderController> Rider;
	TSharedPtr<SBox> Rows;
	TSharedPtr<SEditableTextBox> NameBox;
	TSharedPtr<SMultiLineEditableTextBox> Notes;
	FString PendingOverwrite;
	ETuningPage CurrentPage = ETuningPage::Drive;
	bool bLibrary = false;
};
