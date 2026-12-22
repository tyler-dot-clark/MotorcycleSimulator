// Only reached after a continuous ride. Keep staged direction changes out of
// those measurements. Use the real pawn's recovery latch across the reload.
FTransform Remote;
FCountyPosition RemoteLane;
FVector BeforeRecovery;
int32 Extra=0;
void ExerciseStream(AMotorcyclePawn& Bike)
{
    auto& R=Bike.TestRide();
    const FVector Here=Bike.GetActorLocation()*.01;
    if (++Extra>1800 || Failures)
    {
        Check(false,TEXT("stream exercise timed out or failed"),R.CountyPose.D);
        Finish();
        return;
    }
    if (Dir<0)
    {
        if (!Phase)
        {
            Check(FireTower::AdvanceStream(Here,FVector::ZeroVector,R.CountyPose.D,nullptr),TEXT("home still usable"));
            if (!FireTower::VacantCell(1) || !FireTower::VacantCell(3)) return;
            Check(FireTower::SceneCheck(1,false) && FireTower::SceneCheck(3,false),TEXT("east collision evicted"));
            FTransform Missing;
            Check(!FireTower::Spawn(4600.,Dir,Missing),TEXT("refuse unloaded spawn"));
            BeforeRecovery=Here;
            Bike.SafePose=Remote;
            if (FireTower::M5()) Bike.SafeTowerLane=RemoteLane;
            Bike.RequestRecovery();
            Bike.SetActorTickEnabled(true);
            ++Phase;
            return;
        }
        if (Bike.bRecover)
        {
            Check(Here.Equals(BeforeRecovery,.001),TEXT("wait at original pose"));
            return;
        }
        Check(FireTower::ActiveCell(1) && FireTower::ActiveCell(3) &&
            FireTower::SceneCheck(1,true) && FireTower::SceneCheck(3,true) &&
            FVector::Dist(Here,Remote.GetLocation()*.01)<.5 && R.Manual.Contact.Front && R.Manual.Contact.Rear,
            TEXT("rebuild before teleport"),R.CountyPose.D);
        UE_LOG(LogTemp,Display,TEXT("TowerStream recovery=%d station=%.3f"),int32(Failures==0),R.CountyPose.D);
        Finish();
        return;
    }
    // Pair opposing rolling entries at the shallow bend. Use the actual
    // simulation after each start, including tire grip, pitch and balance.
    if (Phase<4)
    {
        const int32 Sign=(Phase%2) ? -1:1;
        const int32 Cut=7+Phase/2;
        const double D=FireTowerData::Crossings[Cut][Sign+1];
        constexpr double Speed=21.;
        FTransform Pose;
        if (!FireTower::Spawn(D-4.*Sign,Sign,Pose)) { Check(false,TEXT("reverse start")); return; }
        R.Reset(Pose);
        R.Manual.Reset();
        R.Manual.bParked=false;
        R.Speed=Speed;
        R.Manual.Wheels.Front.Omega=Speed/WheelDynamics::FrontRadiusM;
        R.Manual.Wheels.Rear.Omega=Speed/.31;
        FRiderCommands C;
        C.bValid=C.bSteeringValid=true;
        C.Clutch=1.f;
        bool Across=false;
        for (int32 I=0;I<24;++I)
        {
            const FVector P=Bike.GetActorLocation()*.01;
            Check(FireTower::AdvanceStream(P,Bike.GetActorForwardVector()*Speed,R.CountyPose.D,nullptr),TEXT("turnaround readiness"));
            R.Advance(1.f/60,C,nullptr);
            Across|=Straddles(P,Bike.GetActorForwardVector(),Cut);
            Check(R.Manual.Contact.Front && R.Manual.Contact.Rear && !R.IsFallen() && !R.IsAirborne(),TEXT("fast contact"),D);
            FireTower::UseTires(Bike.GetActorLocation()*.01,Bike.GetActorForwardVector(),R.CountyPose.D);
        }
        Check(Across && (R.CountyPose.D-D)*Sign>1. && FireTower::SceneCheck(1,true) && FireTower::SceneCheck(3,true),
            TEXT("turnaround deck, tire and trunk continuity"),D);
        UE_LOG(LogTemp,Display,TEXT("TowerStream quick cut=%d dir=%d end=%.3f mps=%.2f"),Cut+1,Sign,R.CountyPose.D,R.GetSignedSpeedKmh()/3.6);
        ++Phase;
        return;
    }
    UE_LOG(LogTemp,Display,TEXT("TowerStream turnaround=%d"),int32(!Failures));
    Finish();
}
