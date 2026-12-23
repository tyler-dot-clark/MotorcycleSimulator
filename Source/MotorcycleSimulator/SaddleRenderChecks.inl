// Development-only repeatable steering sweep. Index motion by rendered frame so
// synchronous readback cannot change the camera path of the next comparison.
bool SaddleRenderTest(AMotorcyclePawn& Rider)
{
    const TCHAR* Args=FCommandLine::Get();
    if (Saddle::OmitCaster(TEXT("Lamp"))) Rider.bTestDark=true;
    if (!FParse::Param(Args,TEXT("SaddleFilm"))) return false;
    if (Frame<60) return true;
    if (FParse::Param(Args,TEXT("SaddleContinuity"))) return ShadowReplay(Rider);
    const bool Beam=FParse::Param(Args,TEXT("SaddleBeam"));
    const int32 N=Frame-60;
    if (!N)
    {
        FParse::Value(Args,TEXT("SaddleStart="),SaddleStartM);
        FParse::Value(Args,TEXT("SaddleHour="),SaddleHour);
        Rider.SetActorTickEnabled(false);
        CountyClock::Seek(Rider.GetWorld(),SaddleHour);
        FTransform Origin;
        if (!FireTower::Spawn(SaddleStartM,Dir,Origin)) { Check(false,TEXT("film spawn")); Finish(); return true; }
        Rider.TestRide().Park(Origin);
        Rider.UpdateView(0.f,0.f);
        if (FParse::Param(Args,TEXT("SaddleSpatial")))
            IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod"))->Set(1,ECVF_SetByConsole);
    }
    auto* Rig=Rider.FindComponentByClass<UBikeVisuals>();
    if (!Rig) { Check(false,TEXT("film cockpit")); Finish(); return true; }
    const bool Moving=!Beam && N>=44;
    const int32 I=Moving ? N-44 : N;
    const bool Main=Beam && N>=42;
    if (Moving)
    {
        FTransform Pose;
        if (!FireTower::Spawn(SaddleStartM+Dir*(I*.18),Dir,Pose)) { Check(false,TEXT("film sample")); Finish(); return true; }
        Rider.SetActorTransform(Pose);
    }
    const float Angle=Beam ? 0.f : 10.f*FMath::Sin((I-29)*.112f);
    Rig->UpdatePose(0,Angle,Moving ? 18.f:0.f,Moving ? 24:0,1400,1,&Rider.TestRide().Wheels());
    Rig->SetLighting(Main,0,false,1.f/60);
    if (I==26)
        UE_LOG(LogTemp,Display,TEXT("SaddleFilm move=%d AA=%d blurQuality=%d frame=%llu"),Moving,
            IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod"))->GetInt(),
            IConsoleManager::Get().FindConsoleVariable(TEXT("r.MotionBlurQuality"))->GetInt(),GFrameCounter);
    if (Beam ? (N==34 || N==77) : (I>=26 && I<=33))
    {
        Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("previous film frame completed"));
        const FString File=FString::Printf(TEXT("Saddle_%s_%03d"),Beam ? (Main ? TEXT("High"):TEXT("Low")) :
            (Moving ? TEXT("Moving"):TEXT("Still")),I);
        FScreenshotRequest::RequestScreenshot(File,false,false);
    }
    if (N>=84 && !FScreenshotRequest::IsScreenshotRequested()) Finish();
    return true;
}
