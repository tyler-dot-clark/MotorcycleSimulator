// Five independent measured-bar courses cover six movements. The fifth is
// uninterrupted from QT through both wheel-track crossings, round the cap,
// back to QT and uphill past both legs of The Notch.
struct FStudyRoute
{
    TArray<FVector> Path;
    FRiderBuffer Events;
    FRiderCommands Input;
    int32 Index=0,Ticks=0,Physics=0,SplitIn=0,SplitOut=0,Outward=0,Inbound=0,Notch=0,Stopped=0;
    double Error=0.,Peak=0.,Cut=0.,Cap=0.;
    double CrossOut=0.,CrossBack=0.,PitchStep=0.,LastPitch=0.;
    bool bBendOut=false,bBendBack=false;
    FVector Previous,Heading;

    void Leg(bool Spur,double Start,double Stop)
    {
        const double Sign=Stop>Start ? 1.:-1.;
        const auto& Route=Spur ? FireTower::Spur():FireTower::Data();
        const int32 Count=FMath::CeilToInt(FMath::Abs(Stop-Start)*4.);
        for (int32 I=0;I<=Count;++I)
        {
            const double S=FMath::Lerp(Start,Stop,double(I)/Count);
            const double Bend=1.-FMath::SmoothStep(12.,32.,FMath::Abs(S-1937.));
            const double Pad=FMath::SmoothStep(SpurEnd()-21.,SpurEnd()-5.,S);
            const double Offset=Sign*(Spur ? 1.+3.2*Pad:1.75-.65*Bend);
            Path.Add(StudyPoint(Route,S,Offset));
        }
    }
    void Turn(bool Enter,int32 Sign)
    {
        const double J=FireTower::JunctionStation();
        const double D=Sign==1 ? 6.8:5.65;
        const double T=J+(Enter ? -1.:1.)*Sign*D;
        if (Enter) Leg(false,J-Sign*33.,T);
        else Leg(true,37.,D);
        const FVector A=Path.Last();
        const FVector B=Enter ? StudyPoint(FireTower::Spur(),D,1.) : StudyPoint(FireTower::Data(),T,1.75*Sign);
        const auto Along=StudyAxis(FireTower::Data(),T,Sign);
        const auto Branch=StudyAxis(FireTower::Spur(),D,Enter ? 1:-1);
        const double Handle=.55*(D+(Sign==1 ? 1.32:-1.32));
        const auto X=A+Handle*(Enter ? Along:Branch),Y=B-Handle*(Enter ? Branch:Along);
        for (int32 I=1;I<40;++I)
        {
            const double V=double(I)/40.,U=1.-V;
            Path.Add(A*(U*U*U)+X*(3.*U*U*V)+Y*(3.*U*V*V)+B*(V*V*V));
        }
        if (Enter) Leg(true,D,37.);
        else Leg(false,T,J+Sign*33.);
    }
    void Build(int32 Case)
    {
        const double J=FireTower::JunctionStation(), L=SpurEnd();
        Cut=SpurCut();
        if (Case==0) Leg(false,J-33.,J+33.);
        if (Case==1) Leg(false,J+33.,J-33.);
        if (Case==2) Turn(true,-1);
        if (Case==3) Turn(false,-1);
        if (Case!=4 && Case!=5) return;
        // The extra E trial rolls through the edit faster, reverses on the pad,
        // and crosses back without an intervening park or state reset.
        if (Case==4) Turn(true,1);
        Leg(true,Case==4 ? 37.:Cut-54.,L);
        const auto F=StudyAxis(FireTower::Spur(),L,1);
        const FVector Right(-F.Y,F.X,0.);
        for (int32 I=1;I<60;++I)
        {
            const double A=UE_DOUBLE_PI*I/60.;
            Path.Add(StudyPoint(FireTower::Spur(),L)+4.2*(Right*FMath::Cos(A)+F*FMath::Sin(A)));
        }
        Leg(true,L,Case==4 ? 37.:Cut-54.);
        if (Case==5) return;
        Turn(false,1);
        Leg(false,J+33.,2670.);
    }
};
FStudyRoute Course;
int32 Completed=0,Recoveries=0;
FString RideCsv;

