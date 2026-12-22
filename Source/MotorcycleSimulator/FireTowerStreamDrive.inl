// Inside FFireTowerVerification. Run the same measured bar controller as
// Drive across multiple rendered frames. No teleports or velocity edits.
// These batched frames are diagnostics, separate from the real-time profiles.
struct FContinuousDrive
{
    FRiderBuffer Events;
    FRiderCommands Input;
    FString Csv;
    double Station=0., Start=0., Peak=0., Worst=0., LastWall=0.;
    int32 Ticks=0, Physics=0, Frames=0, DroppedStart=0, Stopped=0, Unloaded=0;
    int32 StraddlesAt[9]={};
};
FContinuousDrive DriveState;
bool bDriveComplete=false;

void DriveStep(const UAssistedRide& R)
{
    auto& D=DriveState;
    ++D.Physics;
    const auto& Road=R.CountyPose;
    const auto& Contact=R.Manual.Contact;
    D.Unloaded=R.Wheels().Front.bContact && R.Wheels().Rear.bContact ? 0 : D.Unloaded+1;
    if (!Road.bValid || Road.Edge!=FireTower::Edge() || !Contact.Front || !Contact.Rear ||
        R.IsFallen() || R.IsBlocked() || R.IsAirborne() || R.IsStranded() || D.Unloaded>24)
    {
        Check(false,TEXT("continuous ride support or control"),D.Station,Road.Offset);
        return;
    }
    const FVector P=R.GetOwner()->GetActorLocation()*.01-FVector(0.,0.,.96);
    const auto Forward=R.GetOwner()->GetActorForwardVector();
    FireTower::UseTires(P,Forward,Road.D);
    for (int32 I=0;I<9;++I)
    {
        if (FMath::Abs(Road.D-FireTowerData::Crossings[I][Dir+1])>5. || !Straddles(P,Forward,I)) continue;
        const auto Half=Forward*(.5*WheelDynamics::WheelbaseM);
        const auto Front=FireTowerData::Owner(P.X+Half.X,P.Y+Half.Y);
        const auto Rear=FireTowerData::Owner(P.X-Half.X,P.Y-Half.Y);
        if ((Front^Rear)!=(I==6 ? 1u:2u)) continue;
        if (++D.StraddlesAt[I]==1)
            UE_LOG(LogTemp,Display,TEXT("M3Straddle dir=%d crossing=%d station=%.4f front=%u rear=%u step=%d mps=%.3f"),
                Dir,I+1,Road.D,Front,Rear,D.Physics,R.GetSignedSpeedKmh()/3.6);
    }
}

