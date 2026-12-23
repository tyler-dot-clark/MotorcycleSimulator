// Included inside FFireTowerVerification in Development Editor only.
// The expected crossing and bend positions are acceptance data for FC-0079.
// Neither the ride nor the generation pipeline uses these test fixtures.
double SaddleHour=12., SaddleStartM=3120., SaddleDuration=18., SaddleElapsed=0.;
bool bSaddleSingle=false;
const bool bSaddleFast=FParse::Param(FCommandLine::Get(),TEXT("SaddleFast")) &&
    FParse::Param(FCommandLine::Get(),TEXT("SaddleCheck"));
double SaddleSeamSpeed=0.,SaddlePauseStart=-1.;
int64 SaddlePauseSteps=0;
FTransform SaddlePausePose;

// Fullscreen profile trial only. Hand the pawn back to its normal menu tick
// while paused. Verify both the pose and the fixed-step count on resume.
bool SaddleMenuTrial(AMotorcyclePawn& Bike)
{
    if (Run!=2 || SaddleElapsed<4. || SaddlePauseStart==-2.) return false;
    auto* PC=Cast<ARiderController>(Bike.GetController());
    if (!PC || !PC->Experience || !PC->Experience->Enabled())
    {
        Check(false,TEXT("SaddleFast requires -LiveTest to enable the normal pause menu"));
        Finish();
        return true;
    }
    auto Start=[&]()
    {
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_Special_Right,IE_Pressed,1.f));
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Gamepad_Special_Right,IE_Released,0.f));
    };
    const auto& R=Bike.TestRide();
    if (SaddlePauseStart<0.)
    {
        SaddlePauseStart=FPlatformTime::Seconds();
        SaddlePausePose=Bike.GetActorTransform();
        SaddlePauseSteps=int64(R.Clock.Total.Executed);
        Start();
        Check(PC->Experience->Screen==FPlayerExperience::EScreen::Pause,TEXT("Saddle pause entry"));
        Bike.SetActorTickEnabled(true);
        UE_LOG(LogTemp,Display,TEXT("SaddleFast pause station=%.3f"),R.CountyPose.D);
    }
    else if (FPlatformTime::Seconds()-SaddlePauseStart>=3.)
    {
        Bike.SetActorTickEnabled(false);
        Check(SaddlePauseSteps==int64(R.Clock.Total.Executed) && SaddlePausePose.Equals(Bike.GetActorTransform(),.001),
            TEXT("Saddle paused physics"));
        Start();
        Check(!PC->Experience->IsOpen(),TEXT("Saddle resume"));
        UE_LOG(LogTemp,Display,TEXT("SaddleFast resume station=%.3f"),R.CountyPose.D);
        SaddlePauseStart=-2.;
    }
    return true;
}
TArray<double> SaddleCuts;
bool bSaddleTraverse=false;
bool bSaddleRestarted=false;
double SaddleRestartS=0., SaddleProjection=0.;
int32 SaddleVisitMask=0, SaddleTurns=0, SaddleEarth=0;

bool SaddleLane(const CountySurface::FHit& H) const
{
    return H.bValid && H.Kind==Kind::Gravel && H.Grip==.66 && H.Road.bValid &&
        H.Road.Edge==FireTower::Edge() && H.Road.RoadId==2 && H.Road.SurfaceRole==FireTowerData::Lane;
}

void SaddleCrossings()
{
    const auto& Mesh=FireTower::Data();
    // Derive cuts from cell changes, retaining repeated visits in driving order.
    for (size_t I=1;I<Mesh.Samples.size();++I)
    {
        double A=Mesh.Samples[I-1].S,B=Mesh.Samples[I].S;
        if (A<2400. || B>5000.) continue;
        const int32 From=Saddle::Cell(StudyPoint(Mesh,A));
        if (From==Saddle::Cell(StudyPoint(Mesh,B))) continue;
        for (int32 J=0;J<32;++J)
        {
            const double Mid=(A+B)*.5;
            if (From==Saddle::Cell(StudyPoint(Mesh,Mid))) A=Mid;
            else B=Mid;
        }
        SaddleCuts.Add((A+B)*.5);
    }
    Check(SaddleCuts.Num()==3,TEXT("Saddle Gap repeated crossings"),SaddleCuts.Num());
    if (Failures) return;
    constexpr double Expected[]={3130.,4355.,4553.};
    for (int32 I=0;I<3;++I)
        Check(FMath::Abs(SaddleCuts[I]-Expected[I])<3.,TEXT("Saddle crossing location"),SaddleCuts[I]);
}