// Compare probe grip to the suspension's actual material response. StepLive
// sampled at the entering pose. Keep that pose for ownership at the seam.
void StudySample(const UAssistedRide& R)
{
    auto& D=Course;
    const FVector P=R.GetOwner()->GetActorLocation()*.01-FVector(0,0,.96);
    const FVector F=R.GetOwner()->GetActorForwardVector();
    const auto& Road=R.CountyPose;
    const auto& Contact=R.Manual.Contact;
    const auto& Front=R.FrontPatch;
    const auto& Rear=R.RearPatch;
    const auto& W=R.Wheels();
    const auto Half=D.Heading*(.5*WheelDynamics::WheelbaseM);
    const auto A=D.Previous+Half, B=D.Previous-Half;
    const int32 Left=int32(FireTowerData::Owner(A.X,A.Y)),Right=int32(FireTowerData::Owner(B.X,B.Y));
    FStudyHit HA,HB;
    auto ValidPatch=[&](FVector Q,int32 Id,const CountySurface::FHit& Hit,double Grip,FStudyHit& Res)
    {
        const bool Gravel=Hit.Kind==Kind::Gravel;
        return Hit.bValid && (Gravel || Hit.Kind==Kind::Asphalt) &&
            Hit.Grip==(Gravel ? .66:1.) && FMath::Abs(Grip-(Gravel ? .66*R.WheelSetup().LooseGrip:1.))<.0001 &&
            FireTower::ActiveCell(Id) && FireTower::CellGeneration(Id)>0 &&
            FireTower::Data().Query(Q.X,Q.Y,Res) && Res.Kind==(Gravel ? 2u:1u) && FMath::Abs(Res.Z-Hit.Z)<.00001;
    };
    const bool OKA=ValidPatch(A,Left,Front,W.Front.SurfaceGrip,HA);
    const bool OKB=ValidPatch(B,Right,Rear,W.Rear.SurfaceGrip,HB);
    if (!OKA || !OKB || !Contact.Front || !Contact.Rear || R.IsFallen() || R.IsAirborne() ||
        R.IsStranded() || R.IsBlocked() || !Road.bValid)
    {
        if (!Failures) UE_LOG(LogTemp,Display,TEXT("M5Loss course=%d step=%d D=%.4f offset=%.4f XY=%.4f/%.4f patch=%d/%d kind=%d/%d reach=%d/%d %s"),
            Run,D.Physics,Road.D,Road.Offset,P.X,P.Y,int32(OKA),int32(OKB),int32(Front.Kind),int32(Rear.Kind),
            int32(Contact.Front),int32(Contact.Rear),*R.MotionDebug());
        Check(false,TEXT("M5 live tire support and owner"),Road.D,Road.Offset);
        return;
    }
    ++D.Physics;
    FireTower::UseTires(P,F,Road.D);
    D.Previous=P;
    D.Heading=F;
    if (Front.Kind==Kind::Gravel && Rear.Kind==Kind::Asphalt) ++D.SplitIn;
    if (Front.Kind==Kind::Asphalt && Rear.Kind==Kind::Gravel) ++D.SplitOut;
    const bool OnWO=Road.Edge==FireTower::SpurEdge();
    if (OnWO)
    {
        if (FMath::Abs(Road.D-D.Cut)<4. && Left!=Right)
        {
            const double Speed=R.GetSignedSpeedKmh()/3.6;
            if (Road.Direction>0) { ++D.Outward; D.CrossOut=FMath::Max(D.CrossOut,Speed); }
            else { ++D.Inbound; D.CrossBack=FMath::Max(D.CrossBack,Speed); }
            D.PitchStep=FMath::Max(D.PitchStep,FMath::Abs(R.GetOwner()->GetActorRotation().Pitch-D.LastPitch));
        }
        if (FMath::Abs(Road.D-246.)<.5)
        {
            D.bBendOut|=Road.Direction>0;
            D.bBendBack|=Road.Direction<0;
        }
        if (Road.D>SpurEnd()-10.)
            D.Cap=FMath::Max(D.Cap,(P-StudyPoint(FireTower::Spur(),SpurEnd())).Dot(StudyAxis(FireTower::Spur(),SpurEnd(),1)));
    }
    else
    {
        Check(Road.Edge==FireTower::Edge(),TEXT("M5 registered road"),Road.D);
        if (FMath::Abs(Road.D-1951.)<.3) D.Notch|=1;
        if (FMath::Abs(Road.D-2639.)<.3) D.Notch|=2;
    }
    D.LastPitch=R.GetOwner()->GetActorRotation().Pitch;
    const bool NearJoin=OnWO ? Road.D<12.:FMath::Abs(Road.D-FireTower::JunctionStation())<13.;
    if (D.Physics%12==0 || NearJoin || Left!=Right)
        RideCsv.Appendf(TEXT("%d,%d,%s,%d,%.5f,%.4f,%.6f,%.4f,%d,%d,%d,%d,%d,%.5f,%d,%u,%.3f,%.4f,%d,%d,%d,%d,%d,%.5f,%d,%u,%.3f,%.4f\n"),
            Run,D.Physics,OnWO ? TEXT("WO-01"):TEXT("QT"),Road.Direction,Road.D,Road.Offset,
            R.GetOwner()->GetActorRotation().Pitch,R.GetSignedSpeedKmh()/3.6,
            Left,FireTower::CellGeneration(Left),int32(HA.Road),int32(HA.Role),Front.Road.Direction,HA.S,int32(Contact.Front),HA.Kind,Front.Grip,W.Front.SurfaceGrip,
            Right,FireTower::CellGeneration(Right),int32(HB.Road),int32(HB.Role),Rear.Road.Direction,HB.S,int32(Contact.Rear),HB.Kind,Rear.Grip,W.Rear.SurfaceGrip);
}