void StreamDrive(AMotorcyclePawn& Bike,float Dt)
{
    auto& R=Bike.TestRide();
    const auto& Tile=FireTower::Data();
    auto& D=DriveState;
    auto& C=D.Input;
    const double Wall=FPlatformTime::Seconds();
    if (!D.Frames)
    {
        Bike.SetActorTickEnabled(false);
        D.Start=D.Station=Dir==1 ? 12. : End-12.;
        Check(R.IsManual() && R.CountyPose.bValid && R.CountyPose.Direction==Dir &&
            FMath::Abs(R.CountyPose.D-D.Start)<.3,TEXT("continuous ride spawn"),R.CountyPose.D);
        if (Failures) { Finish(); return; }
        R.Manual.Reset();
        D.DroppedStart=R.Clock.DroppedSteps();
        C.bValid=C.bMeasuredBars=C.bSteeringValid=true;
        C.SampleTimeSeconds=Wall;
        C.Sequence=1;
        D.Events.Accept(C,Wall,true);
        D.Csv.Reserve(256*1024);
        D.Csv=TEXT("frame,step,station,mps,wallMs,streamMs,dropped\n");
    }
    const auto Velocity=Bike.GetActorForwardVector()*(R.GetSignedSpeedKmh()/3.6)+Bike.GetActorRightVector()*R.Balance().SideMps;
    const auto Position=Bike.GetActorLocation()*.01-FVector(0.,0.,.96);
    const double Begin=FPlatformTime::Seconds();
    if (!FireTower::AdvanceStream(Position,Velocity,R.CountyPose.D,nullptr))
    {
        Check(false,TEXT("unexpected hold on continuous ride"),R.CountyPose.D);
        Finish();
        return;
    }
    const double StreamMs=(FPlatformTime::Seconds()-Begin)*1000.;
    float Distance=0.f;
    R.ManualRecorder=[this](const UAssistedRide& Live,TConstArrayView<ERiderEvent>){ DriveStep(Live); };
    for (int32 Batch=0;Batch<36 && !Failures && D.Stopped<12;++Batch)
    {
        const double T=D.Ticks/60.;
        const FVector Here=Bike.GetActorLocation()*.01;
        const auto Near=Tile.At(D.Station);
        D.Station=Near.S+(Here.X-Near.X)*Near.TX+(Here.Y-Near.Y)*Near.TY;
        if (D.Ticks==10) D.Events.Buttons(2,FPlatformTime::Seconds());
        const double Bend=1.-FMath::SmoothStep(12.,32.,FMath::Abs(D.Station-1937.));
        const auto K=Tile.At(D.Station+Dir*(6.-2.6*Bend));
        const double Lane=(1.75-.65*Bend)*Dir;
        const auto Look=FVector(K.X-K.TY*Lane,K.Y+K.TX*Lane,K.Z)-Here;
        const double Curve=2.*Look.Dot(Bike.GetActorRightVector())/FMath::Max(2.,Look.SizeSquared2D());
        C.BarDegrees=float(FMath::RadiansToDegrees(FMath::Atan(Curve*WheelDynamics::WheelbaseM)));
        const double V=R.GetSignedSpeedKmh()/3.6;
        const bool Brake=(D.Station-D.Start)*Dir>End-32.;
        const double Slip=FMath::Clamp(.56-.09*FMath::Max(0.,V-2.3),.20,.56);
        C.Clutch=Brake ? 1.f : float(FMath::Max(FMath::Clamp(1.-(T-.65)/2.2,0.,1.),Slip));
        C.Throttle=Brake || T<.4 ? 0.f : float(FMath::Clamp(.12+(4.6-V)*.15,0.,.22));
        C.RearBrake=Brake ? .25f : T<1.2 ? .2f : float(FMath::Clamp((V-4.75)*.36,0.,.38));
        C.FrontBrake=Brake ? .32f : 0.f;
        Distance+=R.Advance(1.f/60,C,&D.Events);
        if (!(D.Ticks++%30)) Bike.TrackRecovery();
        D.Peak=FMath::Max(D.Peak,V);
        D.Worst=FMath::Max(D.Worst,FMath::Abs(R.CountyPose.Offset-1.75*Dir));
        D.Stopped=Brake && FMath::Abs(R.GetSignedSpeedKmh())<.1f ? D.Stopped+1 : 0;
        if (T>=2100. || (T>6. && V<.1 && !Brake) || D.Worst>1.7 || FMath::Abs(R.CountyPose.D-D.Station)>.6)
            Check(false,TEXT("continuous ride progress or lane"),D.Station,R.CountyPose.Offset);
    }
    R.ManualRecorder=nullptr;
    Bike.UpdateView(Dt,Distance);
    Bike.UpdateEnvironment();
    const int32 Dropped=R.Clock.DroppedSteps()-D.DroppedStart;
    D.Csv.Appendf(TEXT("%d,%d,%.5f,%.4f,%.4f,%.4f,%d\n"),++D.Frames,D.Physics,R.CountyPose.D,
        R.GetSignedSpeedKmh()/3.6,D.LastWall ? 1000.*(Wall-D.LastWall) : 0.,StreamMs,Dropped);
    D.LastWall=Wall;
    if (D.Stopped<12 && !Failures) return;
    int32 Count=0;
    for (int32 N:D.StraddlesAt) if (N>0) ++Count;
    Check(Count==9 && D.Stopped>=12 && D.Peak>2. && !Dropped && D.Physics==2*D.Ticks,
        TEXT("continuous nine cuts, stop and fixed steps"),R.CountyPose.D);
    Check(FFileHelper::SaveStringToFile(D.Csv,*(FPaths::ProjectSavedDir()/TEXT("TowerDrive.csv")),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("write continuous diagnostics"));
    UE_LOG(LogTemp,Display,TEXT("M3Drive dir=%d crossings=%d steps=%d frames=%d dropped=%d station=%.3f peak=%.3f stop=%d failures=%d"),
        Dir,Count,D.Physics,D.Frames,Dropped,R.CountyPose.D,D.Peak,int32(D.Stopped>=12),Failures);
    if (Failures) { Finish(); return; }
    bDriveComplete=true;
}
