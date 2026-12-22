#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "FireTowerSpurFinish.inl"
#endif

namespace FireTowerBridge
{
    inline void DrawRange(FFlintImpl& Impl,const FireTowerData::Mesh& Cell,SIZE_T Begin,SIZE_T End,SIZE_T& Frame,
                         const FLinearColor* Ink,double Edge,FLinearColor Grass,FLinearColor Rock)
    {
        for (SIZE_T I=Begin;I<End;++I)
        {
            const auto& F=Cell.Faces[I];
            const auto* Basis=Frame<Cell.SplitFrames.size() && Cell.SplitFrames[Frame].FaceId==I ?
                &Cell.SplitFrames[Frame++] : nullptr;
            const bool Road=F.Kind==1 || F.Kind==2;
            auto Color=Road ? Ink[Cell.Bands[I]] : F.Kind==3 ? Rock : Grass;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            if (!Cell.Tags.empty())
            {
                const auto& Tag=Cell.Tags[I];
                if (Tag.Road==FireTowerData::WO && (F.Kind==2 || Tag.Role==FireTowerData::Ditch))
                {
                    SpurGravel(Impl,Cell,I,Basis);
                    continue;
                }
                if (F.Kind==1 && EntranceLine(Cell,I)) Color=Ink[2];
            }
#endif
            const auto Layer=Road ? (F.Kind==1 ? ECountyLayer::Asphalt : ECountyLayer::Gravel) :
                (F.Kind==3 ? ECountyLayer::Rock : ECountyLayer::Ground);
            const FVector Lateral(Cell.Deck[F.A].Offset,Cell.Deck[F.B].Offset,Cell.Deck[F.C].Offset);
            Impl.Polygon(PointM(Cell,F.A),PointM(Cell,F.B),PointM(Cell,F.C),nullptr,
                Color,false,Layer,
                FVector(0,0,Edge),Road ? &Lateral : nullptr,Basis);
        }
    }

    inline void DrawCell(FFlintScene& S,const FireTowerData::Mesh& Cell,uint32 Id,
                         const FLinearColor* Ink,double Edge,FLinearColor Grass,FLinearColor Rock)
    {
        const auto Before=S.Impl.Faces;
        SIZE_T Frame=0;
        DrawRange(S.Impl,Cell,0,Cell.Faces.size(),Frame,Ink,Edge,Grass,Rock);
        UE_LOG(LogTemp,Display,TEXT("FireTowerM2 rendered tile=%u faces=%d frames=%d"),
            Id,S.Impl.Faces-Before,int32(Frame));
    }

    // Keep the same query-only collision contract. Partition within each cell
    // by survey strip. Near a cut, both halves share a local origin on the
    // plane so that float cooking cannot move their common edge apart.
    inline constexpr int32 PanelStride=96;
    inline int32 ThroughPanels(const FireTowerData::Mesh& Root)
    {
        return FMath::DivideAndRoundUp(int32(Root.Samples.size()-1),PanelStride);
    }

    inline int32 PanelCount(const FireTowerData::Mesh& Root)
    {
        int32 Count=ThroughPanels(Root);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (FireTower::M5()) Count+=ThroughPanels(FireTower::Spur());
#endif
        return Count;
    }

    inline void IndexPanel(const FireTowerData::Mesh& Root,const FireTowerData::Mesh& T,
                           const FireTowerData::Face& F,TArray<TArray<int32>>& Panels)
    {
        int32 Base=0;
        const auto* Route=&Root;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        // Include the complete graded ground on WO, even the ditch and
        // rounded end. Keep it out of the parent road's station strips.
        if (!T.Tags.empty() && T.Tags[&F-T.Faces.data()].Road==FireTowerData::WO)
        {
            Base=ThroughPanels(Root);
            Route=&FireTower::Spur();
        }
#endif
        if (!Base && F.Kind!=1 && F.Kind!=2) return;
        const double D=FMath::Min3(T.Stations[F.A],T.Stations[F.B],T.Stations[F.C]);
        const auto Row=std::upper_bound(Route->Samples.begin(),Route->Samples.end(),D,
            [](double S,const FireTowerData::Sample& P){return S<P.S;})-Route->Samples.begin()-1;
        Panels[Base+FMath::Clamp(int32(Row)/PanelStride,0,ThroughPanels(*Route)-1)].Append({int32(F.A),int32(F.C),int32(F.B)});
    }

