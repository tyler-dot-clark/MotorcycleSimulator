#pragma once
// M5 only. Keep the existing county verge / asphalt graphs on QT. The spur
// uses scanned aggregate, without the verge shader's implied asphalt centre.
namespace FireTowerBridge
{
    constexpr int32 SpurFinish=int32(ECountyLayer::Count);
    inline bool EntranceLine(const FireTowerData::Mesh& Tile,SIZE_T I)
    {
        // Break only the near white edge line. The paved triangles and
        // contact beneath the paint stay in place.
        if (Tile.Tags.empty() || (Tile.Bands[I]!=1 && Tile.Bands[I]!=8)) return false;
        const auto& F=Tile.Faces[I];
        const auto& P=FireTower::Spur().Samples.front();
        const FVector Centre=(PointM(Tile,F.A)+PointM(Tile,F.B)+PointM(Tile,F.C))/3.;
        const FVector2D Delta(Centre.X-P.X,Centre.Y-P.Y);
        const double Along=Delta.X*P.TX+Delta.Y*P.TY;
        return Along>2. && Along<5. && FMath::Abs(Delta.X*P.TY-Delta.Y*P.TX)<3.6;
    }

    inline void SpurGravel(FFlintImpl& Impl,const FireTowerData::Mesh& Tile,SIZE_T I,
                            const FireTowerData::Mesh::Basis* Basis)
    {
        const auto& F=Tile.Faces[I];
        const auto A=PointM(Tile,F.A), B=PointM(Tile,F.B), C=PointM(Tile,F.C);
        const FVector N=Basis ? FVector(Basis->Normal.X,Basis->Normal.Y,Basis->Normal.Z) :
            FVector::CrossProduct(B-A,C-A).GetSafeNormal(1.e-28,FVector::UpVector);
        const FVector Origin=Basis ? FVector(Basis->Anchor.X,Basis->Anchor.Y,Basis->Anchor.Z) : A;
        const int32 Layer=Impl.bArt ? SpurFinish : 0;
        const FIntVector Key(FMath::FloorToInt(Origin.X/160.),FMath::FloorToInt(Origin.Y/160.),2*Layer);
        auto& Section=Impl.Tiles.FindOrAdd(Key);
        const uint32 Start=Section.ProcVertexBuffer.Num();
        // Rebase by whole repeats. UV phase and mottling follow the same
        // coordinates on either side of N=0 and the rounded terminal fan.
        constexpr double Repeat=3.4;
        const double U=Repeat*FMath::FloorToDouble(Origin.X/Repeat);
        const double V=Repeat*FMath::FloorToDouble(Origin.Y/Repeat);
        const FProcMeshTangent Tangent(FVector::VectorPlaneProject(FVector::ForwardVector,N).GetSafeNormal(),false);
        const double End=FireTower::Spur().Samples.back().S;
        for (uint32 J:{F.A,F.B,F.C})
        {
            auto& Out=Section.ProcVertexBuffer.AddDefaulted_GetRef();
            const FVector P=PointM(Tile,J);
            const double D=FMath::Abs(Tile.Deck[J].Offset), S=Tile.Stations[J];
            // Dusty crown, paler compacted tracks, iron-rich loose edges.
            // Fade lateral cues on the bulb where tires turn across them.
            const double Track=(1.-FMath::SmoothStep(.17,.95,FMath::Abs(D-1.3)))
                *(1.-FMath::SmoothStep(End-24.,End-9.,S));
            const double Margin=FMath::SmoothStep(2.28,3.86,D)*(1.-FMath::SmoothStep(End-23.,End-8.,S));
            const float Patch=FMath::PerlinNoise2D(FVector2D(P.X*.37,P.Y*.37));
            const float Tint=float(1.+.15*Track+.11*Patch);
            auto Gravel=FMath::Lerp(FLinearColor(.292f,.247f,.189f),FLinearColor(.175f,.134f,.081f),float(Margin));
            if (Tile.Tags[I].Role==FireTowerData::Ditch)
                Gravel=FMath::Lerp(Gravel,FLinearColor(.096f,.087f,.042f),float(FMath::SmoothStep(3.35,4.75,D)));
            Out.Position=P*100.;
            Out.Color=(Gravel*Tint).ToFColor(true);
            Out.UV0=FVector2D(P.X-U,P.Y-V);
            Out.Normal=N;
            Out.Tangent=Tangent;
            Section.SectionLocalBox+=Out.Position;
        }
        Section.ProcIndexBuffer.Append({Start,Start+2u,Start+1u});
        ++Impl.Faces;
    }
}
