// Included inside EngineVoice for the private Development Editor comparison only.
// No sound card, world tick, user preferences or live controller required.
static bool CompareAudioV2()
{
	constexpr int32 Rate = 48000, Block = Rate / 60;
	auto A = MakeShared<FEngineVoiceFeed, ESPMode::ThreadSafe>();
	auto B = MakeShared<FEngineVoiceFeed, ESPMode::ThreadSafe>();
	FString Folder;
	if (!B->Bank.Load(Folder)) return false;
	B->bAudioV2 = true;
	const bool bRecorded = A->Recording.Load();
	B->Recording = A->Recording;
	const FAudioV2Settings Defaults{};
	B->SetAudioV2(Defaults);
	float Left[Block], Right[Block];

	// Independent dry start, idle and kill check, with no gear or lever events.
	{
		FGenerator Baseline(A, Rate), Preview(B, Rate);
		FManualDrive Ignition;
		Ignition.ResetOff();
		FRiderCommands Input;
		Input.bValid = true;
		const ERiderEvent Start[] = { ERiderEvent::Start }, Kill[] = { ERiderEvent::Kill };
		for (int32 Step = 0; Step < 480; ++Step)
		{
			if (Step == 12) Ignition.Step(0., Input, Start);
			else if (Step == 390) Ignition.Step(0., Input, Kill);
			else Ignition.Step(0., Input);
			const auto& S = Ignition.State;
			A->Send(float(S.Rpm), 0.f, 0.f, PhaseOf(S), .65f);
			B->Send(float(S.Rpm), 0.f, 0.f, PhaseOf(S), .65f);
			Baseline.OnGenerateAudio(Left, Block/2);
			Preview.OnGenerateAudio(Right, Block/2);
			if (FMemory::Memcmp(Left, Right, sizeof(float)*Block/2))
			{
				UE_LOG(LogTemp, Error, TEXT("EngineVoice V2 ignition mismatch at step %d"), Step);
				return false;
			}
		}
	}

	// Short, deliberately synthetic commands isolate each setting. Compare the
	// same deterministic voice twice with exactly one gain changed. No export.
	auto Probe = [&](const FAudioV2Settings& Tuning, bool bOriginal, float RoadMps = 0.f, bool bControls = true)
	{
		TArray<float> Out;
		Out.SetNumUninitialized(60 * Block);
		B->SetAudioV2(Tuning);
		auto& Feed = bOriginal ? A : B;
		FGenerator Voice(Feed, Rate);
		for (int32 Frame = 0; Frame < 60; ++Frame)
		{
			const bool bDrive = Frame < 24;
			const bool bShift = Frame >= 43 && Frame < 51;
			Feed->Send(3600.f, bDrive ? .72f : 0.f, bDrive ? .5f : bShift ? 0.f : -.17f,
				EVoicePhase::Running, .65f, false, 0, bControls && Frame >= 46 ? 3 : 2,
				bControls && bShift ? 1.f : 0.f, Frame < 54 ? RoadMps : 0.f);
			Voice.OnGenerateAudio(Out.GetData() + Frame * Block, Block);
		}
		return Out;
	};
	FAudioV2Settings Bypass = Defaults;
	Bypass.bEnabled = false;
	if (Probe(Defaults, true) != Probe(Bypass, false))
	{
		UE_LOG(LogTemp, Error, TEXT("EngineVoice V2 bypass differs from original"));
		return false;
	}
	const TArray<float> Standard = Probe(Defaults, false);
	FAudioV2Settings Quiet = Defaults, Loud = Defaults;
	Quiet.Events = 0.f;
	Loud.Events = 2.f;
	const TArray<float> NoEvents = Probe(Quiet, false);
	// A lever movement must never alter the decoded engine load. Include
	// a stop after rolling to catch any queued clicks or replayed tails.
	if (NoEvents != Probe(Defaults, false, 0.f, false)) return false;
	for (float RoadMps : {-.3f, .05f, 13.4f, 30.f})
		if (Probe(Loud, false, RoadMps) != NoEvents) return false;
	float ClickPeak = 0.f;
	for (int32 I = 0; I < Standard.Num(); ++I)
		ClickPeak = FMath::Max(ClickPeak, FMath::Abs(Standard[I] - NoEvents[I]));
	if (!(ClickPeak > .001f && ClickPeak < .051f)) return false;
	FAudioV2Player::FVoiceFilter Filter(Rate);
	auto ResponseDb = [&](float Hz)
	{
		double Power = 0.;
		for (int32 I = 0; I < Rate/5; ++I)
		{
			const float Sample = Filter.Step(FMath::Sin(2.f * UE_PI * Hz * I / Rate));
			if (I >= Rate/10) Power += double(Sample) * Sample;
		}
		return 10. * FMath::LogX(10., Power * 20. / Rate);
	};
	const double Bass = ResponseDb(100.f), Mid = ResponseDb(420.f), High = ResponseDb(600.f);
	UE_LOG(LogTemp,Display,TEXT("EngineVoice V2 movingSilent=4 loadIsolated=1 stoppedEventPeak=%.5f depthDb100=%.2f depthDb420=%.2f depthDb600=%.2f"),
		ClickPeak, Bass, Mid, High);
	if (!(Bass > -.5 && Bass < .1 && Mid < -10. && High < -16.)) return false;
	FAudioV2Settings Maximal = Defaults;
	for (const auto& Channel : AudioV2Menu::Channels)
	{
		FAudioV2Settings Muted = Defaults;
		Muted.*Channel.Member = 0.f;
		Maximal.*Channel.Member = 2.f;
		const TArray<float> Changed = Probe(Muted, false);
		double Power = 0.;
		for (int32 I = 0; I < Standard.Num(); ++I) Power += FMath::Square(double(Standard[I] - Changed[I]));
		const double Difference = FMath::Sqrt(Power / Standard.Num());
		UE_LOG(LogTemp, Display, TEXT("EngineVoice V2 gain=%s rmsDelta=%.7f"), Channel.Key, Difference);
		if (!(Difference > 1.e-6 && Difference < 2.)) return false;
	}
	for (const float Value : Probe(Maximal, false)) if (!(FMath::Abs(Value) < 1.f)) return false;
	B->SetAudioV2(Defaults);
	// Exercise all three states separately at steady RPM, including the
	// unloaded samples that the continuous in-gear pull should never use.
	for (float Torque : {0.f, .55f, -.16f})
	{
		FGenerator Check(B,Rate);
		float Lowest = 1.f;
		for (int32 Rpm = 2500; Rpm <= 10000; Rpm += 250)
		{
			B->Send(Rpm, Torque < 0.f ? 0.f : .65f, Torque, EVoicePhase::Running, .65f);
			for (int32 I = 0; I < 9; ++I) Check.OnGenerateAudio(Right,Block);
			for (float Sample : Right) if (!(FMath::Abs(Sample) < 1.f)) return false;
			// The uppermost overrun is deliberately synthetic beyond usable samples.
			if (Torque >= 0.f || Rpm <= 9200) Lowest = FMath::Min(Lowest, Check.PreviewBlend());
		}
		UE_LOG(LogTemp,Display,TEXT("EngineVoice V2 coverage load=%.2f minBlend=%.4f"),Torque,Lowest);
		if (Lowest < .005f) return false;
	}

	// A single 120 Hz manual drivetrain on the same ideal level road used by
	// VerifyCoast. Send each completed pair of steps to both actual generators.
	FManualDrive Bike;
	Bike.ResetOff();
	const auto& S = Bike.State;
	FRiderCommands Rider;
	Rider.bValid = true;
	FGenerator Current(A, Rate), Candidate(B, Rate);
	TArray<int16> Original, Preview;
	FString Trace(TEXT("seconds,event,rpm,throttle,gear,load,clutch,blend,cut\n"));
	double Speed = 0., Peak = 0., PeakRpm = 0., QuietestCut = 1.;
	float PeakBlend = 0.f;
	int32 Frame = 0, CutFrames = 0;
	bool bValid = true;
	auto Advance = [&](const TCHAR* Event, float Gas, float Lever, TConstArrayView<ERiderEvent> Buttons = {})
	{
		Rider.Throttle = Gas;
		Rider.Clutch = Lever;
		Speed = Bike.Step(Speed, Rider, Buttons);
		Speed = Bike.Step(Speed, Rider);
		const float Load = FMath::Clamp(float(S.ClutchNm / 68.), -1.f, 1.f);
		A->Send(float(S.Rpm), Gas, Load, PhaseOf(S), .65f, S.bCut, S.CutSerial, S.Gear, Lever, float(Speed));
		B->Send(float(S.Rpm), Gas, Load, PhaseOf(S), .65f, S.bCut, S.CutSerial, S.Gear, Lever, float(Speed));
		Current.OnGenerateAudio(Left, Block);
		Candidate.OnGenerateAudio(Right, Block);
		PeakRpm = FMath::Max(PeakRpm, S.Rpm);
		PeakBlend = FMath::Max(PeakBlend, Candidate.PreviewBlend());
		Trace += FString::Printf(TEXT("%.6f,%s,%.3f,%.5f,%d,%.5f,%.5f,%.5f,%d\n"), Frame/60., Event,
			S.Rpm, Gas, S.Gear, Load, Lever, Candidate.PreviewBlend(), int32(S.bCut));
		++Frame;
		double Power = 0.;
		for (int32 I = 0; I < Block; ++I)
		{
			if (!(FMath::Abs(Left[I]) < 1.f && FMath::Abs(Right[I]) < 1.f))
			{
				bValid = false;
				return;
			}
			Peak = FMath::Max(Peak, FMath::Abs(double(Right[I])));
			Power += Right[I] * Right[I];
			Original.Add(int16(FMath::RoundToInt(Left[I] * 32767.f)));
			Preview.Add(int16(FMath::RoundToInt(Right[I] * 32767.f)));
		}
		if (S.bCut)
		{
			++CutFrames;
			QuietestCut = FMath::Min(QuietestCut, FMath::Sqrt(Power / Block));
		}
	};
	const ERiderEvent Start[] = { ERiderEvent::Start }, Down[] = { ERiderEvent::Down };
	const ERiderEvent Up[] = { ERiderEvent::Up }, Kill[] = { ERiderEvent::Kill };
	Advance(TEXT("start"), 0.f, 0.f, Start);
	for (int32 I = 1; I < 60; ++I) Advance(TEXT("start"), 0.f, 0.f);
	for (int32 I = 0; I < 90; ++I) Advance(TEXT("idle"), 0.f, 0.f);
	bValid &= S.bRunning;
	for (int32 I = 1; I <= 5; ++I) Advance(TEXT("launch"), 0.f, I / 5.f);
	Advance(TEXT("launch"), 0.f, 1.f, Down);
	for (int32 I = 0; I < 10; ++I) Advance(TEXT("launch"), 0.f, 1.f);
	for (int32 I = 0; I < 18; ++I) Advance(TEXT("launch"), .50f, 1.f);
	for (int32 I = 0; I < 60; ++I) Advance(TEXT("launch"), .50f, .65f * (59-I)/60.f);
	for (int32 I = 0; I < 180 && S.Rpm < 3800.; ++I) Advance(TEXT("launch"), .50f, 0.f);
	if (!S.bLocked || S.Gear != 1) return false;
	const double Resistance = (MT07::CurbKg + Bike.Settings.RiderKg) * 9.81 * MT07::Rolling
		+ .5 * 1.225 * MT07::CdAreaM2 * Speed * Speed;
	const double Drag = FEngineParameters::DragNm(S.Rpm);
	const float Steady = float((Drag + Resistance / (MT07::RadPerMetre(1) * MT07::Efficiency)) /
		(Drag + FEngineParameters{}.FullThrottleNm(S.Rpm)));
	for (int32 I = 0; I < 120; ++I) Advance(TEXT("steady"), Steady, 0.f);
	for (int32 I = 0; I < 360 && !S.CutSerial; ++I) Advance(TEXT("pull"), 1.f, 0.f);
	for (int32 I = 0; I < 80; ++I) Advance(TEXT("limiter"), 1.f, 0.f);
	for (int32 I = 1; I <= 5; ++I) Advance(TEXT("shift"), 0.f, I / 5.f);
	Advance(TEXT("shift"), 0.f, 1.f, Up);
	for (int32 I = 0; I < 6; ++I) Advance(TEXT("shift"), 0.f, 1.f);
	for (int32 I = 1; I <= 9; ++I) Advance(TEXT("shift"), .18f, 1.f - I / 9.f);
	for (int32 I = 0; I < 120 && S.Rpm < 9200.; ++I) Advance(TEXT("second"), .82f, 0.f);
	bValid &= S.Gear == 2 && !S.Rejected && !S.bStalled && S.bRunning;
	const int32 Lift = Frame;
	for (int32 I = 0; I < 540 && S.Rpm > 2700.; ++I) Advance(TEXT("lift"), 0.f, 0.f);
	bValid &= S.bLocked && S.ClutchNm < 0.;
	const int32 Pull = Frame;
	for (int32 I = 1; I <= 5; ++I) Advance(TEXT("clutch"), 0.f, I / 5.f);
	for (int32 I = 0; I < 150; ++I) Advance(TEXT("settle"), 0.f, 1.f);
	bValid &= S.bRunning && S.ClutchNm == 0. && S.Rpm > 1200. && S.Rpm < 1500.;
	Advance(TEXT("kill"), 0.f, 1.f, Kill);
	for (int32 I = 1; I < 60; ++I) Advance(TEXT("kill"), 0.f, 1.f);
	UE_LOG(LogTemp, Display, TEXT("EngineVoice A/B V2 recorded=%d ignitionIdentical=1 bypassIdentical=1 loops=%d peakBlend=%.3f lift=%.3fs clutch=%.3fs samples=%d rpm=%.1f cuts=%u cutFrames=%d minCut=%.5f peak=%.4f"),
		bRecorded, B->Bank.Loops.Num(), PeakBlend, Lift/60., Pull/60., Original.Num(), PeakRpm, S.CutSerial, CutFrames, QuietestCut, Peak);
	if (!bValid || !S.bKilled || PeakBlend < .05f || PeakRpm < 9900. || S.CutSerial < 2 ||
		CutFrames < 2 || QuietestCut < .001 || Original == Preview || Original.Num() != Frame * Block) return false;
	auto Write = [&](const TCHAR* Name, const TArray<int16>& PCM)
	{
		TArray<uint8> Wav;
		SerializeWaveFile(Wav, reinterpret_cast<const uint8*>(PCM.GetData()), PCM.Num()*sizeof(int16), 1, Rate);
		return FFileHelper::SaveArrayToFile(Wav, *(Folder / Name), &IFileManager::Get(), FILEWRITE_NoReplaceExisting);
	};
	return Write(TEXT("Current.wav"), Original) && Write(TEXT("Candidate.wav"), Preview) &&
		FFileHelper::SaveStringToFile(Trace, *(Folder / TEXT("Trace.csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
			&IFileManager::Get(), FILEWRITE_NoReplaceExisting);
}