void SaddleSurvey(AMotorcyclePawn& Bike)
{
    const auto& Mesh=FireTower::Data();
    int32 Traces=0,PairCount=0,Splits=0;
    double MaxMm=0.,MaxRise=0.;
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(SaddleSurvey),true,&Bike);
    auto TraceGround=[&](FVector P)
    {
        FHitResult H;
        const auto A=P*100.;
        const bool Found=Bike.GetWorld()->LineTraceSingleByChannel(H,A+FVector(0,0,20),A-FVector(0,0,20),ECC_Visibility,Params);
        const double Mm=FMath::Abs(H.ImpactPoint.Z-A.Z)*10.;
        Check(Found && Mm<=2. && H.ImpactNormal.Z>.75,TEXT("Saddle cooked vs CPU contact mm"),P.X,Mm);
        if (Found) { ++Traces; MaxMm=FMath::Max(MaxMm,Mm); }
    };
    auto Probe=[&](FVector P,FVector F,bool bLane,bool bRay)
    {
        const auto H=CountySurface::Query(P,F,{});
        Check(bLane ? SaddleLane(H) : H.bValid && !H.Road.bValid && H.Kind==Kind::Grass && H.Grip==.40,
            TEXT("Saddle lane vs earth"),P.X,P.Y);
        P.Z=H.Z;
        FWheelContact Tires;
        CountySurface::FHit Front,Rear;
        CountySurface::Sample(P,F,H.Road,Tires,Front,Rear);
        const double Rise=Front.Z-Rear.Z;
        Check(Tires.Front && Tires.Rear && FMath::Abs(Tires.SlopeSin-Rise/FMath::Sqrt(
            FMath::Square(WheelDynamics::WheelbaseM)+Rise*Rise))<1.e-5,TEXT("Saddle signed two-wheel support"),P.X,P.Y);
        ++PairCount;
        if (Front.Kind!=Rear.Kind) ++Splits;
        if (bRay) TraceGround(P);
        return P.Z;
    };
    for (double S=2400.;S<=5000.;S+=1.)
    for (int32 Sign:{1,-1})
        Probe(StudyPoint(Mesh,S,Sign*.8),StudyAxis(Mesh,S,Sign),true,int32(S)%10==0);

    // Oblique trajectories out over the lip, through the apron and back.
    // Stay clear of the exact 2.10 m free edge when asserting material.
    for (double S:{SaddleCuts[0],SaddleCuts[1],SaddleCuts[2],2634.91,3205.89,3723.87,4457.85})
    for (int32 Side:{1,-1})
    for (int32 Sign:{1,-1})
    {
        const auto F=StudyAxis(Mesh,S,1);
        const auto T=(F+FVector(-F.Y,F.X,0.)*(Side*.5)).GetSafeNormal2D()*Sign;
        const int32 Before=Splits;
        double Last=0.;
        for (int32 J=0;J<=180;++J)
        {
            const double L=1.09+(Sign>0 ? J:180-J)*.02;
            const FVector P=StudyPoint(Mesh,S+2.*(L-2.1),Side*L);
            // Beyond the physical apron terrain is supported by the CPU
            // contact mesh, not a second visibility collider.
            const double Z=Probe(P,T,L<2.1,J%10==0 && L<3.8);
            if (J) MaxRise=FMath::Max(MaxRise,FMath::Abs(Z-Last));
            Last=Z;
        }
        Check(Splits>Before,TEXT("Saddle missing mixed grip"),S,Side*Sign);
    }
    Check(MaxRise<.035,TEXT("Saddle shoulder discontinuity"),MaxRise);
    for (double S:SaddleCuts)
    for (double Delta:{-.01,-.001,0.,.001,.01})
        Probe(StudyPoint(Mesh,S+Delta),StudyAxis(Mesh,S,1),true,true);
    UE_LOG(LogTemp,Display,TEXT("SaddleSurvey cutsM=%.5f/%.5f/%.5f rays=%d worstMm=%.4f pairs=%d mixed=%d maxShoulderStepMm=%.3f failures=%d"),
        SaddleCuts[0],SaddleCuts[1],SaddleCuts[2],Traces,MaxMm,PairCount,Splits,MaxRise*1000.,Failures);
}

