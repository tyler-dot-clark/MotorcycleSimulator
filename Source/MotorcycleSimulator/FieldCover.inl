// Inside Crops25. The fitted skin owns drill space, holes and terrain height.
// Each point is a possible location. Only a bounded window has render instances.
struct FSeed
{
    FVector3f XYZ;
    uint32 Variation;
};
struct FTile
{
    TArray<FSeed> Seeds;
    int32 Asset=0,Slot=INDEX_NONE;
    FIntPoint Cell;
};
static constexpr int32 SideM=12;
static constexpr int32 PoolSize=480;
static FIntPoint Bin(double X,double Y)
{
    return FIntPoint(FMath::FloorToInt32(X/SideM),FMath::FloorToInt32(Y/SideM));
}
static uint32 Mix(uint32 H)
{
    H^=H>>16; H*=0x7feb352du; H^=H>>15; H*=0x846ca68bu; return H^(H>>16);
}
struct FWindow
{
    TArray<FTile> Tiles;
    TMultiMap<FIntPoint,int32> Grid;
    TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Parts;
    TMap<int32,TWeakObjectPtr<UStaticMesh>> Models;
    TArray<int32> Free,Live,Queue;
    TArray<FTransform> Poses;
    FVector Last=FVector::ZeroVector;
    bool Started=false;
    int32 Total=0,Beds=0;
    TArray<FBox2D> Plots;
    TArray<FVector2D> Bales;
    void Load(FFlintScene& S,const TMap<uint32,UStaticMesh*>& Assets)
    {
        if (!Tiles.Num()) return;
        for (const auto& It:Assets) Models.Add(It.Key,It.Value);
        for (const auto& It:Assets)
        {
            auto* Keeper=S.Impl.Part<UInstancedStaticMeshComponent>();
            Keeper->SetStaticMesh(It.Value);
            Keeper->SetVisibility(false);
            Keeper->SetCastShadow(false);
            Keeper->RegisterComponent();
        }
        for (int32 J=0;J<PoolSize;J++)
        {
            auto* Part=S.Impl.Part<UInstancedStaticMeshComponent>();
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCastShadow(false);
            Part->SetVisibleInRayTracing(false);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->RegisterComponent();
            Parts.Add(Part); Free.Add(J);
        }
        Patches.SetNum(PoolSize);
        for (auto& Tile:Tiles)
            if (Tile.Asset!=18) Tile.Seeds.Sort([](const FSeed& A,const FSeed& B){
                return ((A.Variation>>16)&255u)<((B.Variation>>16)&255u);
            });
        Poses.Reserve(900);
        Queue.Reserve(PoolSize); Live.Reserve(PoolSize);
        UE_LOG(LogTemp,Display,TEXT("FieldFit beds=%d plots=%d sites=%d cells=%d pool=%d"),
            Beds,Plots.Num(),Total,Tiles.Num(),PoolSize);
    }
    static double Distance(const FTile& T,const FVector& P)
    {
        const double DX=(T.Cell.X+.5)*SideM-P.X,DY=(T.Cell.Y+.5)*SideM-P.Y;
        return FMath::Sqrt(DX*DX+DY*DY);
    }
    struct FPlant
    {
        FVector Scale;
        double Outer,InvWidth;
    };
    struct FPatch
    {
        TArray<FTransform> Roots;
        TArray<FPlant> Plants;
        FVector Sample=FVector::ZeroVector;
        int32 Count=0;
        bool Full=false;
    };
    TArray<FPatch> Patches;
    TArray<int32> Retire;
    static bool Heavy(int32 K) {return K>=12 && K!=16 && K!=17;}
    static double Reach(int32 K) {return K==18 ? 108.:Heavy(K) ? 70.:84.;}
    void Prepare(const FTile& T,FPatch& Patch)
    {
        const bool Hay=T.Asset==18,Graze=T.Asset>=24;
        const double Limit=Reach(T.Asset);
        Patch.Roots.Reset(T.Seeds.Num());
        Patch.Plants.Reset(T.Seeds.Num());
        Patch.Count=0; Patch.Full=false;
        for (const auto& Seed:T.Seeds)
        {
            const uint32 V=Seed.Variation;
            const double Size=.91+.18*double(V>>24)/255.;
            FVector Scale(Size);
            if (Graze)
            {
                const double Pasture=.5+.25*FMath::Sin(Seed.XYZ.X*.48+Seed.XYZ.Y*.17)+.25*FMath::Sin(Seed.XYZ.Y*.77);
                Scale*=.60+Pasture*.33;
                Scale.Z*=.37+.65*Pasture;
            }
            if (Hay) Scale.X*=1.04;
            // Continuous distribution from the old density rank. Windrows stay
            // connected instead of losing individual sections to thinning.
            const double Rank=double((V>>16)&255u)/255.;
            const double Outer=Hay ? Limit : Limit*(.51+.49*FMath::Square(1.-Rank));
            const double Width=Hay ? 56.:Outer*.47;
            Patch.Plants.Add(FPlant{Scale,Outer,1./Width});
            const double Yaw=double(V&65535u)*360./65536.;
            Patch.Roots.Emplace(FRotator(0.,Yaw,0.).Quaternion(),FVector(Seed.XYZ)*100.,Scale);
        }
    }
    void Blend(const FTile& T,const FVector& P,double D)
    {
        auto& Patch=Patches[T.Slot];
        if (Patch.Count && FVector::DistSquared2D(P,Patch.Sample)<.09) return;
        Patch.Sample=P;
        const bool Hay=T.Asset==18;
        const double Closest=D-8.49; // half diagonal of the 12 m bin
        const bool Full=D+8.49<(Hay ? 52.:Reach(T.Asset)*.51*.53);
        if (Full && Patch.Full) return;
        Patch.Full=Full;
        auto* Part=Parts[T.Slot].Get();
        if (!Part) return;
        // Stable far-to-near prefix. Only append or retire hidden instances.
        // Hysteresis on the tail keeps buffer resizes out of small corrections.
        const int32 Old=Patch.Count;
        int32 N=Old;
        while (N && Patch.Plants[N-1].Outer<Closest-5.) --N;
        while (N<Patch.Plants.Num() && Patch.Plants[N].Outer>=Closest-2.) ++N;
        N=FMath::Min(Patch.Plants.Num(),(N+31)&~31);
        if (N<Old)
        {
            Retire.Reset();
            for (int32 J=Old-1;J>=N;--J) Retire.Add(J);
            Part->RemoveInstances(Retire,true);
        }
        Patch.Count=N;
        if (!N) return;
        bool Changed=false;
        for (int32 J=0;J<N;++J)
        {
            auto& Root=Patch.Roots[J];
            const auto& Plant=Patch.Plants[J];
            const double R=Full ? 0.:FVector::Dist2D(P,Root.GetTranslation()*.01);
            const double A=FMath::Clamp((Plant.Outer-R)*Plant.InvWidth,0.,1.);
            const double W=A*A*(3.-2.*A);
            // Keep the foot anchored in the bed. Hay blends into the
            // permanent rake profile with its along-row length intact.
            const double H=FMath::Max(.001,W);
            const double L=FMath::Max(.001,FMath::Sqrt(W));
            const FVector Scale=Plant.Scale*FVector(Hay ? 1.:L,L,H);
            if (!Scale.Equals(Root.GetScale3D(),.0001))
            {
                Root.SetScale3D(Scale);
                Changed=true;
            }
        }
        if (Changed && Old)
        {
            Part->BatchUpdateInstancesTransforms(0,TArrayView<const FTransform>(Patch.Roots.GetData(),FMath::Min(N,Old)),false,false,true);
            Part->MarkRenderInstancesDirty();
        }
        if (N>Old)
        {
            Poses.Reset();
            Poses.Append(Patch.Roots.GetData()+Old,N-Old);
            Part->AddInstances(Poses,false,false,false);
        }
    }
    void Tick(const FVector& P)
    {
        if (Parts.IsEmpty()) return;
        const double D2=FVector::DistSquared2D(P,Last);
        const bool Jump=!Started || D2>45.*45.;
        if (Jump || D2>1.)
        {
            Last=P; Started=true; Queue.Reset();
            for (int32 J=Live.Num()-1;J>=0;--J)
            {
                auto& T=Tiles[Live[J]];
                if (Distance(T,P)<Reach(T.Asset)+18.) continue;
                auto* Part=Parts[T.Slot].Get();
                if (!Part) return;
                Part->ClearInstances();
                Free.Add(T.Slot); T.Slot=INDEX_NONE;
                Live.RemoveAtSwap(J,1,EAllowShrinking::No);
            }
            const auto Home=Bin(P.X,P.Y);
            for(int32 Y=-11;Y<=11;++Y) for(int32 X=-11;X<=11;++X)
                for(auto It=Grid.CreateConstKeyIterator(Home+FIntPoint(X,Y));It;++It)
                {
                    const int32 I=It.Value(); const auto& T=Tiles[I];
                    if (T.Slot==INDEX_NONE && Distance(T,P)<Reach(T.Asset)+14.) Queue.Add(I);
                }
            Queue.Sort([&](int32 A,int32 B){
                return Distance(Tiles[A],P)-Reach(Tiles[A].Asset)>Distance(Tiles[B],P)-Reach(Tiles[B].Asset);
            });
        }
        int32 Writes=0;
        while (!Queue.IsEmpty())
        {
            const int32 Index=Queue.Last();
            auto& T=Tiles[Index];
            if (!Jump && Writes>=6 && Distance(T,P)>Reach(T.Asset)+10.) break;
            if (!ensure(!Free.IsEmpty())) break;
            Queue.Pop(EAllowShrinking::No);
            T.Slot=Free.Pop(EAllowShrinking::No); Live.Add(Index);
            auto* Part=Parts[T.Slot].Get();
            auto* Mesh=Models.FindChecked(T.Asset).Get();
            if (!Part || !Mesh) return;
            if (Part->GetStaticMesh()!=Mesh) Part->SetStaticMesh(Mesh);
            Prepare(T,Patches[T.Slot]); ++Writes;
        }
        for (const auto I:Live) Blend(Tiles[I],P,Distance(Tiles[I],P));
        if (Jump && FParse::Param(FCommandLine::Get(),TEXT("CountyTest")))
            UE_LOG(LogTemp,Display,TEXT("FieldFit window x=%.1f y=%.1f tiles=%d"),P.X,P.Y,Live.Num());
    }
};
static FWindow Cover;

