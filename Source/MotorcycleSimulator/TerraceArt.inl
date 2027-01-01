// TM01 | private static site fittings, optional measured studies and independent obstacle layer.
// Engine metres (east, south, up). No actor ticks, LOD swaps, wheel contact or service state.
namespace TerraceArt
{
    static void Build(FFlintScene& S)
    {
        if (!ValleyLand::Enabled() || !FParse::Param(FCommandLine::Get(),TEXT("Miltown"))) return;
        TArray<FString> Lines;
        if (!FFileHelper::LoadFileToStringArray(Lines,*(Saddle::Directory()/(FParse::Param(FCommandLine::Get(),TEXT("Circle02")) ? (FParse::Param(FCommandLine::Get(),TEXT("Hemingway01")) ? (FParse::Param(FCommandLine::Get(),TEXT("Civic01")) ? (FParse::Param(FCommandLine::Get(),TEXT("Park01")) ? (FParse::Param(FCommandLine::Get(),TEXT("Town02")) ? (FParse::Param(FCommandLine::Get(),TEXT("Town03")) ? TEXT("Town03/Sites.txt") : TEXT("Town02/Sites.txt")) : TEXT("HR/ParkSites.txt")) : TEXT("HR/CivicSites.txt")) : TEXT("HR/Sites.txt")) : TEXT("Circle02/TMProxy.txt")) : TEXT("TMProxy.txt")))))
        {
            UE_LOG(LogTemp,Warning,TEXT("TM01 no site fittings"));
            return;
        }
        TGuardValue<ECountyLayer> Finish(S.Layer,ECountyLayer::Base);
        int32 Obstacles=0;
        for (const FString& Line : Lines)
        {
            TArray<FString> W;
            if (Line.ParseIntoArrayWS(W)!=13 || W[0].Len()!=1)
            {
                UE_LOG(LogTemp,Error,TEXT("TM01 invalid fitting record"));
                continue;
            }
            const auto N=[&](int32 I){ return FCString::Atod(*W[I]); };
            const FVector A(N(1),N(2),N(3)),B(N(4),N(5),N(6));
            const FLinearColor Paint{float(N(9)),float(N(10)),float(N(11))};
            const auto Surface=W[12]==TEXT("wood")?ECountyLayer::Wood:
                W[12]==TEXT("concrete")?ECountyLayer::Concrete:ECountyLayer::Metal;
            switch (W[0][0])
            {
            case 'w':
                // Flush footways fitted to individual receiver faces. W12 names the finish.
                if (FParse::Param(FCommandLine::Get(),TEXT("Hemingway01")))
                {
                    TGuardValue<ECountyLayer> Flat(S.Layer,ECountyLayer::Base);
                    S.Tri(A,B,FVector(N(7),N(8),N(11)),FLinearColor(float(N(9)),float(N(10)),float(FCString::Atod(*W[12]))));
                }
                break;
            case 'p':
                // Non-colliding mulch triangles clipped to the terrain sheet.
                if (FParse::Param(FCommandLine::Get(),TEXT("WestBank01")))
                    S.Tri(A,B,FVector(N(7),N(8),N(11)),FLinearColor(float(N(9)),float(N(10)),.013f));
                break;
            case 't':
                if (FParse::Param(FCommandLine::Get(),TEXT("WestBank01")))
                    S.Text(A,N(7),N(8),W[12].Replace(TEXT("_"),TEXT(" ")),Paint,N(4));
                break;
            case 'b': S.Box(A,B,Paint,N(7)); break;
            case 'm': S.Beam(A,B,N(7),N(8),Paint); break;
            case 'r': S.Rod(A,B,N(7),Paint); break;
            case 'o': S.Obstacle(A,B,N(7),Surface); ++Obstacles; break;
            default: UE_LOG(LogTemp,Error,TEXT("TM01 unknown fitting type")); break;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("TM01 site fittings=%d obstacle boxes=%d"),Lines.Num()-Obstacles,Obstacles);
    }
}
