// Local Roads 01 geometry. Triangles are visual receivers only, grouped into the
// existing 160 m landscape tiles. Never cook them or insert them in Saddle contact.
namespace RoadsPaint
{
    static void Build(FFlintScene& S)
    {
        TArray<uint8> File;
        constexpr int32 Size=13*sizeof(float);
        if (!FFileHelper::LoadFileToArray(File,*(Saddle::Directory()/(FParse::Param(FCommandLine::Get(),TEXT("Hemingway01")) ? (FParse::Param(FCommandLine::Get(),TEXT("Town02")) ? (FParse::Param(FCommandLine::Get(),TEXT("Town03")) ? TEXT("Town03/Paint.bin") : TEXT("Town02/Paint.bin")) : TEXT("HR/Paint.bin")) : TEXT("RoadsPaint.bin")))) ||
            File.Num()<=8 || File.Num()>Size*500000 || (File.Num()-8)%Size ||
            FMemory::Memcmp(File.GetData(),"ROADS01P",8)!=0)
        {
            UE_LOG(LogTemp,Error,TEXT("Roads01 missing or invalid paint"));
            return;
        }
        TGuardValue<ECountyLayer> Finish(S.Layer,ECountyLayer::Base);
        TGuardValue<bool> Shadow(S.bCastLandscapeShadows,false);
        int32 White=0,Yellow=0;
        for (int32 I=8;I<File.Num();I+=Size)
        {
            float P[13];
            FMemory::Memcpy(P,File.GetData()+I,Size);
            for (float V:P)
            {
                if (!FMath::IsFinite(V) || FMath::Abs(V)>20000.f)
                {
                    UE_LOG(LogTemp,Error,TEXT("Roads01 invalid paint vertex"));
                    return;
                }
            }
            // A 4 mm render-only lift keeps the painted film above the receiving
            // plane after the ESU-to-centimetre conversion at the south end of the map.
            auto At=[&](int32 K){ return FVector(P[K],P[K+1],double(P[K+2])+.004); };
            const bool Edge=P[12]>0.f;
            const FLinearColor Tint=Edge ? FLinearColor(.81f,.79f,.72f):FLinearColor(.97f,.53f,.036f);
            S.Quad(At(0),At(3),At(6),At(9),Tint*FMath::Abs(P[12]));
            if (Edge) ++White;
            else ++Yellow;
        }
        UE_LOG(LogTemp,Display,TEXT("Roads01 paint yellow=%d white=%d material=Base contact=0"),Yellow,White);
    }
}
