#include "RiderUsb.h"

#if PLATFORM_WINDOWS
#include "RiderCommands.h"
#include "Templates/RefCounting.h"
#include "Windows/AllowWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_START
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif
#include <dinput.h>
THIRD_PARTY_INCLUDES_END
#include "Windows/HideWindowsPlatformTypes.h"
#endif

struct FRiderUsb::FImpl
{
	FString Message = TEXT("No USB controller selected");

#if PLATFORM_WINDOWS
	TRefCountPtr<IDirectInput8W> Input;
	TRefCountPtr<IDirectInputDevice8W> Device;
	DIPROPRANGE Ranges[8] = {};
	uint8 AxisMask = 0;
	uint32 ButtonMask = 0;
	uint32 Buttons = 0;
	bool bFirst = true;

	bool Initialize()
	{
		if (Input) return true;
		// In an Editor build this code lives in a module DLL.
		HMODULE Module = nullptr;
		static const int ModuleAnchor = 0;
		if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			reinterpret_cast<LPCWSTR>(&ModuleAnchor), &Module)
			|| FAILED(DirectInput8Create(Module, DIRECTINPUT_VERSION, IID_IDirectInput8W,
				reinterpret_cast<void**>(Input.GetInitReference()), nullptr)))
		{
			Message = TEXT("Windows joystick service unavailable");
			return false;
		}
		return true;
	}

	struct FSearch
	{
		TArray<FRiderUsbDevice> Items;
		const FString* Requested = nullptr;
		GUID Match = {};
		bool bFound = false;
	};

	static BOOL CALLBACK Collect(const DIDEVICEINSTANCEW* Info, void* Context)
	{
		FSearch& Search = *static_cast<FSearch*>(Context);
		// Use the instance GUID, never a product name or transient list index.
		const GUID& Guid = Info->guidInstance;
		const FString Id = BytesToHex(reinterpret_cast<const uint8*>(&Guid), sizeof(Guid));
		if (!Search.Requested)
		{
			Search.Items.Add(FRiderUsbDevice{Id, FString(Info->tszProductName)});
		}
		else if (*Search.Requested == Id)
		{
			Search.Match = Guid;
			Search.bFound = true;
			return DIENUM_STOP;
		}
		return DIENUM_CONTINUE;
	}

	bool SearchAttached(FSearch& Search)
	{
		if (!Initialize()) return false;
		if (FAILED(Input->EnumDevices(DI8DEVCLASS_GAMECTRL, Collect, &Search, DIEDFL_ATTACHEDONLY)))
		{
			Message = TEXT("Unable to enumerate Windows joysticks");
			return false;
		}
		return true;
	}

	bool Configure()
	{
		// Non-exclusive foreground access. Never collect inputs from another app.
		HWND Window = ::GetActiveWindow();
		if (!Window || FAILED(Device->SetCooperativeLevel(Window, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE))
			|| FAILED(Device->SetDataFormat(&c_dfDIJoystick))) return false;

		DIPROPDWORD Buffer = {};
		Buffer.diph = {sizeof(Buffer), sizeof(DIPROPHEADER), 0, DIPH_DEVICE};
		Buffer.dwData = 512;
		if (FAILED(Device->SetProperty(DIPROP_BUFFERSIZE, &Buffer.diph))) return false;

		// Query the selected data format by offset so sparse devices keep their slot numbers.
		AxisMask = 0;
		ButtonMask = 0;
		for (int32 Slot = 0; Slot < 8; ++Slot)
		{
			DIPROPRANGE& Range = Ranges[Slot];
			Range.diph = {sizeof(Range), sizeof(DIPROPHEADER), ::DWORD(Slot * sizeof(LONG)), DIPH_BYOFFSET};
			if (SUCCEEDED(Device->GetProperty(DIPROP_RANGE, &Range.diph)) && Range.lMax > Range.lMin
				&& Range.lMin != DIPROPRANGE_NOMIN && Range.lMax != DIPROPRANGE_NOMAX)
			{
				AxisMask |= uint8(1u << Slot);
			}
		}
		for (int32 Slot = 0; Slot < 32; ++Slot)
		{
			DIDEVICEOBJECTINSTANCEW Info = {};
			Info.dwSize = sizeof(Info);
			if (SUCCEEDED(Device->GetObjectInfo(&Info, DIJOFS_BUTTON(Slot), DIPH_BYOFFSET)))
			{
				ButtonMask |= 1u << Slot;
			}
		}
		bFirst = true;
		Buttons = 0;
		return (AxisMask || ButtonMask) && SUCCEEDED(Device->Acquire());
	}

	bool Read(FRiderUsbSample& Out)
	{
		DIJOYSTATE State = {};
		if (FAILED(Device->Poll()) || FAILED(Device->GetDeviceState(sizeof(State), &State))) return false;

		// Use one bounded drain per poll. On overflow we cannot reconstruct event order.
		DIDEVICEOBJECTDATA Events[512];
		::DWORD Count = UE_ARRAY_COUNT(Events);
		if (Device->GetDeviceData(sizeof(Events[0]), Events, &Count, 0) != DI_OK || Count >= UE_ARRAY_COUNT(Events))
			return false;

		if (bFirst)
		{
			// A switch already held at acquisition is a level, never a new press.
			for (int32 Slot = 0; Slot < 32; ++Slot)
			{
				if (State.rgbButtons[Slot] & 0x80) Buttons |= 1u << Slot;
			}
			Buttons &= ButtonMask;
		}
		const uint32 NowMs = uint32(::GetTickCount64());
		for (::DWORD Index = 0; Index < Count;)
		{
			// Objects changed in one report share a sequence number. Apply them
			// together so simultaneous up/down is visible to conflict detection.
			const ::DWORD Sequence = Events[Index].dwSequence;
			uint32 Next = Buttons;
			do
			{
				const DIDEVICEOBJECTDATA& Event = Events[Index++];
				const uint32 Slot = Event.dwOfs - DIJOFS_BUTTON0;
				if (Slot >= 32 || !(ButtonMask & (1u << Slot))) continue;
				// DirectInput timestamps use system milliseconds, at finer resolution
				// than GetTickCount. Signed subtraction accommodates wrap and rounding.
				if (!bFirst && int32(NowMs - Event.dwTimeStamp) > int32(FRiderBuffer::Timeout * 1000.)) return false;
				if (Event.dwData & 0x80) Next |= 1u << Slot;
				else Next &= ~(1u << Slot);
			}
			while (Index < Count && Events[Index].dwSequence == Sequence);
			if (!bFirst && Next != Buttons)
			{
				if (Out.Changes.Num() == 64) return false;
				Out.Changes.Add(Next);
			}
			Buttons = Next;
		}
		// Use the buffered state for buttons after seeding. Merging a second
		// snapshot here could deliver a press twice at the sampling boundary.
		bFirst = false;
		Out.Buttons = Buttons;
		Out.ButtonMask = ButtonMask;
		Out.AxisMask = AxisMask;
		const LONG Values[] = {State.lX, State.lY, State.lZ, State.lRx, State.lRy, State.lRz,
			State.rglSlider[0], State.rglSlider[1]};
		for (int32 Slot = 0; Slot < 8; ++Slot)
		{
			if (!(AxisMask & (1u << Slot))) continue;
			const DIPROPRANGE& Range = Ranges[Slot];
			if (Values[Slot]<Range.lMin || Values[Slot]>Range.lMax)
			{
				// Missing mapped channels invalidate drive. Never convert an
				// impossible raw sample to valid full throttle.
				Out.AxisMask &= uint8(~(1u<<Slot));
				continue;
			}
			const double Level = (double(Values[Slot]) - Range.lMin) / (double(Range.lMax) - Range.lMin);
			Out.Axes[Slot] = float(FMath::Clamp(Level, 0., 1.));
		}
		return true;
	}
