#pragma once
#include "FlintScene.h"
#include "FireTowerMesh.h"

// Use the same immutable mesh as the tire and crash queries.
// The hidden ribbon serves Visibility traces only.
namespace FireTowerBridge
{
    inline FVector PointM(const FireTowerData::Mesh& Data, SIZE_T Index)
    {
        const auto& V = Data.Vertices[Index];
        return FVector(V.X, V.Y, V.Z);
    }

    inline bool BuildSupport(TArray<FVector>& Verts, TArray<int32>& Indices,
                             const FireTowerData::Mesh& Data)
    {
        Verts.Reset();
        Indices.Reset();
        const SIZE_T Rows = Data.Samples.size(), Cols = Data.Offsets.size();
        if (Rows < 2 || Cols != 11 || Rows > SIZE_T(MAX_int32) / (6 * (Cols - 1))
            || Data.Vertices.size() < Rows * Cols) return false;

        const SIZE_T Count = Rows * Cols;
        const SIZE_T Expected = (Rows - 1) * (Cols - 1) * 6;
        Verts.Reserve(int32(Count));
        Indices.Reserve(int32(Expected));
        for (SIZE_T I = 0; I < Count; ++I)
            Verts.Add(PointM(Data, I) * 100.0); // ProceduralMesh uses centimetres.

        for (const auto& Face : Data.Faces)
        {
            if (Face.Kind != 1 && Face.Kind != 2) continue;
            if (Face.A >= Count || Face.B >= Count || Face.C >= Count
                || SIZE_T(Indices.Num()) >= Expected) return false;
            // Match FFlintImpl::Polygon winding and the A-C diagonal.
            Indices.Append({int32(Face.A), int32(Face.C), int32(Face.B)});
        }
        return SIZE_T(Indices.Num()) == Expected;
    }

    inline void BuildScene(FFlintScene& S, const FireTowerData::Mesh& Data)
    {
        TGuardValue<ECountyLayer> RestoreLayer(S.Layer, ECountyLayer::Ground);
        TGuardValue<bool> RestoreShadows(S.bCastLandscapeShadows, false);
        const FLinearColor Grass(.077f,.119f,.032f), Rock(.126f,.102f,.068f);
        const FLinearColor Tar(.119f,.119f,.115f), Gravel(.221f,.190f,.151f);
        const FLinearColor White(.786f,.766f,.712f), Gold(.873f,.499f,.036f);
        for (const auto& Face : Data.Faces)
        {
            if (Face.Kind != 0 && Face.Kind != 3) continue;
            const bool bRock = Face.Kind == 3;
            S.Layer = bRock ? ECountyLayer::Rock : ECountyLayer::Ground;
            S.Tri(PointM(Data, Face.A), PointM(Data, Face.B), PointM(Data, Face.C),
                  bRock ? Rock : Grass);
        }

        // Pavement quads already include both painted lines. No raised decals.
        // From left to right: gravel, white, tar, gold, tar, tar, gold, tar, white, gravel.
        const FLinearColor Ink[] = {Gravel, White, Tar, Gold, Tar, Tar, Gold, Tar, White, Gravel};
        const SIZE_T Cols = Data.Offsets.size();
        check(Cols == UE_ARRAY_COUNT(Ink) + 1);
        const double Edge = Data.Offsets[8]; // inner edge of the white line, 3.38 m
        for (SIZE_T I = 1; I < Data.Samples.size(); ++I)
        {
            for (SIZE_T J = 0; J + 1 < Cols; ++J)
            {
                const SIZE_T A = (I - 1) * Cols + J, B = A + Cols;
                S.Layer = (J == 0 || J + 2 == Cols) ? ECountyLayer::Gravel : ECountyLayer::Asphalt;
                S.Paving(PointM(Data, A), PointM(Data, B), PointM(Data, B + 1), PointM(Data, A + 1),
                         Ink[J], FVector(Data.Offsets[J], Data.Offsets[J + 1], Edge));
            }
        }
    }
}
