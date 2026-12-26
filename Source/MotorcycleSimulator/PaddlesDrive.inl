// Private to FFireTowerVerification. These are marks for a test rider in the
// R2 design, never waypoints for the production bike, road graph or surface.
struct FPaddlesVisit
{
    bool Active=false, Miss=false;
    double Fork=0., Turn=0., GravelBrake=0., FirmBrake=0., Exit=0.;
    double Hold=0., Restart=-100., YardError=0., PeakBars=0.;
    int32 Stops=0, LastPair=INDEX_NONE, SplitIn=0, SplitOut=0, FirmPairs=0;
    int32 StripIn=0, StripOut=0;
    bool Braking=false, PassedPad=false, Rejoined=false;

    // Replace just the excursion from FC-0063. The signed edge list,
    // junction approaches, pad geometry and the entire return stay intact.
    template<typename FAdd,typename FPoint>
    void Detour(FMapCLap& L,FAdd Add,FPoint Point,double Begin,double Start,double Goal,int32 Sign)
    {
        // Map C +Y points south. The entrance is at station 53.2 m.
        const double In=Begin+53.2-Sign*5.5, Out=Begin+53.2-5.5;
        for (double S=Start;(In-S)*Sign>0.;S+=Sign*.25)
            Add(Point(S),FMath::Abs(S-In)<14. ? 3.0 : FMath::Abs(S-Start)<14. ? 3.2 : 5.6);
        Add(Point(In),2.6);
        Turn=L.Meters.Last();
        auto Mark=[](double East,double South){return FVector(East,South,197.);};
        auto Line=[&](FVector EndPoint,double V)
        {
            const FVector From=L.Points.Last();
            const int32 N=FMath::Max(1,FMath::CeilToInt(FVector::Dist2D(From,EndPoint)*5.));
            for (int32 J=1;J<=N;++J) Add(FMath::Lerp(From,EndPoint,double(J)/N),V);
        };
        auto Curve=[&](FVector B,FVector C,FVector D)
        {
            const FVector A=L.Points.Last();
            for (int32 J=1;J<=40;++J)
            {
                const double T=J/40.,U=1.-T;
                Add(A*(U*U*U)+B*(3.*U*U*T)+C*(3.*U*T*T)+D*(T*T*T),2.4);
            }
        };
        const auto& Mesh=FireTower::Data();
        Curve(Point(In)+StudyAxis(Mesh,In,Sign)*3.1,Mark(-6778.,7413.8),Mark(-6778.,7417.));
        Line(Mark(-6778.,7425.),2.6);
        GravelBrake=L.Meters.Last();
        Line(Mark(-6778.,7432.),2.5);
        // Shallow diagonal across the clear west end of the aisle. Stop
        // lengthwise on the strip without borrowing an empty car space.
        Curve(Mark(-6778.,7436.),Mark(-6775.,7437.),Mark(-6772.,7440.));
        FirmBrake=L.Meters.Last()+1.1;
        Curve(Mark(-6771.,7441.),Mark(-6770.5,7441.6),Mark(-6769.,7441.6));
        Curve(Mark(-6767.,7441.6),Mark(-6765.4,7440.),Mark(-6765.4,7438.));
        Curve(Mark(-6765.4,7436.),Mark(-6767.,7434.4),Mark(-6769.,7434.4));
        Line(Mark(-6774.,7434.4),2.5);
        Curve(Mark(-6776.2,7434.4),Mark(-6778.,7432.6),Mark(-6778.,7430.4));
        Line(Mark(-6778.,7417.),3.);
        const auto Rejoin=StudyPoint(Mesh,Out,-.6);
        Curve(Mark(-6778.,7414.2),Rejoin-StudyAxis(Mesh,Out,-1)*3.1,Rejoin);
        Exit=L.Meters.Last();
        for (double S=Out-.25;S>Goal;S-=.25)
            Add(StudyPoint(Mesh,S,-.6),S>Out-14. || S<Begin+21. ? 3.2 : 5.6);
        Add(StudyPoint(Mesh,Goal,-.6),3.2);
    }

    int32 Window(double Progress,double Lead) const
    {
        if (Progress>=Fork-38.-Lead && Progress<Fork+22.) return 0;
        if (Progress>=Turn-(Miss ? 47. : 22.)-Lead && Progress<GravelBrake+4.) return 1;
        if (Progress>=GravelBrake+4.-Lead && Progress<Exit+13.) return 2;
        return INDEX_NONE;
    }

