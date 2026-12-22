#pragma once
// UE 5.9 starting point. Include in the one bridge .cpp, outside namespaces.
// Keep one immutable instance alive. Synchronous startup only, never per wheel.
#include "FireTowerMesh.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace FireTowerBridge
{
    inline bool Requested()
    {
        static const bool bRequested = FParse::Param(FCommandLine::Get(), TEXT("FireTowerRide"));
        return bRequested;
    }

    inline bool LoadRide(FireTowerData::Mesh& Target)
    {
        if (!Requested()) return false;
        const FString File = FPaths::Combine(FPaths::ProjectDir(), TEXT("Saved"), TEXT("FireTowerRide"),
                                              TEXT("FireTower.ftm"));
        TArray<uint8> Bytes;
        FireTowerData::Mesh Parsed;
        if (!FFileHelper::LoadFileToArray(Bytes,*File) || Bytes.Num() != 8959336 ||
            !Parsed.Load(Bytes.GetData(), static_cast<SIZE_T>(Bytes.Num())) ||
            Parsed.Samples.size() != 5063 || Parsed.Faces.size() != 311040 ||
            Parsed.Vertices.size() != 155815 || Parsed.Offsets.size() != 11 ||
            std::abs(Parsed.Samples.back().S - 5061.428637882493) > 1.e-6 ||
            // Check both passes of the switchback against the chosen smoothed profile.
            std::abs(Parsed.Samples[1951].Z - 80.26868919160245) > .001 ||
            std::abs(Parsed.Samples[2639].Z - 86.8416162884671) > .001 ||
            std::abs(Parsed.Samples.back().Z - 182.846) > .002)
        {
            UE_LOG(LogTemp,Error,TEXT("Fire Tower ride data missing or invalid at %s"),*File);
            return false;
        }
        UE_LOG(LogTemp,Display,TEXT("Fire Tower loaded %s, road %.3f m, net rise %.3f m"),
               *File, Parsed.Samples.back().S, Parsed.Samples.back().Z);
        Target = std::move(Parsed);
        return true;
    }
}