void StudyCourse(AMotorcyclePawn& Bike,float Dt)
{
    auto& R=Bike.TestRide();
    auto& D=Course;
    auto& C=D.Input;
    const auto& Path=D.Path;
    if (Path.IsEmpty())
    {
        D.Build(Run);
        FTransform Pose;
        if (!StudyPose(Path[0],(Path[1]-Path[0]).GetSafeNormal2D(),Pose))
        {
            Check(false,TEXT("M5 course staging"));
            return;
        }
        R.Reset(Pose);
        R.Manual.Reset();
        C.bValid=C.bSteeringValid=C.bMeasuredBars=true;
        C.Sequence=1;
        C.SampleTimeSeconds=FPlatformTime::Seconds();
        D.Events.Accept(C,C.SampleTimeSeconds,true);
        D.Previous=Bike.GetActorLocation()*.01-FVector(0,0,.96);
        D.Heading=Bike.GetActorForwardVector();
    }
    Check(FireTower::AdvanceStream(D.Previous,D.Heading*(R.GetSignedSpeedKmh()/3.6),R.CountyPose.D,nullptr),
        TEXT("M5 unexpected stream hold"),R.CountyPose.D);
    float Distance=0.f;
    R.ManualRecorder=[this](const UAssistedRide& Live,TConstArrayView<ERiderEvent>){ StudySample(Live); };
    for (int32 Batch=0;Batch<42 && !Failures && D.Stopped<12;++Batch)
    {
        const double T=D.Ticks/60.;
        if (D.Ticks==10) D.Events.Buttons(2,FPlatformTime::Seconds());
        const double V=R.GetSignedSpeedKmh()/3.6;
        const FVector P=Bike.GetActorLocation()*.01;
        while (D.Index+1<Path.Num() && FVector::DistSquared2D(P,Path[D.Index+1])<=FVector::DistSquared2D(P,Path[D.Index])) ++D.Index;
        D.Error=FMath::Max(D.Error,FVector::Dist2D(P,Path[D.Index]));
        const auto& Road=R.CountyPose;
        const bool OnWO=Road.Edge==FireTower::SpurEdge();
        const bool Slow=OnWO ? Road.D<20. || Road.D>SpurEnd()-31. : FMath::Abs(Road.D-FireTower::JunctionStation())<20.;
        const int32 Preview=Slow ? 11:OnWO || FMath::Abs(Road.D-1937.)<35. ? 14:23;
        const FVector Look=Path[FMath::Min(D.Index+Preview,Path.Num()-1)]-P;
        const double Curve=2.*Look.Dot(Bike.GetActorRightVector())/FMath::Max(2.,Look.SizeSquared2D());
        C.BarDegrees=float(FMath::RadiansToDegrees(FMath::Atan(Curve*WheelDynamics::WheelbaseM)));
        const bool Brake=D.Index>=Path.Num()-28;
        const double Fast=Run==5 ? 2.35*(1.-FMath::SmoothStep(14.,39.,FMath::Abs(Road.D-D.Cut))) : 0.;
        const double Target=Slow ? 2.65:OnWO ? 3.45+Fast:4.6;
        const double Slip=FMath::Clamp(.56-.09*FMath::Max(0.,V-2.3),.20,.56);
        C.Clutch=Brake ? 1.f : float(FMath::Max(FMath::Clamp(1.-(T-.65)/2.2,0.,1.),Slip));
        // The uphill approach needs more authority than the crawl controller.
        // Blend only the extra test run's input limit, never the bike's tune.
        C.Throttle=Brake || T<.4 ? 0.f : float(FMath::Clamp(.12+(Target-V)*.15,0.,.22+.075*Fast));
        C.RearBrake=Brake ? .25f : T<1.2 ? .2f : float(FMath::Clamp((V-Target-.15)*.36,0.,.38));
        C.FrontBrake=Brake ? .32f : 0.f;
        Distance+=R.Advance(1.f/60,C,&D.Events);
        if (!(D.Ticks++%12)) Bike.TrackRecovery();
        D.Peak=FMath::Max(D.Peak,V);
        D.Stopped=Brake && FMath::Abs(R.GetSignedSpeedKmh())<.1f ? D.Stopped+1:0;
        if (T>1200. || (T>6. && V<.1 && !Brake) || D.Error>1.65)
            Check(false,TEXT("M5 route progress"),Road.D,D.Error);
    }
    R.ManualRecorder=nullptr;
    Bike.UpdateView(Dt,Distance);
    Bike.UpdateEnvironment();
    if (!Failures && D.Stopped<12) return;
    const bool Full=Run==4;
    const bool FastRun=Run==5;
    const bool Split=(Run<2 || FastRun) ? !D.SplitIn && !D.SplitOut : Run==2 ? D.SplitIn>0 : Run==3 ? D.SplitOut>0 : D.SplitIn>0 && D.SplitOut>0;
    const bool EndOK=R.CountyPose.Edge==((Run==2 || FastRun) ? FireTower::SpurEdge():FireTower::Edge()) &&
        R.CountyPose.Direction==((Run==1 || Run==3 || FastRun) ? -1:1);
    if (Full || FastRun)
    {
        UE_LOG(LogTemp,Display,TEXT("M6Seam case=%d outMps=%.4f backMps=%.4f peakPitchStepDeg=%.6f"),
            Run,D.CrossOut,D.CrossBack,D.PitchStep);
        if (FastRun) Check(D.CrossOut>4.5 && D.CrossBack>4.5 && D.Cap>2. && D.PitchStep<.20,
            TEXT("M6 faster two-way traversal and reversal"),D.CrossOut,D.CrossBack);
    }
    Check(D.Stopped>=12 && D.Physics==2*D.Ticks && D.Peak>2. && Split && EndOK &&
        (!Full || (D.Outward && D.Inbound && D.bBendOut && D.bBendBack && D.Cap>2. && D.Notch==3)),
        TEXT("M5 movement and final stop"),R.CountyPose.D,D.Error);
    UE_LOG(LogTemp,Display,TEXT("M5Course case=%d steps=%d stop=%d errorM=%.3f peak=%.3f splitIn=%d splitOut=%d bend=%d/%d seam=%d/%d capM=%.3f notchMask=%d edge=%d dir=%d endS=%.2f failures=%d"),
        Run,D.Physics,D.Stopped,D.Error,D.Peak,D.SplitIn,D.SplitOut,int32(D.bBendOut),int32(D.bBendBack),D.Outward,D.Inbound,
        D.Cap,D.Notch,R.CountyPose.Edge,R.CountyPose.Direction,R.CountyPose.D,Failures);
    if (!Failures && !FastRun) Completed+=Full ? 2:1;
    ++Run;
    Course=FStudyRoute{};
}