    void Controls(FRiderCommands& C,double Progress,double T,double V,float YawLimit)
    {
        if (Stops<2 && Progress>=(Stops ? FirmBrake : GravelBrake)) Braking=true;
        if (Braking)
        {
            C.Clutch=1.f;
            C.Throttle=0.f;
            C.RearBrake=.25f;
            C.FrontBrake=.32f;
        }
        else if (T-Restart<2.85)
        {
            C.Clutch=float(FMath::Max(double(C.Clutch),FMath::Clamp(1.-(T-Restart-.65)/2.2,0.,1.)));
            if (T-Restart<.4) C.Throttle=0.f;
            if (T-Restart<1.2) C.RearBrake=.2f;
        }
        // Look toward the shop only while parked, then glance down the walk.
        if (Braking && Stops==1 && FMath::Abs(V)<.1)
            C.LookYaw=float(FMath::Min(1.,(28.+37.*FMath::SmoothStep(.8,1.6,Hold))/FMath::Max(1.f,YawLimit)));
        else C.LookYaw=0.f;
    }
};
FPaddlesVisit Visit;

bool VisitorContact(AMotorcyclePawn& Bike,double Progress,double T,double V,double Offset,
    double Dt,double Bars,const FTransform& PriorSafe)
{
    auto& R=Bike.TestRide();
    const auto& Site=R.CountyPose;
    const auto& W=R.Wheels();
    const auto P=Bike.GetActorLocation()*.01;
    const bool InYard=Progress>=Visit.Turn-1. && Progress<=Visit.Exit+1.;
    const auto& F=R.FrontPatch;
    const auto& B=R.RearPatch;
    Visit.PassedPad|=FVector::Dist2D(P,FVector(-6870.,7425.,0.))<12.;
    if (InYard)
    {
        const int32 Pair=int32(F.Kind)*256+int32(B.Kind);
        if (Pair!=Visit.LastPair)
        {
            UE_LOG(LogTemp,Display,TEXT("Paddles contact at %.2f pos=%s v=%.3f pair=%d/%d grip=%.3f/%.3f loadN=%.1f/%.1f recovery=%d"),
                Progress,*P.ToString(),V,int32(F.Kind),int32(B.Kind),W.Front.SurfaceGrip,W.Rear.SurfaceGrip,
                W.Front.LoadN,W.Rear.LoadN,int32(Site.Recovery));
            Visit.LastPair=Pair;
        }
        Visit.YardError=FMath::Max(Visit.YardError,Offset);
        Visit.PeakBars=FMath::Max(Visit.PeakBars,FMath::Abs(Bars));
        if (P.Y>7436. && !Lap.Capture)
        {
            const double Loose=R.WheelSetup().LooseGrip;
            Check(PaddlesTread(W.Front,F.Kind,Loose) && PaddlesTread(W.Rear,B.Kind,Loose),
                TEXT("Strip independent grip and tire sound inputs"),Progress,V);
            if (F.Kind==Kind::Asphalt && B.Kind==Kind::Gravel) ++Visit.StripIn;
            if (F.Kind==Kind::Gravel && B.Kind==Kind::Asphalt) ++Visit.StripOut;
        }
        if (P.Y<7421.)
        {
            if (F.Kind==Kind::Gravel && B.Kind==Kind::Asphalt) ++Visit.SplitIn;
            if (F.Kind==Kind::Asphalt && B.Kind==Kind::Gravel) ++Visit.SplitOut;
        }
        if (P.Y>7439.1 && F.Kind==Kind::Asphalt && B.Kind==Kind::Asphalt) ++Visit.FirmPairs;
        if (P.Y>7418.)
            Check(!Site.bValid && !Site.Recovery && PriorSafe.Equals(Bike.GetSafePose(),.01),
                TEXT("Visitor private ground protects public recovery"),Progress);
        if (Visit.Braking)
        {
            Visit.Hold=FMath::Abs(R.GetSignedSpeedKmh())<.10 ? Visit.Hold+Dt : 0.;
            if (Visit.Hold>=(Visit.Stops ? 2.6 : .75))
            {
                const bool Firm=Visit.Stops==1;
                const Kind Expected=Firm ? Kind::Asphalt : Kind::Gravel;
                const double Grip=Firm ? 1. : .66*R.WheelSetup().LooseGrip;
                const auto Rescue=Bike.GetSafePose();
                const auto Stored=FireTower::Locate(Rescue.GetLocation()*.01,Rescue.GetRotation().GetForwardVector(),{},true);
                Check(F.Kind==Expected && B.Kind==Expected &&
                    FMath::Abs(W.Front.SurfaceGrip-Grip)<.0001 && FMath::Abs(W.Rear.SurfaceGrip-Grip)<.0001 &&
                    Stored.Recovery && Stored.RoadId==63 && (!Firm ||
                    (P.X>-6773.5 && P.X<-6764.5 && P.Y>7439.1 && P.Y<7443.9)),
                    TEXT("Paddles stop grip and safe road"),Progress,V);
                UE_LOG(LogTemp,Display,TEXT("Paddles stop=%d hold=%.3f pos=%s speedKmh=%.5f rpm=%.1f grip=%.3f/%.3f rescue=%d at=%.2f"),
                    Visit.Stops+1,Visit.Hold,*P.ToString(),R.GetSignedSpeedKmh(),R.GetRpm(),W.Front.SurfaceGrip,W.Rear.SurfaceGrip,
                    int32(Stored.RoadId),Stored.D);
                ++Visit.Stops;
                Visit.Braking=false;
                Visit.Restart=T;
                Visit.Hold=0.;
            }
        }
    }
    if (Progress>Visit.Exit && Site.Recovery && Site.RoadId==63 && Site.Direction==-1 &&
        F.Kind==Kind::Asphalt && B.Kind==Kind::Asphalt) Visit.Rejoined=true;
    return (Site.bValid || InYard) && (V>.1 || T<7. || Visit.Braking || T-Visit.Restart<6.);
}

