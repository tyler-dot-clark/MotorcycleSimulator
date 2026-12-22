#pragma once
#include "County.h"
#include "FlintScene.h"
#include "FireTower.h"
#include "FireTowerCuts.h"
#include "CrashBrush.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "FireTowerSpurPlanting.inl"
#endif

// Submit all planting to the existing Flint nursery. No county terrain lookups.
namespace FireTowerBridge
{
    // Continue just the outermost surveyed edge into the distant blue ridges.
    // One welded, visual-only section. No horizon vertices enter the FTM,
    // support ribbon, collision scene or foliage/ground placement queries.
    inline void BuildHorizon(FFlintScene& S, const FireTowerData::Mesh& Data)
    {
        FBox2D Bounds(ForceInit);
        for (const auto& V : Data.Vertices) Bounds+=FVector2D(V.X,V.Y);
        const FVector2D Center=Bounds.GetCenter();
        TArray<FVector> Rim;
        for (const auto& V : Data.Vertices)
            if (V.X==Bounds.Min.X || V.X==Bounds.Max.X || V.Y==Bounds.Min.Y || V.Y==Bounds.Max.Y)
                Rim.Emplace(V.X,V.Y,V.Z);
        Rim.Sort([Center](const FVector& A,const FVector& B)
        {
            return std::atan2(A.Y-Center.Y,A.X-Center.X)<std::atan2(B.Y-Center.Y,B.X-Center.X);
        });
        const int32 N=Rim.Num();
        if (N<4) return;
        FProcMeshSection Section;
        auto& Verts=Section.ProcVertexBuffer;
        constexpr int32 Rows=45;
        Verts.Reserve(N*Rows);
        for (int32 I=0; I<Rows; ++I)
        {
            const double Distance=22.*I+.88*I*I;
            for (const FVector& P : Rim)
            {
                const FVector2D Axis=(FVector2D(P)-Center).GetSafeNormal();
                const double X=P.X+Axis.X*Distance,Y=P.Y+Axis.Y*Distance;
                const double Crest=.5+.5*std::cos(.005*X+.003*Y+.75*std::sin(.007*Y));
                const double Spine=.5+.5*std::sin(.005*Y-.0015*X+.72*std::cos(.006*X));
                const double Relief=15.*std::cos(.017*X+.013*Y)+8.*std::sin(.023*Y-.012*X)
                    +3.*std::sin(.061*X+.053*Y);
                const double Z=FMath::Lerp(P.Z,12.+150.*Crest*Spine+Relief+.058*Distance,
                    FMath::SmoothStep(0.,550.,Distance));
                auto& V=Verts.AddDefaulted_GetRef();
                V.Position=FVector(X,Y,Z)*100.;
                V.UV0=FVector2D(X,Y);
                V.Normal=FVector::ZeroVector;
                const float Woods=float(FMath::SmoothStep(0.,180.,Distance));
                const float Var=FMath::PerlinNoise2D(FVector2D(X*.009,Y*.012));
                V.UV1=FVector2D(Woods*(.85+.14*Var),0.);
                V.Color=FMath::Lerp(FLinearColor(.077f,.119f,.032f),
                    FLinearColor(.033f,.060f,.042f)*(1.f+.48f*Var),Woods).ToFColor(true);
                Section.SectionLocalBox+=V.Position;
            }
        }
        auto Face=[&](uint32 A,uint32 B,uint32 C)
        {
            const FVector Normal=FVector::CrossProduct(Verts[B].Position-Verts[A].Position,
                Verts[C].Position-Verts[A].Position).GetSafeNormal();
            Verts[A].Normal+=Normal;
            Verts[B].Normal+=Normal;
            Verts[C].Normal+=Normal;
            Section.ProcIndexBuffer.Append({A,C,B});
        };
        for (int32 I=0; I<Rows-1; ++I)
        for (int32 J=0; J<N; ++J)
        {
            const int32 A=I*N+J, B=I*N+(J+1)%N;
            Face(A,A+N,B+N);
            Face(A,B+N,B);
        }
        for (auto& V : Verts)
        {
            V.Normal.Normalize();
            V.Tangent=FProcMeshTangent(FVector::VectorPlaneProject(FVector::ForwardVector,V.Normal).GetSafeNormal(),false);
        }
        S.GroundTile(FIntPoint(0,0),N,Rows,MoveTemp(Section));
    }

