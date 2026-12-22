#pragma once

// Included after FFlintImpl and the resident drawing / cooking routines.
// No display section or Chaos panel crosses a cell ownership boundary.
namespace TowerStream
{
struct FLand
{
    using FCell = FireTowerData::Mesh;
    using FTri = FireTowerData::Face;
    uint64 Bytes=0,FarBytes=0;
    int32 Faces=0,Panels=0,Chunks=0,DeckFaces=0,FarFaces=0;

    // Raw pointers are non-owning. The scene actor owns registered components.
    // The coordinator destroys Detail and the hidden collision panels on eviction.
    TArray<UProceduralMeshComponent*> Far,Detail;
    TMap<FIntVector,FProcMeshSection> Sections;
    TArray<FIntVector> Keys;
    TArray<TArray<int32>> Strips;
    TArray<int32> Remap;
    int32 Strip=0;
    SIZE_T Cursor=0,Frame=0;

    FLinearColor Grass{.077f,.119f,.032f},Rock{.126f,.102f,.068f};
    FLinearColor Tar{.119f,.119f,.115f},Gravel{.221f,.190f,.151f};
    FLinearColor White{.786f,.766f,.712f},Gold{.873f,.499f,.036f};
    FLinearColor Ink[10]={Gravel,White,Tar,Gold,Tar,Tar,Gold,Tar,White,Gravel};

    static uint64 SectionBytes(UProceduralMeshComponent* Part)
    {
        const auto* Section=Part->GetProcMeshSection(0);
        return Section->ProcVertexBuffer.GetAllocatedSize()+Section->ProcIndexBuffer.GetAllocatedSize();
    }

    // Display-only approximation. Replace a closed fan by one rooted at a
    // neighbour. Keep every open fan (survey perimeter and shared cuts) and
    // reject any flip, poor height fit or change of painted lateral address.
    // Collapse disjoint fans per pass, rebuilding adjacency between passes.
    static std::vector<FTri> Simplify(const FCell& T)
    {
        auto Output=T.Faces;
        struct FFan
        {
            TArray<int32,TInlineAllocator<8>> Incident;
            bool bLocked=false;
        };
        TArray<FFan> Fans;
        Fans.SetNum(int32(T.Vertices.size()));
        auto Point=[&](int32 V){return FireTowerBridge::PointM(T,V);};
        for (int32 Pass=0;Pass<3;++Pass)
        {
            for (auto& Fan:Fans) { Fan.Incident.Reset(); Fan.bLocked=false; }
            for (int32 I=0;I<int32(Output.size());++I)
            {
                const auto& F=Output[I];
                if (F.A==F.B) continue;
                Fans[F.A].Incident.Add(I);
                Fans[F.B].Incident.Add(I);
                Fans[F.C].Incident.Add(I);
            }
            for (int32 V=0;V<Fans.Num();++V)
            {
                auto& Fan=Fans[V];
                if (Fan.bLocked || Fan.Incident.IsEmpty()) continue;
                const FVector P=Point(V);
                if (P.X==FireTowerData::CutX || P.Y==FireTowerData::CutY) continue;
                int32 Nearest=INDEX_NONE;
                double Best=FMath::Square(19.);
                uint32 Open=0;
                auto Neighbours=[&](const FTri& F,uint32& B,uint32& C)
                {
                    if (F.A==uint32(V)) { B=F.B; C=F.C; }
                    else if (F.B==uint32(V)) { B=F.C; C=F.A; }
                    else { B=F.A; C=F.B; }
                };
                for (int32 I:Fan.Incident)
                {
                    uint32 B,C;
                    Neighbours(Output[I],B,C);
                    // On this verified manifold each edge occurs twice, except
                    // for the two distinct external edges of an open fan.
                    Open^=B^C;
                    if (T.Deck[V].Offset!=T.Deck[B].Offset) continue;
                    const double D=FVector::DistSquared(P,Point(B));
                    if (D<Best) { Best=D; Nearest=int32(B); }
                }
                if (Open || Nearest==INDEX_NONE) continue;
                const FVector Q=Point(Nearest);
                int32 Removed=0;
                bool bAccept=true;
                for (int32 I:Fan.Incident)
                {
                    uint32 B,C;
                    Neighbours(Output[I],B,C);
                    if (Fans[B].bLocked || Fans[C].bLocked) { bAccept=false; break; }
                    if (B==uint32(Nearest) || C==uint32(Nearest)) { ++Removed; continue; }
                    const FVector N=FVector::CrossProduct(Point(B)-Q,Point(C)-Q);
                    if (N.Z<=1.e-8 || FMath::Abs(FVector::DotProduct(N,P-Q))>.05*N.Z)
                    {
                        bAccept=false;
                        break;
                    }
                }
                if (!bAccept || Removed!=2) continue;
                for (int32 I:Fan.Incident)
                {
                    auto& F=Output[I];
                    uint32 B,C;
                    Neighbours(F,B,C);
                    Fans[B].bLocked=Fans[C].bLocked=true;
                    if (B==uint32(Nearest) || C==uint32(Nearest)) F={};
                    else F={uint32(Nearest),B,C,F.Kind};
                }
            }
        }
        return Output;
    }

