#include "RiderRig.h"
#include "Misc/App.h"

FRiderRig::FRiderRig()
{
	Directory = FPaths::ProjectSavedDir() / TEXT("Controllers");
	if (FApp::IsUnattended() || FParse::Param(FCommandLine::Get(), TEXT("InputTest")))
		Directory = FPaths::ProjectSavedDir() / TEXT("Automation/Controllers") / FGuid::NewGuid().ToString();
	Demo();
}

void FRiderRig::ResetMonitor()
{
	Previous = MapButtons(Raw.Buttons);
	PreviousRaw = Raw.Buttons;
	LastButton = 0;
	for (uint32& Value : Presses) Value = 0;
	Conflicts = 0;
}

void FRiderRig::Demo()
{
	Usb.Close();
	DeviceIndex = -1;
	bDrive = false;
	bDemo = bLive = true;
	Profile = FRiderProfile{};
	Profile.DeviceId = TEXT("demo");
	LastPoll = 0.;
	Raw = FRiderUsbSample{};
	Raw.AxisMask = 255;
	Raw.ButtonMask = MAX_uint32;
	Raw.Axes[0] = .5f;
	for (int32 I = 0; I < 5; ++I) Profile.Axes[I].Channel = I;
	for (int32 I = 0; I < 4; ++I) Profile.Buttons[I] = I;
	ResetMonitor();
}

void FRiderRig::NextDevice(bool bRefresh)
{
	Usb.Close();
	bDrive = bDemo = bLive = false;
	if (bRefresh || Devices.IsEmpty()) Devices = Usb.Enumerate();
	Raw = FRiderUsbSample{};
	LastPoll = 0.;
	if (Devices.IsEmpty())
	{
		DeviceIndex = -1;
		Profile = FRiderProfile{};
		ResetMonitor();
		return;
	}
	DeviceIndex = bRefresh ? 0 : (DeviceIndex + 1) % Devices.Num();
	const FString& Id = Devices[DeviceIndex].Id;
	if (Profile.DeviceId != Id)
	{
		Profile = FRiderProfile{};
		Profile.DeviceId = Id;
	}
	bLive = Usb.Open(Id);
	if (bLive) Poll();
	ResetMonitor();
}

void FRiderRig::Poll()
{
	if (bDemo) { Filter(FPlatformTime::Seconds()); return; }
	if (!bLive) return;
#if WITH_DEV_AUTOMATION_TESTS
	const bool bRead = TestRead ? TestRead(Raw) : Usb.Poll(Raw);
#else
	const bool bRead = Usb.Poll(Raw);
#endif
	if (!bRead)
	{
		bLive = false;
		Raw = FRiderUsbSample{};
		return;
	}
	Filter(FPlatformTime::Seconds());
	for (uint32 Mask : Raw.Changes) PreviewButtons(Mask);
	PreviewButtons(Raw.Buttons);
}

void FRiderRig::Filter(double Now)
{
	const double Dt = Now - LastPoll;
	for (int32 I = 0; I < 5; ++I)
	{
		const auto& Axis = Profile.Axes[I];
		const float Target = Present(I) ? Axis.Normalize(RawAxis(I), I==0) : 0.f;
		if (LastPoll <= 0. || Dt < 0. || Dt > FRiderBuffer::Timeout || Axis.FilterMs <= 0.f || !Present(I))
			Filtered[I] = Target;
		else
		{
			const double Alpha = 1. - FMath::Exp(-1000.*Dt/Axis.FilterMs);
			Filtered[I] += float(Alpha*(Target-Filtered[I]));
			if (FMath::Abs(Filtered[I]-Target)<.0001f) Filtered[I] = Target;
		}
	}
	LastPoll = Now;
}

FString FRiderRig::Status() const
{
	if (bDemo) return TEXT("Simulator   /   mock device only");
	if (!Devices.IsValidIndex(DeviceIndex)) return TEXT("No controller found. Connect and scan again.");
	const auto& Device = Devices[DeviceIndex];
	return FString::Printf(TEXT("%d/%d   %s   [%s]   %s"), DeviceIndex+1, Devices.Num(),
		*Device.Name, *Device.Id.Right(8), *Usb.Status());
}

bool FRiderRig::Present(int32 I) const
{
	const int32 C = Profile.Axes[I].Channel;
	return bLive && C >= 0 && C < 8 && (Raw.AxisMask & (1 << C));
}

float FRiderRig::RawAxis(int32 I) const
{
	return Present(I) ? Raw.Axes[Profile.Axes[I].Channel] : 0.f;
}

