#pragma once

namespace FireTowerBridge
{
    inline void DrawCell(FFlintScene& S,const FireTowerData::Mesh& Cell,uint32 Id,
                         const FLinearColor* Ink,double Edge,FLinearColor Grass,FLinearColor Rock)
    {
        const auto Before=S.Impl.Faces;
        SIZE_T Frame=0;
        for (SIZE_T I=0;I<Cell.Faces.size();++I)
        {
            const auto& F=Cell.Faces[I];
            const auto* Basis=Frame<Cell.SplitFrames.size() && Cell.SplitFrames[Frame].FaceId==I ?
                &Cell.SplitFrames[Frame++] : nullptr;
            const bool Road=F.Kind==1 || F.Kind==2;
            const auto Layer=Road ? (F.Kind==1 ? ECountyLayer::Asphalt : ECountyLayer::Gravel) :
                (F.Kind==3 ? ECountyLayer::Rock : ECountyLayer::Ground);
            const FVector Lateral(Cell.Deck[F.A].Offset,Cell.Deck[F.B].Offset,Cell.Deck[F.C].Offset);
            S.Impl.Polygon(PointM(Cell,F.A),PointM(Cell,F.B),PointM(Cell,F.C),nullptr,
                Road ? Ink[Cell.Bands[I]] : F.Kind==3 ? Rock : Grass,false,Layer,
                FVector(0,0,Edge),Road ? &Lateral : nullptr,Basis);
        }
        UE_LOG(LogTemp,Display,TEXT("FireTowerM2 rendered tile=%u faces=%d frames=%d"),
            Id,S.Impl.Faces-Before,int32(Frame));
    }

    // Keep the same query-only collision contract. Partition within each cell
    // by survey strip. Near a cut, both halves share a local origin on the
    // plane so that float cooking cannot move their common edge apart.
    inline UProceduralMeshComponent* CookCells(FFlintImpl& Impl,const FireTowerData::Mesh& Root)
    {
        constexpr int32 Stride=96;
        UProceduralMeshComponent* First=nullptr;
        for (uint32 Id=0;Id<Root.Tiles.size();++Id)
        {
            const auto& T=Root.Tiles[Id];
            TArray<TArray<int32>> Panels;
            Panels.SetNum(FMath::DivideAndRoundUp(int32(Root.Samples.size()-1),Stride));
            for (const auto& F:T.Faces)
            {
                if (F.Kind!=1 && F.Kind!=2) continue;
                const double D=FMath::Min3(T.Stations[F.A],T.Stations[F.B],T.Stations[F.C]);
                const auto Row=std::upper_bound(Root.Samples.begin(),Root.Samples.end(),D,
                    [](double S,const FireTowerData::Sample& P){return S<P.S;})-Root.Samples.begin()-1;
                Panels[FMath::Clamp(int32(Row)/Stride,0,Panels.Num()-1)].Append({int32(F.A),int32(F.C),int32(F.B)});
            }
            int32 Faces=0,Count=0;
            TArray<int32> Remap;
            Remap.Init(INDEX_NONE,int32(T.Vertices.size()));
            for (int32 J=0;J<Panels.Num();++J)
            {
                const auto& Indices=Panels[J];
                if (Indices.IsEmpty()) continue;
                const auto& Mid=Root.Samples[FMath::Min(J*Stride+Stride/2,int32(Root.Samples.size())-1)];
                FVector Origin(Mid.X,Mid.Y,Mid.Z);
                for (int32 K=0;K<9;++K)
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
                if (!First) First=Part;
                Faces+=Tri.Num()/3;
                ++Count;
            }
            UE_LOG(LogTemp,Display,TEXT("FireTowerM2 support tile=%u panels=%d triangles=%d"),Id,Count,Faces);
        }
        return First;
    }
}
