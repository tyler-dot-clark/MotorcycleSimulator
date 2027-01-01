// TM01 | private static site fittings, optional measured studies and independent obstacle layer.
// Engine metres (east, south, up). No actor ticks, LOD swaps, wheel contact or service state.
namespace TerraceArt
{
    static void Build(FFlintScene& S)
    {
        if (!ValleyLand::Enabled() || !FParse::Param(FCommandLine::Get(),TEXT("Miltown"))) return;
        TArray<FString> Lines;
        if (!FFileHelper::LoadFileToStringArray(Lines,*(Saddle::Directory()/TEXT("TMProxy.txt"))))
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
