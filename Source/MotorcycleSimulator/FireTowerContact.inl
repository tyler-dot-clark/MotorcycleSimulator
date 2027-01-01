#pragma once

// MotorcycleSimulator f7b7d67. Include in ONE bridge .cpp after CountySurface.h
// and FireTowerMesh.h. Expose non-inline wrappers there to the existing callers.
// Only use with a validated, immutable mesh and the opt-in Fire Tower ride.
//
// 1. Call Append(*this, Data) ONCE at the end of FCounty::FCounty(), after
//    County::Patch. Keep its returned index. Do not use Get() during construction.
// 2. Route FCounty::Locate and CountySurface.cpp's internal Probe here FIRST.
//    Return even an invalid result. The old grid, Works and river overlap this
//    local coordinate system. CountySurface::Sample must still check wheel reach.
// 3. Use Start to initialize Start/SafePose, Spawn for safe recoveries. On
//    failure preserve a verified safe pose or fail startup with a diagnostic.
//    Route home, title, station and reset paths explicitly. Do not wrap the road.
// 4. Render the same triangles. Do not add another blocking road under the bike.
//    Suppress county-wide rendering, atlas and legacy POI lookups in this mode.
//    No County::Sample, County::Cut, procedural roughness or terrain Z override.
//
// P and surface heights are local metres. X east, Y south, Z up. Only the
// returned actor transform uses centimetres. S grows from the fork to the tower.

namespace FireTowerBridge
{
    inline int32 Append(FCounty& Map, const FireTowerData::Mesh& Data)
    {
        if (Data.Samples.size() < 2 || Map.FindNode(TEXT("Q")) != INDEX_NONE ||
            Map.FindNode(TEXT("T")) != INDEX_NONE || Map.FindEdge(TEXT("QT")) != INDEX_NONE)
            return INDEX_NONE;

        FCountyEdge Road;
        Road.Id = Saddle::Enabled() ? *Saddle::Id() : TEXT("QT");
        Road.Name = Saddle::Enabled() ? Saddle::Name() : TEXT("Forest Service Road 2");
        Road.bLot = false;
        Road.bBridge = false;
        for (const auto& K : Data.Samples)
        {
            const FVector P(K.X, K.Y, K.Z);
            const FVector T(K.TX, K.TY, 0.);
            if (P.ContainsNaN() || T.ContainsNaN() || !FMath::IsFinite(K.S) ||
                FMath::Abs(T.SizeSquared2D() - 1.) > .001 ||
                (Road.Samples.Num() == 0 ? K.S != 0. : K.S <= Road.Samples.Last().D))
                return INDEX_NONE;
            Road.Samples.Add(FFlintPoint{P, T, FVector(-T.Y, T.X, 0.), K.S});
        }
        Road.Length = Road.Samples.Last().D;
        if (Road.Length < 24.) return INDEX_NONE;

        // Keep existing indices stable. No junction polygons, old spatial grid
        // entries or links to legacy roads. Query this edge via the mesh index.
        const int32 EdgeIndex = Map.Edges.Num();
        auto AddTerminal = [&](const TCHAR* Id, const TCHAR* Name, const FVector& Position)
        {
            const int32 Index = Map.Nodes.AddDefaulted();
            auto& Node = Map.Nodes[Index];
            Node.Id = Id;
            Node.Name = Name;
            Node.P = Position;
            Node.Edges.Add(EdgeIndex);
            return Index;
        };
        Road.A = Saddle::Enabled() ? AddTerminal(*(Saddle::Id()+TEXT("-A")), *Saddle::Name(), Road.Samples[0].P) : AddTerminal(TEXT("Q"), TEXT("The Fork"), Road.Samples[0].P);
        Road.B = Saddle::Enabled() ? AddTerminal(*(Saddle::Id()+TEXT("-B")), *Saddle::Name(), Road.Samples.Last().P) : AddTerminal(TEXT("T"), TEXT("Fire Tower"), Road.Samples.Last().P);
        Map.Length += Road.Length;
        return Map.Edges.Add(MoveTemp(Road));
    }

