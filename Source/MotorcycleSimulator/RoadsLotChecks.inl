// Test-only wheel and collision inspection. This trace is not a powered lap.
bool CheckRoadsParking(AMotorcyclePawn& Bike)
{
    TArray<FString> Rows;
    TArray<FVector> Path;
    TArray<TPair<FVector,FVector>> Spaces;
    if (FFileHelper::LoadFileToStringArray(Rows,*(Saddle::Directory()/TEXT("ParkingProbe.txt"))))
    {
        for (const auto& Row:Rows)
        {
            TArray<FString> Fields;
            const int32 Count=Row.ParseIntoArrayWS(Fields);
            auto XY=[&](int32 J){return FVector(FCString::Atod(*Fields[J]),FCString::Atod(*Fields[J+1]),0.);};
            if (Count==3 && Fields[0]==TEXT("R")) Path.Add(XY(1));
            else if (Count==5 && Fields[0]==TEXT("S")) Spaces.Emplace(XY(1),XY(3));
            else Check(false,TEXT("parking trace syntax"));
        }
    }
    if (Path.Num()<3 || Spaces.IsEmpty()) {Check(false,TEXT("parking trace missing")); return true;}
    // Freeze the last bank pose before jumping the test rig. Otherwise the
    // pawn streams that bank back in between consecutive parking probes.
    Bike.SetActorTickEnabled(false);
    Saddle::EndSurvey();
    if (!Saddle::PinCells(Path.Last(),Path.Last())) return false;
    // The collision window follows the actual pawn on the next world tick,
    // independently of contact page readiness. Check from inside the bay.
    if (BridgeAudit.Stage!=100)
    {
        FireTowerData::Hit Floor;
        const FVector Bay=Path.Last();
        if (!FireTower::Data().Query(Bay.X,Bay.Y,Floor))
        { Check(false,TEXT("parking test anchor")); return true; }
        const auto Heading=(Bay-Path[Path.Num()-2]).Rotation();
        Bike.TestRide().Park(FTransform(Heading,(Bay+FVector(0.,0.,Floor.Z+.96))*100.));
        BridgeAudit.Stage=100;
        return false;
    }
    auto& World=*Bike.GetWorld();
    const FCollisionQueryParams Rays(SCENE_QUERY_STAT(RoadsParking),true,&Bike);
    int32 Samples=0;
    double MaxError=0.;
    auto Probe=[&](FVector P,FVector F)
    {
        FireTowerData::Hit H;
        if (!FireTower::Data().Query(P.X,P.Y,H)) { Check(false,TEXT("missing parking face")); return; }
        P.Z=H.Z;
        CountySurface::FHit Front,Rear;
        FWheelContact Pair;
        CountySurface::Sample(P,F,{},Pair,Front,Rear);
        const bool Supported=Pair.Front && Pair.Rear && Front.Kind==CountySurface::EKind::Asphalt &&
            Rear.Kind==CountySurface::EKind::Asphalt && Pair.FrontGrip>0. && Pair.RearGrip>0.;
        FHitResult Hit;
        const bool Solid=World.LineTraceSingleByChannel(Hit,P*100.+FVector::UpVector*125.,
            P*100.-FVector::UpVector*40.,ECC_Visibility,Rays);
        const double Error=Solid ? FMath::Abs(Hit.ImpactPoint.Z*.01-P.Z) : 100.;
        MaxError=FMath::Max(MaxError,Error);
        if ((!Supported || Error>.012) && Failures<5)
            UE_LOG(LogTemp,Display,TEXT("Roads01 parking mismatch %s wheels=%d/%d error=%.4f"),
                *P.ToString(),int32(Front.Kind),int32(Rear.Kind),Error);
        Check(Supported && Error<.012,TEXT("parking contact and collision"),Samples,Error);
        ++Samples;
    };
    for (int32 I=1;I<Path.Num();++I)
    {
        const FVector D=Path[I]-Path[I-1];
        const int32 Count=FMath::Max(1,FMath::CeilToInt(D.Size2D()*10.));
        for (int32 J=0;J<=Count;++J)
        {
            const FVector P=Path[I-1]+D*(double(J)/Count);
            Probe(P,D.GetSafeNormal2D());
            Probe(P,-D.GetSafeNormal2D());
        }
    }
    for (const auto& Bay:Spaces) Probe(Bay.Key,(Bay.Value-Bay.Key).GetSafeNormal2D());
    UE_LOG(LogTemp,Display,TEXT("Roads01 parking spaces=%d samples=%d maxErrorM=%.6f failures=%d"),
        Spaces.Num(),Samples,MaxError,Failures);
    if (Failures || !FParse::Param(FCommandLine::Get(),TEXT("RoadsManeuver"))) return true;
    // Two low-speed forward runs, staged facing out for the return instead
    // of claiming a reverse manoeuvre. Use the same controls as MapCLap.
    auto& Ride=Bike.TestRide();
    for (int32 Return=0;Return<=1 && !Failures;++Return)
    {
        TArray<FVector> DrivePoints;
        for (int32 I=1;I<Path.Num();++I)
        {
            const int32 Start=Return ? Path.Num()-I : I-1;
            const FVector D=Path[Start+(Return ? -1:1)]-Path[Start];
            const int32 N=FMath::CeilToInt(D.Size2D()*10.);
            for (int32 J=0;J<N;++J) DrivePoints.Add(Path[Start]+D*(double(J)/N));
        }
        DrivePoints.Add(Return ? Path[0]:Path.Last());
        FireTowerData::Hit H;
        if (!FireTower::Data().Query(DrivePoints[0].X,DrivePoints[0].Y,H))
        { Check(false,TEXT("driveway support")); return true; }
        Ride.Reset(FTransform((DrivePoints[1]-DrivePoints[0]).Rotation(),(DrivePoints[0]+FVector(0.,0.,H.Z+.96))*100.));
        Ride.Manual.Reset();
        FRiderBuffer Events;
        FRiderCommands C{};
        C.bValid=C.bSteeringValid=C.bMeasuredBars=true;
        C.Sequence=1;
        C.SampleTimeSeconds=FPlatformTime::Seconds();
        Events.Accept(C,C.SampleTimeSeconds,true);
        int32 K=0,Rest=0;
        double Peak=0.,Worst=0.,Gap=0.;
        bool Brake=false;
        for (int32 I=0;I<2700 && !Failures && Rest<30;++I)
        {
            const FVector P=Bike.GetActorLocation()*.01;
            const double V=Ride.GetSignedSpeedKmh()/3.6,T=I/60.;
            if (I==10) Events.Buttons(2,FPlatformTime::Seconds());
            if (I==17) Events.Buttons(0,FPlatformTime::Seconds());
            while (K+1<DrivePoints.Num() && FVector::DistSquared2D(P,DrivePoints[K+1])<FVector::DistSquared2D(P,DrivePoints[K])) ++K;
            const auto Look=DrivePoints[FMath::Min(K+28,DrivePoints.Num()-1)]-P;
            const double Offset=FVector::Dist2D(P,DrivePoints[K]);
            Gap=FVector::Dist2D(P,DrivePoints.Last());
            Peak=FMath::Max(Peak,V);
            Worst=FMath::Max(Offset,Worst);
            Brake|=Gap<.75;
            C.BarDegrees=float(FMath::RadiansToDegrees(FMath::Atan(2.*Look.Dot(Bike.GetActorRightVector())*
                WheelDynamics::WheelbaseM/FMath::Max(2.,Look.SizeSquared2D()))));
            C.Clutch=Brake ? 1.f:float(FMath::Clamp(1.-(T-.65)/2.2,.56,1.));
            C.Throttle=T<.4 || Brake ? 0.f:float(FMath::Clamp(.12+(2.35-V)*.15,0.,.22));
            C.RearBrake=Brake || T<1.2 ? .25f:float(FMath::Clamp((V-2.5)*.36,0.,.38));
            C.FrontBrake=Brake ? .32f:float(FMath::Clamp((V-2.8)*.17,0.,.26));
            Ride.Advance(1.f/60,C,&Events);
            Check(Ride.Wheels().Front.bContact && Ride.Wheels().Rear.bContact &&
                Ride.FrontPatch.Kind==CountySurface::EKind::Asphalt && Ride.RearPatch.Kind==CountySurface::EKind::Asphalt &&
                !Ride.IsFallen() && !Ride.IsBlocked() && Ride.Shaft().bRunning && Offset<1.3,TEXT("powered parking"),T,Offset);
            if (Brake && FMath::Abs(V)<.05) ++Rest;
        }
        UE_LOG(LogTemp,Display,TEXT("Roads01 maneuver out=%d peakMps=%.3f worstM=%.3f endM=%.3f stoppedFrames=%d"),
            Return,Peak,Worst,Gap,Rest);
        Check(Rest==30 && Gap<1.,TEXT("parking stop"),Return,Gap);
    }
    return true;
}
