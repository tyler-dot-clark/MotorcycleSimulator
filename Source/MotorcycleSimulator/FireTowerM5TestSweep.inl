// Geometric sweeps are deliberately separate from rider-driven motion.
void StudySurvey(AMotorcyclePawn& Bike)
{
    const auto& QT=FireTower::Data();
    const auto& WO=FireTower::Spur();
    const double J=FireTower::JunctionStation(), Cut=SpurCut(), L=SpurEnd();
    if (FireTower::M6())
    {
        const auto Expected=FireTower::ExpectedCrossing();
        const auto P=StudyPoint(WO,Cut);
        Check(FMath::Abs(J-1317.851)<.001 && FMath::Abs(Cut-Expected.Z)<.001 &&
            FVector::Dist2D(P,Expected)<.001 && FMath::Abs(L-FireTower::ExpectedLength())<.001,
            TEXT("M6 sketch stationing"),L,Cut);
        UE_LOG(LogTemp,Display,TEXT("M6Loaded length=%.6f crossing=%.6f localX=%.6f localY=%.6f"),L,Cut,P.X,P.Y);
    }
    else Check(FMath::Abs(J-1317.851)<.001 && FMath::Abs(Cut-513.229)<.001 &&
          FMath::Abs(L-619.936)<.001,TEXT("M5 reference stationing"),J,Cut);
    int32 N=0,Rejected=0,Splits=0;
    double Error=0.,Jump=0.,EdgeGrade=0.;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(WOStudy),true,&Bike);
    auto Cooked=[&](FVector P,bool bBorder=false)
    {
        FStudyHit H;
        if (!QT.Query(P.X,P.Y,H)) { Check(false,TEXT("M5 no CPU ground"),P.X,P.Y); return; }
        const unsigned Id=FireTowerData::Owner(P.X,P.Y);
        const FVector A(P.X*100.,P.Y*100.,H.Z*100.+12.), B=A-FVector(0.,0.,24.);
        FHitResult Hit;
        auto& World=*Bike.GetWorld();
        if (!World.LineTraceSingleByChannel(Hit,A,B,ECC_Visibility,Params) || !Hit.GetComponent())
        {
            Check(false,TEXT("M5 cooked gap"),P.X,P.Y);
            return;
        }
        ++N;
        const double Mm=FMath::Abs(Hit.ImpactPoint.Z-H.Z*100.)*10.;
        Error=FMath::Max(Mm,Error);
        Check(Mm<=1. && FireTower::ActiveCell(int32(Id)),TEXT("M5 contact delta mm"),H.S,Mm);
        static const FName Tags[]={TEXT("QT_NW"),TEXT("QT_NE"),TEXT("QT_SW"),TEXT("QT_SE")};
        Check(Hit.GetComponent()->ComponentHasTag(Tags[Id]) ||
            (bBorder && Hit.GetComponent()->ComponentHasTag(Tags[Id^2u])),TEXT("M5 collision owner"),P.X,P.Y);
        if (!bBorder)
        {
            auto Ignore=Params;
            Ignore.AddIgnoredComponent(Hit.GetComponent());
            FHitResult Duplicate;
            Check(!World.LineTraceSingleByChannel(Duplicate,A,B,ECC_Visibility,Ignore),
                TEXT("M5 duplicate panel"),P.X,P.Y);
        }
    };
    // At a joint between cooked panels either owner can receive an exact-edge ray.
    for (double D:{-3.,-2.58,-1.12,0.,1.12,2.58,3.})
    {
        const auto F=StudyAxis(WO,Cut,1);
        FVector P=StudyPoint(WO,Cut,D);
        P+=F*((FireTowerData::CutY-P.Y)/F.Y);
        P.Y=FireTowerData::CutY;
        for (double Shift:{-.013,-.00025,0.,.00025,.013})
            Cooked(P+FVector(0.,Shift,0.),Shift==0.);
        for (int32 Sign:{-1,1})
        for (double Skew:{0.,.13,-.13})
        {
            const auto T=(F+FVector(-F.Y,F.X,0.)*Skew).GetSafeNormal2D()*Sign;
            auto Aim=T.Rotation();
            for (int32 Step=-115;Step<=115;++Step)
            {
                const auto Q=P+T*(Step*.01);
                const double Last=Aim.Pitch;
                FStudyHit H;
                if (!QT.Query(Q.X,Q.Y,H) || !RideSupport::GroundPitch(FVector(Q.X,Q.Y,H.Z),Aim,{}))
                {
                    Check(false,TEXT("M5 crossing support"),Cut,D);
                    break;
                }
                FWheelContact Pair;
                CountySurface::FHit Front,Rear;
                CountySurface::Sample(FVector(Q.X,Q.Y,H.Z),Aim.Vector(),{},Pair,Front,Rear);
                Check(Pair.Front && Pair.Rear && Front.Grip==.66 && Rear.Grip==.66 &&
                    FMath::Abs(Aim.Pitch-FMath::RadiansToDegrees(FMath::Asin(Pair.SlopeSin)))<.003,
                    TEXT("M5 split support and pitch"),H.S,D);
                if (Step!=-115) Jump=FMath::Max(Jump,FMath::Abs(Last-Aim.Pitch));
                if (!Step && Straddles(Q,Aim.Vector(),0)) ++Splits;
            }
        }
    }
    Check(Splits==42 && Jump<.03,TEXT("M5 split-pair tracks and pitch per cm"),Cut,Jump);
    for (double D:{-2.48,-1.1,0.,1.1,2.48})
    for (double S=1.113;S<10.;S+=.125) Cooked(StudyPoint(WO,S,D));
    for (double S=J-12.153;S<J+12.;S+=.24)
    for (double D:{-3.42,-1.75,0.,1.75,3.42})
    {
        const auto P=StudyPoint(QT,S,D);
        FStudyHit H;
        Check(QT.Query(P.X,P.Y,H) && H.Kind==1 && H.Road==1 &&
            FMath::Abs(H.S-S)<.2 && FMath::Abs(H.Z-P.Z)<.001,TEXT("M5 through lane"),S,D);
        Cooked(P);
    }
    for (double S=7.113;S<L-1.;S+=1.)
    {
        const auto P=StudyPoint(WO,S);
        Check(!Bike.GetWorld()->OverlapBlockingTestByChannel((P+FVector(0,0,.96))*100.,
            StudyAxis(WO,S,1).Rotation().Quaternion(),ECC_Pawn,FCollisionShape::MakeBox(FVector(85,245,75)),Params),
            TEXT("M5 obstructed gravel lane"),S);
        for (double D:{-2.48,1.11,2.48})
        {
            const auto Q=StudyPoint(WO,S,D);
            Cooked(Q);
            FStudyHit H;
            Check(QT.Query(Q.X,Q.Y,H) && H.Kind==2 && H.Road==2,TEXT("M5 lane coverage"),S,D);
        }
    }
    // D is a fixed reference. E's inner edge can move with the edited bends.
    // Sweep the entire constructed lane beyond the apron, using horizontal run
    // on each offset track. A gentle edge is valid. Keep the 12% upper gate.
    const bool bEdited=FireTower::M6();
    const double Begin=bEdited ? 6.1 : 220.;
    const double EdgeEnd=bEdited ? L-.1 : 250.;
    for (double D:{-2.55,2.55})
    for (double S=Begin;S<=EdgeEnd;S+=.1)
    {
        const FVector A=StudyPoint(WO,S,D), B=StudyPoint(WO,S+.1,D);
        FStudyHit X,Y;
        if (!QT.Query(A.X,A.Y,X) || !QT.Query(B.X,B.Y,Y))
        {
            Check(false,TEXT("M5 inner edge"),S,D);
            continue;
        }
        EdgeGrade=FMath::Max(EdgeGrade,100.*FMath::Abs(Y.Z-X.Z)/FVector::Dist2D(A,B));
    }
    const double Grade=(WO.At(250.).Z-WO.At(220.).Z)/.3;
    if (bEdited)
    {
        Check(EdgeGrade<12.,TEXT("M6 lane edge limit"),Grade,EdgeGrade);
        // The regular design grid carries rate constraints. This mesh also
        // includes additional knots at unequal spacing, so check each actual
        // segment against the published axis and gravel_local rise/run limits.
        const auto& Axis=WO.Samples;
        double DeltaMm=0.;
        for (size_t I=1;I<Axis.size();++I)
        {
            const auto& A=Axis[I-1];
            const auto& B=Axis[I];
            if (A.S<6.) continue;
            const double Limit=B.S>L-9.+1.e-7 ? 2. : 9.;
            Check(B.S>A.S && 100.*FMath::Abs(B.Z-A.Z)<=(Limit+.0001)*(B.S-A.S),
                TEXT("M6 installed grade"),B.S,Limit);
            FStudyHit H;
            if (!QT.Query(B.X,B.Y,H) || H.Road!=2 || H.Kind!=2)
            {
                Check(false,TEXT("M6 missing profile"),B.S);
                continue;
            }
            DeltaMm=FMath::Max(DeltaMm,1000.*FMath::Abs(H.Z-B.Z));
        }
        Check(DeltaMm<1.,TEXT("M6 installed profile mismatch mm"),DeltaMm);
        UE_LOG(LogTemp,Display,TEXT("M6Profile knots=%d centerMaxMm=%.6f edgeMaxPct=%.6f"),
            int32(Axis.size()),DeltaMm,EdgeGrade);
    }
    else Check(FMath::Abs(Grade+9.)<.01 && EdgeGrade>9. && EdgeGrade<12.,TEXT("M5 steep bend"),Grade,EdgeGrade);
    const auto Hub=StudyPoint(WO,L);
    const auto Tangent=StudyAxis(WO,L,1);
    for (int32 I=0;I<64;++I)
    {
        const double Angle=2.*UE_DOUBLE_PI*(I+.13)/64.;
        for (double Radius:{1.23,4.65,6.97})
        {
            const FVector P=Hub+FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.)*Radius;
            FStudyHit H;
            Check(QT.Query(P.X,P.Y,H) && H.Kind==2 && H.Road==2 &&
                FMath::Abs(H.Z-Hub.Z)<.18,TEXT("M5 full turnaround"),Angle,Radius);
            Cooked(P);
        }
    }
    // Both the original and the new gravel shoulders must fail closed.
    for (auto P:{StudyPoint(QT,J-22.,3.83),StudyPoint(WO,125.,2.9),StudyPoint(WO,125.,4.25),
                 StudyPoint(WO,125.,6.1),StudyPoint(WO,4.75),Hub+Tangent*4.})
    {
        FStudyHit H;
        Check(QT.Query(P.X,P.Y,H) && !FireTowerData::Eligible(H),TEXT("M5 prohibited recovery"),P.X,P.Y);
        H.Recovery=1;
        if (!FireTowerData::Eligible(H)) ++Rejected;
    }
    FTransform Pose;
    Check(Rejected==6 && FireTower::SpawnOn(FireTower::SpurEdge(),Cut,1,Pose) &&
        !FireTower::SpawnOn(FireTower::SpurEdge(),4.75,1,Pose) &&
        !FireTower::SpawnOn(FireTower::SpurEdge(),L,-1,Pose) &&
        !FireTower::SpawnOn(FireTower::SpurEdge(),Cut,0,Pose),
        TEXT("M5 role and heading gate"),Cut,Rejected);
    UE_LOG(LogTemp,Display,TEXT("M5Survey traces=%d maxMm=%.6f seamSplits=%d pitchDegPerCm=%.6f grade=%.5f edgePct=%.5f badFlagsRejected=%d failures=%d"),
        N,Error,Splits,Jump,Grade,EdgeGrade,Rejected,Failures);
}
