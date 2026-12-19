#include "RiderRig.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "ManualDrive.h"
#include "RiderActuators.h"
#include "SimulationClock.h"
#include <limits>

bool VerifyRiderBuffer()
{
	int32 Checks = 0;
	int32 Failures = 0;
	auto Check = [&](bool bPass, const TCHAR* Case)
	{
		++Checks;
		if (bPass) return;
		++Failures;
		UE_LOG(LogTemp, Error, TEXT("InputTest buffer failed: %s"), Case);
	};
	uint64 Sequence = 0;
	auto Snapshot = [&Sequence](double Stamp)
	{
		FRiderCommands Value;
		Value.Sequence = ++Sequence;
		Value.bValid = true;
		Value.SampleTimeSeconds = Stamp;
		return Value;
	};
	constexpr double T = 12.;
	constexpr double Late = T + FRiderBuffer::Timeout + .01;
	constexpr uint8 Up = 1, Down = 2, Start = 4, Kill = 8;
	auto Tap = [&](FRiderBuffer& Queue, uint8 Button)
	{
		Queue.Buttons(Button, T);
		Queue.Buttons(0, T);
	};

	FRiderBuffer Events;
	Check(!Events.Accept(Snapshot(T), T, true).bValid && !Events.Awaiting(), TEXT("neutral at startup"));
	Tap(Events, Up);
	Tap(Events, Down);
	Tap(Events, Start);
	Check(Events.Accept(Snapshot(T), T, true).bValid && Events.Pending() == 3,
		TEXT("zero fixed steps preserve ordered short presses"));
	Events.Consume(T);
	Check(Events.LastCount == 3 && Events.Last[0] == ERiderEvent::Up && Events.Last[1] == ERiderEvent::Down
		&& Events.Last[2] == ERiderEvent::Start, TEXT("first step preserves ordering"));
	for (int32 Step = 1; Step < 8; ++Step) Events.Consume(T + Step / 120.);
	Check(!Events.Pending() && !Events.LastCount && Events.Delivered[0] == 1 && Events.Delivered[1] == 1
		&& Events.Delivered[2] == 1, TEXT("eight steps deliver each press once"));
	Tap(Events, Up | Down);
	Check(!Events.Pending() && Events.Conflicts == 1, TEXT("simultaneous opposites rejected"));
	Events.Buttons(Up, T);
	Events.Buttons(Up, T);
	Events.Buttons(Up | Down, T);
	Events.Buttons(Down, T);
	Events.Buttons(0, T);
	Check(Events.Pending() == 1 && Events.Conflicts == 2, TEXT("held input and overlapping opposite"));
	Tap(Events, Kill | Start);
	Events.Consume(T);
	Check(Events.NeedsArm() && Events.LastCount == 1 && Events.Last[0] == ERiderEvent::Kill
		&& Events.Delivered[0] == 1, TEXT("kill cancels pending drive events"));

	FRiderCommands Held = Snapshot(T);
	Held.Throttle = 1.f;
	Held.FrontBrake = .6f;
	Held.RearBrake = .4f;
	Events.Buttons(Start, T);
	const FRiderCommands Coast = Events.Accept(Held, T, false);
	Check(!Coast.bValid && Coast.Throttle == 0.f && Coast.FrontBrake == .6f && Coast.RearBrake == .4f,
		TEXT("inhibited input keeps independent fresh brakes"));
	Events.Accept(Snapshot(T), T, true);
	Events.Buttons(0, T);
	Events.Accept(Snapshot(T), T, true);
	Check(Events.NeedsArm(), TEXT("a held starter cannot rearm"));
	Events.Buttons(Start, T);
	Check(!Events.Accept(Snapshot(T), T, true).bValid && Events.Awaiting(), TEXT("separate rearm press"));
	Events.Buttons(0, T);
	Events.Accept(Snapshot(T), T, true);
	Check(Events.Accept(Snapshot(T), T, true).bValid && !Events.Pending(), TEXT("rearm release without starter leak"));
	Tap(Events, Down);
	Events.Clear(false);
	Check(!Events.Pending() && Events.Awaiting(), TEXT("pause/reset clears events"));
	Events.Accept(Snapshot(T), T, true);
	Tap(Events, Start);
	Events.Clear(true);
	Events.Accept(Snapshot(T), T, true);
	Check(!Events.Pending() && Events.NeedsArm(), TEXT("disconnect requires deliberate rearm"));

	auto Reject = [&](FRiderCommands Sample, double Now, const TCHAR* Case)
	{
		FRiderBuffer Queue;
		Queue.Accept(Snapshot(T), T, true);
		Sample.Sequence = ++Sequence;
		Tap(Queue, Up);
		Check(!Queue.Accept(Sample, Now, false).bValid && !Queue.Pending() && Queue.NeedsArm()
			&& Queue.Rejected == 1, Case);
	};
	Reject(Snapshot(T), Late, TEXT("expired input"));
	Reject(Snapshot(T + .01), T, TEXT("future timestamp"));
	Reject(Snapshot(T - .01), T, TEXT("backward timestamp"));
	Reject(Snapshot(Late), Late, TEXT("expired edge invalidates fresh input"));
	FRiderBuffer OldEdge;
	OldEdge.Accept(Snapshot(T),T,true);
	Tap(OldEdge,Up);
	auto Fresh=Snapshot(Late);
	Fresh.Throttle=1.f;
	Fresh.FrontBrake=.6f;
	Fresh.RearBrake=.4f;
	const auto Retained=OldEdge.Accept(Fresh,Late,false);
	Check(!Retained.bValid && Retained.Throttle==0.f && Retained.FrontBrake==.6f &&
		Retained.RearBrake==.4f && !OldEdge.Pending(),TEXT("fresh brake after expired edge"));
	Reject({}, T, TEXT("invalid source"));
	auto Bad = Snapshot(T);
	Bad.Clutch = 1.1f;
	Reject(Bad, T, TEXT("invalid clutch"));
	Bad = Snapshot(T);
	Bad.BarDegrees = std::numeric_limits<float>::quiet_NaN();
	Reject(Bad, T, TEXT("nonfinite angle"));

	FRiderBuffer Duplicate;
	const auto Same = Snapshot(T);
	Duplicate.Accept(Same, T, true);
	Check(!Duplicate.Accept(Same, T, true).bValid && Duplicate.NeedsArm(), TEXT("duplicate sequence"));
	FRiderBuffer Expiry;
	Expiry.Accept(Snapshot(T), T, true);
	Tap(Expiry, Down);
	Expiry.Consume(Late);
	Check(Expiry.NeedsArm() && !Expiry.LastCount && !Expiry.Delivered[1], TEXT("expiration at consumption"));
	FRiderBuffer Overflow;
	Overflow.Accept(Snapshot(T), T, true);
	for (int32 I = 0; I <= FRiderBuffer::Capacity; ++I) Tap(Overflow, Up);
	Check(Overflow.NeedsArm() && !Overflow.Pending() && Overflow.Rejected == 1, TEXT("overflow fails closed"));

	// Start from a running drivetrain in first. No mechanical step is due until
	// after the fault, well beyond the ordinary event lifetime.
	auto VerifyStop = [&](FRiderBuffer& Queue, const TCHAR* Case)
	{
		FManualDrive Drive;
		Drive.State.Gear = 1;
		FRiderActuators Controls;
		Controls.bManual = Controls.bBalance = true;
		Controls.Gas = Controls.Pull = Controls.Front = 1.f;
		FSimulationClock Clock;
		Check(Clock.Consume(.001) == 0 && Queue.KillPending() && Queue.Pending() == 1, Case);
		const double Now = T + .235;
		auto Brake = Snapshot(Now);
		Brake.Throttle = 1.f;
		Brake.FrontBrake = .6f;
		Brake.RearBrake = .4f;
		const auto Inhibited = Queue.Accept(Brake, Now, false);
		const int32 Count = Clock.Consume(.234);
		Queue.Consume(Now);
		const auto Command = Controls.Step(Inhibited);
		double Speed = Drive.Step(4., Command, TConstArrayView<ERiderEvent>(Queue.Last, Queue.LastCount));
		const auto& S = Drive.State;
		Check(Count == 8 && Queue.LastCount == 1 && Queue.Last[0] == ERiderEvent::Kill &&
			!Command.bValid && Command.Throttle == 0.f && Controls.Gas == 0.f && Controls.Pull == 0.f &&
			S.bKilled && !S.bRunning && !S.CrankSteps && S.Gear == 1 && S.Rpm == 0. &&
			S.DriveNm == 0. && S.ClutchNm == 0. && S.FrontNm > 0. && S.RearNm > 0. && Speed < 4., Case);
		for (int32 I = 1; I < Count; ++I) Speed = Drive.Step(Speed, Controls.Step(Inhibited));
		Queue.Consume(Now);
		Drive.Recover();
		Check(S.bKilled && !S.bRunning && !S.Gear && S.Rpm == 0. && !Queue.LastCount &&
			Queue.NeedsArm() && Queue.Delivered[3] == 1 && !Queue.Delivered[0] && !Queue.Delivered[2], Case);
		return Drive;
	};
	enum class EInterruption { Invalid, Stale, Flush, Reset, Timeout };
	auto Interrupt = [&](EInterruption Fault, const TCHAR* Case)
	{
		FRiderBuffer Queue;
		Queue.Accept(Snapshot(T), T, true);
		Tap(Queue, Up);
		Tap(Queue, Start);
		Tap(Queue, Kill);
		Tap(Queue, Start);
		switch (Fault)
		{
		case EInterruption::Invalid: Queue.Accept({}, T, false); break;
		case EInterruption::Stale: Queue.Accept(Snapshot(T), Late, false); break;
		case EInterruption::Flush: Queue.Clear(true); Queue.Clear(false); break;
		case EInterruption::Reset: Queue.Clear(false); break;
		case EInterruption::Timeout: break; // No further input until the hitch.
		}
		VerifyStop(Queue, Case);
	};
	Interrupt(EInterruption::Invalid, TEXT("kill after invalid input"));
	Interrupt(EInterruption::Stale, TEXT("kill after stale input"));
	Interrupt(EInterruption::Flush, TEXT("kill across focus flush"));
	Interrupt(EInterruption::Reset, TEXT("kill across queue reset"));
	Interrupt(EInterruption::Timeout, TEXT("kill beyond event timeout"));
	// Also check the mechanical boundary directly, bypassing queue arbitration.
	FManualDrive Mixed;
	auto Pulled = Snapshot(T);
	Pulled.Clutch = Pulled.Throttle = 1.f;
	const ERiderEvent Conflicting[] = {ERiderEvent::Down, ERiderEvent::Kill, ERiderEvent::Start};
	Mixed.Step(0., Pulled, Conflicting);
	Check(Mixed.State.bKilled && !Mixed.State.Gear && !Mixed.State.CrankSteps && !Mixed.State.bRunning,
		TEXT("drivetrain prioritizes kill over simultaneous shift and restart"));

	FRiderRig Rig;
	FString Reason;
	Check(Rig.bDemo && !Rig.bDrive && !Rig.CanUse(Reason), TEXT("demo locked out of live ride"));
	Rig.Profile.Axes[1].FilterMs = 50.f;
	Rig.Filter(T-.05);
	Rig.Raw.Axes[1] = 1.f;
	Rig.Filter(T);
	Check(FMath::IsNearlyEqual(Rig.Output(1), .63212055f, .0001f), TEXT("filter time constant"));
	Rig.Raw.Axes[1] = 0.f;
	Rig.Filter(Late);
	Check(Rig.Output(1)==0.f, TEXT("stale filter resets without ghost input"));
	Rig.Demo();
	Rig.LastPoll = T;
	for (auto& Axis : Rig.Profile.Axes) Axis.DeadZone = 0.f;
	Rig.Raw.Axes[0] = .75f;
	Rig.Raw.Axes[1] = .125f;
	Rig.Raw.Axes[2] = .5f;
	Rig.Raw.Axes[3] = .25f;
	Rig.Raw.Axes[4] = 1.f;
	FRiderCommands Input = Snapshot(T);
	FRiderBuffer Stream;
	Stream.Accept(Snapshot(T), T, true);
	Check(Rig.Apply(Input, Stream, 0, T) && Input.bMeasuredBars && Input.BarDegrees == 12.5f && Input.Steer == .5f
		&& Input.Throttle == .125f && Input.Clutch == .5f && Input.FrontBrake == .25f && Input.RearBrake == 1.f,
		TEXT("five simultaneous demo axes"));
	Rig.Profile.Axes[0].DeadZone = .2f;
	Rig.Raw.Axes[0] = .5625f;
	Check(Rig.Apply(Input, Stream, 0, T) && Input.Steer == 0.f && Input.BarDegrees == 3.125f,
		TEXT("steering degrees bypass assisted dead zone"));
	Rig.PreviewButtons(Up | Down);
	Rig.PreviewButtons(0);
	Rig.PreviewButtons(Down);
	Rig.PreviewButtons(Down);
	Check(Rig.Conflicts == 1 && Rig.Presses[0] == 0 && Rig.Presses[1] == 1, TEXT("monitor conflicts and held"));
	Rig.ResetMonitor();
	Check(!Rig.Conflicts && !Rig.Presses[1], TEXT("reset monitor"));

	// A single knob and two switches. No real joystick is opened.
	Rig.bDemo = false;
	Rig.Devices.Add(FRiderUsbDevice{TEXT("test"), TEXT("Synthetic bench")});
	Rig.DeviceIndex = 0;
	Rig.Profile = FRiderProfile{};
	Rig.Profile.DeviceId = TEXT("test");
	Check(!Rig.CanUse(Reason), TEXT("no assignments"));
	Rig.Profile.Axes[2].Channel = 7;
	Rig.Profile.Buttons[0] = 31;
	Rig.Profile.Buttons[1] = 5;
	Rig.Raw.AxisMask = 1u << 7;
	Rig.Raw.Axes[7] = 1.f;
	Rig.Raw.ButtonMask = (1u << 31) | (1u << 5);
	Check(Rig.CanUse(Reason), TEXT("partially connected controller"));
	Input = Snapshot(T);
	Input.Steer = -.25f;
	Input.Throttle = .375f;
	Input.FrontBrake = .625f;
	Input.RearBrake = .75f;
	Rig.Raw.Changes.Add(1u << 31);
	Rig.Raw.Changes.Add(0);
	Rig.Raw.Buttons = 1u << 5;
	Check(Rig.Apply(Input, Stream, 0, T) && Input.Clutch == 1.f && Input.Steer == -.25f && !Input.bMeasuredBars
		&& Input.Throttle == .375f && Input.FrontBrake == .625f && Input.RearBrake == .75f,
		TEXT("unassigned channels retain existing inputs"));
	Stream.Consume(T);
	Check(Stream.LastCount == 2 && Stream.Last[0] == ERiderEvent::Up && Stream.Last[1] == ERiderEvent::Down
		&& Stream.Held() == Down, TEXT("sparse USB buttons preserve transitions and final level"));
	Rig.Raw.Changes.Reset();
	Rig.Raw.Buttons = 0;
	Rig.Apply(Input, Stream, Start, T);
	Check(Stream.Pending() == 1 && Stream.Held() == Start, TEXT("keyboard starter with USB"));
	Stream.Consume(T);
	Check(!Rig.Apply(Input, Stream, 0, Late) && !Rig.Apply(Input, Stream, 0, T - .01), TEXT("stale/future USB"));
	Rig.LastPoll = std::numeric_limits<double>::quiet_NaN();
	Check(!Rig.Apply(Input, Stream, 0, T), TEXT("nonfinite USB time"));
	Rig.LastPoll = T;
	Rig.Raw.AxisMask = 0;
	Check(!Rig.CanUse(Reason) && !Rig.Apply(Input, Stream, 0, T), TEXT("missing assigned axis"));
	Rig.Raw.AxisMask = 1u << 7;
	Rig.Raw.ButtonMask = 1u << 5;
	Check(!Rig.CanUse(Reason) && !Rig.Apply(Input, Stream, 0, T), TEXT("missing assigned button"));
	Rig.Raw.ButtonMask = MAX_uint32;
	// A buffered, already released kill switch must survive rejection of a
	// separate bad axis in that same USB report.
	FRiderBuffer UsbQueue;
	UsbQueue.Accept(Snapshot(T), T, true);
	Rig.Profile.Buttons[3] = 3;
	Rig.Raw.Changes.Add(1u << 3);
	Rig.Raw.Changes.Add(0);
	Rig.Raw.Axes[7] = std::numeric_limits<float>::quiet_NaN();
	Input = Snapshot(T);
	Input.bValid = Rig.Apply(Input, UsbQueue, Start | Up, T);
	Check(!Input.bValid && !UsbQueue.Accept(Input, T, false).bValid, TEXT("reject malformed USB axis"));
	auto Recovered = VerifyStop(UsbQueue, TEXT("USB kill despite malformed axis"));
	Rig.Raw.Changes.Reset();
	Rig.Profile.Axes[2].Channel = -1;
	Rig.Profile.Axes[1].Channel = 7;
	double ReconnectTime = T + .25;
	auto Reconnect = [&](float Level, uint8 Keys)
	{
		const double Now = ReconnectTime;
		ReconnectTime += FEngineModel::StepSeconds;
		Rig.LastPoll = Now;
		Rig.Raw.Axes[7] = Level;
		auto Sample = Snapshot(Now);
		Sample.bValid = Rig.Apply(Sample, UsbQueue, Keys, Now);
		auto Accepted = UsbQueue.Accept(Sample, Now, Sample.Throttle == 0.f);
		UsbQueue.Consume(Now);
		Recovered.Step(0., Accepted, TConstArrayView<ERiderEvent>(UsbQueue.Last, UsbQueue.LastCount));
		return Accepted;
	};
	// A USB report drained during a menu still carries its stop edge.
	FRiderBuffer Paused;
	Rig.Raw.Changes.Add(1u<<3);
	Rig.CheckStop(Paused,0,Rig.LastPoll);
	Rig.Raw.Changes.Reset();
	Paused.Clear(false);
	Check(Paused.KillPending(),TEXT("paused USB stop retained"));
	FRiderBuffer Stale;
	Rig.CheckStop(Stale,Start,Rig.LastPoll+.234);
	Check(Stale.KillPending() && Stale.NeedsArm(),TEXT("stale assigned stop fails closed"));
	Rig.bLive = false;
	Check(!Reconnect(1.f, 0).bValid, TEXT("USB unavailable"));
	Check(Recovered.State.bKilled && UsbQueue.Delivered[3]==2,TEXT("unavailable assigned stop fails closed"));
	Rig.bLive = true;
	const auto OpenThrottle = Reconnect(1.f, Start);
	Reconnect(0.f, Start);
	Check(!OpenThrottle.bValid && !OpenThrottle.Throttle && UsbQueue.NeedsArm() && Recovered.State.bKilled,
		TEXT("held throttle and held starter block reconnect"));
	Reconnect(0.f, 0);
	Reconnect(0.f, Start);
	Reconnect(0.f, 0);
	Check(!UsbQueue.Awaiting() && Recovered.State.bKilled && !Recovered.State.CrankSteps && !UsbQueue.Delivered[2],
		TEXT("USB rearm is separate from restart"));
	const auto Cranking = Reconnect(0.f, Start);
	for (int32 I = 1; I < 36; ++I) Reconnect(0.f, 0);
	Check(Cranking.bValid && Recovered.State.bRunning && !Recovered.State.bKilled && Recovered.State.Rpm > 0. &&
		UsbQueue.Delivered[2] == 1, TEXT("intentional neutral restart after USB rearm"));
	Rig.Profile.DeviceId = TEXT("other");
	Check(!Rig.CanUse(Reason), TEXT("different device"));
	Rig.Poll();
	Check(!Rig.bLive && !Rig.Apply(Input, Stream, 0, T), TEXT("failed poll invalidates rig"));

	const auto Available = Rig.Usb.Enumerate();
	Check(!Rig.Usb.Open(TEXT("invalid-device")), TEXT("no fallback for invalid USB ID"));
	Rig.Raw.Buttons = MAX_uint32;
	Rig.Raw.Changes.Add(Up);
	Rig.Raw.AxisMask = 255;
	Check(!Rig.Usb.Poll(Rig.Raw) && !Rig.Raw.AxisMask && !Rig.Raw.Buttons && Rig.Raw.Changes.IsEmpty(),
		TEXT("failed USB poll clears sample"));
	Rig.Usb.Close();
	Rig.Usb.Close();
	UE_LOG(LogTemp, Display, TEXT("InputTest buffer checks=%d failures=%d enumerated=%d demoAxes=5 syntheticUsbAxes=1 conflicts=%u"),
		Checks, Failures, Available.Num(), Events.Conflicts);
	return Failures == 0;
}
#endif