    inline UProceduralMeshComponent* CookPanel(FFlintImpl& Impl,const FireTowerData::Mesh& Root,
        const FireTowerData::Mesh& T,uint32 Id,int32 J,const TArray<int32>& Indices,TArray<int32>& Remap)
    {
        const auto* Route=&Root;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (J>=ThroughPanels(Root))
        {
            J-=ThroughPanels(Root);
            Route=&FireTower::Spur();
        }
#endif
        const auto& Mid=Route->Samples[FMath::Min(J*PanelStride+PanelStride/2,int32(Route->Samples.size())-1)];
        FVector Origin(Mid.X,Mid.Y,Mid.Z);
        if (Route!=&Root)
        {
            // Pin an intersecting strip to the shared plane for float cooking.
            for (int32 V:Indices)
            {
                const auto& P=T.Vertices[V];
                if (P.X==FireTowerData::CutX) Origin.X=FireTowerData::CutX;
                if (P.Y==FireTowerData::CutY) Origin.Y=FireTowerData::CutY;
            }
        }
        else for (int32 K=0;K<9;++K)
        {
            const double D=FireTowerData::Crossings[K][1];
            if (FMath::Abs(D-Mid.S)>58.) continue;
            const auto P=Root.At(D);
            Origin=FVector(K==6 ? FireTowerData::CutX : P.X,K==6 ? P.Y : FireTowerData::CutY,P.Z);
        }
        TArray<FVector> Local;
        TArray<int32> Tri;
        Tri.Reserve(Indices.Num());
        for (int32 Index:Indices)
        {
            if (Remap[Index]==INDEX_NONE) Remap[Index]=Local.Add((PointM(T,Index)-Origin)*100.);
            Tri.Add(Remap[Index]);
        }
        for (int32 Index:Indices) Remap[Index]=INDEX_NONE;
        auto* Part=Impl.Part<UProceduralMeshComponent>();
        Part->ComponentTags.Add(FName(*FString::Printf(TEXT("QT_%s"),ANSI_TO_TCHAR(FireTowerData::Names[Id]))));
        Part->SetRelativeLocation(Origin*100.);
        Part->bUseAsyncCooking=false;
        Part->bUseComplexAsSimpleCollision=true;
        Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Part->SetCollisionResponseToAllChannels(ECR_Ignore);
        Part->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        Part->SetHiddenInGame(true);
        Part->SetCastShadow(false);
        Part->CreateMeshSection(0,Local,Tri,{},{},{},{},true);
        Part->RegisterComponent();
        return Part;
    }

    inline UProceduralMeshComponent* CookCells(FFlintImpl& Impl,const FireTowerData::Mesh& Root)
    {
        UProceduralMeshComponent* First=nullptr;
        for (uint32 Id=0;Id<Root.Tiles.size();++Id)
        {
            const auto& T=Root.Tiles[Id];
            TArray<TArray<int32>> Panels;
            Panels.SetNum(PanelCount(Root));
            for (const auto& F:T.Faces) IndexPanel(Root,T,F,Panels);
            int32 Faces=0,Count=0;
            TArray<int32> Remap;
            Remap.Init(INDEX_NONE,int32(T.Vertices.size()));
            for (int32 J=0;J<Panels.Num();++J)
            {
                const auto& Indices=Panels[J];
                if (Indices.IsEmpty()) continue;
                auto* Part=CookPanel(Impl,Root,T,Id,J,Indices,Remap);
                if (!First) First=Part;
                Faces+=Indices.Num()/3;
                ++Count;
            }
            UE_LOG(LogTemp,Display,TEXT("FireTowerM2 support tile=%u panels=%d triangles=%d"),Id,Count,Faces);
        }
        return First;
    }
}
