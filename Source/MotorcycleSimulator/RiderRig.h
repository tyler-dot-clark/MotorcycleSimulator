#pragma once

#include "RiderCalibration.h"
#include "RiderCommands.h"
#include "RiderUsb.h"

// The same mapper handles the stationary demo, physical bench and opted-in ride.
struct FRiderRig
{
	FRiderRig();
	void Demo();
	void NextDevice(bool bRefresh);
	void Poll();
	void CheckStop(FRiderBuffer& Events, uint8 Keys, double Now) const;
	void Filter(double Now);
	float Filtered[5] = {};
	void PreviewButtons(uint32 State);
	bool CanUse(FString& Reason) const;
	bool Apply(FRiderCommands& Input, FRiderBuffer& Events, uint8 Keys, double Now) const;
	uint8 MapButtons(uint32 RawButtons) const;
	float RawAxis(int32 I) const;
	float Output(int32 I) const;
	bool Present(int32 I) const;
	void ResetMonitor();
	FString Status() const;

	FRiderProfile Profile;
	FRiderUsbSample Raw;
	FRiderUsb Usb;
	TArray<FRiderUsbDevice> Devices;
	int32 DeviceIndex = -1;
	bool bDemo = true;
	bool bLive = false;
	bool bDrive = false;
	double LastPoll = 0.;
	uint32 Presses[4] = {};
	int32 LastButton = 0;
	uint32 PreviousRaw = 0;
#if WITH_DEV_AUTOMATION_TESTS
	TFunction<bool(FRiderUsbSample&)> TestRead;
#endif
	uint8 Previous = 0;
	uint32 Conflicts = 0;
	FString Directory;
};
