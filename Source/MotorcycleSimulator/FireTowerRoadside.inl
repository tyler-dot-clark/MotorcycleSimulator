#pragma once
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

// Include after FlintScene.h and FireTowerMesh.h. Optional first-pass scenery.
// Generated once per scene. The terrain seam at 5.35 m supplies signed relief.
// These are art heuristics for this specific virtual mountain.
namespace FireTowerBridge
{
    struct RoadsideStats
    {
        int32 Rails = 0, Walls = 0;
        double RailMetres = 0., WallMetres = 0.;
#if WITH_DEV_AUTOMATION_TESTS
        struct FRun
        {
            FVector Start;
            int32 Side, Begin, End;
            bool bWall;
        };
        TArray<FRun> Runs;
#endif
    };

    inline RoadsideStats BuildRoadside(FFlintScene& S, const FireTowerData::Mesh& Data)
    {
        RoadsideStats Stats;
        const SIZE_T N = Data.Samples.size(), Stride = Data.Offsets.size();
        const bool bPieces = !Data.Tiles.empty();
        if (N < 64 || Stride != 11) return Stats;
        if (bPieces ? (Data.RoadsideZ[0].size()!=N || Data.RoadsideZ[1].size()!=N)
                    : Data.Vertices.size()<N*(Stride+2)) return Stats;
#if WITH_DEV_AUTOMATION_TESTS
        const bool bAudit = FParse::Param(FCommandLine::Get(),TEXT("FireTowerM2Check"));
#endif
        TGuardValue<ECountyLayer> Restore(S.Layer, ECountyLayer::Metal);
        const FLinearColor Zinc(.239f,.253f,.258f), Post(.143f,.153f,.154f);
        const FLinearColor Face(.195f,.196f,.174f), Cap(.261f,.266f,.251f);
        const FLinearColor Reflector(.97f,.51f,.055f), Joint(.063f,.067f,.059f);
        for (int32 Side : {-1,1})
        {
            // Follow a continuous survey on both sides. Cutting a run at the
            // grid would introduce extra end posts and reset the panel rhythm.
            const SIZE_T Seam = bPieces ? 0 : Data.RowStart(std::uint32_t(N)) + (Side > 0 ? N : 0);
            auto Edge = [&](SIZE_T I, double Offset, double Height)
            {
                const auto& K = Data.Samples[I];
                return FVector(K.X - Side * K.TY * Offset, K.Y + Side * K.TX * Offset,
                               K.Z - .03 + Height);
            };
            auto Rise = [&](SIZE_T I)
            {
                const double Z = bPieces ? Data.RoadsideZ[Side>0 ? 1 : 0][I] : Data.Vertices[Seam + I].Z;
                return Z - Data.Samples[I].Z + .03;
            };
            auto Along = [&](SIZE_T J)
            {
                const auto& K=Data.Samples[J];
                return FVector(K.TX,K.TY,0.);
            };
            // Combine contiguous exposures. Demand a stronger peak than the end
            // threshold to avoid short isolated pieces and a fully fenced road.
            for (bool bWall : {false,true})
            {
                auto Relief = [&](SIZE_T I) { return (bWall ? 1. : -1.) * Rise(I); };
                const double Shoulder = bWall ? 1.85 : 1.05;
                const double Trigger = bWall ? 3.05 : 2.40;
                const SIZE_T Stop = N - 22;
                SIZE_T I = 22;
                while (I < Stop)
                {
                    if (Relief(I) < Shoulder) { ++I; continue; }
                    const SIZE_T Begin = I;
                    double Peak = 0.;
                    while (I < Stop && Relief(I) >= Shoulder)
                    {
                        Peak = (std::max)(Peak, Relief(I));
                        ++I;
                    }
                    const SIZE_T End = I - 1;
                    const double Length = Data.Samples[End].S - Data.Samples[Begin].S;
                    if (Peak < Trigger || Length < 14.) continue;
#if WITH_DEV_AUTOMATION_TESTS
                    if (bAudit) Stats.Runs.Add(RoadsideStats::FRun{
                        Edge(Begin,bWall ? 4.40 : 4.025,0.),Side,int32(Begin),int32(End),bWall});
#endif

                    if (bWall)
                    {
                        ++Stats.Walls;
                        Stats.WallMetres += Length;
                        S.Layer = ECountyLayer::Concrete;
                        // One panel per metre, embedded toe, coping above. Keep
                        // the sloping mesh underneath for wheel and ground probes.
                        auto Top = [&](SIZE_T J)
                        {
                            const double Run = (std::min)(Data.Samples[J].S - Data.Samples[Begin].S,
                                                          Data.Samples[End].S - Data.Samples[J].S);
                            return (.40 + .60 * (std::min)(Run / 5.,1.)) * Rise(J) + .08;
                        };
                        for (SIZE_T J = Begin; J < End; ++J)
                        {
                            const double A = Top(J), B = Top(J+1);
                            const double Mid = .25 * (A+B) - .105;
                            const SIZE_T Panel=(J-Begin)/5;
                            const float Age=.87f+.045f*float((Panel*7+Begin)%5);
                            S.Beam(Edge(J,4.40,Mid), Edge(J+1,4.40,Mid), .30,
                                   .5*(A+B)+.29, Face*Age, true, ECountyLayer::Concrete);
                            // Cover the small stair-step at each panel join on a rising cut.
                            const double Lip=.18+(std::min)(.18,std::abs(A-B));
                            S.Beam(Edge(J,4.40,A+.04), Edge(J+1,4.40,B+.04), .37, Lip, Cap);
                            // Damp foot, recessed joint lines and iron drain mouths.
                            // Cosmetic details sit on the face of the original collider.
                            const double Tide=.23+.062*std::sin(.071*J);
                            S.Beam(Edge(J,4.25,Tide*.5),Edge(J+1,4.25,Tide*.5),.021,Tide+.04,
                                   FLinearColor(.104f,.119f,.086f));
                            if ((J-Begin)%5==0)
                                S.Box(Edge(J,4.247,A*.5),FVector(.039,.035,A),Joint,Along(J).Rotation().Yaw);
                            if ((J-Begin)%5==2)
                            {
                                const double Height=.43+.034*std::cos(.11*J);
                                S.Rod(Edge(J,4.26,Height),Edge(J,4.214,Height),.075,Joint);
                                S.Rod(Edge(J,4.217,Height),Edge(J,4.208,Height),.046,FLinearColor(.011f,.013f,.010f));
                                S.Box(Edge(J,4.242,Height*.49),FVector(.085,.019,Height),
                                      FLinearColor(.079f,.081f,.058f),Along(J).Rotation().Yaw);
                            }
                        }
                    }
                    else
                    {
                        ++Stats.Rails;
                        Stats.RailMetres += Length;
                        // Use cool galvanized steel here. The default county metal
                        // finish is a sheet of oxidized iron for farm buildings.
                        S.Layer = ECountyLayer::Base;
                        for (SIZE_T J = Begin; J <= End; ++J)
                        {
                            if (J < End)
                            {
                                S.Beam(Edge(J,4.025,.62), Edge(J+1,4.025,.62), .125,
                                       .302, Zinc, true, ECountyLayer::Metal);
                                // Four folds on the traffic side of the original
                                // safety envelope. Shared edges stay welded in bends.
                                constexpr double Rib[]={3.96,3.914,3.96,3.914,3.96};
                                for (int32 K=0;K<4;++K)
                                {
                                    const double Z=.469+.0755*K;
                                    const SIZE_T U=Side>0 ? J:J+1, V=Side>0 ? J+1:J;
                                    S.Quad(Edge(U,Rib[K],Z),Edge(V,Rib[K],Z),
                                           Edge(V,Rib[K+1],Z+.0755),Edge(U,Rib[K+1],Z+.0755),
                                           Zinc*((K%2) ? 1.33f : .79f));
                                }
                            }
                            if ((J-Begin) % 3 == 0 || J == End)
                            {
                                S.Box(Edge(J,4.14,.324), FVector(.106,.106,.816),
                                      Post, 0., true, ECountyLayer::Metal);
                                S.Rod(Edge(J,3.965,.62),Edge(J,3.933,.62),.025,Joint);
                            }
                            if ((J-Begin) % 12 == 0 || J == End)
                            {
                                const double Yaw=Along(J).Rotation().Yaw;
                                S.Box(Edge(J,4.07,.818),FVector(.059,.126,.16),Post,Yaw);
                                S.Box(Edge(J,4.07,.835),FVector(.066,.094,.089),Reflector,Yaw);
                            }
                        }
                    }
                }
            }
        }
        return Stats;
    }
}
