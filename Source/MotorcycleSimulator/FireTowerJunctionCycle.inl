#include "FireTowerM6TestWitness.inl"

// M5 and M6. Parked at The Fork, force the northern half of the branch
// out of memory and exercise the actual respawn gate during reconstruction.
int32 FireTower::M5Cycle()
{
    if (!M5() || !TowerStream::Session) return -1;
    auto& M=*TowerStream::Session;
    const auto Home=Start().GetLocation()*.01;
    const double S=Spur().Samples.back().S-24.;
    constexpr int32 Id=0;
    const auto K=Spur().At(S);
    const FVector F(-K.TX,-K.TY,0.);
    const auto Site=FVector(K.X,K.Y,K.Z);
    auto Cooked=[&]()
    {
        FHitResult Hit;
        const FVector Up(0.,0.,40.);
        return M.Scene.Owner.GetWorld()->LineTraceSingleByChannel(Hit,Site*100.+Up,Site*100.-Up,
            ECC_Visibility,FCollisionQueryParams(SCENE_QUERY_STAT(M5Deck),true));
    };
    static FCountyPosition Prior;
    static FVector Target;
    static int32 Wait=0;
    FTransform Pose;
    if (++Wait>3000 || FireTowerData::Owner(K.X,K.Y)!=Id) return -1;
    if (M.Cycle==0)
    {
        Prior=Locate(Site,F,{},true);
        if (!Cooked() || !RecoveryTarget(Prior,Pose) ||
            !TowerStream::M6Witness(M,TEXT("initial"))) return -1;
        Target=Pose.GetLocation()*.01;
        ++M.Cycle;
    }
    if (M.Cycle==1)
    {
        const int32 Result=StageCell(Id,false,Home,12.);
        if (Result!=1) return Result;
        FireTowerData::Hit H;
        FireTowerData::Mesh Broken;
        if (Data().Query(Site.X,Site.Y,H) || Cooked() || RecoveryTarget(Prior,Pose) ||
            ReadCell(CellDirectory()/TEXT("Absent"),Id,Broken)) return -1;
        UE_LOG(LogTemp,Display,TEXT("M5Cycle NW absent no contact/collision, missing copy rejected, target retained"));
        ++M.Cycle;
    }
    if (!AdvanceStream(Home,FVector::ZeroVector,12.,&Target))
        return !ActiveCell(Id) && RecoveryTarget(Prior,Pose) ? -1:0;
    const auto Current=Locate(Site,F,{},true);
    if (!Cooked() || RecoveryTarget(Prior,Pose) || !RecoveryTarget(Current,Pose) ||
        !(Pose.GetLocation()*.01).Equals(Target,.001) || Current.SurfaceGeneration<=Prior.SurfaceGeneration ||
        !SceneCheck(Id,true) || !TowerStream::M6Witness(M,TEXT("restored"))) return -1;
    UE_LOG(LogTemp,Display,TEXT("M5Cycle NW file-backed %d -> %d stale pose rejected, WO-01 target and support restored"),
        Prior.SurfaceGeneration,Current.SurfaceGeneration);
    return 1;
}
