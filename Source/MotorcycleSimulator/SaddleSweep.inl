// Development only. A continuous presentation replay, deliberately separate
// from the powered Pace/Traverse tests. Drive the real view, mirrors and world
// once per render. Hand control back to the live pawn for crash and recovery.
const bool bSweep=FParse::Param(FCommandLine::Get(),TEXT("SaddleSweep")) &&
    FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
    FParse::Param(FCommandLine::Get(),TEXT("SaddlePace"));
double SweepS=2400.,SweepV=0.,FallAt=0.,PhaseTime=0.;
int32 SweepDir=1;

void Sweep(AMotorcyclePawn& Bike,float Dt)
{
    if (Frame<60) return;
    auto& R=Bike.TestRide();
    const auto& Map=FireTower::Data();
    if (Frame==60)
    {
        FParse::Value(FCommandLine::Get(),TEXT("SaddleFall="),FallAt);
        FParse::Value(FCommandLine::Get(),TEXT("SaddleSeconds="),SaddleDuration);
        Check(!FallAt || (FallAt>=2450. && FallAt<=7300.),TEXT("fall station"));
        Check(Bike.GetWorld()->GetFirstPlayerController()->GetViewTarget()==&Bike && !Bike.CameraIndex(),TEXT("helmet view"));
        Bike.SetActorTickEnabled(false);
        Bike.TrackRecovery();
        Saddle::TraceChanges=true;
        LastFrame=FPlatformTime::Seconds();
        UE_LOG(LogTemp,Display,TEXT("Saddle sweep start frame=%llu fall=%.2f"),GFrameCounter,FallAt);
    }
    const double Now=FPlatformTime::Seconds();
    if (Failures || Frame>120000 || Now-LastFrame>FMath::Clamp(SaddleDuration,45.,760.))
    {
        Check(false,TEXT("sweep incomplete"),SweepS);
        Saddle::SaveSweep();
        Finish();
        return;
    }
    // Match every diagnostic approach by frame. Use wall-paced motion for
    // the complete route, with bounded travel even after an unrelated hitch.
    const double Step=FallAt ? .01 : FMath::Clamp(double(Dt),.001,.05);
    PhaseTime+=Dt;
    if (Phase>=2)
    {
        if (Phase==2 && PhaseTime>=3.)
        {
            Check(R.IsCrashed(),TEXT("sweep transfer"),SweepS);
            Bike.RequestRecovery();
            Phase=3; PhaseTime=0.;
        }
        else if (Phase==3 && PhaseTime>=1.)
        {
            Check(!Bike.bRecover && !R.IsFallen() && R.CountyPose.bValid &&
                FMath::Abs(R.CountyPose.D-SweepS)<3.,TEXT("sweep recovery"),R.CountyPose.D,SweepS);
            Check(Saddle::SaveSweep(),TEXT("save rendered pass"));
            UE_LOG(LogTemp,Display,TEXT("Saddle sweep complete frames=%d station=%.3f recovered=%.3f seconds=%.2f"),
                Frame,SweepS,R.CountyPose.D,Now-LastFrame);
            Finish();
        }
        return;
    }
    const double Goal=FallAt ? FallAt : SweepDir==1 ? 7300. : 2400.;
    const double Left=FMath::Abs(Goal-SweepS);
    double Lean=0.;
    if (!Phase)
    {
        auto Curvature=[&](double M)
        {
            const auto A=Map.At(M-7.),B=Map.At(M+7.);
            return (A.TX*B.TY-A.TY*B.TX)/14.;
        };
        double Target=FallAt ? 20. : 24.;
        if (!FallAt)
        {
            for (double M=0.;M<=84.;M+=7.)
                Target=FMath::Min(Target,FMath::Sqrt(4./(FMath::Abs(Curvature(SweepS+M*SweepDir))+.0001)+6.*M));
        }
        const double EndV=FallAt ? 7.56 : 0.;
        Target=FMath::Min(Target,FMath::Sqrt(EndV*EndV+7.*Left));
        SweepV+=FMath::Clamp(Target-SweepV,-4.*Step,3.*Step);
        SweepS+=SweepDir*FMath::Min(Left,SweepV*Step);
        Lean=FallAt ? .963*FMath::SmoothStep(-16.,0.,SweepS-Goal) :
            FMath::Clamp(FMath::Atan(SweepDir*Curvature(SweepS)*SweepV*SweepV/9.81),-.5,.5);
    }
    FTransform Pose;
    if (!FireTower::Spawn(SweepS,SweepDir,Pose))
    {
        Check(false,TEXT("sweep road pose"),SweepS);
        Finish();
        return;
    }
    if (Phase==1)
    {
        FTransform Back;
        if (!FireTower::Spawn(SweepS,-1,Back)) { Check(false,TEXT("return pose")); Finish(); return; }
        Pose.Blend(FTransform(Pose),Back,FMath::SmoothStep(.5,3.5,PhaseTime));
    }
    if (Frame==60) R.Park(Pose);
    Bike.SetActorTransform(Pose);
    R.Speed=float(SweepV);
    R.LeanDegrees=float(FMath::RadiansToDegrees(Lean));
    R.Manual.Balance.State.RollRad=Lean;
    R.Manual.Wheels.Front.Omega=SweepV/.30;
    R.Manual.Wheels.Rear.Omega=SweepV/.315;
    Bike.UpdateView(Dt,float(SweepV*Step*100.));
    Bike.UpdateEnvironment();
    Bike.GetWorld()->GetFirstPlayerController()->PlayerCameraManager->UpdateCamera(0.f);
    if (Phase==1)
    {
        if (PhaseTime>=4.) { SweepDir=-1; Phase=0; }
        return;
    }
    if (SweepS!=Goal) return;
    if (!FallAt && SweepDir>0)
    {
        UE_LOG(LogTemp,Display,TEXT("Saddle sweep turn frame=%llu station=%.2f"),GFrameCounter,SweepS);
        Phase=1; PhaseTime=SweepV=0.;
        return;
    }
    // Stage the safe point from this location, then exercise the normal
    // rigid transfer, crash camera, recovery input and mirror reset.
    Check(FallAt || (SweepDir<0 && SweepS==2400.),TEXT("sweep returned"),SweepS);
    R.Park(Pose);
    // Park clears contact eligibility. Establish a real supported pose
    // before asking the pawn to remember a recovery location.
    FRiderCommands Stopped{};
    Stopped.bValid=true;
    Stopped.FrontBrake=1.f;
    for (int32 I=0;I<6;++I) R.Advance(1.f/60.f,Stopped,nullptr);
    Bike.TrackRecovery();
    Check(Bike.GetSafePose().GetLocation().Equals(Pose.GetLocation(),50.),TEXT("sweep safe pose"),SweepS);
    if (FallAt)
    {
        R.Speed=7.56f;
        R.Manual.Balance.State.RollRad=.963;
        R.Manual.Balance.State.SideMps=.339;
        R.Manual.Wheels.PitchRad=-.007;
        R.Manual.Wheels.HeaveRate=-.420;
        R.Manual.Wheels.Front.Omega=25.656;
        R.Manual.Wheels.Rear.Omega=23.742;
    }
    R.Transfer(Pose,true,TEXT("SaddleSweep"));
    Bike.SetActorTickEnabled(true);
    Phase=2; PhaseTime=0.;
}
