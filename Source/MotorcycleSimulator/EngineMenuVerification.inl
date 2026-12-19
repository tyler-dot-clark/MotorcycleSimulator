// Drive two real engine generators with identical inputs. One remains on the
// road so sample-level recovery checks also cover V2 loop phase and gain.
static bool VerifyMenuTransition()
{
	auto Feed = MakeShared<FEngineVoiceFeed, ESPMode::ThreadSafe>();
	auto DryFeed = MakeShared<FEngineVoiceFeed, ESPMode::ThreadSafe>();
	FRecording Take;
	const bool bLocal = Take.Load();
	FString Folder;
	const bool bV2 = FAudioV2Settings::IsRequested() && Feed->Bank.Load(Folder);
	if (bV2)
	{
		DryFeed->Bank = Feed->Bank;
		Feed->bAudioV2 = DryFeed->bAudioV2 = true;
	}
	bool bPassed = true;
	for (int32 Rate : {44100, 48000})
	for (int32 Frames : {30, 60, 120})
	{
		// Include an unrecorded starter on hosts with a personal WAV.
		const bool bUseTake = Frames != 30 && bLocal;
		if (bUseTake) Feed->Recording = Take;
		else Feed->Recording.PCM.Reset();
		DryFeed->Recording = Feed->Recording;
		FGenerator Wet(Feed, Rate), Dry(DryFeed, Rate);
		FAudioV2Settings Mix;
		if (Frames == 120)
			for (const auto& Channel : AudioV2Menu::Channels) Mix.*Channel.Member = 2.f;
		Feed->SetAudioV2(Mix);
		DryFeed->SetAudioV2(Mix);
		float Test[1600], Ref[1600];
		double High[2]{}, Power[2]{}, A[2]{}, B[2]{};
		const double Alpha = 1. - FMath::Exp(-2. * UE_DOUBLE_PI * 3000. / Rate);
		float Peak = 0.f;
		int32 Clips = 0, Recovered = 0, Silent = 0;
		bool bOk = true;
		// Non-integral samples/frame at 44.1 kHz / 120 Hz. Count by
		// differences of endpoints so the renderer still gets one second.
		for (int32 Frame = 0; Frame < 4 * Frames; ++Frame)
		{
			const int32 Begin = Frame * Rate / Frames;
			const int32 N = (Frame+1) * Rate / Frames - Begin;
			const bool bQuick = Frame >= Frames/2 && Frame < Frames*2/3;
			const bool bLong = Frame >= Frames*3/2 && Frame < Frames*3;
			// Before entering a menu the lever is pulled. Releasing while
			// frozen must not schedule a mechanical event on the next block.
			const float Lever = Frame < Frames*2/3 ? 1.f : 0.f;
			DryFeed->Send(5400.f,.63f,.55f,EVoicePhase::Running,1.f,false,0,2,Lever,20.f);
			if (bQuick || bLong) Feed->Hold(EVoicePhase::Running,1.f,0);
			else Feed->Send(5400.f,.63f,.55f,EVoicePhase::Running,1.f,false,0,2,Lever,20.f);
			Wet.OnGenerateAudio(Test,N);
			Dry.OnGenerateAudio(Ref,N);
			bOk &= !Wet.HasTransient();
			for (int32 I = 0; I < N; ++I)
			{
				const double T = double(Begin + I) / Rate;
				Peak = FMath::Max(Peak,FMath::Abs(Test[I]));
				if (!(FMath::Abs(Test[I]) < 1.f)) ++Clips;
				if (T < .5 || (T >= 1.35 && T < 1.5) || T >= 3.66)
				{
					bOk &= Test[I] == Ref[I];
					++Recovered;
				}
				if (T >= 2.35 && T < 3.)
				{
					bOk &= Test[I] == 0.f;
					++Silent;
				}
				// Compare high-pass energy as a fraction of total energy.
				// This rejects a plain gain fade with no change of timbre.
				for (int32 Ch = 0; Ch < 2; ++Ch)
				{
					const double X = Ch ? Test[I] : Ref[I];
					A[Ch] += Alpha * (X - A[Ch]);
					B[Ch] += Alpha * (X - A[Ch] - B[Ch]);
					if (T >= 1.84 && T < 2.06)
					{
						High[Ch] += FMath::Square(X - A[Ch] - B[Ch]);
						Power[Ch] += X*X;
					}
				}
			}
		}
		const double HighDb = 10. * FMath::LogX(10.,FMath::Max(1.e-15, High[1]*Power[0] /
			FMath::Max(1.e-15,High[0]*Power[1])));
		bOk &= Power[1] > .01 && Power[1] < Power[0] && HighDb < -4. && !Clips && Peak > .05f;

		// Stationary release and gear/cut discontinuities during a short
		// reversal. A second hold sees a kill before the fade has finished.
		Feed->Send(9200.f,.75f,.4f,EVoicePhase::Running,.6f,false,0,2,1.f);
		Wet.OnGenerateAudio(Test,512);
		Feed->Hold(EVoicePhase::Running,.6f,0);
		Wet.OnGenerateAudio(Test,512);
		Feed->Send(9200.f,.75f,.4f,EVoicePhase::Running,.6f,false,5,1,0.f);
		Wet.OnGenerateAudio(Test,512);
		bOk &= Wet.CutCount == 0 && !Wet.HasTransient();
		Feed->Hold(EVoicePhase::Running,.6f,0);
		Wet.OnGenerateAudio(Test,512);
		Feed->Hold(EVoicePhase::Killed,.6f,0);
		for (int32 I=0; I<12; ++I) Wet.OnGenerateAudio(Test,512);
		Feed->Send(0.f,0.f,0.f,EVoicePhase::Killed,.6f);
		Wet.OnGenerateAudio(Test,512);
		bOk &= !Wet.HasTransient();
		for (int32 I=0; I<512; ++I) bOk &= Test[I] == 0.f;

		// The bike can be at rest throughout map use. A long silent hold
		// still closes the filter, then travel begins at the new idle.
		Feed->Hold(EVoicePhase::Killed,.6f,0);
		for (int32 I=0; I<96; ++I) Wet.OnGenerateAudio(Test,512);
		Feed->Send(1350.f,0.f,0.f,EVoicePhase::Running,.6f,false,0,0,0.f,0.f,1);
		Wet.OnGenerateAudio(Test,512);
		bOk &= !Wet.HasTransient();
		for (int32 I=0; I<512; ++I) bOk &= FMath::Abs(Test[I]) < .001f;
		for (int32 I=0; I<80; ++I) Wet.OnGenerateAudio(Test,512);
		double IdlePower = 0.;
		for (int32 I=0; I<512; ++I) IdlePower += Test[I]*Test[I];
		bOk &= IdlePower > .001;
		Feed->Send(1350.f,0.f,0.f,EVoicePhase::Running,0.f,false,0,0,0.f,0.f,1);
		for (int32 I=0; I<10; ++I) Wet.OnGenerateAudio(Test,512);
		for (int32 I=0; I<512; ++I) bOk &= Test[I] == 0.f;

		// A paused starter can finish its burst, but cannot repeat the
		// recording or keep winding up the fallback until the map closes.
		Feed->Send(350.f,0.f,0.f,EVoicePhase::Cranking,.8f,false,0,0,0.f,0.f,2);
		for (int32 I=0; I<5; ++I) Wet.OnGenerateAudio(Test,512);
		Feed->Hold(EVoicePhase::Cranking,.8f,2);
		for (int32 I=0; I<90; ++I) Wet.OnGenerateAudio(Test,512);
		Feed->Send(350.f,0.f,0.f,EVoicePhase::Cranking,.8f,false,0,0,0.f,0.f,2);
		for (int32 I=0; I<6; ++I)
		{
			Wet.OnGenerateAudio(Test,512);
			for (int32 J=0; J<512; ++J) bOk &= Test[J] == 0.f;
		}
		UE_LOG(LogTemp,Display,TEXT("EngineVoice menu rate=%d fps=%d local=%d v2=%d maxMix=%d highDb=%.2f peak=%.4f clips=%d drySamples=%d silentSamples=%d ok=%d"),
			Rate,Frames,bUseTake,bV2,Frames==120,HighDb,Peak,Clips,Recovered,Silent,bOk);
		bPassed &= bOk;
	}
	return bPassed;
}
