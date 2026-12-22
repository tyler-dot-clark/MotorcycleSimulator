#pragma once
// UE 5.9 starting point. Include in the one bridge .cpp, outside namespaces.
// Keep one immutable instance alive. Synchronous startup only, never per wheel.
#include "FireTowerMesh.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/SecureHash.h"

namespace FireTowerBridge
{
    inline bool Requested()
    {
        static const bool bRequested = FParse::Param(FCommandLine::Get(), TEXT("FireTowerRide"));
        return bRequested;
    }

    inline bool LoadTile(FireTowerData::Mesh& Target, bool bBlend)
    {
        if (!Requested()) return false;
        const FString File = FPaths::Combine(FPaths::ProjectDir(), TEXT("Saved"), TEXT("FireTowerRide"),
            bBlend ? TEXT("FireTower-TerrainBlend.ftm") : TEXT("FireTower.ftm"));
        // Separate from the SHA-256 staging check. Both tiles pass the same
        // station tests, so also pin each file's identity on every editor run.
        const TCHAR* Fingerprint = bBlend ? TEXT("8770C99B55082B2B186665F7F7F260FE7EBC47E6")
                                          : TEXT("A86014038D6D59E1A5ECA3D43B479ABE3936FAF1");
        TArray<uint8> Bytes;
        FireTowerData::Mesh Parsed;
        if (!FFileHelper::LoadFileToArray(Bytes,*File) || Bytes.Num() != 8959336 ||
            !FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num()).ToString().Equals(Fingerprint,ESearchCase::IgnoreCase) ||
            !Parsed.Load(Bytes.GetData(), static_cast<SIZE_T>(Bytes.Num())) ||
            Parsed.Samples.size() != 5063 || Parsed.Faces.size() != 311040 ||
            Parsed.Vertices.size() != 155815 || Parsed.Offsets.size() != 11 ||
            std::abs(Parsed.Samples.back().S - 5061.428637882493) > 1.e-6 ||
            // Check both passes of the switchback against the chosen smoothed profile.
            std::abs(Parsed.Samples[1951].Z - 80.26868919160245) > .001 ||
            std::abs(Parsed.Samples[2639].Z - 86.8416162884671) > .001 ||
            std::abs(Parsed.Samples.back().Z - 182.846) > .002)
        {
            UE_LOG(LogTemp,Error,TEXT("Fire Tower missing, mismatched fingerprint or invalid mesh at %s"),*File);
            return false;
        }
        Target = std::move(Parsed);
        return true;
    }
}