void StudyBrake(AMotorcyclePawn& Bike)
{
    const auto& WO=FireTower::Spur();
    FTransform Pose;
    if (!StudyPose(StudyPoint(WO,3.83,-.5),StudyAxis(WO,3.83,-1),Pose))
    {
        Check(false,TEXT("M5 split brake staging"));
        return;
    }
    auto& R=Bike.TestRide();
    R.Reset(Pose);
    R.Manual.Reset();
    R.Manual.bParked=false;
    R.Speed=.75f;
    R.Manual.Wheels.Front.Omega=R.Speed/WheelDynamics::FrontRadiusM;
    R.Manual.Wheels.Rear.Omega=R.Speed/.31;
    FRiderCommands C;
    C.bValid=C.bSteeringValid=true;
    C.Clutch=1.f;
    C.FrontBrake=.36f;
    C.RearBrake=.29f;
    for (int32 I=0;I<60;++I) R.Advance(1.f/60,C,nullptr);
    Check(FMath::Abs(R.GetSignedSpeedKmh())<.1 && R.Manual.Contact.Front && R.Manual.Contact.Rear &&
        R.FrontPatch.Kind==Kind::Asphalt && R.RearPatch.Kind==Kind::Gravel &&
        R.Wheels().Front.SurfaceGrip>R.Wheels().Rear.SurfaceGrip && !R.IsFallen(),
        TEXT("M5 stop on split grip"),R.CountyPose.D);
    UE_LOG(LogTemp,Display,TEXT("M5Brake front=%.4f rear=%.4f mps=%.4f"),R.Wheels().Front.SurfaceGrip,
        R.Wheels().Rear.SurfaceGrip,R.GetSignedSpeedKmh()/3.6);
}

