// Development Editor verification only. Isolate negative tests from both
// timing and the normal personal ride. All staged moves use verified asphalt.
int32 ViewStage=0, Wait=0;
void StreamViews(AMotorcyclePawn& Bike,UWorld& World)
{
    struct FView { int32 D, Id; };
    static const FView Points[]={{12,1},{1047,3},{1933,1},{3611,0},{4975,2},{5049,0}};
    if (View==UE_ARRAY_COUNT(Points) || Failures || Frame>9000)
    {
        Check(View==UE_ARRAY_COUNT(Points),TEXT("paired streaming views"));
        UE_LOG(LogTemp,Display,TEXT("TowerStream views=%d failures=%d"),View,Failures);
        Finish();
        return;
    }
    const auto& V=Points[View];
    auto& R=Bike.TestRide();
    if (ViewStage==0)
    {
        FTransform Pose;
        if (!FireTower::Spawn(V.D,1,Pose)) { Check(false,TEXT("view staging")); return; }
        R.Park(Pose);
        ViewStage=1;
    }
    const bool Restoring=ViewStage>2;
    if (ViewStage==1 || ViewStage==3)
    {
        const int32 Result=FireTower::StageCell(V.Id,Restoring,Bike.GetActorLocation()*.01,V.D);
        if (!Result) return;
        Check(Result==1,TEXT("view register and deck"),V.D);
        CountyClock::Seek(&World,12.);
        ++ViewStage;
        Wait=0;
    }
    Bike.HeadYaw=V.D==1047 ? 65.f : 0.f;
    Bike.HeadPitch=0.f;
    if (V.D==5049)
    {
        const auto& Last=FireTower::Data().Samples.back();
        const auto Aim=(FVector(Last.X,Last.Y-25.,Last.Z+15.)-Bike.GetActorLocation()*.01).Rotation();
        Bike.HeadYaw=FMath::Clamp(float(FRotator::NormalizeAxis(Aim.Yaw-Bike.GetActorRotation().Yaw)),-90.f,90.f);
        Bike.HeadPitch=29.f;
    }
    if (++Wait==39)
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("M3%s_%04d"),Restoring?TEXT("Restored"):TEXT("Vacant"),V.D),false,true);
    if (Wait>43 && !FScreenshotRequest::IsScreenshotRequested())
    {
        if (Restoring) { ++View; ViewStage=0; }
        else ViewStage=3;
    }
}

void StreamFault(AMotorcyclePawn& Bike)
{
    auto& R=Bike.TestRide();
    const auto P=Bike.GetActorLocation()*.01;
    if (Frame>1500 || Failures)
    {
        Check(false,TEXT("fault check failed or timed out"),Phase);
        Finish();
        return;
    }
    if (Phase==0)
    {
        const int32 Status=FireTower::StageCell(1,false,P,12.);
        if (!Status) return;
        Check(Status>0,TEXT("fault setup release"));
        FireTower::FaultSource(1);
        FTransform Approach;
        Check(FireTower::Spawn(1047.,1,Approach),TEXT("in-flight approach"));
        R.Park(Approach);
        Check(FireTower::AdvanceStream(Approach.GetLocation()*.01,Approach.GetRotation().GetForwardVector()*14.,
            1047.,nullptr),TEXT("approach accepted"));
        ++Phase;
        return;
    }
    if (Phase==1)
    {
        // Simulate an abrupt course reversal back to the verified Fork
        // before the delayed worker returns. Never accept its old result.
        FTransform Home;
        Check(FireTower::Spawn(12.,-1,Home),TEXT("return to fork"));
        R.Park(Home);
        ++Phase;
        return;
    }
    if (Phase==2)
    {
        Check(FireTower::AdvanceStream(P,Bike.GetActorForwardVector()*14.,12.,nullptr),TEXT("return protected"));
        if (!FireTower::VacantCell(1)) return;
        Check(FireTower::SceneCheck(1,false),TEXT("stale result discarded"));
        ++Phase;
        return;
    }
    if (Phase==3)
    {
        const int32 Status=FireTower::StageCell(3,true,P,12.);
        if (!Status) return;
        Check(Status>0,TEXT("valid SE"));
        FTransform Near;
        Check(FireTower::Spawn(4506.,1,Near),TEXT("near-side staging"));
        R.Park(Near);
        BeforeRecovery=Near.GetLocation()*.01;
        FireTower::FaultSource(2);
        ++Phase;
        return;
    }
    if (Phase<6)
    {
        Check(FireTower::FaultHold() && P.Equals(BeforeRecovery,.00001) && FireTower::ActiveCell(3),
            TEXT("failed reload must retain supported pose"),Phase);
        if (!FireTower::FaultRejected()) return;
        Check(FireTower::SceneCheck(1,false),TEXT("no cooked fallback"));
        UE_LOG(LogTemp,Display,TEXT("TowerStream fault=%s stoppedAt=%.3f"),Phase==4?TEXT("missing"):TEXT("corrupt"),R.CountyPose.D);
        FireTower::FaultSource(Phase==4 ? 3 : 4);
        ++Phase;
        return;
    }
    if (!FireTower::ActiveCell(1) || FireTower::FaultHold())
    {
        Check(P.Equals(BeforeRecovery,.00001),TEXT("delay hold"));
        ++Wait;
        return;
    }
    Check(Wait>2 && FireTower::SceneCheck(1,true) && FireTower::SceneCheck(3,true),TEXT("delay completion"));
    FTransform Beyond;
    Check(FireTower::Spawn(4600.,1,Beyond),TEXT("restored destination"));
    UE_LOG(LogTemp,Display,TEXT("TowerStream faults=4 failures=%d"),Failures);
    Finish();
}