double NextRoadFrame=0.;
int32 RoadFrame=0;
bool bCaptureRoad=false;
void SaddleViews(AMotorcyclePawn& Bike)
{
    constexpr double Stations[]={2410.,2620.,3124.,3194.,3710.,4349.,4445.,4546.,4600.,4990.,5310.,5730.,6610.,6634.,7200.};
    const int32 ViewCount=Saddle::MaxStation()>7205. ? UE_ARRAY_COUNT(Stations):10;
    const int32 Sign=bSaddleSingle ? Dir : ((View==8 || View==9 || View>=13) ? -1:1);
    const double S=bSaddleSingle ? SaddleStartM : Stations[View];
    if (!Wait)
    {
        FTransform Pose;
        if (!FireTower::Spawn(S,Sign,Pose)) { Check(false,TEXT("Saddle view staging"),S); Finish(); return; }
        Bike.TestRide().Park(Pose);
        CountyClock::Seek(Bike.GetWorld(),SaddleHour);
    }
    if (++Wait==45)
    {
        Check(Bike.GetWorld()->GetFirstPlayerController()->GetViewTarget()==&Bike,TEXT("Saddle helmet camera"),S);
        const auto Name=FString::Printf(TEXT("Saddle_%04d_%04d_%s"),int32(FMath::RoundToInt(SaddleHour*100)),int32(S),Sign>0?TEXT("Up"):TEXT("Down"));
        UE_LOG(LogTemp,Display,TEXT("SaddleView %s"),*Name);
        FScreenshotRequest::RequestScreenshot(Name,false,false);
    }
    if (Wait>48 && !FScreenshotRequest::IsScreenshotRequested())
    {
        Wait=0;
        if (bSaddleSingle || ++View==ViewCount) Finish();
    }
}


// The probes and driven trials are independent. Count straddling only if
// both tire patches from the live manual model reach their respective lanes.
void SaddleSample(const UAssistedRide& R)
{
    auto& D=Course;
    const auto& Road=R.CountyPose;
    const auto& A=R.FrontPatch;
    const auto& B=R.RearPatch;
    const bool Verge=bSaddleTraverse && Run>=2;
    auto Tire=[&](const CountySurface::FHit& H,double Grip)
    {
        const bool Earth=Verge && H.bValid && !H.Road.bValid && H.Kind==Kind::Grass && H.Grip==.40;
        return (SaddleLane(H) || Earth) && FMath::Abs(Grip-H.Grip*R.WheelSetup().LooseGrip)<.0001;
    };
    Check((Verge || (Road.bValid && Road.Edge==FireTower::Edge())) &&
        R.Manual.Contact.Front && R.Manual.Contact.Rear && !R.IsAirborne() && !R.IsBlocked() && !R.IsFallen() &&
        Tire(A,R.Wheels().Front.SurfaceGrip) && Tire(B,R.Wheels().Rear.SurfaceGrip),
        TEXT("Saddle live support and grip"),Road.D,Road.Offset);
    const double Pitch=R.GetOwner()->GetActorRotation().Pitch;
    if (D.Physics++) D.PitchStep=FMath::Max(D.PitchStep,FMath::Abs(Pitch-D.LastPitch));
    D.LastPitch=Pitch;
    D.Error=FMath::Max(D.Error,FMath::Abs(Road.Offset));
    D.Peak=FMath::Max(D.Peak,R.GetSignedSpeedKmh()/3.6);
    if (A.Road.SurfaceOwner!=B.Road.SurfaceOwner && FMath::Abs(Road.D-D.Cut)<8.)
    {
        if (bSaddleFast && !D.Outward)
        {
            SaddleSeamSpeed=R.GetSignedSpeedKmh()/3.6;
            UE_LOG(LogTemp,Display,TEXT("SaddleFast case=%d station=%.3f seamMps=%.3f"),Run,Road.D,SaddleSeamSpeed);
        }
        ++D.Outward;
    }
    if (FMath::Abs(Road.D-3205.89)<.2) D.bBendOut=true;
    if (Verge)
    {
        if (A.Kind!=B.Kind) ++D.SplitIn;
        if (A.Kind==Kind::Grass && B.Kind==Kind::Grass) ++SaddleEarth;
        if (SaddleEarth && SaddleLane(A) && SaddleLane(B)) ++D.SplitOut;
    }
    else if (bSaddleTraverse)
    {
        if (A.Road.SurfaceOwner!=B.Road.SurfaceOwner)
            for (int32 I=0;I<SaddleCuts.Num();++I)
                if (FMath::Abs(Road.D-SaddleCuts[I])<8.) SaddleVisitMask|=1<<I;
        constexpr double Bends[]={2634.91,3205.89,3723.87,4457.85,6620.78};
        for (int32 I=0;I<5;++I)
            if (FMath::Abs(Road.D-Bends[I])<.2) SaddleTurns|=1<<I;
    }
}