    static UProceduralMeshComponent* Display(FFlintImpl& Impl,int32 Layer,FProcMeshSection& Section,bool bVisible)
    {
        auto* Mesh=Impl.Part<UProceduralMeshComponent>();
        Mesh->SetCastShadow(false);
        auto* Finish=Layer==FireTowerBridge::SpurFinish ?
            LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/County/M_Gravel.M_Gravel")) : Impl.Layers[Layer];
        Mesh->SetMaterial(0,Finish ? Finish : Impl.Surface);
        Section.bSectionVisible=bVisible;
        Mesh->SetProcMeshSection(0,Section);
        Mesh->RegisterComponent();
        return Mesh;
    }

    void Prepare(FFlintImpl& Impl,const FCell& Root,int32 Id)
    {
        const auto& T=Root.Tiles[Id];
        const auto Reduced=Simplify(T);
        // Share vertices across incident triangles except where the surface
        // or paint differs. Keep only indexed render buffers (no support data).
        const ECountyLayer Layers[]={ECountyLayer::Ground,ECountyLayer::Asphalt,ECountyLayer::Gravel,ECountyLayer::Rock};
        FProcMeshSection Distant[4];
        TArray<int32> Map;
        Map.Init(INDEX_NONE,6*int32(T.Vertices.size()));
        double AreaDelta=0.;
        for (int32 I=0;I<int32(Reduced.size());++I)
        {
            auto Normal=[&](const FTri& Tri)
            {
                const FVector A=FireTowerBridge::PointM(T,Tri.A);
                return FVector::CrossProduct(FireTowerBridge::PointM(T,Tri.B)-A,FireTowerBridge::PointM(T,Tri.C)-A);
            };
            const auto& F=Reduced[I];
            AreaDelta-=Normal(T.Faces[I]).Z;
            if (F.A==F.B) continue;
            const FVector N=Normal(F);
            AreaDelta+=N.Z;
            auto& Section=Distant[F.Kind];
            const bool Spur=!T.Tags.empty() && T.Tags[I].Road==FireTowerData::WO;
            const FLinearColor Color=F.Kind==0 ? Grass : F.Kind==3 ? Rock :
                FireTowerBridge::EntranceLine(T,I) ? Tar : Ink[T.Bands[I]];
            const int32 Group=Color==White ? 4 : Color==Gold ? 5 : int32(F.Kind);
            for (uint32 V:{F.A,F.C,F.B})
            {
                auto& Index=Map[6*V+Group];
                if (Index==INDEX_NONE)
                {
                    Index=Section.ProcVertexBuffer.AddDefaulted();
                    auto& Vertex=Section.ProcVertexBuffer[Index];
                    const FVector P=FireTowerBridge::PointM(T,V);
                    Vertex.Position=P*100.;
                    Vertex.Color=Color.ToFColor(true);
                    Vertex.UV0=FVector2D(P.X,P.Y);
                    if (!Spur && (F.Kind==1 || F.Kind==2)) Vertex.UV1=FVector2D(T.Deck[V].Offset,Root.Offsets[8]);
                    Vertex.Normal=FVector::ZeroVector;
                    Section.SectionLocalBox+=Vertex.Position;
                }
                Section.ProcVertexBuffer[Index].Normal+=N;
                Section.ProcIndexBuffer.Add(Index);
            }
            ++FarFaces;
        }
        if (FMath::Abs(AreaDelta)>1.e-5)
            UE_LOG(LogTemp,Error,TEXT("FireTowerM3 far footprint mismatch tile=%d doubleAreaDelta=%g"),Id,AreaDelta);
        for (int32 Kind=0;Kind<4;++Kind)
        {
            auto& Section=Distant[Kind];
            if (Section.ProcVertexBuffer.IsEmpty()) continue;
            for (auto& V:Section.ProcVertexBuffer)
            {
                V.Normal=V.Normal.GetSafeNormal(1.e-24,FVector::UpVector);
                V.Tangent=FProcMeshTangent(FVector::VectorPlaneProject(FVector::ForwardVector,V.Normal).GetSafeNormal(),false);
            }
            auto* Proxy=Display(Impl,Impl.bArt ? int32(Layers[Kind]) : 0,Section,true);
            Far.Add(Proxy);
            FarBytes+=SectionBytes(Proxy);
        }
        UE_LOG(LogTemp,Display,TEXT("FireTowerM3 skyline tile=%d faces=%d bytes=%llu doubleAreaDelta=%g"),
            Id,FarFaces,FarBytes,AreaDelta);
    }

