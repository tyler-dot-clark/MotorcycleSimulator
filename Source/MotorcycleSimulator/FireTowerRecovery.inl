// Included in namespace FireTower. Only registered lanes have spawn authority.
// During replacement no detail is published until both Chaos and CPU are live.
static bool Supported(const FTransform& Pose,int32 EdgeId,int32 DirectionSign)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    const auto P=Pose.GetLocation()*.01-FVector(0.,0.,.96);
    const auto F=Pose.GetRotation().GetForwardVector();
    const uint8 Id=EdgeId==Joint.EdgeId ? FireTowerData::WO:FireTowerData::QT;
    for (double Along:{0.,-.5,.5})
    {
        const auto Site=P+F*(Along*WheelDynamics::WheelbaseM);
        FireTowerData::Hit H;
        const int32 Owner=int32(FireTowerData::Owner(Site.X,Site.Y));
        if (CellGeneration(Owner)<=0 || !Data().Query(Site.X,Site.Y,H) ||
            !FireTowerData::Eligible(H) || H.Road!=Id || FMath::Abs(Site.Z-H.Z)>.25) return false;
        const auto K=(Id==FireTowerData::WO ? Spur():Data()).At(H.S);
        if ((K.TX*F.X+K.TY*F.Y)*DirectionSign<.95) return false;
    }
    return true;
#else
    return false;
#endif
}

bool SpawnOn(int32 EdgeId,double Station,int32 TravelDirection,FTransform& Out)
{
    if (Saddle::IsNetwork())
    {
        const auto* R=Saddle::Roads().FindByPredicate([EdgeId](const auto& Road){return Road.Edge==EdgeId;});
        FTransform Pose;
        if (!R || !(Station>=0. && Station<=R->Length) ||
            !Spawn(R->Begin+Station,TravelDirection,Pose) ||
            !MapCContact::Supported(Data(),Pose,R->Road,TravelDirection)) return false;
        Out=Pose;
        return true;
    }
    if (!M5()) return EdgeId==Edge() && Spawn(Station,TravelDirection,Out);
    if (!Ready() || !FMath::IsFinite(Station) || (TravelDirection!=1 && TravelDirection!=-1)) return false;
    const bool Branch=EdgeId==Joint.EdgeId;
    if (!Branch && EdgeId!=RideEdge) return false;
    const auto& Axis=Branch ? Spur():Data();
    const double Length=Axis.Samples.back().S;
    if (Branch && (Station<Joint.Apron || Station>Length-3.*Joint.Radius)) return false;
    const double D=FMath::Clamp(Station,2.,Length-2.);
    const auto K=Axis.At(D);
    const FVector F(K.TX*TravelDirection,K.TY*TravelDirection,0.);
    const double Lateral=Branch ? Joint.Width*.25:1.75;
    FVector P=FVector(K.X,K.Y,K.Z)+FVector(-F.Y,F.X,0.)*Lateral;
    const auto Site=Probe(P,F,{});
    if (!Site.bValid || !Site.Road.bValid || Site.Road.Edge!=EdgeId ||
        Site.Road.Direction!=TravelDirection || FMath::Abs(Site.Road.D-D)>.5) return false;
    P.Z=Site.Z+.96;
    FTransform Pose(FVector(F.X,F.Y,Site.Road.Grade).Rotation(),P*100.);
    if (!RideSupport::AlignSpawn(Pose) || !Supported(Pose,EdgeId,TravelDirection)) return false;
    Out=Pose;
    return true;
}

bool RecoveryTarget(const FCountyPosition& Here,FTransform& Out)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Saddle::IsNetwork())
    {
        const auto* R=Saddle::ByRoad(Here.RoadId);
        // Recovery targets are dry, supported lane anchors. A stale or
        // submerged anchor with road metadata must not project onto a deck.
        if (R) for (const auto& Span:ExpansionBridge::Spans())
        {
            if (Span.Road!=R->Road || Here.D<Span.Start-2. || Here.D>Span.Stop+2.) continue;
            const auto K=Data().At(R->Begin+Here.D);
            if (!(FMath::Abs(Here.Z-K.Z)<.15)) return false;
        }
        return R && Here.bValid && Here.Node==INDEX_NONE && Here.Edge==R->Edge &&
            Here.SurfaceRole==FireTowerData::Lane && Here.Recovery && Here.SurfaceGeneration>0 &&
            Here.SurfaceGeneration==Saddle::Generation(Here.SurfaceOwner) &&
            SpawnOn(Here.Edge,Here.D,Here.Direction,Out);
    }
    if (!M5() || !Here.bValid || Here.SurfaceGeneration<=0 ||
        Here.SurfaceGeneration!=CellGeneration(Here.SurfaceOwner)) return false;
    // The turning apron is never a destination. Its only referral is back
    // down the same road, before the full-width flare, facing the exit.
    if (Here.Edge==Joint.EdgeId && Here.RoadId==FireTowerData::WO &&
        (Here.SurfaceRole==FireTowerData::Cap || Here.SurfaceRole==FireTowerData::Lane) &&
        Here.D>=Spur().Samples.back().S-3.*Joint.Radius)
        return SpawnOn(Joint.EdgeId,Spur().Samples.back().S-3.*Joint.Radius-3.,-1,Out);
    FireTowerData::Hit H;
    H.Road=Here.RoadId; H.Role=Here.SurfaceRole; H.Recovery=Here.Recovery; H.Kind=Here.MaterialId;
    return FireTowerData::Eligible(H) && Here.Edge==(H.Road==FireTowerData::WO ? Joint.EdgeId:RideEdge) &&
        SpawnOn(Here.Edge,Here.D,Here.Direction,Out);
#else
    return false;
#endif
}
