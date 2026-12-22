// Keep the normal return ride separate from magnified sightline diagnostics
// and the external survey angles. The pawn updates its helmet every frame.
TWeakObjectPtr<ACameraActor> StudyCamera;
void StudyViews(AMotorcyclePawn& Bike)
{
    const double J=FireTower::JunctionStation(), Cut=SpurCut(), L=SpurEnd();
    enum class EShot { Helmet, Bearing, Above, Below };
    struct FStudyView { const TCHAR* Name; bool Spur; double S; int32 Sign; float Look=0.f; EShot Mode=EShot::Helmet; };
    const FStudyView Shots[]={
        {TEXT("QT_Up42"),false,J-42.,1},{TEXT("QT_Up14"),false,J-14.,1,-15.f},
        {TEXT("QT_Down42"),false,J+42.,-1},{TEXT("QT_Down14"),false,J+14.,-1,15.f},
        {TEXT("Apron"),true,7.,1},{TEXT("BendIn"),true,207.,1},{TEXT("Bend"),true,233.,1,21.f},
        {TEXT("BendReturn"),true,261.,-1,-18.f},{TEXT("CutOut"),true,Cut-16.,1},
        {TEXT("CutBack"),true,Cut+16.,-1},{TEXT("PadEntry"),true,L-22.,1},
        {TEXT("Pad"),true,L-7.,1},{TEXT("Vista"),true,L-1.,1,-66.f},
        {TEXT("Turned"),true,L-1.,-1},
        {TEXT("Return_040"),true,L-40.,-1},{TEXT("Return_049"),true,L-49.,-1},
        {TEXT("Return_055"),true,L-55.,-1},{TEXT("Return_067"),true,L-67.,-1},
        {TEXT("Return_080"),true,L-80.,-1},{TEXT("Return_100"),true,L-100.,-1},
        {TEXT("Return_150"),true,L-150.,-1},{TEXT("Return_250"),true,L-250.,-1},
        {TEXT("Return_400"),true,L-400.,-1},{TEXT("Return_480"),true,L-480.,-1},
        {TEXT("Return_500"),true,L-500.,-1},{TEXT("Return_520"),true,L-520.,-1},
        {TEXT("Return_540"),true,L-540.,-1},{TEXT("Return_560"),true,L-560.,-1},
        {TEXT("Return_570"),true,L-570.,-1},{TEXT("Return_580"),true,L-580.,-1},
        {TEXT("Return_590"),true,L-590.,-1},{TEXT("Return_600"),true,L-600.,-1},
        {TEXT("Rejoin"),true,7.,-1},
        {TEXT("Bearing_049"),true,L-49.,-1,0.f,EShot::Bearing},
        {TEXT("Bearing_067"),true,L-67.,-1,0.f,EShot::Bearing},
        {TEXT("Bearing_100"),true,L-100.,-1,0.f,EShot::Bearing},
        {TEXT("Bearing_150"),true,L-150.,-1,0.f,EShot::Bearing},
        {TEXT("Above"),true,L,-1,0.f,EShot::Above},{TEXT("Below"),true,L,-1,0.f,EShot::Below}
    };
    if (View==UE_ARRAY_COUNT(Shots) || Failures)
    {
        UE_LOG(LogTemp,Display,TEXT("M5Views captures=%d failures=%d"),View,Failures);
        Finish();
        return;
    }
    const auto& Shot=Shots[View];
    auto& PC=*Bike.GetWorld()->GetFirstPlayerController();
    // The first M4 terrain ray reached a different QT station from the junction.
    const bool FirstRoad=Shot.Mode==EShot::Bearing && FMath::IsNearlyEqual(L-Shot.S,49.,.001);
    const auto Target=StudyPoint(FireTower::Data(),FirstRoad ? 1295.:J)+FVector(0.,0.,.15);
    if (Wait==0)
    {
        if (StudyCamera.IsValid())
        {
            Bike.SetActorHiddenInGame(false);
            Bike.SetActorTickEnabled(true);
            PC.SetViewTarget(&Bike);
        }
        CountyClock::Seek(Bike.GetWorld(),12.);
        const auto& Route=Shot.Spur ? FireTower::Spur():FireTower::Data();
        FTransform Pose;
        const FVector F=StudyAxis(Route,Shot.S,Shot.Sign);
        if (!StudyPose(StudyPoint(Route,Shot.S,(Shot.Spur ? 1. : 1.75)*Shot.Sign),F,Pose))
        {
            Check(false,TEXT("M5 view support"),Shot.S);
            return;
        }
        Bike.TestRide().Park(Pose);
    }
    Bike.HeadYaw=Shot.Look;
    Bike.HeadPitch=0.f;
    if (Shot.Mode!=EShot::Helmet && Wait==9)
    {
        FVector Camera;
        FRotator Facing;
        PC.GetPlayerViewPoint(Camera,Facing);
        Camera*=.01;
        FVector Aim=Target;
        const bool Sight=Shot.Mode==EShot::Bearing;
        if (!Sight)
        {
            Aim=StudyPoint(FireTower::Spur(),L);
            const bool Above=Shot.Mode==EShot::Above;
            Camera=Aim+StudyAxis(FireTower::Spur(),L,1)*(Above ? 10.:19.);
            FStudyHit H;
            if (!FireTower::Data().Query(Camera.X,Camera.Y,H))
            {
                Check(false,TEXT("M5 toe"));
                return;
            }
            Camera.Z=Above ? Aim.Z+28.:H.Z+1.65;
        }
        if (!StudyCamera.IsValid()) StudyCamera=Bike.GetWorld()->SpawnActor<ACameraActor>();
        if (!StudyCamera.IsValid())
        {
            Check(false,TEXT("M5 survey camera"));
            return;
        }
        Bike.SetActorHiddenInGame(true);
        Bike.SetActorTickEnabled(false);
        StudyCamera->GetCameraComponent()->bConstrainAspectRatio=false;
        StudyCamera->GetCameraComponent()->SetFieldOfView(Sight ? 30.f:65.f);
        StudyCamera->SetActorLocationAndRotation(Camera*100.,(Aim-Camera).Rotation());
        PC.SetViewTarget(StudyCamera.Get());
    }
    if (++Wait==28)
    {
        FVector Eye;
        FRotator Facing;
        PC.GetPlayerViewPoint(Eye,Facing);
        if (Shot.Mode==EShot::Helmet) Check(PC.GetViewTarget()==&Bike,TEXT("M5 helmet view"),Shot.S);
        else Check(StudyCamera.IsValid() && PC.GetViewTarget()==StudyCamera.Get() &&
            Eye.Equals(StudyCamera->GetActorLocation(),1.) &&
            Facing.Vector().Dot(StudyCamera->GetActorForwardVector())>.9999,TEXT("M5 survey view"),Shot.S);
        Eye*=.01;
        const auto Bearing=(Target-Eye).Rotation();
        const auto Delta=(Bearing-Facing).GetNormalized();
        UE_LOG(LogTemp,Display,TEXT("M5View %s s=%.3f dir=%d QTrelativeYaw=%.2f pitch=%.2f"),Shot.Name,Shot.S,Shot.Sign,Delta.Yaw,Delta.Pitch);
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("M5_%s"),Shot.Name),false,false);
    }
    if (Wait>31 && !FScreenshotRequest::IsScreenshotRequested()) { ++View; Wait=0; }
}