#endif
};

FRiderUsb::FRiderUsb() : Impl(MakeUnique<FImpl>()) {}

FRiderUsb::~FRiderUsb()
{
	Close();
}

TArray<FRiderUsbDevice> FRiderUsb::Enumerate()
{
#if PLATFORM_WINDOWS
	FImpl::FSearch Search;
	if (Impl->SearchAttached(Search))
	{
		if (!Impl->Device)
		{
			Impl->Message = Search.Items.IsEmpty() ? TEXT("No USB joysticks found") : TEXT("Select a USB joystick");
		}
		return MoveTemp(Search.Items);
	}
#else
	Impl->Message = TEXT("USB input requires Windows");
#endif
	return {};
}

bool FRiderUsb::Open(const FString& Id)
{
	Close();
#if PLATFORM_WINDOWS
	FImpl::FSearch Search;
	Search.Requested = &Id;
	if (!Impl->SearchAttached(Search)) return false;
	if (!Search.bFound)
	{
		Impl->Message = TEXT("Joystick disconnected. Refresh and select again");
		return false;
	}
	if (FAILED(Impl->Input->CreateDevice(Search.Match, Impl->Device.GetInitReference(), nullptr))
		|| !Impl->Configure())
	{
		Close();
		Impl->Message = TEXT("Cannot open joystick. Check game focus and device access");
		return false;
	}
	Impl->Message = TEXT("USB joystick connected");
	return true;
#else
	Impl->Message = TEXT("USB input requires Windows");
	return false;
#endif
}

bool FRiderUsb::Poll(FRiderUsbSample& Out)
{
	Out = {};
#if PLATFORM_WINDOWS
	if (Impl->Device)
	{
		if (Impl->Read(Out)) return true;
		Out = {};
		Close();
		Impl->Message = TEXT("Joystick lost, stale or overflowed. Reconnect and rearm");
	}
#endif
	return false;
}

void FRiderUsb::Close()
{
#if PLATFORM_WINDOWS
	if (Impl->Device)
	{
		Impl->Device->Unacquire();
		Impl->Device.SafeRelease();
	}
#endif
	Impl->Message = TEXT("No USB controller selected");
}

const FString& FRiderUsb::Status() const
{
	return Impl->Message;
}