int32 StudyIssues=0;
void StudyRide(AMotorcyclePawn& Bike,float Dt)
{
    auto& R=Bike.TestRide();
    if (Phase==0)
    {
        Bike.SetActorTickEnabled(false);
        CountyClock::Seek(Bike.GetWorld(),12.);
        StudySurvey(Bike);
        StudyBrake(Bike);
        RideCsv.Reserve(1024*1024);
        RideCsv=TEXT("course,step,road,dir,station,offset,pitch,mps,frontCell,frontGen,frontRoad,frontRole,frontDir,frontS,frontReach,frontKind,frontProbe,frontGrip,rearCell,rearGen,rearRoad,rearRole,rearDir,rearS,rearReach,rearKind,rearProbe,rearGrip\n");
        StudyIssues=Failures;
        Failures=0;
        Phase=1;
        return;
    }
    if (Phase==1)
    {
        const int32 Last=Run;
        StudyCourse(Bike,Dt);
        if (Failures)
        {
            if (Last==Run) ++Run;
            StudyIssues+=Failures;
            Failures=0;
            Course=FStudyRoute{};
        }
        if (Run<(FireTower::M6() ? 6:5)) return;
        Check(FFileHelper::SaveStringToFile(RideCsv,*(FPaths::ProjectSavedDir()/TEXT("TowerM5Drive.csv")),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM),TEXT("M5 write drive"));
        Bike.SetActorTickEnabled(true);
        Phase=2;
    }
    const double Expected=Recoveries==0 ? 246.:Recoveries==1 ? SpurCut():Recoveries==2 ?
        SpurEnd()-24.:SpurCut()+(Recoveries==3 ? -6.:6.);
    const int32 Sign=(Recoveries==2 || Recoveries==4) ? -1:1;
    if (Phase==2)
    {
        FTransform Pose;
        const auto& WO=FireTower::Spur();
        const auto F=StudyAxis(WO,SpurEnd(),1);
        const bool OK=Recoveries==2 ? StudyPose(StudyPoint(WO,SpurEnd())+F*4.,F,Pose)
            : FireTower::SpawnOn(FireTower::SpurEdge(),Expected,Sign,Pose);
        if (!OK)
        {
            Check(false,TEXT("M5 crash staging"),Expected);
            Finish();
            return;
        }
        R.Park(Pose);
        Phase=3; Wait=0;
        return;
    }
    if (++Wait<10) return;
    if (Phase==3)
    {
        Bike.TrackRecovery();
        Safe=Bike.GetSafePose().GetLocation();
        R.Transfer(Bike.GetActorTransform(),true,TEXT("M5Crash"));
        Phase=4; Wait=0;
        return;
    }
    if (Phase==4)
    {
        Check(R.IsCrashed() && !R.IsStranded() && Safe.Equals(Bike.GetSafePose().GetLocation(),.1),
            TEXT("M5 crash support"),Expected);
        Bike.RequestRecovery();
        Phase=5; Wait=0;
        return;
    }
    if (Bike.bRecover && Wait<300) return;
    Check(!Bike.bRecover && !R.IsFallen() && !R.Shaft().bRunning && FVector::Dist(Safe,Bike.GetActorLocation())<50. &&
        R.Wheels().Front.bContact && R.Wheels().Rear.bContact && R.CountyPose.bValid &&
        R.CountyPose.Edge==FireTower::SpurEdge() && FMath::Abs(R.CountyPose.D-Expected)<.5 && R.CountyPose.Direction==Sign,
        TEXT("M5 crash recovery"),R.CountyPose.D,Expected);
    UE_LOG(LogTemp,Display,TEXT("M5Recovery case=%d station=%.4f dir=%d edge=%d failures=%d"),
        Recoveries,R.CountyPose.D,R.CountyPose.Direction,R.CountyPose.Edge,Failures);
    if (++Recoveries<(FireTower::M6() ? 5:3)) { Phase=2; return; }
    Failures+=StudyIssues;
    Check(Completed==6,TEXT("M5 six movements"));
    UE_LOG(LogTemp,Display,TEXT("M5Drive movements=%d recoveries=%d failures=%d"),Completed,Recoveries,Failures);
    Finish();
}