// Real frame deltas, M3 control and M5 candidate at identical QT positions.
// WO is additional, never compared as if a gravel road already existed in M3.
// Round zero is warmup. Position reset, memory and disk I/O stay outside timing.
void StudyPace(AMotorcyclePawn& Bike,float Dt)
{
    auto& R=Bike.TestRide();
    const int32 PerRound=FireTower::M5() ? 4:2;
    const bool Gravel=Run%PerRound>=2;
    const int32 Sign=Run%2 ? -1:1;
    const auto& Route=Gravel ? FireTower::Spur():FireTower::Data();
    constexpr double ReferenceJunction=1317.85123365;
    const double S=Gravel ? SpurCut() : ReferenceJunction;
    const double Wall=FPlatformTime::Seconds();
    if (Trace.IsEmpty())
    {
        Bike.SetActorTickEnabled(false);
        Trace.Reserve(1024*1024);
        Trace=TEXT("pass,round,road,dir,step,station,mps,wallMs,dropped,pitch\n");
    }
    if (!bMoving)
    {
        if (Run==PerRound*4 || Failures)
        {
            Check(FFileHelper::SaveStringToFile(Trace,*(FPaths::ProjectSavedDir()/TEXT("TowerM5Pace.csv")),
                FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("write M5 pacing"));
            UE_LOG(LogTemp,Display,TEXT("M5Pace passes=%d failures=%d"),Run,Failures);
            Finish();
            return;
        }
        FTransform Pose;
        if (!(Gravel ? FireTower::SpawnOn(FireTower::SpurEdge(),S-7.*Sign,Sign,Pose)
                     : FireTower::Spawn(S-7.*Sign,Sign,Pose)))
        {
            Check(false,TEXT("M5 pace pose"),S);
            return;
        }
        CountyClock::Seek(Bike.GetWorld(),12.);
        R.Reset(Pose);
        R.Manual.Reset();
        R.Manual.bParked=false;
        R.Speed=4.7f;
        R.Manual.Wheels.Front.Omega=R.Speed/WheelDynamics::FrontRadiusM;
        R.Manual.Wheels.Rear.Omega=R.Speed/.31;
        Bike.UpdateView(0.f,0.f);
        Bike.UpdateEnvironment();
        Steps=0;
        PaceOrigin=R.Clock.DroppedSteps();
        bMoving=true;
        LastFrame=0.;
        return;
    }
    const double Relative=(R.CountyPose.D-S)*Sign;
    const int32 Dropped=R.Clock.DroppedSteps()-PaceOrigin;
    if (LastFrame>0.)
        Trace.Appendf(TEXT("%d,%d,%s,%d,%d,%.6f,%.5f,%.5f,%d,%.6f\n"),Run,Run/PerRound,Gravel?TEXT("WO"):TEXT("QT"),
            Sign,Steps,R.CountyPose.D,R.GetSignedSpeedKmh()/3.6,(Wall-LastFrame)*1000.,Dropped,Bike.GetActorRotation().Pitch);
    if (Relative>=4. || Failures)
    {
        const auto Memory=FPlatformMemory::GetStats();
        UE_LOG(LogTemp,Display,TEXT("M5Pace pass=%d road=%s dir=%d steps=%d dropped=%d residentMiB=%.2f peakMiB=%.2f"),
            Run,Gravel ? TEXT("WO"):TEXT("QT"),Sign,Steps,Dropped,Memory.UsedPhysical/1048576.,Memory.PeakUsedPhysical/1048576.);
        ++Run;
        bMoving=false;
        return;
    }
    if (Relative>=-4.) LastFrame=Wall;
    const FVector Here=Bike.GetActorLocation()*.01;
    Check(FireTower::AdvanceStream(Here,Bike.GetActorForwardVector()*(R.GetSignedSpeedKmh()/3.6),R.CountyPose.D,nullptr),
        TEXT("M5 pace streaming"),S);
    const FVector Look=StudyPoint(Route,R.CountyPose.D+Sign*3.,Sign*(Gravel ? 1.:1.75))-Here;
    const double Curve=2.*Look.Dot(Bike.GetActorRightVector())/FMath::Max(2.,Look.SizeSquared2D());
    FRiderCommands C;
    C.bValid=C.bSteeringValid=C.bMeasuredBars=true;
    C.Clutch=1.f;
    C.BarDegrees=float(FMath::RadiansToDegrees(FMath::Atan(Curve*WheelDynamics::WheelbaseM)));
    R.ManualRecorder=[this](const UAssistedRide& Live,TConstArrayView<ERiderEvent>)
    {
        ++Steps;
        Check(!Live.IsFallen() && !Live.IsAirborne() && !Live.IsBlocked() && Live.CountyPose.bValid &&
            Live.Manual.Contact.Front && Live.Manual.Contact.Rear && Steps<1200,TEXT("M5 pace support"),Live.CountyPose.D);
    };
    const float Distance=R.Advance(Dt,C,nullptr);
    R.ManualRecorder=nullptr;
    Bike.TrackRecovery();
    Bike.UpdateView(Dt,Distance);
    Bike.UpdateEnvironment();
}