    inline void BuildScenery(FFlintScene& S, const FireTowerData::Mesh& Data)
    {
        if (Data.Samples.empty()) return;
        BuildHorizon(S,Data);
        const auto& End = Data.Samples.back();
        FireTowerData::Hit Hit;
        auto Planting=[&](double X,double Y)
        {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (FireTower::M5()) return OriginalPlanting(X,Y,Hit);
#endif
            return FireTower::PlantingUp(Hit);
        };
        FRandomStream Random(29213);
        // Index the metre-spaced samples once. Always consider adjacent hairpin
        // legs, including the paired, vertically offset turns near The Notch.
        TMap<FIntPoint,TArray<FVector2D>> Road;
        auto Cell = [](double X, double Y)
        {
            return FIntPoint(FMath::FloorToInt(X/20.),FMath::FloorToInt(Y/20.));
        };
        for (const auto& P : Data.Samples)
            Road.FindOrAdd(Cell(P.X,P.Y)).Emplace(P.X,P.Y);
        auto Clear = [&](double X, double Y, double Radius)
        {
            const FIntPoint Key=Cell(X,Y);
            for (int32 A=-1; A<=1; ++A)
            for (int32 B=-1; B<=1; ++B)
            {
                if (const auto* Candidates=Road.Find(Key+FIntPoint(A,B)))
                    for (const auto& P : *Candidates)
                        if (FMath::Square(P.X-X)+FMath::Square(P.Y-Y)<Radius*Radius) return false;
            }
            return true;
        };
        // Leave windows onto the valley near West Overlook and along the summit
        // approach. Let forest resume on the far slopes beyond the sightlines.
        const auto View = Data.At(1047.);
        auto Vista = [&](double X, double Y)
        {
            const double DX = X-End.X, DY = Y-End.Y;
            return DX*DX+DY*DY < 74.*74. || (DX < 0. && DX > -220. && std::abs(DY) < -DX*.42)
                || (Y>View.Y-18. && Y<View.Y+190. && X>View.X-174. && X<View.X+86.);
        };
        FBox2D Extent(ForceInit);
        for (const auto& V : Data.Vertices) Extent+=FVector2D(V.X,V.Y);
        constexpr double Spacing=9.75;
        for (int32 I=FMath::FloorToInt(Extent.Min.X/Spacing); I<=FMath::CeilToInt(Extent.Max.X/Spacing); ++I)
        for (int32 J=FMath::FloorToInt(Extent.Min.Y/Spacing); J<=FMath::CeilToInt(Extent.Max.Y/Spacing); ++J)
        {
            const double X = I * Spacing + Random.FRandRange(-4.2f,4.2f);
            const double Y = J * Spacing + Random.FRandRange(-4.2f,4.2f);
            if (Vista(X,Y) || !Data.Query(X,Y,Hit) || Planting(X,Y)<.80) continue;
            const double Grove=.68+.21*std::sin(.018*X)*std::cos(.024*Y)+.14*std::cos(.068*Y-.032*X);
            if (Random.FRand()>Grove || !Clear(X,Y,11.5)) continue;
            const double Height=Random.FRandRange(11.f,20.f);
            County::QueueHedgerow(S,FVector(X,Y,Hit.Z-.21),Height,Random.FRandRange(0.f,360.f));
        }
        // Low dogwood and fern patches follow the actual cut/fill surface. Use
        // a separate stream so variations in brush never move a solid tree.
        FRandomStream Verge(38113);
        const int32 Trees=S.Hedgerow.Num();
        for (int32 Side : {-1,1})
        for (const auto& P : Data.Samples)
        {
            const double Patch=std::sin(.092*P.S+Side)+.59*std::cos(.31*P.S);
            for (int32 Band=0; Band<5; ++Band)
            {
                const bool bShrub=Band>=3;
                if (Verge.FRand()>(bShrub ? .42 : .74)+.22*Patch) continue;
                const double D=Side*(bShrub ? Verge.FRandRange(8.5f,15.f)+5.*(Band-3) :
                    Verge.FRandRange(5.78f,7.05f)+1.72*Band);
                const double X=P.X-D*P.TY, Y=P.Y+D*P.TX;
                if (!Data.Query(X,Y,Hit) || Planting(X,Y)<(bShrub ? .84 : .88)
                    || !Clear(X,Y,bShrub ? 8.45 : 5.75)) continue;
                const FVector Root(X,Y,Hit.Z-(bShrub ? .14 : .045));
                if (bShrub)
                {
                    if (!Vista(X,Y))
                        County::QueueHedgerow(S,Root,Verge.FRandRange(1.35f,3.93f),Verge.FRandRange(0.f,360.f));
                }
                else
                {
                    const FVector Normal(Hit.NX,Hit.NY,Hit.NZ);
                    const double Angle=Verge.FRandRange(0.f,6.28f);
                    const auto Face=FRotationMatrix::MakeFromZX(Normal,FVector(std::cos(Angle),std::sin(Angle),0.)).Rotator();
                    S.Hedgerow.Emplace(Face,Root,FVector(Verge.FRandRange(.45f,.94f)));
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Fire Tower forest trees=%d understory=%d"),Trees,S.Hedgerow.Num()-Trees);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (FireTower::M5()) PlantSpur(S,Data);
#endif
#if WITH_DEV_AUTOMATION_TESTS
        // Compare ordered XY and size across A/B runs. Z and tuft rotations
        // intentionally follow the selected mesh, not the planting mask.
        if (FParse::Param(FCommandLine::Get(),TEXT("CountyTest")))
        {
            uint32 Plan = 0;
            int32 Misplaced = 0;
            for (const FTransform& Site : S.Hedgerow)
            {
                const FVector P=Site.GetLocation();
                const double H=Site.GetScale3D().Z;
                const double Stamp[]={P.X,P.Y,H};
                Plan = FCrc::MemCrc32(Stamp,sizeof Stamp,Plan);
                const double Burial = H<1. ? .045 : H<4. ? .14 : .21;
                if (!Data.Query(P.X,P.Y,Hit) || Hit.Kind!=0 || FMath::Abs(P.Z+Burial-Hit.Z)>.001) ++Misplaced;
            }
            UE_LOG(LogTemp,Display,TEXT("Fire Tower planting plan=%08X misplaced=%d"),Plan,Misplaced);
            if (Misplaced) UE_LOG(LogTemp,Error,TEXT("Fire Tower planting missed selected terrain"));
        }
#endif

        // Four independent footings, north of the road terminus on this study.
        const double X = End.X, Y = End.Y-25.;
        if (!Data.Query(X,Y,Hit) || Hit.Kind != 0) return;
        const FVector Base(X,Y,Hit.Z);
        const FVector Up(0.,0.,1.);
        FVector Feet[4];
        for (int32 I=0; I<4; ++I)
        {
            const double A = X + (I==0 || I==3 ? -3. : 3.), B = Y + (I<2 ? -3. : 3.);
            if (!Data.Query(A,B,Hit) || Hit.Kind != 0) return;
            Feet[I] = FVector(A,B,Hit.Z-.35);
        }
        TGuardValue<ECountyLayer> Restore(S.Layer,ECountyLayer::Metal);
        const FLinearColor Iron(.067f,.114f,.102f), Trim(.52f,.46f,.31f), Roof(.36f,.064f,.026f);
        const FLinearColor Deck(.171f,.104f,.052f);
        for (int32 I=0; I<4; ++I)
        {
            const FVector A = Feet[I], B = Feet[(I+1)%4];
            const double H = Base.Z + 18. - A.Z;
            S.Layer=ECountyLayer::Concrete;
            S.Box(A+Up*.19,FVector(.79,.79,1.),FLinearColor(.29f,.26f,.22f),0.,true,ECountyLayer::Concrete);
            S.Layer=ECountyLayer::Metal;
            S.Beam(A,A+Up*H,.24,.24,Iron);
            S.Obstacle(A+Up*(.5*H),FVector(.24,.24,H),0.,ECountyLayer::Metal);
            for (int32 K=0; K<3; ++K)
            {
                const FVector L(A.X,A.Y,Base.Z+1.5+K*5.5), R(B.X,B.Y,L.Z);
                S.Beam(L,R+Up*5.5,.095,.095,Iron);
                S.Beam(R,L+Up*5.5,.095,.095,Iron);
                S.Beam(L,R,.14,.14,Iron);
            }
            // Catwalk, window mullions and a hipped standing-seam roof.
            const FVector L(A.X-X,A.Y-Y,0.), R(B.X-X,B.Y-Y,0.);
            const FVector Eave=Base+Up*20.83, Peak=Eave+Up*1.45;
            S.Tri(Eave+L*1.12,Eave+R*1.12,Peak,Roof);
            S.Beam(Eave+L*1.12,Peak,.068,.07,Roof);
            for (double Ht : {18.57,19.13})
                S.Beam(Base+L*1.14+Up*Ht,Base+R*1.14+Up*Ht,.065,.065,Iron);
            for (int32 J=0; J<5; ++J)
            {
                const FVector Axis=FMath::Lerp(L,R,J*.2);
                S.Box(Base+Axis*1.14+Up*18.62,FVector(.059,.059,1.06),Iron);
                S.Box(Base+Axis*.927+Up*20.,FVector(.105,.105,1.45),Trim);
                if (J>0) S.Beam(Eave+Axis*1.12,Peak,.042,.041,Roof);
            }
        }
        // Five return landings inside the cross braces, with treads visible
        // between the stringers from the last bend.
        for (int32 I=0; I<6; ++I)
        {
            const double Sign=(I%2) ? -1. : 1.;
            const FVector Start=Base+FVector(-1.94*Sign,.64*Sign,3.*I);
            const FVector Stop=Start+FVector(3.88*Sign,0.,3.);
            for (double Side : {-1.,1.})
            {
                const FVector Offset(0.,Side*.54,0.);
                S.Beam(Start+Offset,Stop+Offset,.085,.15,Iron);
                S.Beam(Start+Offset+Up*.92,Stop+Offset+Up*.92,.049,.058,Iron);
                for (int32 K=0; K<=3; ++K)
                    S.Box(FMath::Lerp(Start,Stop,K/3.)+Offset+Up*.46,FVector(.05,.05,.92),Iron);
            }
            TGuardValue<ECountyLayer> Wood(S.Layer,ECountyLayer::Wood);
            for (int32 K=0; K<16; ++K)
                S.Box(FMath::Lerp(Start,Stop,(K+.5)/16.),FVector(.275,1.08,.085),Deck,0.,I<2,ECountyLayer::Wood);
            if (I<5) S.Box(Stop+FVector(Sign*.37,-Sign*.64,0.),FVector(.85,2.46,.135),Deck);
        }
        S.Box(Base+Up*18.,FVector(7.,7.,.26),Trim);
        S.Box(Base+Up*18.7,FVector(5.6,5.6,1.2),Trim);
        S.Box(Base+Up*20.,FVector(5.54,5.54,1.4),FLinearColor(.048f,.094f,.104f));
        S.Box(Base+Up*20.74,FVector(6.72,6.72,.17),Roof);
        S.Rod(Base+Up*22.25,Base+Up*24.7,.065,Iron);
        S.Box(Base+FVector(0.,3.18,1.65),FVector(6.19,.14,.67),Iron,0.,true,ECountyLayer::Metal);
        S.Text(Base+FVector(0.,3.26,1.65),90.,.32,TEXT("FLINT  /  LOOKOUT  07"),Trim);
        UE_LOG(LogTemp,Display,TEXT("Fire Tower lookout base (m) %s"),*Base.ToString());
    }

    // Verify the single ordered planting pass and the *registered* scene,
    // including collision instances that are invisible in the helmet views.
    // A whole run belongs to its first anchor. Its individual collision cores
    // belong to the cell containing each centre. Neither is emitted per tile.
    template<class Scene>
    inline void AuditOwners(const Scene& S, const RoadsideStats& Structures,bool bPlanned=false)
    {
#if WITH_DEV_AUTOMATION_TESTS
        const bool bDump=FireTower::M5() && FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
            FParse::Param(FCommandLine::Get(),TEXT("FireTowerM6Scenery"));
        if (!bDump && !FParse::Param(FCommandLine::Get(),TEXT("FireTowerM2Check"))) return;
        // Export rendered ISM transforms and mapped crash shapes before
        // partition. The streamer's Verify checks registered replay batches.
        // Compare by world coordinates, never iteration order or runtime IDs.
        TArray<FString> Records;
        auto Stamp=[&](const FTransform& T,uint32 Tile,const TCHAR* Kind,const FString& Model)
        {
            const FVector P=T.GetLocation()*.01;
            const FQuat Q=T.GetRotation();
            const FVector V=T.GetScale3D();
            Records.Add(FString::Printf(TEXT("%u,%s,%s,%.5f,%.5f,%.5f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f"),
                Tile,Kind,*Model,P.X,P.Y,P.Z,Q.X,Q.Y,Q.Z,Q.W,V.X,V.Y,V.Z));
        };
        struct FCounts
        {
            int32 Trees=0, Understory=0, Rails=0, Walls=0, Solids=0, Trunks=0;
            int32 Duplicates=0, Missing=0;
            uint32 Crc=0;
            void Stamp(FVector P, int32 Type, int32 Key, int32 Detail)
            {
                const int32 Values[]={FMath::RoundToInt32(P.X*1000.),FMath::RoundToInt32(P.Y*1000.),
                    FMath::RoundToInt32(P.Z*1000.),Type,Key,Detail};
                Crc=FCrc::MemCrc32(Values,sizeof Values,Crc);
            }
        };
        FCounts Counts[4];
        TSet<FIntVector> RunIds;
        for (const auto& Run : Structures.Runs)
        {
            FCounts& Row=Counts[FireTowerData::Owner(Run.Start.X,Run.Start.Y)];
            if (Run.bWall) ++Row.Walls;
            else ++Row.Rails;
            bool bSeen=false;
            RunIds.Add(FIntVector(Run.Side,Run.Begin,int32(Run.bWall)),&bSeen);
            if (bSeen) ++Row.Duplicates;
            Row.Stamp(Run.Start,Run.bWall ? 1 : 2,Run.Side*Run.Begin,Run.End);
        }

        // Match each root to its actual render instance and tree core by
        // local XY in the same float centimetres used for instance storage.
        TMap<FVector2f,uint32> Plants,Trunks;
        for (int32 I=0;I<S.Hedgerow.Num();++I)
        {
            const auto& Site=S.Hedgerow[I];
            const FVector P=Site.GetLocation();
            const uint32 Tile=FireTowerData::Owner(P.X,P.Y);
            FCounts& Row=Counts[Tile];
            const FVector2f XY(float(100.*P.X),float(100.*P.Y));
            if (Plants.Contains(XY)) ++Row.Duplicates;
            Plants.Add(XY,Tile);
            const double H=Site.GetScale3D().Z;
            if (H>=6.) { ++Row.Trees; Trunks.Add(XY,Tile); }
            else ++Row.Understory;
            Row.Stamp(P,3,I,FMath::RoundToInt32(H*1000.));
        }
        TSet<FVector> SolidCenters;
        TSet<uint32> CoreIds;
        auto Inspect=[&](UInstancedStaticMeshComponent* Group, bool bPlant,FName Model=NAME_None)
        {
            if (!Group || (!bPlanned && !Group->IsRegistered())) { ++Counts[0].Missing; return; }
            FHitResult Hit;
            Hit.Component=Group;
            for (int32 Index=0;Index<Group->GetInstanceCount();++Index)
            {
                FTransform T;
                if (!Group->GetInstanceTransform(Index,T)) { ++Counts[0].Missing; continue; }
                const FVector P=T.GetLocation()*.01;
                const FVector2f XY(float(T.GetLocation().X),float(T.GetLocation().Y));
                const uint32 Tile=FireTowerData::Owner(P.X,P.Y);
                FCounts& Row=Counts[Tile];
                uint32 Expected=0;
                if (bPlant)
                {
                    if (bDump) Stamp(T,Tile,Trunks.Contains(XY) ? TEXT("tree"):TEXT("under"),Model.ToString());
                    if (!Plants.RemoveAndCopyValue(XY,Expected)) ++Row.Duplicates;
                    else if (Expected!=Tile) ++Row.Missing;
                    continue;
                }
                Hit.Item=Index;
                const auto Core=UCrashScenery::Resolve(Hit);
                if (bDump) Stamp(T,Tile,Core.bTrunk ? TEXT("trunk"):TEXT("solid"),FString::FromInt(int32(Core.Material)));
                if (!Core.Id) ++Row.Missing;
                bool bSameId=false,bSameCenter=false;
                CoreIds.Add(Core.Id,&bSameId);
                SolidCenters.Add(T.GetLocation(),&bSameCenter);
                if (bSameId || bSameCenter) ++Row.Duplicates;
                ++Row.Solids;
                if (Core.bTrunk)
                {
                    ++Row.Trunks;
                    if (!Trunks.RemoveAndCopyValue(XY,Expected)) ++Row.Duplicates;
                    else if (Expected!=Tile) ++Row.Missing;
                }
                Row.Stamp(P,4,int32(Core.Id),int32(Core.Material));
            }
        };
        for (const auto& Pair : S.Impl.Plants) Inspect(Pair.Value,true,Pair.Key);
        for (const auto& Pair : S.Impl.Batches)
            if (Pair.Value->GetCollisionEnabled()!=ECollisionEnabled::NoCollision) Inspect(Pair.Value,false);
        Inspect(S.Impl.Obstacles,false);
        if (bDump)
        {
            Records.Sort();
            const FString CSV=FString::Join(Records,TEXT("\n"));
            const FString Path=FPaths::ProjectSavedDir()/TEXT("TowerM6Scenery.csv");
            if (!FFileHelper::SaveStringToFile(CSV,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
                UE_LOG(LogTemp,Error,TEXT("FireTowerM6 failed to export scene"));
            UE_LOG(LogTemp,Display,TEXT("FireTowerM6 scene instances=%d crc=%08X"),Records.Num(),FCrc::StrCrc32(*CSV));
        }
        for (const auto& Pair : Plants) ++Counts[Pair.Value].Missing;
        for (const auto& Pair : Trunks) ++Counts[Pair.Value].Missing;
        for (int32 Tile=0;Tile<4;++Tile)
        {
            const auto& Row=Counts[Tile];
            UE_LOG(LogTemp,Display,TEXT("FireTowerM2 owners tile=%d trees=%d understory=%d rails=%d walls=%d solids=%d trunks=%d crc=%08X duplicates=%d missing=%d"),
                Tile,Row.Trees,Row.Understory,Row.Rails,Row.Walls,Row.Solids,Row.Trunks,Row.Crc,Row.Duplicates,Row.Missing);
            if (Row.Duplicates || Row.Missing || Row.Trunks!=Row.Trees)
                UE_LOG(LogTemp,Error,TEXT("FireTowerM2 inconsistent scene ownership tile=%d"),Tile);
        }
#endif
    }
}
