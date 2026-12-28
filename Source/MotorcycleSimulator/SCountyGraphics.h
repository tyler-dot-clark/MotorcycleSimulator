#pragma once

#include "CountyGraphics.h"
#include "Widgets/SCompoundWidget.h"

class ARiderController;

// The draft is private to the pause panel. Apply commits it, closing discards it.
class SCountyGraphics : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCountyGraphics) {}
		SLATE_ARGUMENT(ARiderController*, Rider)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args);
	virtual bool SupportsKeyboardFocus() const override { return true; }
	bool IsBenchmarkPending() const { return BenchmarkDelay>0; }
	virtual FReply OnPreviewKeyDown(const FGeometry&, const FKeyEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override;
	virtual void Tick(const FGeometry& Geometry, double Time, float Delta) override;
#if WITH_DEV_AUTOMATION_TESTS
	const CountyGraphics::FSettings& PendingSettings() const { return Draft; }
#endif

private:
	TSharedRef<SWidget> Pages();
	bool SecondPage() const;
	void SwitchPage();
	void RevertMode();
	TSharedRef<SWidget> Column(CountyGraphics::EGroup Group, const TCHAR* Heading);
	FText Readout(int32 Index) const;
	void Step(int32 Index, int32 Direction);
	void Restore();
	void Commit();
	void Benchmark();
	void Close();

	TWeakObjectPtr<ARiderController> Rider;
	CountyGraphics::FSettings Draft;
	int32 Selected = 0;
	int32 BenchmarkDelay = 0;
	bool bTestingMode = false;
	FText Message;
};
