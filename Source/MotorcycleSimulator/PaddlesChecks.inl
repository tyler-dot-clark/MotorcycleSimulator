// FlintEnvironment::Contact consumes the two wheel surfaces separately. Check
// its live inputs, including load, rather than inferring both from the chassis.
static bool PaddlesTread(const FWheelEnd& Tire,Kind Patch,double Loose)
{
    if (!Tire.bContact || Tire.LoadN<=0.) return false;
    if (Patch==Kind::Asphalt)
        return Tire.Surface==EWheelSurface::Asphalt && FMath::Abs(Tire.SurfaceGrip-1.)<.0001;
    return Patch==Kind::Gravel && Tire.Surface==EWheelSurface::Gravel &&
        FMath::Abs(Tire.SurfaceGrip-.66*Loose)<.0001;
}

// Fixed survey witness only. Start on HARD in either direction, slip the
// clutch and hold the measured bar stop until both tires are in the aisle.
void PaddlesLockExit(AMotorcyclePawn& Bike,double Sign)
{
    auto& R=Bike.TestRide();
    const FVector Forward(-Sign,0.,0.);
    FVector Start(-6769.,7441.,197.);
    Start.Z=CountySurface::Query(Start,Forward,{}).Z+.96;
    R.Reset(FTransform(Forward.Rotation(),Start*100.));
    R.Manual.Reset();
    FRiderCommands C{};
    FRiderBuffer Events{};
    C.bValid=C.bSteeringValid=C.bMeasuredBars=true;
    C.Sequence=1;
    C.SampleTimeSeconds=FPlatformTime::Seconds();
    Events.Accept(C,C.SampleTimeSeconds,true);
    C.BarDegrees=float(35.*Sign);
    int32 Firm=0,Split=0,Loose=0;
    double Peak=0.,PeakStep=0.,LastF=0.,LastB=0.;
    for (int32 I=0;I<960 && !Failures && Loose<12;++I)
    {
        const double V=R.GetSignedSpeedKmh()/3.6,T=I/120.;
        if (I==20) Events.Buttons(2,FPlatformTime::Seconds());
        C.Clutch=float(FMath::Max(FMath::Clamp(1.-(T-.65)/2.2,0.,1.),.56));
        C.Throttle=T<.4 ? 0.f : float(FMath::Clamp(.12+(1.8-V)*.15,0.,.22));
        C.RearBrake=T<1.2 ? .2f : float(FMath::Clamp((V-1.95)*.36,0.,.38));
        R.Advance(1.f/120,C,&Events);
        const auto& F=R.FrontPatch;
        const auto& B=R.RearPatch;
        if (I) PeakStep=FMath::Max(PeakStep,FMath::Max(FMath::Abs(F.Z-LastF),FMath::Abs(B.Z-LastB)));
        LastF=F.Z;
        LastB=B.Z;
        Check(!R.IsBlocked() && !R.IsFallen() && !R.IsStranded() && R.Shaft().bRunning &&
            PaddlesTread(R.Wheels().Front,F.Kind,R.WheelSetup().LooseGrip) &&
            PaddlesTread(R.Wheels().Rear,B.Kind,R.WheelSetup().LooseGrip),
            TEXT("Powered full-lock support and tread"),Sign,T);
        if (V<.3) continue;
        const double Angle=FMath::RadiansToDegrees(R.Balance().BarRad);
        Check(FMath::Abs(Angle-C.BarDegrees)<.01,TEXT("Actual steering stop"),Angle,T);
        Peak=FMath::Max(Peak,V);
        if (F.Kind==Kind::Asphalt && B.Kind==Kind::Asphalt) ++Firm;
        if (F.Kind==Kind::Gravel && B.Kind==Kind::Asphalt) ++Split;
        if (F.Kind==Kind::Gravel && B.Kind==Kind::Gravel) ++Loose;
    }
    const auto EndPoint=Bike.GetActorLocation()*.01;
    Check(Firm && Split && Loose==12 && EndPoint.Y<7439.1 && PeakStep<.02,
        TEXT("Full-lock departure into aisle"),Sign,EndPoint.Y);
    UE_LOG(LogTemp,Display,TEXT("Paddles lock=%.0f firm=%d split=%d gravel=%d peakMps=%.3f maxWheelMm=%.3f end=%s failures=%d"),
        C.BarDegrees,Firm,Split,Loose,Peak,1000.*PeakStep,*EndPoint.ToString(),Failures);
}