    // Read station and lateral offset only from a road or shoulder triangle.
    // Offset is signed relative to increasing S, even when travelling downhill.
    inline FCountyPosition Footprint(const FireTowerData::Mesh& Data, int32 EdgeIndex,
        const FireTowerData::Hit& H, FVector Heading, const FCountyPosition& Last, FVector Position)
    {
        FCountyPosition Road;
        if (EdgeIndex < 0 || Data.Samples.size() < 2 || (H.Kind != 1 && H.Kind != 2) ||
            Heading.ContainsNaN() || !(H.NZ > 1.e-8) || !FMath::IsFinite(H.S) ||
            !FMath::IsFinite(H.Offset)) return Road;
        if (Saddle::IsNetwork()) return MapCContact::Footprint(Data,H,Heading,Last,Position);
        const bool Branch=!Saddle::Enabled() && H.Road==FireTowerData::WO;
        const auto& Axis=Branch ? FireTower::Spur():Data;
        if (Branch && (Axis.Samples.empty() || FireTower::SpurEdge()==INDEX_NONE)) return Road;
        Road.Edge = Branch ? FireTower::SpurEdge():EdgeIndex;
        Road.D = FMath::Clamp(H.S, 0., Axis.Samples.back().S);
        Road.RoadId=H.Road; Road.MaterialId=uint8(H.Kind);
        Road.SurfaceRole=H.Role; Road.Recovery=H.Recovery;
        Road.Offset = H.Offset;
        Road.Z = H.Z;
        const auto K = Axis.At(Road.D);
        FVector F = Heading.GetSafeNormal2D();
        const int32 Previous = Last.bValid && Last.Edge == Road.Edge && Last.Direction < 0 ? -1 : 1;
        if (F.IsNearlyZero()) F = FVector(K.TX * Previous, K.TY * Previous, 0.);
        const double Along = K.TX * F.X + K.TY * F.Y;
        Road.Direction = FMath::Abs(Along) < .1 ? Previous : (Along < 0. ? -1 : 1);
        // dz/ds in the actual horizontal travel direction, including crossfall.
        // Applying Direction again would invert the descent a second time.
        Road.Grade = -(H.NX * F.X + H.NY * F.Y) / H.NZ;
        Road.bValid = true;
        return Road;
    }

    inline uint32 Access(FireTowerData::Hit& H,FVector P)
    {
        const uint32 Kind=Saddle::AccessAt(H.FaceIndex,P.X,P.Y,H.Z,H.NX,H.NY,H.NZ);
        if (Kind && !H.Recovery)
        {
            if (Kind==8)
            {
                H.Role=0;
                H.Kind=0;
                return 0;
            }
            H.Kind=Kind==2 ? 2 : 1;
            H.Role=FireTowerData::Cap;
        }
        return Kind;
    }
    inline FCountyPosition Locate(const FireTowerData::Mesh& Data, int32 EdgeIndex,
        FVector P, FVector Heading, const FCountyPosition& Last, bool bFootprint = false)
    {
        FireTowerData::Hit H{};
        if (P.ContainsNaN() || !Data.Query(P.X, P.Y, H, P.Z) ||
            (!bFootprint && FMath::Abs(P.Z - H.Z) > 1.5)) return {};
        const uint32 Surface=Access(H,P);
        auto Site=Footprint(Data, EdgeIndex, H, Heading, Last, P);
        if (Surface) Site.MaterialId=uint8(Surface);
        return Site;
    }