float FRiderRig::Output(int32 I) const
{
	const auto& A = Profile.Axes[I];
	if (!Present(I) || !A.Valid(I == 0)) return 0.f;
	return A.FilterMs > 0.f ? Filtered[I] : A.Normalize(RawAxis(I), I == 0);
}

uint8 FRiderRig::MapButtons(uint32 RawButtons) const
{
	uint8 Mask = 0;
	for (int32 I = 0; I < 4; ++I)
	{
		const int32 B = Profile.Buttons[I];
		if (B >= 0 && B < 32 && (RawButtons & (1u << B))) Mask |= 1 << I;
	}
	return Mask;
}

void FRiderRig::PreviewButtons(uint32 State)
{
	const uint32 Changed = State & ~PreviousRaw;
	if (Changed) LastButton = FMath::CountTrailingZeros(Changed) + 1;
	PreviousRaw = State;
	const uint8 Next = MapButtons(State);
	const uint8 Rising = Next & ~Previous;
	const bool bBoth = (Next & 3) == 3;
	if (bBoth && (Rising & 3)) ++Conflicts;
	for (int32 I = 0; I < 4; ++I)
		if ((Rising & (1 << I)) && (!bBoth || I >= 2)) ++Presses[I];
	Previous = Next;
}

bool FRiderRig::CanUse(FString& Reason) const
{
	if (bDemo || !bLive || !Devices.IsValidIndex(DeviceIndex) || Profile.DeviceId != Devices[DeviceIndex].Id)
	{
		Reason = TEXT("Select a connected USB device first.");
		return false;
	}
	if (!Profile.Valid(Reason)) return false;
	bool bAssigned = false;
	for (int32 I = 0; I < 5; ++I)
		if (Profile.Axes[I].Channel >= 0) bAssigned = true;
	for (int32 B : Profile.Buttons) if (B >= 0) bAssigned = true;
	FRiderCommands Sample;
	FRiderBuffer Test;
	if (!bAssigned || !Apply(Sample, Test, 0, LastPoll))
	{
		Reason = TEXT("Assign at least one control. Remove any missing axes or buttons.");
		return false;
	}
	return true;
}

void FRiderRig::CheckStop(FRiderBuffer& Events, uint8 Keys, double Now) const
{
	const int32 Stop=Profile.Buttons[3];
	if (Stop<0 || Stop>=32) return;
	const uint32 Bit=1u<<Stop;
	// A failed DirectInput drain (including stale or overflow) can hide a
	// short press. Fail closed when this device owns a stop switch.
	const bool Lost=!bLive || !(Raw.ButtonMask & Bit) || !FMath::IsFinite(Now-LastPoll) ||
		Now<LastPoll || Now-LastPoll>FRiderBuffer::Timeout;
	if (Lost || (Raw.Buttons & Bit) || Raw.Changes.ContainsByPredicate([Bit](uint32 State){ return (State & Bit)!=0; }))
		Events.Buttons(Keys | 8,Now);
}

bool FRiderRig::Apply(FRiderCommands& Input, FRiderBuffer& Events, uint8 Keys, double Now) const
{
	CheckStop(Events,Keys,Now);
	if (!bLive || !FMath::IsFinite(Now) || !FMath::IsFinite(LastPoll) || Now < LastPoll || Now - LastPoll > FRiderBuffer::Timeout) return false;
	float* Targets[] = {&Input.Steer, &Input.Throttle, &Input.Clutch, &Input.FrontBrake, &Input.RearBrake};
	for (int32 I = 0; I < 5; ++I)
	{
		if (Profile.Axes[I].Channel < 0) continue;
		if (!Present(I) || !(RawAxis(I)>=0.f && RawAxis(I)<=1.f) || !Profile.Axes[I].Valid(I == 0)) return false;
		*Targets[I] = Output(I);
	}
	if (Present(0))
	{
		Input.bMeasuredBars = true;
		const auto& A = Profile.Axes[0];
		// Preserve measured angle independently of the intent dead zone.
		FRiderAxis Angle = A;
		Angle.DeadZone = 0.f;
		Input.BarDegrees = Angle.Normalize(RawAxis(0), true) * Profile.SteeringDegrees;
	}
	for (int32 B : Profile.Buttons)
		if (B >= 0 && (B >= 32 || !(Raw.ButtonMask & (1u << B)))) return false;
	for (uint32 Mask : Raw.Changes) Events.Buttons(Keys | MapButtons(Mask), Now);
	Events.Buttons(Keys | MapButtons(Raw.Buttons), Now);
	Input.SampleTimeSeconds = LastPoll;
	return true;
}