    // Bound one call to a batch of projections, one 160 m display section,
    // or one M2 visibility panel. Never reuse a section in another cell.
    bool Step(FFlintImpl& Impl,const FCell& Root,const FCell& Cell,int32 Id,TArray<UActorComponent*>& Parts)
    {
        if (Cursor==0)
        {
            Strips.SetNum(FireTowerBridge::PanelCount(Root));
            Remap.Init(INDEX_NONE,int32(Cell.Vertices.size()));
        }
        if (Cursor<Cell.Faces.size())
        {
            const SIZE_T End=FMath::Min<SIZE_T>(Cursor+256,Cell.Faces.size());
            for (SIZE_T I=Cursor;I<End;++I)
                FireTowerBridge::IndexPanel(Root,Cell,Cell.Faces[I],Strips);
            const int32 Before=Impl.Faces;
            Swap(Impl.Tiles,Sections);
            FireTowerBridge::DrawRange(Impl,Cell,Cursor,End,Frame,Ink,Root.Offsets[8],Grass,Rock);
            Swap(Impl.Tiles,Sections);
            Faces+=Impl.Faces-Before;
            Impl.Faces=Before;
            Cursor=End;
            if (End==Cell.Faces.size()) Sections.GenerateKeyArray(Keys);
            return false;
        }
        if (!Keys.IsEmpty())
        {
            const auto Key=Keys.Pop(EAllowShrinking::No);
            auto& Section=Sections.FindChecked(Key);
            auto* Mesh=Display(Impl,Key.Z/2,Section,false);
            Detail.Add(Mesh);
            Parts.Add(Mesh);
            Bytes+=SectionBytes(Mesh);
            ++Chunks;
            Sections.Remove(Key);
            return false;
        }
        while (Strip<Strips.Num())
        {
            const int32 Index=Strip++;
            auto& Indices=Strips[Index];
            if (Indices.IsEmpty()) continue;
            auto* Panel=FireTowerBridge::CookPanel(Impl,Root,Cell,uint32(Id),Index,Indices,Remap);
            Parts.Add(Panel);
            Bytes+=SectionBytes(Panel);
            ++Panels;
            DeckFaces+=Indices.Num()/3;
            Indices.Empty();
            return false;
        }
        UE_LOG(LogTemp,Display,TEXT("FireTowerM2 rendered tile=%u faces=%d frames=%d"),uint32(Id),Faces,int32(Frame));
        UE_LOG(LogTemp,Display,TEXT("FireTowerM2 support tile=%u panels=%d triangles=%d"),uint32(Id),Panels,DeckFaces);
        Sections.Empty();
        Strips.Empty();
        Remap.Empty();
        Keys.Empty();
        return true;
    }

    // Send visibility changes together at the commit point. The components
    // have already built render proxies in separate registration steps.
    void ShowFar(bool bShow)
    {
        for (auto* Mesh:Far) Mesh->SetMeshSectionVisible(0,bShow);
        for (auto* Mesh:Detail) Mesh->SetMeshSectionVisible(0,!bShow);
    }

    void Cancel()
    {
        Detail.Empty();
        Sections.Empty();
        Strips.Empty();
        Remap.Empty();
        Keys.Empty();
        Bytes=0;
        Faces=Panels=Chunks=DeckFaces=Strip=0;
        Cursor=Frame=0;
    }
};
}
