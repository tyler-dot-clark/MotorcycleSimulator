// Included by SaddleScene, once the compatible Roads 01 layers have been validated.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "LivingHomes.inl"
#include "LivingOutbuildings.inl"
#include "LivingRows.inl"
#include "Crops25.inl"
#include "MillMargin.inl"
#include "MillWear.inl"
#include "Ranch01.inl"
#include "HalfMoon.inl"
#include "GapArt.inl"
#include "GapWoods.inl"
#include "ValleyArt.inl"
#include "TerraceArt.inl"
#endif

namespace LivingCountyArt
{
    static void Tint(FVector A,FLinearColor& Color,double Variation)
    {
        const uint8 Kind=Saddle::LivingUse(A.X,A.Y);
        if (!Kind || (ValleyLand::Enabled() && Kind<=6)) return;
        const FLinearColor Tints[]={{0,0,0},{.084f,.158f,.032f},{.072f,.142f,.031f},{.30f,.182f,.074f},
            {.264f,.228f,.075f},{.14f,.202f,.056f},{.21f,.125f,.062f},{.165f,.193f,.066f},{.195f,.158f,.089f}};
        Color=FMath::Lerp(Color,Tints[Kind]*float(.78+.39*Variation),.72f);
    }

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static void Service(const MapCPlaces::FSite& B,double Span)
    {
        using namespace MapCPlaces;
        const FVector Tap=B.At(-Span,0.,0.);
        FireTowerData::Hit Ground;
        if (!FireTower::Data().Query(Tap.X,Tap.Y,Ground)) return;
        const FVector End(Tap.X,Tap.Y,Ground.Z+4.85);
        const FLinearColor Wire(.038f,.035f,.031f),FirPole(.181f,.118f,.071f);
        TGuardValue<ECountyLayer> Finish(B.S.Layer,ECountyLayer::Wood);
        B.S.Cylinder(B.At(0.,0.,4.48),.145,9.48,FirPole,true);
        B.Box(0.,0.,8.94,{.17,1.18,.15},FirPole);
        B.S.Layer=ECountyLayer::Metal;
        for (double Side:{-1.,1.})
            B.S.Cylinder(B.At(0.,Side*.46,9.11),.078,.23,Glass);
        B.S.Cylinder(B.At(-.43,0.,7.45),.303,.96,Zinc);
        for (double Z:{7.02,7.88})
        {
            B.S.Cylinder(B.At(-.43,0.,Z),.336,.062,Slate);
            B.Box(-.2,0.,Z,{.41,.146,.09},Slate);
        }
        B.S.Rod(B.At(-.43,0.,7.97),B.At(0.,.46,9.19),.026,Wire);
        B.S.Rod(End-FVector(0,0,3.67),End,.045,Zinc);
        B.S.Box(End-FVector(0,0,3.32),{.27,.23,.49},Slate,B.T.Rotation().Yaw);
        const FVector Start=B.At(0.,0.,8.3);
        FVector A=Start;
        for (int32 I=1;I<=8;++I)
        {
            const double U=I/8.;
            const FVector Next=FMath::Lerp(Start,End,U)-FVector(0,0,.069*Span*U*(1.-U));
            B.S.Rod(A,Next,.019,Wire);
            A=Next;
        }
    }

    #include "LivingPower.inl"

    static void Gate(const MapCPlaces::FSite& B,uint32 Seed)
    {
        using namespace MapCPlaces;
        for (const double Side:{-1.,1.})
        {
            FVector Prior;
            for (int32 I=0;I<((Seed&2u) ? 5:3);++I)
            {
                FVector At=B.At(.35*I,Side*(3.85+I*2.45),0.);
                FireTowerData::Hit G;
                if (!FireTower::Data().Query(At.X,At.Y,G) || G.Kind || Saddle::OnPrivateDrive(At.X,At.Y)) break;
                At.Z=G.Z;
                const auto Wood=ECountyLayer::Wood;
                TGuardValue<ECountyLayer> Layer(B.S.Layer,Wood);
                const double W=I ? .115:.19;
                B.S.Box(At+FVector(0,0,.59),{W,W,1.44},Pine,B.T.Rotation().Yaw,true,Wood);
                if (I)
                {
                    for (double H:{.37,.73,1.07})
                        B.S.Beam(At+FVector(0,0,H),Prior+FVector(0,0,H),.06,.118,
                            (Seed&4u) ? FLinearColor(.33f,.268f,.186f):Pine,true,Wood);
                }
                else B.S.Box(At+FVector(0,0,1.29),{.202,.202,.054},Zinc,B.T.Rotation().Yaw);
                Prior=At;
            }
        }
    }
#endif