void VisitorResult(int32 Dropped)
{
    if (!Lap.Capture)
    {
        Check(Visit.StripIn && Visit.StripOut,TEXT("Strip split contacts"),Visit.StripIn,Visit.StripOut);
        UE_LOG(LogTemp,Display,TEXT("Paddles strip grip and tread split in=%d out=%d"),Visit.StripIn,Visit.StripOut);
    }
    Check(Dropped==0 && Visit.PassedPad==Visit.Miss && Visit.Stops==2 && Visit.SplitIn>0 && Visit.SplitOut>0 &&
        Visit.FirmPairs>0 && Visit.Rejoined,TEXT("Paddles complete visit"),Visit.Stops,Visit.YardError);
    double WorstStep=0.,WorstPitch=0.,WorstChord=0.;
    int32 Samples=0,Unsupported=0;
    for (int32 I=1;I<RideTrace.Samples.Num();++I)
    {
        const auto& A=RideTrace.Samples[I-1];
        const auto& B=RideTrace.Samples[I];
        if (B.Ground.X< -6792. || B.Ground.X> -6758. || B.Ground.Y<7405. || B.Ground.Y>7445.) continue;
        ++Samples;
        if (!(B.FrontContact && B.RearContact && B.FrontReach && B.RearReach)) ++Unsupported;
        WorstStep=FMath::Max(WorstStep,FMath::Max(FMath::Abs(B.FrontZ-A.FrontZ),FMath::Abs(B.RearZ-A.RearZ)));
        WorstPitch=FMath::Max(WorstPitch,FMath::Abs(B.ActorPitch-A.ActorPitch));
        WorstChord=FMath::Max(WorstChord,FMath::Abs(B.Chord-A.Chord));
    }
    if (!Lap.Capture)
        Check(Samples>1200 && !Unsupported && WorstStep<.02 && WorstPitch<1. && WorstChord<1.,
            TEXT("Paddles 120 Hz approach continuity"),WorstStep,WorstPitch);
    UE_LOG(LogTemp,Display,TEXT("Paddles visitor miss=%d pad=%d stops=%d split=%d/%d firm=%d rejoin=%d errorM=%.4f peakBars=%.2f steps=%d unsupported=%d maxWheelMm=%.4f maxPitchDeltaDeg=%.4f maxChordDeltaDeg=%.4f dropped=%d"),
        int32(Visit.Miss),int32(Visit.PassedPad),Visit.Stops,Visit.SplitIn,Visit.SplitOut,Visit.FirmPairs,int32(Visit.Rejoined),
        Visit.YardError,Visit.PeakBars,Samples,Unsupported,1000.*WorstStep,WorstPitch,WorstChord,Dropped);
}
