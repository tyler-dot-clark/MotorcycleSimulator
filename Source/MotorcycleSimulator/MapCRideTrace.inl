// Inside FFireTowerVerification. Capture the existing live-step observer and
// the post-view pose separately. No queries, formatting or disk IO in a step.
struct FMapCRideTrace
{
    struct FLocation
    {
        int32 Frame, Road;
        double Station, Offset;
        int32 Direction;
        double Speed;
    };
    struct FSample
    {
        FLocation At;
        FVector Ground;
        double Yaw, ActorPitch, FrontZ, RearZ, FrontN, RearN;
        bool FrontContact, RearContact, FrontReach, RearReach;
        double Chord, Heave, Pitch;
        int32 FrontKind, RearKind;
    };
    struct FView
    {
        FLocation At;
        int32 Step;
        double Dt, ChassisZ, ChassisPitch, HelmetZ, HelmetPitch;
        int32 Dropped;
    };
    TArray<FSample> Samples;
    TArray<FView> Views;

    static FLocation Location(const UAssistedRide& R,int32 FrameId)
    {
        const auto& Site=R.CountyPose;
        return {FrameId,Site.RoadId,Site.D,Site.Offset,Site.Direction,R.GetSignedSpeedKmh()/3.6};
    }

    void Sample(const UAssistedRide& R,int32 FrameId)
    {
        // The patches and loads were evaluated at the entering pose. The
        // owner here already has the next pose, as in Fire Tower motion.
        const auto& W=R.Wheels();
        const auto& C=R.Manual.Contact;
        const auto Rotation=R.GetOwner()->GetActorRotation();
        Samples.Add(FSample{Location(R,FrameId),R.GetOwner()->GetActorLocation()*.01-FVector(0,0,.96),
            Rotation.Yaw,Rotation.Pitch,R.FrontPatch.Z,R.RearPatch.Z,W.Front.LoadN,W.Rear.LoadN,
            W.Front.bContact,W.Rear.bContact,C.Front,C.Rear,FMath::RadiansToDegrees(FMath::Asin(C.SlopeSin)),
            W.HeaveM,FMath::RadiansToDegrees(W.PitchRad),int32(R.FrontPatch.Kind),int32(R.RearPatch.Kind)});
    }

    void View(AMotorcyclePawn& Bike,int32 FrameId,float Dt,int32 Dropped)
    {
        Views.Add(FView{Location(Bike.TestRide(),FrameId),Samples.Num(),Dt,
            Bike.Bike->GetComponentLocation().Z*.01,Bike.Bike->GetComponentRotation().Pitch,
            Bike.Helmet->GetComponentLocation().Z*.01,Bike.Helmet->GetComponentRotation().Pitch,Dropped});
    }

    bool Save(int32 RouteId) const
    {
        auto Write=[RouteId](const TCHAR* Stem,const FString& Content)
        {
            const auto Path=FPaths::ProjectSavedDir()/FString::Printf(TEXT("%s_%d.csv"),Stem,RouteId);
            return FFileHelper::SaveStringToFile(Content,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        };
        FString Rows;
        Rows.Reserve(256*Samples.Num());
        Rows=TEXT("step,frame,road,station,offset,dir,mps,x,y,z,yaw,actorPitch,frontZ,rearZ,frontN,rearN,frontContact,rearContact,frontReach,rearReach,chord,heave,pitch,frontKind,rearKind\n");
        int32 Index=0;
        for (const auto& S:Samples)
        {
            const auto& A=S.At;
            Rows.Appendf(TEXT("%d,%d,%d,%.7f,%.7f,%d,%.6f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.5f,%.5f,%d,%d,%d,%d,%.8f,%.9f,%.8f,%d,%d\n"),
                ++Index,A.Frame,A.Road,A.Station,A.Offset,A.Direction,A.Speed,S.Ground.X,S.Ground.Y,S.Ground.Z,
                S.Yaw,S.ActorPitch,S.FrontZ,S.RearZ,S.FrontN,S.RearN,int32(S.FrontContact),int32(S.RearContact),
                int32(S.FrontReach),int32(S.RearReach),S.Chord,S.Heave,S.Pitch,S.FrontKind,S.RearKind);
        }
        if (Samples.IsEmpty() || !Write(TEXT("RideSteps"),Rows)) return false;
        if (Views.IsEmpty()) return true;
        Rows=TEXT("frame,step,dt,road,station,offset,dir,mps,chassisZ,chassisPitch,helmetZ,helmetPitch,dropped\n");
        for (const auto& V:Views)
        {
            const auto& A=V.At;
            Rows.Appendf(TEXT("%d,%d,%.9f,%d,%.7f,%.7f,%d,%.6f,%.8f,%.8f,%.8f,%.8f,%d\n"),
                A.Frame,V.Step,V.Dt,A.Road,A.Station,A.Offset,A.Direction,A.Speed,
                V.ChassisZ,V.ChassisPitch,V.HelmetZ,V.HelmetPitch,V.Dropped);
        }
        return Write(TEXT("RideFrames"),Rows);
    }
};
FMapCRideTrace RideTrace;