// Review-only probe. No simulated traffic. Sweep the complete study envelope
// over the runtime support mesh against the same blockers as recovery.
void PaddlesSurvey(AMotorcyclePawn& Bike)
{
    TArray<FString> Data;
    if (!FFileHelper::LoadFileToStringArray(Data,*(Saddle::Directory()/TEXT("Trailer-path.csv"))) || Data.Num()!=4293)
    {
        Check(false,TEXT("Missing R2 forward loop"));
        return;
    }
    FCollisionQueryParams Params(SCENE_QUERY_STAT(PaddlesClearance),false,&Bike);
    int32 Blocked=0,Missing=0,Load=0,Probes=0;
    double PeakRelief=0.,PeakHitchAngle=0.,Low=1.e6;
    auto Floor=[&](FVector P)
    {
        FireTowerData::Hit G{};
        ++Probes;
        if (!FireTower::Data().Query(P.X,P.Y,G)) ++Missing;
        return G.Z;
    };
    for (int32 I=1;I<Data.Num();++I)
    {
        TArray<FString> F;
        if (Data[I].ParseIntoArray(F,TEXT(","),false)!=9)
        {
            Check(false,TEXT("Trailer row"),I);
            return;
        }
        auto Point=[&](int32 N){return FVector(FCString::Atod(*F[N]),-FCString::Atod(*F[N+1]),0.);};
        const FVector Rear=Point(2),Hitch=Point(4),Axle=Point(6);
        Load+=FCString::Atoi(*F[8]);
        const FVector A=(Rear-Hitch).GetSafeNormal(),B=(Hitch-Axle).GetSafeNormal();
        const double HitchZ=Floor(Hitch);
        PeakHitchAngle=FMath::Max(PeakHitchAngle,FMath::RadiansToDegrees(FMath::Acos(A.Dot(B))));
        auto Box=[&](FVector Mid,FVector Axis,double Length,double Width)
        {
            const FVector Cross(-Axis.Y,Axis.X,0.);
            double Min=1.e6,Max=-1.e6;
            for (int32 Along=-2;Along<=2;++Along)
                for (int32 Side=-1;Side<=1;++Side)
                {
                    const double Z=Floor(Mid+Axis*(Length*.25*Along)+Cross*(Width*.5*Side));
                    Min=FMath::Min(Min,Z); Max=FMath::Max(Max,Z);
                }
            PeakRelief=FMath::Max(PeakRelief,Max-Min);
            // Include even low bollards and allow a conservative 3.2 m load.
            const double Radius=(Max-Min+3.2)*.5;
            Mid.Z=Min+Radius;
            if (Bike.GetWorld()->OverlapBlockingTestByChannel(Mid*100.,Axis.Rotation().Quaternion(),ECC_Pawn,
                FCollisionShape::MakeBox(FVector(Length*50.,Width*50.,Radius*100.)),Params))
            {
                if (!Blocked) UE_LOG(LogTemp,Warning,TEXT("Paddles path blocked sample=%d center=%s"),I,*Mid.ToString());
                ++Blocked;
            }
        };
        Box(Rear+A*1.475,A,5.15,2.10);
        Box(Hitch-B*3.125,B,6.25,2.16);
        // Provisional drawbar at 45 cm over axle support, checking tail strike
        // as well as the crown under the span. No dynamic suspension claim.
        const double AxleZ=Floor(Axle);
        for (int32 J=0;J<=25;++J)
        {
            const double S=J*.25;
            Low=FMath::Min(Low,HitchZ+(AxleZ-HitchZ)*S/4.25+.45-Floor(Hitch-B*S));
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Paddles trial poses=%d stops=%d probes=%d missing=%d blocked=%d relief=%.4f tongue=%.4f articulation=%.3f"),
        Data.Num()-1,Load,Probes,Missing,Blocked,PeakRelief,Low,PeakHitchAngle);
    Check(Load>0 && !Missing && !Blocked && Low>.12 && PeakHitchAngle<50.,TEXT("Static towing trial"),Low,Blocked);
    if (FParse::Param(FCommandLine::Get(),TEXT("PaddlesLock")))
    {
        const auto Workshop=Bike.GetActorTransform();
        for (double Sign:{-1.,1.}) if (!Failures) PaddlesLockExit(Bike,Sign);
        Bike.TestRide().Reset(Workshop);
    }
}