void SaddleCourse(AMotorcyclePawn& Bike,float Dt,bool Timed)
{
    auto& R=Bike.TestRide();
    auto& D=Course;
    auto& C=D.Input;
    const int32 Sign=Timed ? Dir : Run%2 ? -1:1;
    const bool Verge=bSaddleTraverse && Run>=2;
    const double S=Timed ? SaddleStartM : SaddleCuts[Run/2];
    // The two extra shoulder runs use a surveyed, rail-free approach.
    // Start and end past the acceptance stations to leave braking room.
    const double Low=bSaddleFast ? S-48. : bSaddleTraverse ? (Verge ? 2430.:2392.) : S-19.;
    const double High=bSaddleFast ? S+48. : bSaddleTraverse ? (Verge ? 2550.:FMath::Max(5008.,Saddle::StartStation(-1))) : (!Timed && Run<2) ? 3223.:S+19.;
    const double Destination=Sign>0 ? High:Low;
    if (!D.Ticks)
    {
        FTransform Pose;
        const double Origin=Timed ? S:Sign>0 ? Low:High;
        if (!FireTower::Spawn(Origin,Sign,Pose)) { Check(false,TEXT("Saddle drive staging"),Origin); Finish(); return; }
        R.Reset(Pose);
        R.Manual.Reset();
        Bike.UpdateView(0.f,0.f);
        Bike.UpdateEnvironment();
        D.Cut=S;
        SaddleSeamSpeed=0.;
        if (bSaddleFast) UE_LOG(LogTemp,Display,TEXT("SaddleFast riding case=%d start=%.3f sign=%d"),Run,Origin,Sign);
        C.bValid=C.bSteeringValid=C.bMeasuredBars=true;
        C.Sequence=1;
        C.SampleTimeSeconds=FPlatformTime::Seconds();
        D.Events.Accept(C,C.SampleTimeSeconds,true);
        SaddleProjection=Origin;
        SaddleVisitMask=SaddleTurns=SaddleEarth=0;
        SaddleRestartS=0.;
        bSaddleRestarted=false;
        SaddleElapsed=0.;
        if (Timed)
        {
            Trace.Reserve(1024*1024);
            Trace=TEXT("frame,seconds,station,mps,wallMs,gameMs,renderMs,gpuMs,dropped,pitch,cell\n");
            PaceOrigin=R.Clock.DroppedSteps();
            UE_LOG(LogTemp,Display,TEXT("SaddlePace start=%.2f sign=%d duration=%.2f hour=%.2f residentMiB=%.1f"),
                S,Sign,SaddleDuration,SaddleHour,FPlatformMemory::GetStats().UsedPhysical/1048576.);
            LastFrame=FPlatformTime::Seconds();
        }
    }
    else
    {
        // In pace mode the normal moving collision window is active. Check
        // both sides of each transition without tracing every frame.
        const int32 Cell=R.CountyPose.SurfaceOwner;
        if (Saddle::Layer()>=1 && !Verge && Cell!=D.Index)
        {
            const auto P=Bike.GetActorLocation()*.01;
            const auto F=Bike.GetActorForwardVector();
            const FCollisionQueryParams Params(SCENE_QUERY_STAT(SaddleWindow),true,&Bike);
            double WorstMm=0.;
            for (double Side:{-.5,.5})
            {
                const auto Q=P+F*(Side*WheelDynamics::WheelbaseM);
                const auto H=CountySurface::Query(Q,F,R.CountyPose);
                const auto A=FVector(Q.X,Q.Y,H.Z)*100.;
                FHitResult Hit;
                const bool Found=Bike.GetWorld()->LineTraceSingleByChannel(Hit,A+FVector(0,0,20),A-FVector(0,0,20),ECC_Visibility,Params);
                WorstMm=FMath::Max(WorstMm,FMath::Abs(Hit.ImpactPoint.Z-A.Z)*10.);
                Check(SaddleLane(H) && Found && WorstMm<=2.,TEXT("Saddle live collision window"),R.CountyPose.D,WorstMm);
            }
            UE_LOG(LogTemp,Display,TEXT("SaddleWindow old=%d new=%d station=%.4f maxMm=%.4f"),D.Index,Cell,R.CountyPose.D,WorstMm);
            D.Index=Cell;
        }
    }
    if (bSaddleFast && SaddleMenuTrial(Bike)) return;
    if (Timed && D.Ticks>0)
    {
        const double Now=FPlatformTime::Seconds();
        Trace.Appendf(TEXT("%d,%.6f,%.5f,%.5f,%.4f,%.4f,%.4f,%.4f,%d,%.5f,%d\n"),
            D.Ticks,SaddleElapsed,R.CountyPose.D,R.GetSignedSpeedKmh()/3.6,(Now-LastFrame)*1000.,
            FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),
            FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),int32(R.Clock.DroppedSteps()-PaceOrigin),
            Bike.GetActorRotation().Pitch,R.CountyPose.SurfaceOwner);
        LastFrame=Now;
    }
    float Distance=0.f;
    R.ManualRecorder=[this](const UAssistedRide& Live,TConstArrayView<ERiderEvent>){ SaddleSample(Live); };
    // Optional image readback is synchronous. Drive the same controls with
    // a repeatable simulation step. Never use this run as a pacing sample.
    if (bCaptureRoad) Dt=1.f/60;
    const int32 Batch=(Timed || bSaddleFast) ? 1 : bSaddleTraverse ? 180 : 42;
    for (int32 I=0;I<Batch && !Failures && D.Stopped<12;++I)
    {
        const double T=SaddleElapsed;
        const float Delta=(Timed || bSaddleFast) ? Dt:1.f/60;
        SaddleElapsed+=Delta;
        if (!bSaddleRestarted && T<.16 && SaddleElapsed>=.16) D.Events.Buttons(2,FPlatformTime::Seconds());
        const double V=R.GetSignedSpeedKmh()/3.6;
        const auto& Mesh=FireTower::Data();
        const auto P=Bike.GetActorLocation()*.01;
        // Off-road the navigation identity is intentionally invalid. Project
        // just the steering target, keeping actual pose and velocity free.
        if (Verge)
        {
            const auto K=Mesh.At(SaddleProjection);
            SaddleProjection=K.S+(P.X-K.X)*K.TX+(P.Y-K.Y)*K.TY;
        }
        const double Station=Verge ? SaddleProjection : R.CountyPose.D;
        const double Progress=(Station-(Sign>0 ? Low:High))*Sign+3.4;
        const double Shoulder=Verge ? 1.86*(FMath::SmoothStep(12.,48.,Progress)-FMath::SmoothStep(68.,104.,Progress)) : 0.;
        const double Preview=bSaddleFast ? FMath::Clamp(V*1.65,3.4,14.) : 3.4;
        const FVector Look=StudyPoint(Mesh,Station+Sign*Preview,Sign*((bSaddleFast ? .36 : .75)+Shoulder))-P;
        const double Curve=2.*Look.Dot(Bike.GetActorRightVector())/FMath::Max(2.,Look.SizeSquared2D());
        C.BarDegrees=float(FMath::RadiansToDegrees(FMath::Atan(Curve*WheelDynamics::WheelbaseM)));
        if (bSaddleFast)
        {
            // Like the higher-speed Fire Tower passage checks, ask the normal
            // rider for coordinated lean and countersteer above walking pace.
            C.bMeasuredBars=V<5.;
            C.Steer=C.bMeasuredBars ? 0.f : float(FMath::Clamp(FMath::Atan(Curve*V*V/9.81)/.59,-.38,.38));
        }
        const bool BendStop=bSaddleTraverse && !Verge && !bSaddleRestarted && (3205.89-Station)*Sign<1.8;
        const bool Brake=BendStop || (!Timed && (Destination-Station)*Sign<(bSaddleFast ? 44.:5.));
        const double Target=bSaddleFast ? 8.0 : 3.6;
        const double Slip=bSaddleFast ? FMath::Clamp(.55-.10*FMath::Max(0.,V-1.5),.05,.55) :
            FMath::Clamp(.56-.09*FMath::Max(0.,V-2.3),.20,.56);
        C.Clutch=Brake ? 1.f : float(FMath::Max(FMath::Clamp(1.-(T-.65)/2.2,0.,1.),Slip));
        C.Throttle=Brake || T<.4 ? 0.f : float(FMath::Clamp(.12+(Target-V)*.15,0.,bSaddleFast ? .43 : .30));
        C.RearBrake=Brake ? .25f : T<1.2 ? .2f : float(FMath::Clamp((V-Target-.15)*.36,0.,.38));
        C.FrontBrake=Brake ? .32f : 0.f;
        Distance+=R.Advance(Delta,C,&D.Events);
        if (Timed || bSaddleFast || !(D.Ticks%12)) Bike.TrackRecovery();
        ++D.Ticks;
        D.Stopped=Brake && FMath::Abs(R.GetSignedSpeedKmh())<.1 ? D.Stopped+1:0;
        Check((Timed || T<(bSaddleTraverse ? 2800.:90.)) && (T<7. || Brake || V>.1),TEXT("Saddle progress"),Station,V);
        if (BendStop && D.Stopped>=12)
        {
            SaddleRestartS=R.CountyPose.D;
            Check(FMath::Abs(SaddleRestartS-3205.89)<2. && R.Shaft().bRunning,TEXT("Saddle bend stop"),SaddleRestartS);
            // Reapply the launch inputs, retaining first gear and the entire
            // physical state. No reset, teleport or second shift.
            bSaddleRestarted=true;
            SaddleElapsed=0.;
            D.Stopped=0;
        }
    }
    R.ManualRecorder=nullptr;
    Bike.UpdateView(Dt,Distance);
    Bike.UpdateEnvironment();
    if (bCaptureRoad && R.CountyPose.D>=NextRoadFrame && SaddleElapsed>1.)
    {
        RoadCamera(Bike,9,RoadFrame);
        UE_LOG(LogTemp,Display,TEXT("SG powered i=%d s=%.4f speed=%.3f"),RoadFrame,R.CountyPose.D,R.GetSignedSpeedKmh()/3.6);
        FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("SG_009_%04d_2"),RoadFrame++),false,false);
        NextRoadFrame+=2.;
    }
    if (!Failures && (Timed ? SaddleElapsed<SaddleDuration:D.Stopped<12)) return;
    if (Timed)
    {
        Check(FFileHelper::SaveStringToFile(Trace,*(FPaths::ProjectSavedDir()/TEXT("SaddlePace.csv")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("Saddle pacing CSV"));
        const auto Mem=FPlatformMemory::GetStats();
        UE_LOG(LogTemp,Display,TEXT("SaddlePace end=%.2f frames=%d peakMps=%.3f dropped=%d residentMiB=%.2f peakMiB=%.2f"),
            R.CountyPose.D,D.Ticks,D.Peak,int32(R.Clock.DroppedSteps()-PaceOrigin),Mem.UsedPhysical/1048576.,Mem.PeakUsedPhysical/1048576.);
        Finish();
        return;
    }
    if (bSaddleTraverse)
    {
        const bool Covered=Verge ? (SaddleEarth>0 && D.SplitIn>0 && D.SplitOut>0) :
            (SaddleVisitMask==7 && SaddleTurns==(High>6630. ? 31:15) && bSaddleRestarted);
        Check(Covered && D.Physics==2*D.Ticks && R.CountyPose.bValid && R.CountyPose.Direction==Sign &&
            D.Stopped>=12 && FMath::Abs(R.CountyPose.D-Destination)<6.,TEXT("Saddle end-to-end or shoulder rejoin"),R.CountyPose.D);
        UE_LOG(LogTemp,Display,TEXT("SaddleTraverse case=%d dir=%d end=%.3f steps=%d cuts=%d bends=%d restartM=%.3f mixed=%d earth=%d rejoined=%d peakMps=%.3f pitchStepDeg=%.5f failures=%d"),
            Run,Sign,R.CountyPose.D,D.Physics,SaddleVisitMask,SaddleTurns,SaddleRestartS,D.SplitIn,SaddleEarth,D.SplitOut,D.Peak,D.PitchStep,Failures);
        StudyIssues+=Failures;
        Failures=0;
        Course=FStudyRoute{};
        if (++Run==4) { Failures=StudyIssues; Finish(); }
        return;
    }
    Check(D.Outward>0 && (bSaddleFast ? SaddleSeamSpeed>=6. : D.Physics==2*D.Ticks) && D.Peak>2. && R.CountyPose.Direction==Sign &&
        (bSaddleFast || Run>=2 || D.bBendOut) && D.Stopped>=12,TEXT("Saddle driven crossing and stop"),S,D.Error);
    UE_LOG(LogTemp,Display,TEXT("SaddleDrive case=%d dir=%d cut=%.4f end=%.3f steps=%d straddle=%d bend=%d peakMps=%.3f maxOffsetM=%.4f maxPitchStepDeg=%.5f failures=%d"),
        Run,Sign,S,R.CountyPose.D,D.Physics,D.Outward,int32(D.bBendOut),D.Peak,D.Error,D.PitchStep,Failures);
    StudyIssues+=Failures;
    Failures=0;
    Course=FStudyRoute{};
    if (++Run==6)
    {
        if (bSaddleFast) Check(SaddlePauseStart==-2.,TEXT("Saddle completed pause cycle"));
        Bike.SetActorTickEnabled(true);
        Phase=2;
    }
}


// Recovery uses the normal pawn request after a real crash state transition.
// It does not substitute an immediate transform reset for the recovery path.
void SaddleRecovery(AMotorcyclePawn& Bike)
{
    auto& R=Bike.TestRide();
    const int32 Sign=Recoveries%2 ? -1:1;
    const double S=SaddleCuts[Recoveries/2];
    if (Phase==2)
    {
        FTransform Pose;
        if (!FireTower::Spawn(S,Sign,Pose)) { Check(false,TEXT("Saddle crash staging"),S); Finish(); return; }
        R.Park(Pose);
        Phase=3; Wait=0;
        return;
    }
    if (++Wait<10) return;
    if (Phase==3)
    {
        Bike.TrackRecovery();
        Safe=Bike.GetSafePose().GetLocation();
        R.Transfer(Bike.GetActorTransform(),true,TEXT("SaddleCrash"));
        Phase=4; Wait=0;
        return;
    }
    if (Phase==4)
    {
        Check(R.IsCrashed() && !R.IsStranded() && Safe.Equals(Bike.GetSafePose().GetLocation(),.1),
            TEXT("Saddle crash support"),S);
        Bike.RequestRecovery();
        Phase=5; Wait=0;
        return;
    }
    if (Bike.bRecover && Wait<300) return;
    Check(!Bike.bRecover && !R.IsFallen() && !R.Shaft().bRunning && FVector::Dist(Safe,Bike.GetActorLocation())<50. &&
        R.Wheels().Front.bContact && R.Wheels().Rear.bContact && R.CountyPose.bValid &&
        R.CountyPose.Edge==FireTower::Edge() && FMath::Abs(R.CountyPose.D-S)<.5 && R.CountyPose.Direction==Sign,
        TEXT("Saddle recovery on the same road"),R.CountyPose.D,S);
    UE_LOG(LogTemp,Display,TEXT("SaddleRecovery case=%d station=%.4f dir=%d failures=%d"),
        Recoveries,R.CountyPose.D,R.CountyPose.Direction,Failures);
    if (++Recoveries<6) { Phase=2; return; }
    Failures+=StudyIssues;
    UE_LOG(LogTemp,Display,TEXT("SaddleCheck courses=%d recoveries=%d failures=%d"),Run,Recoveries,Failures);
    Finish();
}

bool SaddleTick(AMotorcyclePawn& Bike,float Dt)
{
    const auto* Args=FCommandLine::Get();
    const bool Timed=FParse::Param(Args,TEXT("SaddlePace"));
    const bool Views=FParse::Param(Args,TEXT("SaddleViews"));
    bSaddleTraverse=FParse::Param(Args,TEXT("SaddleTraverse"));
    if (!Timed && !Views && !bSaddleTraverse && !FParse::Param(Args,TEXT("SaddleCheck"))) return false;
    if (Frame<60) return true;
    if (!Saddle::Enabled() || Frame>30000)
    {
        Check(false,TEXT("Saddle tests require the generated ride and bounded runtime"));
        Finish();
        return true;
    }
    if (Phase==0)
    {
        FParse::Value(Args,TEXT("SaddleHour="),SaddleHour);
        FParse::Value(Args,TEXT("SaddleSeconds="),SaddleDuration);
        bSaddleSingle=FParse::Value(Args,TEXT("SaddleStart="),SaddleStartM);
        bCaptureRoad=Timed && FParse::Param(Args,TEXT("SaddleTrack"));
        NextRoadFrame=SaddleStartM;
        CountyClock::Seek(Bike.GetWorld(),SaddleHour);
        if (!Views)
        {
            Bike.SetActorTickEnabled(false);
            if (!Timed)
            {
                SaddleCrossings();
                if (SaddleCuts.Num()!=3) { Finish(); return true; }
                if (!bSaddleTraverse)
                {
                    SaddleSurvey(Bike);
                    Saddle::EndSurvey();
                }
                StudyIssues=Failures;
                Failures=0;
            }
        }
        Phase=1;
        return true;
    }
    if (bSaddleFast)
    {
        if (Trace.IsEmpty())
        {
            Trace.Reserve(2000000);
            Trace=TEXT("frame,phase,course,paused,station,mps,wallMs,gameMs,renderMs,gpuMs,dropped\n");
            LastFrame=FPlatformTime::Seconds();
        }
        const double Now=FPlatformTime::Seconds();
        const auto& Ride=Bike.TestRide();
        Trace.Appendf(TEXT("%d,%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d\n"),Frame,Phase,Run,
            int32(SaddlePauseStart>=0.),Ride.CountyPose.D,Ride.GetSignedSpeedKmh()/3.6,(Now-LastFrame)*1000.,
            FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),
            FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),int32(Ride.Clock.DroppedSteps()));
        LastFrame=Now;
    }
    if (Views) SaddleViews(Bike);
    else if (Phase==1) SaddleCourse(Bike,Dt,Timed);
    else SaddleRecovery(Bike);
    if (bSaddleFast && Phase<0)
        FFileHelper::SaveStringToFile(Trace,*(FPaths::ProjectSavedDir()/TEXT("SaddleFast.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    return true;
}