    // Private entrances share the county aggregate finish. Only the exposed
    // perimeter feathers into grass. At the public tie keep a compacted lip
    // across the flush shoulder or curb, leaving the actual lane untouched.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static int32 DriveFinish(FFlintScene& S,UMaterialInterface* Travel,const Ranch01::FPlan& Plan)
    {
        const auto& Gravel=Saddle::LivingGravel();
        const bool bReturns=FParse::Param(FCommandLine::Get(),TEXT("LivingCounty011"));
        TMap<FIntPoint,int32> Nodes;
        TArray<int32> Ids;
        TArray<FVector> Positions;
        TSet<uint64> Rim;
        for (const FVector& P:Gravel)
        {
            // Weld for topology only. Keep original support vertices for drawing.
            const FIntPoint Key(FMath::RoundToInt(P.X*10000.),FMath::RoundToInt(P.Y*10000.));
            if (const int32* Index=Nodes.Find(Key)) Ids.Add(*Index);
            else
            {
                const int32 IndexNew=Positions.Add(P);
                Nodes.Add(Key,IndexNew);
                Ids.Add(IndexNew);
            }
        }
        for (int32 I=0;I<Ids.Num();I+=3)
            for (int32 K=0;K<3;++K)
            {
                const int32 A=Ids[I+K],B=Ids[I+(K+1)%3];
                const uint64 Key=(uint64(FMath::Min(A,B))<<32)|uint32(FMath::Max(A,B));
                if (A!=B && !Rim.Remove(Key)) Rim.Add(Key);
            }
        // Bin exposed segments once at startup. Distinguish the road end
        // by sampling just across the shared edge, even on a curved drive.
        const bool bValley=FParse::Param(FCommandLine::Get(),TEXT("ValleyLife"));
        struct FBoundary { FVector2D A,B; bool bTie,bSealed; };
        TMap<FIntPoint,TArray<FBoundary>> Grid;
        auto Cell=[](FVector2D A){return FIntPoint(FMath::FloorToInt(A.X/3.),FMath::FloorToInt(A.Y/3.));};
        int32 Ties=0;
        auto AddBoundary=[&](FVector2D A,FVector2D B)
        {
            const FVector2D Offset=FVector2D(A.Y-B.Y,B.X-A.X).GetSafeNormal()*.04;
            auto Lane=[](FVector2D Q)
            {
                FireTowerData::Hit H{};
                return FireTower::Data().Query(Q.X,Q.Y,H) ? int32(H.Kind) : 0;
            };
            const int32 SideA=Lane((A+B)*.5+Offset),SideB=Lane((A+B)*.5-Offset);
            const bool bSealed=SideA==1 || SideB==1;
            // A gravel-to-gravel tie has neither an asphalt lip nor a turf wedge.
            const bool bTie=bSealed || (bValley && (SideA==2 || SideB==2));
            Ties+=int32(bTie);
            const auto L=Cell(A),R=Cell(B);
            for (int32 X=FMath::Min(L.X,R.X)-1;X<=FMath::Max(L.X,R.X)+1;++X)
                for (int32 Y=FMath::Min(L.Y,R.Y)-1;Y<=FMath::Max(L.Y,R.Y)+1;++Y)
                    Grid.FindOrAdd(FIntPoint(X,Y)).Add(FBoundary{A,B,bTie,bSealed});
        };
        for (uint64 Pair:Rim)
        {
            const FVector2D A(Positions[int32(Pair>>32)]),B(Positions[int32(uint32(Pair))]);
            bool bAtApron=false;
            for (const auto& Lot:Plan)
                if ((FVector2D(Lot.Value.Frame.GetTranslation())-(A+B)*.5).Size()<=30.+.5*(A-B).Size())
                {
                    bAtApron=true;
                    break;
                }
            if (!bAtApron) {AddBoundary(A,B); continue;}
            // New gravel is clipped to the baked court. At T-junctions a
            // shared seam need not have identical endpoints. Only feather
            // exposed sections, using the same footprint as wheel contact.
            const FVector2D Across=FVector2D(A.Y-B.Y,B.X-A.X).GetSafeNormal()*.01;
            const int32 N=FMath::Max(1,FMath::CeilToInt((B-A).Size()/.10));
            FVector2D Start=A;
            for (int32 J=0;J<N;++J)
            {
                const auto M=A+(B-A)*((J+.5)/N);
                if (!Saddle::OnPrivateDrive(M.X+Across.X,M.Y+Across.Y) ||
                    !Saddle::OnPrivateDrive(M.X-Across.X,M.Y-Across.Y)) continue;
                const auto End=A+(B-A)*(double(J)/N);
                if (!Start.Equals(End,1.e-6)) AddBoundary(Start,End);
                Start=A+(B-A)*(double(J+1)/N);
            }
            if (!Start.Equals(B,1.e-6)) AddBoundary(Start,B);
        }
        auto Measure=[&](const FVector& P)
        {
            const FVector2D Q(P);
            FVector D(3.,3.,3.);
            if (const auto* Nearby=Grid.Find(Cell(Q)))
                for (const auto& E:*Nearby)
                {
                    const auto V=E.B-E.A;
                    const double U=FMath::Clamp(((Q-E.A)|V)/FMath::Max(1.e-9,V.SizeSquared()),0.,1.);
                    double& Distance=E.bTie ? D.Y:D.X;
                    const double Gap=(Q-E.A-U*V).Size();
                    Distance=FMath::Min(Distance,Gap);
                    if (E.bSealed) D.Z=FMath::Min(D.Z,Gap);
                }
            return D;
        };
        TArray<FVector> Depth;
        for (const FVector& P:Positions) Depth.Add(Measure(P));
        int32 Bad=0;
        TMap<FIntPoint,FProcMeshSection> Tiles;
        for (int32 I=0;I<Gravel.Num();I+=3)
        {
            const FVector* P=&Gravel[I];
            const FVector M=(P[0]+P[1]+P[2])/3.;
            if (!Saddle::OnPrivateDrive(M.X,M.Y)) ++Bad;
            const FIntPoint Tile(FMath::FloorToInt(M.X/160.),FMath::FloorToInt(M.Y/160.));
            auto& Section=Tiles.FindOrAdd(Tile);
            const FVector Origin(Tile.X*160.,Tile.Y*160.,0.);
            const FVector Normal=FVector::CrossProduct(P[1]-P[0],P[2]-P[0]).GetSafeNormal(1.e-18,FVector::UpVector);
            auto Corner=[&](FVector Q,FVector D)
            {
                const double Wear=.54+.23*FMath::Sin(.79*Q.X+.55*Q.Y)+.23*FMath::Cos(1.64*Q.X-.85*Q.Y);
                // UV3.y gates the shared scanned turf/soil/gravel margin in
                // farm3e_art.margin. A little more wear at the turning throat.
                const double Shoulder=FMath::SmoothStep(.1,2.6,D.Y);
                const double Border=D.X-.02-Shoulder*(.21+.20*(Wear-.5));
                Section.ProcIndexBuffer.Add(Section.ProcVertexBuffer.Num());
                auto& V=Section.ProcVertexBuffer.AddDefaulted_GetRef();
                // Stay above the support everywhere. Intersecting the turf
                // here would reveal sharp facets at shallow viewing angles.
                const double Lift=.002+.005*Shoulder;
                V.Position=(Q-Origin+FVector(0.,0.,Lift))*100.;
                V.Normal=Normal;
                V.Tangent=FProcMeshTangent(FVector::VectorPlaneProject(FVector::ForwardVector,Normal).GetSafeNormal(),false);
                V.UV0=FVector2D(Q.X-3.4*FMath::RoundToDouble(Origin.X/3.4),Q.Y-3.4*FMath::RoundToDouble(Origin.Y/3.4));
                // The wheel tracks follow the sides of the drive. Fade them
                // through the flare before they can turn along the public lane.
                // Stretch the aggregate's chip blend slightly on the loose side.
                V.UV1=FVector2D(D.X,bReturns ? -(.08+.92*Shoulder):-1.);
                V.UV2=FVector2D(bReturns ? .018-.65*D.Y:-FMath::Min(4.,D.Y),0.);
                V.UV3=FVector2D(Border,(FMath::SmoothStep(.16,.85,D.X)-1.)*Shoulder);
                if (bValley)
                {
                    // The two curved outside edges already describe each flare.
                    // Follow their inward offsets with lighter wear on turn-in.
                    const double Mouth=1.-Shoulder;
                    const double Scuff=.08*FMath::Sin(1.47*Q.X-.65*Q.Y)+.19*(Wear-.54);
                    const double Lip=.77*(Border+Scuff-.14*Shoulder);
                    V.UV1=FVector2D(D.X-.24*Mouth+.42*Scuff,-1.+.39*Mouth);
                    V.UV2=FVector2D(FMath::Max(-4.,.024+.52*Scuff-1.34*D.Z),0.);
                    V.UV3=FVector2D(Lip,(1.-FMath::SmoothStep(.18,1.34,D.X))*
                        FMath::SmoothStep(.02,.77,D.Y));
                }
                V.Color=FColor::White;
                Section.SectionLocalBox+=V.Position;
            };
            // Long support faces can span both verges. Interpolate around
            // their interior instead of drawing a band of turf across gravel.
            const FVector D[]={Depth[Ids[I]],Depth[Ids[I+1]],Depth[Ids[I+2]]};
            bool Split[3]{},Any=false;
            for (int32 K=0;K<3;++K)
            {
                const int32 J=(K+1)%3;
                const double Span2=FVector::DistSquared(P[K],P[J]);
                Split[K]=(FMath::Min(D[K].X,D[J].X)<1. && Span2>3.24)
                    || (bReturns && FMath::Min(D[K].Y,D[J].Y)<2.6 && Span2>1.);
                Any|=Split[K];
            }
            if (!Any)
            {
                for (int32 K:{0,2,1}) Corner(P[K],D[K]);
                continue;
            }
            const auto Center=Measure(M);
            for (int32 K=0;K<3;++K)
            {
                const int32 J=(K+1)%3;
                Corner(M,Center);
                Corner(P[J],D[J]);
                if (Split[K])
                {
                    const FVector Mid=(P[K]+P[J])*.5;
                    const auto Half=Measure(Mid);
                    Corner(Mid,Half);
                    Corner(M,Center);
                    Corner(Mid,Half);
                }
                Corner(P[K],D[K]);
            }
        }
        for (auto& Pair:Tiles)
        {
            auto* C=S.Impl.Part<UProceduralMeshComponent>();
            C->SetRelativeLocation(FVector(Pair.Key.X*16000.,Pair.Key.Y*16000.,0.));
            C->SetCastShadow(false);
            C->SetVisibleInRayTracing(false);
            C->SetMaterial(0,Travel);
            C->SetProcMeshSection(0,Pair.Value);
            C->RegisterComponent();
        }
        UE_LOG(LogTemp,Display,TEXT("LivingCounty01 gravel=%d tiles=%d lipSegments=%d finish=%s"),
            Gravel.Num()/3,Tiles.Num(),Ties,*GetPathNameSafe(Travel));
        return Bad;
    }
#endif