    inline CountySurface::FHit Probe(const FireTowerData::Mesh& Data, int32 EdgeIndex,
        FVector P, FVector Heading, const FCountyPosition& Last)
    {
        using Kind = CountySurface::EKind;
        CountySurface::FHit Out;
        Out.Kind = Kind::Outside;
        FireTowerData::Hit H{};
        if (EdgeIndex < 0 || P.ContainsNaN() || Heading.ContainsNaN() ||
            !Data.Query(P.X, P.Y, H, P.Z) || !FMath::IsFinite(H.Z) || !(H.NZ > 1.e-8))
            return Out;
        const uint32 Finish=Access(H,P);
        const FVector N(H.NX, H.NY, H.NZ);
        if (N.ContainsNaN()) return Out;
        // Only a clipped private gravel patch on existing soft ground.
        // Keep face ownership, road identity, normals, height and recovery.
        const bool Drive=H.Kind==0 && Saddle::OnPrivateDrive(P.X,P.Y);
        // H1's private clay triangles carry the same material code as soft
        // verges. Limit compacted dirt grip to the surveyed stadium ring.
        static const bool OpenOval=FParse::Param(FCommandLine::Get(),TEXT("ValleyLife"));
        bool Clay=false;
        if (OpenOval && H.Kind==3 && H.Role==6 && FMath::Abs(P.Y-4295.)<42.)
        {
            const double X=FMath::Max(0.,FMath::Abs(P.X-5880.)-44.035);
            const double D2=X*X+FMath::Square(P.Y-4295.);
            Clay=D2>=30.*30. && D2<=42.*42.;
        }
        switch (Drive || Clay ? 2 : H.Kind)
        {
            case 1: Out.Kind = Kind::Asphalt; Out.Grip = 1.; break;
            case 2: Out.Kind = Kind::Gravel;  Out.Grip = .66; break;
            case 0: Out.Kind = Kind::Grass;   Out.Grip = .40; break;
            // EKind has no rock. Treat exposed cut slopes as rough off-road
            // ground for this ride. The renderer can still draw rock.
            case 3: Out.Kind = Kind::Grass;   Out.Grip = .40; break;
            default: return Out;
        }
        Out.Z = H.Z;
        Out.Normal = N.GetSafeNormal();
        Out.Road = Footprint(Data, EdgeIndex, H, Heading, Last, P);
        if (Drive || Clay) Out.Road.MaterialId=2;
        if (Finish) Out.Road.MaterialId=uint8(Finish);
#if WITH_EDITOR
        Out.WitnessFace = int32(H.FaceIndex);
#endif
        // Solid here only means there is a surface below this XY. Keep the
        // actual gap for StepLive, wheel reach, ledges and free-flight physics.
        Out.bValid = true;
        return Out;
    }

    // Distance always means station measured from the fork. Keep both wheels
    // on the mesh even if a caller supplies an endpoint or an out-of-range S.
    inline bool Spawn(const FireTowerData::Mesh& Data, int32 EdgeIndex,
        double Distance, int32 Direction, FTransform& Out)
    {
        if (EdgeIndex < 0 || Data.Samples.size() < 2 || Data.Samples.back().S < 24. ||
            !FMath::IsFinite(Distance) || (Direction != 1 && Direction != -1)) return false;
        if (Saddle::IsNetwork()) return MapCContact::Spawn(Data,Distance,Direction,Out);
        const double S = Saddle::Enabled() ? FMath::Clamp(Distance,Saddle::MinStation()+2.,Saddle::MaxStation()-2.) :
            FMath::Clamp(Distance, 2., Data.Samples.back().S - 2.);
        const auto K = Data.At(S);
        const FVector F(K.TX * Direction, K.TY * Direction, 0.);
        const FVector Right(-F.Y, F.X, 0.);
        FVector P = FVector(K.X, K.Y, K.Z) + Right * (Saddle::Enabled() ? .85 : 1.75);
        const auto Ground = Probe(Data, EdgeIndex, P, F, FCountyPosition{});
        if (!Ground.bValid || Ground.Kind != (Saddle::Enabled() ? CountySurface::EKind::Gravel : CountySurface::EKind::Asphalt) ||
            !Ground.Road.bValid || FMath::Abs(Ground.Road.D - S) > .5) return false;
        P.Z = Ground.Z + .96;
        const FVector Forward(F.X, F.Y, Ground.Road.Grade);
        Out = FTransform(Forward.Rotation(), P * 100.);
        return true;
    }

    inline bool Start(const FireTowerData::Mesh& Data, int32 EdgeIndex,
        FTransform& Out, int32 Direction = 1)
    {
        if (Data.Samples.size() < 2) return false;
        return Spawn(Data, EdgeIndex, Saddle::Enabled() ? Saddle::StartStation(Direction) : Direction < 0 ? Data.Samples.back().S - 12. : 12.,
            Direction, Out);
    }
}
