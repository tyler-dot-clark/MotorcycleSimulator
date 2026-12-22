// Parked diagnostics only. Inspect the registered display section rather
// than inferring a render hit from the CPU surface or hidden Chaos proxy.
namespace TowerStream
{
static int32 M6DisplayHeight(const FLand& Land,FVector P,double& ErrorMm)
{
    int32 Count=0;
    ErrorMm=0.;
    P*=100.;
    for (auto* Part:Land.Detail)
    {
        if (!Part->IsRegistered() || !Part->IsMeshSectionVisible(0)) continue;
        const auto* Section=Part->GetProcMeshSection(0);
        const auto& Index=Section->ProcIndexBuffer;
        const auto& Vertex=Section->ProcVertexBuffer;
        for (int32 I=0;I<Index.Num();I+=3)
        {
            const auto A=Vertex[Index[I]].Position;
            const FVector U=Vertex[Index[I+1]].Position-A,V=Vertex[Index[I+2]].Position-A;
            const double Det=U.X*V.Y-U.Y*V.X;
            if (FMath::Abs(Det)<1.e-12) continue;
            const double S=((P.X-A.X)*V.Y-(P.Y-A.Y)*V.X)/Det;
            if (S<0. || S>1.) continue;
            const double T=((P.Y-A.Y)*U.X-(P.X-A.X)*U.Y)/Det;
            if (T<0. || S+T>1.) continue;
            ++Count;
            ErrorMm=FMath::Max(ErrorMm,10.*FMath::Abs(A.Z+S*U.Z+T*V.Z-P.Z));
        }
    }
    return Count;
}

static bool M6Witness(FSession& M,const TCHAR* Stage)
{
    // Matched survey landmarks are fixture controls only. The loaded
    // alignment and stationing must independently match the saved sketch.
    constexpr double CountyOrigin=2780.6248500271722;
    constexpr double OldX=3206.57591-CountyOrigin, MovedX=3198.59274-CountyOrigin;
    const auto Target=FireTower::M6() ? FireTower::ExpectedCrossing() :
        FVector(OldX,FireTowerData::CutY,513.22908);
    const auto Axis=FireTower::Spur().At(Target.Z);
    if (FMath::Abs(Axis.X-Target.X)>.001 || FMath::Abs(Axis.Y-Target.Y)>.001) return false;
    for (double Shift:{-.047,.047})
    {
        const double Y=FireTowerData::CutY+Shift;
        const int32 Id=Shift<0. ? 0:2;
        const int32 Gen=FireTower::CellGeneration(Id);
        if (Gen<=0) return false;
        auto& World=*M.Scene.Owner.GetWorld();
        auto Probe=[&](double X,const TCHAR* Site,int32 Expected)
        {
            FireTowerData::Hit H;
            if (!M.Root.Query(X,Y,H)) return false;
            const bool Lane=FireTowerData::Eligible(H);
            const FVector P(X,Y,H.Z);
            const auto Hit=FireTower::Probe(P,FVector(Axis.TX,Axis.TY,0.),{});
            const FVector Up(0.,0.,36.);
            FCollisionQueryParams Params(SCENE_QUERY_STAT(M6Witness),true);
            FHitResult Deck;
            const bool Found=World.LineTraceSingleByChannel(Deck,P*100.+Up,P*100.-Up,ECC_Visibility,Params);
            const bool NeedPanel=H.Road==FireTowerData::WO;
            const double Mm=Found ? 10.*FMath::Abs(Deck.ImpactPoint.Z-P.Z*100.):0.;
            bool Duplicate=false;
            if (Found && Deck.GetComponent())
            {
                Params.AddIgnoredComponent(Deck.GetComponent());
                Duplicate=World.LineTraceTestByChannel(P*100.+Up,P*100.-Up,ECC_Visibility,Params);
            }
            double DisplayMm=0.;
            const int32 DisplayCount=M6DisplayHeight(M.Cells[Id].Land,P,DisplayMm);
            UE_LOG(LogTemp,Display,TEXT("M6Witness stage=%s site=%s tile=%d gen=%d east=%.6f north=%.4f z=%.6f road=%d role=%d kind=%u recovery=%d lane=%d grip=%.2f panel=%d duplicate=%d cookedMm=%.6f display=%d displayMm=%.6f"),
                Stage,Site,Id,Gen,X+CountyOrigin,-Shift,H.Z,int32(H.Road),int32(H.Role),H.Kind,int32(H.Recovery),
                int32(Lane),Hit.Grip,int32(Found),int32(Duplicate),Mm,DisplayCount,DisplayMm);
            if (!Hit.bValid || FMath::Abs(Hit.Z-P.Z)>.00001 || Found!=NeedPanel ||
                Duplicate || Mm>1. || DisplayCount!=1 || DisplayMm>1.) return false;
            if (Found && (!Deck.GetComponent() || !Deck.GetComponent()->ComponentHasTag(
                FName(Id==0 ? TEXT("QT_NW"):TEXT("QT_SW"))))) return false;
            if (Expected==1)
                return Lane && Hit.Grip==.66 && Hit.Road.bValid && Hit.Road.SurfaceOwner==Id &&
                    Hit.Road.SurfaceGeneration==Gen && Hit.Road.Edge==FireTower::SpurEdge();
            if (Expected==0)
                return H.Role!=FireTowerData::Lane && !Lane && !H.Recovery && !Hit.Road.Recovery;
            return true;
        };
        auto ExpectedAt=[&](double X)
        {
            const double Distance=FMath::Abs(X-Target.X);
            return Distance<.5 ? 1 : Distance>3.5 ? 0:-1;
        };
        if (!Probe(OldX,TEXT("original"),ExpectedAt(OldX)) ||
            !Probe(MovedX,TEXT("visible8"),ExpectedAt(MovedX)) ||
            !Probe(Target.X,TEXT("sketch"),1)) return false;
        // Cross-section where the centre moved by less than the lane
        // width. Locate the actual two lane and two gravel transitions.
        for (double Side:{-1.,1.})
        for (bool Surface:{false,true})
        {
            double Low=0.,High=5.;
            for (int32 I=0;I<20;++I)
            {
                const double D=(Low+High)*.5;
                FireTowerData::Hit H;
                if (!M.Root.Query(Target.X+Side*D,Y,H)) return false;
                const bool Within=Surface ? H.Kind==2 : FireTowerData::Eligible(H);
                if (Within) Low=D;
                else High=D;
            }
            const double X=Target.X+Side*Low;
            UE_LOG(LogTemp,Display,TEXT("M6Edge stage=%s tile=%d side=%.0f region=%s east=%.6f"),
                Stage,Id,Side,Surface ? TEXT("gravel"):TEXT("lane"),X+CountyOrigin);
            if (Low<2.5 || High>=5. || !Probe(X-.025*Side,Surface ? TEXT("shoulder"):TEXT("lane"),
                    Surface ? 0:1) || !Probe(X+.025*Side,Surface ? TEXT("ditch"):TEXT("margin"),0)) return false;
        }
    }
    return true;
}
}
