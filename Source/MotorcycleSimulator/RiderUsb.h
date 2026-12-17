#pragma once

#include "CoreMinimal.h"

struct FRiderUsbDevice
{
	FString Id;
	FString Name;
};

struct FRiderUsbSample
{
	// X, Y, Z, Rx, Ry, Rz, slider 1, slider 2. Only masked slots are present.
	float Axes[8] = {};
	uint8 AxisMask = 0;
	uint32 Buttons = 0;
	uint32 ButtonMask = 0;
	// Ordered full button states, including releases. Buttons is the final level.
	TArray<uint32, TInlineAllocator<64>> Changes;
};

// Game thread only. Enumeration never acquires a controller. A failed poll needs
// explicit reopening and a fresh neutral/rearm check by the command adapter.
class FRiderUsb
{
public:
	FRiderUsb();
	~FRiderUsb();
	TArray<FRiderUsbDevice> Enumerate();
	bool Open(const FString& Id);
	bool Poll(FRiderUsbSample& Out);
	void Close();
	const FString& Status() const;

private:
	struct FImpl;
	TUniquePtr<FImpl> Impl;
};
