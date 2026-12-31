// Editor-only Saddle Gap rear camera and instrumentation. The two panes
// sample one texture. The physical glass and housing never stop steering.
void UBikeVisuals::SaddleRear(float Bars, float Lean, bool bRigidPose)
{
	static const bool Old=FParse::Param(FCommandLine::Get(),TEXT("SaddleOldMirror"));
	static const bool Freeze=FParse::Param(FCommandLine::Get(),TEXT("SaddleFreezeMirrors"));
	static const bool Trace=FParse::Param(FCommandLine::Get(),TEXT("SaddleMirrorTrace"));
	static const bool Dump=FParse::Param(FCommandLine::Get(),TEXT("SaddleMirrorRaw"));
	static const bool History=FParse::Param(FCommandLine::Get(),TEXT("SaddleForceHistory"));
	const double Now=FPlatformTime::Seconds();
	const bool NewFrame=PreviousPoseFrame!=GFrameCounter;
	const auto* Pawn=Cast<AMotorcyclePawn>(GetOwner());
	const int32 Reset=Pawn ? Pawn->GetResetCount() : 0;
	const FVector P=GetComponentLocation();
	const bool Jump=FVector::DistSquared(P,LastRearLocation)>FMath::Square(1200.);
	const bool Recover=Reset!=LastRearReset || (bRearRigid && !bRigidPose);
	const double Period=CountyGraphics::MirrorInterval();
	const bool Restart=Jump || Recover || LastRearInterval!=Period;
    // Synchronize paired fixed-time camera runs only. Wall time remains authoritative for powered tests.
    static const bool PairClock=FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
        FParse::Param(FCommandLine::Get(),TEXT("MotionPair")) && FParse::Param(FCommandLine::Get(),TEXT("MotionVariants"));
    const bool Due=PairClock ? (Restart || !(GFrameCounter&1)) : Old ? (Now>=NextRearFrame || Jump) : (Restart || Now>=NextRearFrame);
#if WITH_DEV_AUTOMATION_TESTS
	// Diagnostic only. Confirm a non-clear image once at startup before
	// holding the target. No readbacks in normal rides or scored passes.
	static const bool Hold=FParse::Param(FCommandLine::Get(),TEXT("P2Freeze")) &&
		FParse::Param(FCommandLine::Get(),TEXT("CountyTest"));
	if (Hold && !bP2RearHeld && RearView && NewFrame && LastRearFrame<GFrameCounter)
	{
		auto* Target=RearView->TextureTarget.Get();
		auto* Resource=Target->GameThread_GetRenderTargetResource();
		TArray<FColor> Pixels;
		if (Resource && Resource->ReadPixels(Pixels) && Pixels.Num()==Target->SizeX*Target->SizeY)
		{
			bP2RearHeld=Pixels.ContainsByPredicate([&](FColor C)
			{
				return C.R!=Pixels[0].R || C.G!=Pixels[0].G || C.B!=Pixels[0].B;
			});
			if (bP2RearHeld)
				UE_LOG(LogTemp,Display,TEXT("P2Freeze holding valid image from frame=%llu checked=%llu"),LastRearFrame,GFrameCounter);
		}
	}
#endif
	const bool Capture=RearView && !bP2RearHeld && Due && LastRearFrame!=GFrameCounter &&
		(!Freeze || LastRearFrame==MAX_uint64);

	if (Dump && NewFrame && RearView && ((!FParse::Param(FCommandLine::Get(),TEXT("Stages")) && GFrameCounter>=125 && GFrameCounter<=135) ||
        (FParse::Param(FCommandLine::Get(),TEXT("Stages")) && GFrameCounter>=255 && GFrameCounter<=265)))
	{
		// Synchronous readback for inspection ONLY. The target holds the image
		// of the previous render, before this frame's deferred update is submitted.
		auto* Target=RearView->TextureTarget.Get();
		auto* Resource=Target->GameThread_GetRenderTargetResource();
		TArray<FColor> Pixels;
		if (Resource && Resource->ReadPixels(Pixels) && Pixels.Num()==Target->SizeX*Target->SizeY)
		{
			for (auto& Pixel:Pixels) Pixel.A=255;
			const FString File=FPaths::ProjectSavedDir()/FString::Printf(TEXT("SaddleRear_%04llu.png"),GFrameCounter);
			const bool Saved=FImageUtils::SaveImageByExtension(*File,FImageView(Pixels.GetData(),Target->SizeX,Target->SizeY));
			UE_LOG(LogTemp,Display,TEXT("SaddleRear frame=%llu from=%llu saved=%d"),GFrameCounter,LastRearFrame,int32(Saved));
		}
	}
	if (Trace || History)
	{
		const FTransform Current=Steering->GetComponentTransform();
		if (NewFrame) FrameStartSteering=PreviousPoseTime>0. ? PreviousSteering : Current;
		if (History && FMotionVectorSimulation::IsEnabled() && !Recover && !Jump)
		{
			// Test only. Direct children are the rigid bar, grip, mirror and
			// dashboard assemblies. Do not override the moving slider or wheels.
			for (USceneComponent* Child:Steering->GetAttachChildren())
				if (auto* Primitive=Cast<UPrimitiveComponent>(Child))
					FMotionVectorSimulation::Get().SetPreviousTransform(Primitive,
						Primitive->GetRelativeTransform()*FrameStartSteering);
		}
		if (Trace)
		{
			const double IntervalMs=LastRearTime>0. ? (Now-LastRearTime)*1000. : 0.;
			UE_LOG(LogTemp,Display,TEXT("SaddleMirror frame=%llu time=%.6f dtMs=%.3f scheduled=%d ageMs=%.3f hz=%.1f reset=%d bars=%.4f lean=%.4f history=%d previous=%s current=%s"),
				GFrameCounter,Now,PreviousPoseTime>0. ? (Now-PreviousPoseTime)*1000. : 0.,
				int32(Capture),IntervalMs,1./Period,int32(Recover),Bars,Lean,
				int32(History && FMotionVectorSimulation::IsEnabled()),*FrameStartSteering.ToString(),*Current.ToString());
		}
		PreviousSteering=Current;
		PreviousPoseTime=Now;
	}
	PreviousPoseFrame=GFrameCounter;
#if WITH_DEV_AUTOMATION_TESTS
	static const bool Delivery=FParse::Param(FCommandLine::Get(),TEXT("P2Delivery")) &&
		FParse::Param(FCommandLine::Get(),TEXT("CountyTest"));
	if (Delivery && RearView && RearGlass)
	{
		if (!P2Delivery)
		{
			P2Delivery=MakeShared<FP2RearDelivery,ESPMode::ThreadSafe>(RearView.Get(),Steering.Get(),RearGlass.Get());
			FCoreDelegates::OnEndFrame.AddSP(P2Delivery.ToSharedRef(),&FP2RearDelivery::EndFrame);
		}
		auto& Stamp=P2Delivery->Current;
		Stamp.Request=Capture ? GFrameCounter : LastRearFrame;
		Stamp.Submitted=Capture ? Now : LastRearTime;
		Stamp.Hz=1./Period;
		Stamp.Bars=Bars;
		Stamp.Lean=Lean;
	}
#endif
	if (!Capture) return;
#if WITH_DEV_AUTOMATION_TESTS
	Saddle::MirrorFrame=GFrameCounter;
#endif
	const float Fill=CountySky::RearDaylight(GetWorld());
	RearGlass->SetScalarParameterValue(TEXT("Daylight"),Fill);
	if (RearFill) RearFill->SetScalarParameterValue(TEXT("Daylight"),Fill);
	RearView->SetRelativeRotation(FRotator(-3.,180.+Bars*1.5,0.));
	RearView->CaptureSceneDeferred();
	// Rounding every interval up to an integral frame count steadily steals
	// refreshes. Carry the fractional phase, dropping missed slots after a
	// hitch or pause. Never queue a burst to repay stale imagery.
	if (Old || Restart || Now-NextRearFrame>=Period)
		NextRearFrame=Now+Period;
	else
		NextRearFrame+=Period;
	Saddle::RearSubmission=GFrameCounter;
	LastRearLocation=P;
	LastRearInterval=Period;
	LastRearTime=Now;
	LastRearFrame=GFrameCounter;
	LastRearReset=Reset;
	bRearRigid=bRigidPose;
#if WITH_DEV_AUTOMATION_TESTS
	ScheduledMirrorInterval=Period;
#endif
}