static bool Sow(FProcMeshSection& Section,const FBatch& Batch,uint32 Id)
{
    auto& V=Section.ProcVertexBuffer;
    auto& Ids=Section.ProcIndexBuffer;
    const int32 K=int32(Batch.Asset);
    const bool Hay=K==18,Graze=K>=24,Melon=K>=21 && K<=23;
    const FVector Offset(Batch.X,Batch.Y,0.);
    FBox2D Limits(ForceInit),UV(ForceInit);
    double Area=0.;
    for (const auto& Vertex:V)
    {
        Limits+=FVector2D(Vertex.Position*.01+Offset);
        UV+=Vertex.UV0;
    }
    const int32 End=Ids.Num();
    for (int32 J=0;J<End;J+=3)
    {
        const auto& A=V[Ids[J]].Position;
        Area+=FMath::Abs(FVector::CrossProduct(V[Ids[J+1]].Position-A,V[Ids[J+2]].Position-A).Z)*.00005;
    }
    // Hand-planted gardens keep their exact transforms, including the separate B1 garden.
    if (Area<64.) {Cover.Plots.Add(Limits.ExpandBy(.05));return true;}
    // Texture coordinates are the signed bed's drill frame. Rasterize only the fitted
    // triangles. Holes, driveways and field splits never become bounding-box plants.
    const int32 Rows=Hay ? 1:Melon || K==3 ? 2:K==16 ? 5:K==17 ? 4:3;
    const double Step=Hay ? 1.36:Melon ? 1.80:Graze ? .84:K==3 || K==17 ? .69:.465;
    const FVector2D Rate(4.5/Step,Rows);
    const int32 LoX=FMath::FloorToInt32(UV.Min.X*Rate.X)-1,LoY=FMath::FloorToInt32(UV.Min.Y*Rate.Y)-1;
    const int32 W=FMath::CeilToInt32(UV.Max.X*Rate.X)+1-LoX,H=FMath::CeilToInt32(UV.Max.Y*Rate.Y)+1-LoY;
    if (W<3 || H<3 || int64(W)*H>12000000) return false;
    TArray<FVector3f> Roots;
    Roots.SetNumZeroed(W*H);
    TArray<FVector2D> Guards;
    for (const auto& P:Cover.Bales) if (Limits.ExpandBy(2.).IsInside(P)) Guards.Add(P);
    FVector2D Axis(1.,0.);
    double Best=0.;
    // Count geometric edges, as receiver vertices can be split at every triangle.
    auto Key=[](const FProcMeshVertex& P)
    {
        return FIntPoint(FMath::RoundToInt32(P.Position.X*10.),FMath::RoundToInt32(P.Position.Y*10.));
    };
    TMap<FIntPoint,int32> Nodes;
    TSet<FIntPoint> Edges;
    for (int32 J=0;J<End;J+=3)
    {
        const auto& A=V[Ids[J]];
        const auto& B=V[Ids[J+1]];
        const auto& C=V[Ids[J+2]];
        int32 N[3];
        for(int32 L=0;L<3;++L)
        {
            const FIntPoint Point=Key(V[Ids[J+L]]);
            const int32 Index=Nodes.Num();
            N[L]=Nodes.FindOrAdd(Point,Index);
        }
        for(int32 L=0;L<3;++L)
        {
            const int32 I=N[L],M=N[(L+1)%3];
            const FIntPoint E(FMath::Min(I,M),FMath::Max(I,M));
            if (!Edges.Remove(E)) Edges.Add(E);
        }
        const FVector2D P=A.UV0*Rate,Q=B.UV0*Rate,R=C.UV0*Rate;
        const FVector2D E1=Q-P,E2=R-P;
        const double Det=E1^E2;
        if (FMath::Abs(Det)<1.e-10) continue;
        if (FMath::Abs(Det)>Best)
        {
            Best=FMath::Abs(Det);
            Axis=FVector2D(((B.Position-A.Position)*E2.Y-(C.Position-A.Position)*E1.Y)/Det).GetSafeNormal();
        }
        const int32 X0=FMath::FloorToInt32(FMath::Min3(P.X,Q.X,R.X)),X1=FMath::FloorToInt32(FMath::Max3(P.X,Q.X,R.X));
        const int32 Y0=FMath::FloorToInt32(FMath::Min3(P.Y,Q.Y,R.Y)),Y1=FMath::FloorToInt32(FMath::Max3(P.Y,Q.Y,R.Y));
        for(int32 Y=Y0;Y<=Y1;++Y) for(int32 X=X0;X<=X1;++X)
        {
            const uint32 Bits=Mix(uint32(X)*73856093u^uint32(Y)*19349663u^uint32(K));
            const double Jitter=Graze ? .79:Hay ? .046:.14;
            const FVector2D Delta=FVector2D(X+.5+Jitter*((Bits&255u)/255.-.5),
                Y+.5+Jitter*(((Bits>>8)&255u)/255.-.5))-P;
            const double U=(Delta^E2)/Det,T=(E1^Delta)/Det;
            if (U<0. || T<0. || U+T>1.) continue;
            const FVector World=(A.Position+(B.Position-A.Position)*U+(C.Position-A.Position)*T)*.01+Offset;
            const int32 Addr=(Y-LoY)*W+X-LoX;
            if (!Roots.IsValidIndex(Addr)) return false;
            Roots[Addr]=FVector3f(World);
        }
    }
    TBitArray<> Outer(false,Nodes.Num());
    for(const auto& E:Edges) {Outer[E.X]=true;Outer[E.Y]=true;}
    // Blend back to the matching residue map at cut edges, keep plants consistent
    // with that local variation instead of shading the old road-ranked clusters.
    for(auto& Vertex:V)
    {
        const bool Lip=Outer[Nodes.FindChecked(Key(Vertex))];
        const double X=Vertex.Position.X*.01+Offset.X,Y=Vertex.Position.Y*.01+Offset.Y;
        const double Wave=FMath::Sin(X*.36+Y*.11)*FMath::Cos(Y*.23-X*.15);
        Vertex.Color.R=uint8(Lip ? 86.+35.*Wave:Graze ? 214.+34.*Wave:Hay ? 236.:184.);
        const double Tone=(Lip ? .84:1.)*(Graze ? .91+.12*Wave:Hay ? .92+.045*Wave:1.);
        Vertex.Color.G=uint8(FMath::Clamp(Vertex.Color.G*Tone,0.,255.));
    }
    const double Heading=FMath::RadiansToDegrees(FMath::Atan2(Axis.Y,Axis.X));
    const int32 Initial=Cover.Total;
    TMap<FIntPoint,int32> Local;
    int32 Links=0;
    const FVector Right(-Axis.Y,Axis.X,0.);
    for(int32 Y=1;Y<H-1;++Y)
    {
        int32 Previous=INDEX_NONE;
        for(int32 X=1;X<W-1;++X)
        {
            const int32 I=Y*W+X;
            auto Point=Roots[I];
            if (Point.Z==0.f || Roots[I-1].Z==0.f || Roots[I+1].Z==0.f) continue;
            if (!Hay && !Melon && (Roots[I-W].Z==0.f || Roots[I+W].Z==0.f)) continue;
            const uint32 Hash=Mix(uint32(X+LoX)*971329u^uint32(Y+LoY)*44017u^uint32(K*29));
            const double Patch=FMath::Sin(Point.X*.48+Point.Y*.17)+FMath::Sin(Point.Y*.77);
            if (Graze && (Hash&255u)<64.-24.*Patch) continue;
            bool Blocked=false;
            for(const auto& Guard:Guards) if ((Guard-FVector2D(Point.X,Point.Y)).SizeSquared()<3.61) {Blocked=true;break;}
            if (Blocked) continue;
            const auto Cell=Bin(Point.X,Point.Y);
            int32* Found=Local.Find(Cell);
            if (!Found)
            {
                const int32 Index=Cover.Tiles.AddDefaulted();
                auto& Tile=Cover.Tiles[Index]; Tile.Cell=Cell; Tile.Asset=K;
                Cover.Grid.Add(Cell,Index); Found=&Local.Add(Cell,Index);
            }
            uint32 Rotation=Hash;
            if (Hay)
            {
                const double Yaw=Heading+360.+((Hash&255u)/255.-.5)*7.;
                Rotation=(Hash&0xffff0000u)|(uint32(Yaw*(65536./360.))&65535u);
                // A low continuous rake profile stays on the bed beyond the mesh window.
                // Each segment follows the two terrain samples along the same drill.
                if (Previous==I-1)
                {
                    const uint32 Start=V.Num();
                    for (int32 M=I-1;M<=I;++M)
                    {
                        const double U=(M-Y*W+LoX+.5)/Rate.X;
                        for (int32 L=-1;L<=1;++L)
                        {
                            auto& D=V.AddDefaulted_GetRef();
                            D.Position=(FVector(Roots[M])-Offset+Right*(L*.49)+FVector(0.,0.,L==0 ? .143:-.048))*100.;
                            D.UV0=FVector2D(U,Y+LoY+.5+L*.073);
                            D.Normal=(FVector::UpVector+Right*(L*.28)).GetSafeNormal();
                            D.Tangent=FProcMeshTangent(FVector(Axis.X,Axis.Y,0.),false);
                            D.Color=FColor(246,L==0 ? 196:161,255,255);
                            Section.SectionLocalBox+=D.Position;
                        }
                    }
                    for (uint32 M=0;M<2;++M)
                    {
                        const uint32 A=Start+M;
                        Ids.Append({A,A+1,A+3,A+3,A+1,A+4});
                    }
                    ++Links;
                }
                Previous=I;
            }
            Point.Z-=Hay ? .043f:.026f;
            Cover.Tiles[*Found].Seeds.Add({Point,Rotation});
            ++Cover.Total;
        }
    }
    ++Cover.Beds;
    UE_LOG(LogTemp,Display,TEXT("FieldFit group=%u model=%d area=%.2f sites=%d tiles=%d links=%d"),Id,K,Area,Cover.Total-Initial,Local.Num(),Links);
    return Cover.Total>Initial;
}