    static void Build(FFlintScene& S)
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        using namespace MapCPlaces;
        const auto Plan=Ranch01::Read();
        HalfMoon::Place(S);
        GapArt::Place(S);
        GapWoods::Place(S);
        const auto Valley=ValleyArt::Build(S);
        Crops25::Build(S);
        MillMargin::Build(S);
        MillWear::Build(S);
        if (FParse::Param(FCommandLine::Get(),TEXT("TerraceMilk"))) TerraceArt::Build(S);
        ValleyLand::Crops=Crops25::Active;
        if (FParse::Param(FCommandLine::Get(),TEXT("Ranch01")))
            UE_LOG(LogTemp,Display,TEXT("Ranch01 active=%d fallback=%d"),Plan.Num(),int32(UE_ARRAY_COUNT(Ranch01::Allowed))-Plan.Num());
        for (const auto& Pair:Plan)
            Saddle::AddRanchSurface(Pair.Value.Gravel,Pair.Value.Frame,Pair.Value.Bounds);
        const auto& Gravel=Saddle::LivingGravel();
        auto* Aggregate=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/ArtLab/Materials01/M_LaneAggregate.M_LaneAggregate"));
        int32 Bad=Aggregate ? DriveFinish(S,Aggregate,Plan) : 0;
        if (!Aggregate)
        {
            TGuardValue<ECountyLayer> Road(S.Layer,ECountyLayer::Gravel);
            TGuardValue<bool> Cast(S.bCastLandscapeShadows,false);
            const FVector Lift(0,0,.009);
            for (int32 I=0;I<Gravel.Num();I+=3)
            {
                const FVector* P=&Gravel[I];
                const FVector M=(P[0]+P[1]+P[2])/3.;
                if (!Saddle::OnPrivateDrive(M.X,M.Y)) ++Bad;
                const float Wear=float(.94+.055*FMath::Sin(.58*M.X+.31*M.Y));
                S.Tri(P[0]+Lift,P[1]+Lift,P[2]+Lift,FLinearColor(.214f,.166f,.116f)*Wear);
            }
        }
        int32 Count[13]{};
        UInstancedStaticMeshComponent* Hay=nullptr;
        UStaticMesh* Straw=Crops25::Active ? nullptr : LoadObject<UStaticMesh>(nullptr,TEXT("/Game/ArtLab/Batch01/Meshes/SM_Bale.SM_Bale"));
        for (const auto& Part:Saddle::LivingParts())
        {
            FireTowerData::Hit Ground;
            if (!FireTower::Data().Query(Part.X,Part.Y,Ground)) {++Bad; continue;}
            const FVector T(-Part.DX,-Part.DY,0.);
            const FVector Side(-T.Y,T.X,0.);
            double Z=Ground.Z;
            if (Part.Kind==0)
            {
                for (double X:{-.46,.46})
                    for (double Y:{-.46,.46})
                    {
                        FireTowerData::Hit Corner;
                        FVector V=FVector(Part.X,Part.Y,Z)+T*(X*Part.D)+Side*(Y*Part.W);
                        if (FireTower::Data().Query(V.X,V.Y,Corner)) Z=FMath::Max(Z,double(Corner.Z)-.10);
                    }
            }
            const FSite B{S,FVector(Part.X,Part.Y,Z),T,Side};
            const int32 Kind=int32(Part.Kind);
            const uint32 Seed=uint32(Part.Seed);
            if (Kind==3 && Plan.Contains(Seed)) continue; // parking is integral to the new home
            if (Valley.Replaced(Seed,Kind)) continue;
            ++Count[Kind];
            if (!Kind)
            {
                if (const auto* Home=Plan.Find(Seed)) Ranch01::Place(S,*Home);
                else LivingHomes::House(B,.46*Part.D,.46*Part.W,Seed);
            }
            else if (Kind==8)
            {
                const double H=1.42+.024*(Seed%9);
                if (Crops25::Active)
                {
                    // Preserve the same solid bale, once. Its signed model is in Crops25.bin.
                    S.Obstacle(B.At(0,0,.461*H),{H,H*.90,H*.86},T.Rotation().Yaw,ECountyLayer::Wood);
                    continue;
                }
                if (!Straw || !Straw->GetMaterial(0)) {RiverBale(B,H); continue;}
                if (!Hay)
                {
                    Hay=S.Impl.Part<UInstancedStaticMeshComponent>();
                    Hay->SetStaticMesh(Straw);
                    Hay->SetCullDistances(27000,38000);
                }
                const FBox Bounds=Straw->GetBoundingBox();
                const FVector Scale=FVector(H*100.)/Bounds.GetSize();
                const FQuat Q=T.Rotation().Quaternion();
                const FVector Center=B.At(0,0,.461*H);
                Hay->AddInstance(FTransform(Q,Center*100.-Q.RotateVector(Bounds.GetCenter()*Scale),Scale));
                ++S.Impl.Instances;
                S.Obstacle(Center,{H,H*.90,H*.86},T.Rotation().Yaw,ECountyLayer::Wood);
            }
            else if (Kind==9) Gate(B,Seed);
            else if (Kind==10)
            {
                if (Saddle::LivingPower().Nodes.IsEmpty()) Service(B,Part.W);
            }
            else if (Kind!=11) LivingWorks::Build(B,Kind,Seed);
        }
        if (!Saddle::LivingPower().Nodes.IsEmpty()) BuildPower(S,Saddle::LivingPower(),Plan);
        TArray<FVector4> Groups;
        Groups.Reserve(Saddle::LivingRowsData().Num());
        for (const auto& V:Saddle::LivingRowsData()) Groups.Emplace(V.X,V.Y,0.,V.Z);
        if (!Crops25::Active) LivingRows::Build(S,Groups);
        UE_LOG(LogTemp,Display,TEXT("LivingCounty01 houses=%d barns=%d shops=%d garages=%d bins=%d tanks=%d mail=%d gardens=%d bales=%d gates=%d services=%d shelterTrees=%d bad=%d mesh=%s material=%s"),
            Count[0],Count[1],Count[2],Count[3],Count[4],Count[5],Count[6],Count[7],Count[8],Count[9],Count[10],Count[11],Bad,
            *GetPathNameSafe(Straw),*GetPathNameSafe(Hay ? Hay->GetMaterial(0):nullptr));
        if (Bad) UE_LOG(LogTemp,Error,TEXT("LivingCounty01 unresolved contact/placement"));
#endif
    }
}
