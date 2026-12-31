// SG004 attributes on the candidate's conformed mesh. No overlay sheet or collider.
namespace GapClay
{
    struct FMask { float Dust,Polish,Drag,Crescent,Chalk; };
    struct FRecord { uint32 Id; FMask Mask; };
    static_assert(sizeof(FRecord)==24);

    static void Read(TMap<uint32,FMask>& Result, size_t VertexCount)
    {
        if (!FParse::Param(FCommandLine::Get(),TEXT("GapCombined"))) return;
        TArray<uint8> Bytes;
        const FString File=Saddle::Directory()/TEXT("GapMasks.bin");
        uint32 N=0,CRC=0;
        if (FFileHelper::LoadFileToArray(Bytes,*File) && Bytes.Num()>=16 &&
            !FMemory::Memcmp(Bytes.GetData(),"GAPMASK1",8))
        {
            FMemory::Memcpy(&N,Bytes.GetData()+8,4);
            FMemory::Memcpy(&CRC,Bytes.GetData()+12,4);
        }
        if (!N || 16+uint64(N)*sizeof(FRecord)!=uint64(Bytes.Num()) ||
            FCrc::MemCrc32(Bytes.GetData()+16,Bytes.Num()-16)!=CRC)
        {
            UE_LOG(LogTemp,Error,TEXT("GapClay invalid attribute file"));
            return;
        }
        Result.Reserve(N);
        for (uint32 I=0;I<N;++I)
        {
            FRecord Record;
            FMemory::Memcpy(&Record,Bytes.GetData()+16+I*sizeof(FRecord),sizeof(FRecord));
            const auto& A=Record.Mask;
            if (Record.Id>=VertexCount || Result.Contains(Record.Id) ||
                !FMath::IsFinite(A.Dust+A.Polish+A.Drag+A.Crescent+A.Chalk))
            {
                Result.Reset();
                UE_LOG(LogTemp,Error,TEXT("GapClay invalid vertex %u"),Record.Id);
                return;
            }
            Result.Add(Record.Id,A);
        }
        UE_LOG(LogTemp,Display,TEXT("GapClay transferred %u vertices crc=%u"),N,CRC);
    }
    static void Apply(const FMask& Mask,FProcMeshVertex& V,double Noise)
    {
        // The county aggregate uses vertex tint. Keep its existing lighting and UV scale.
        const float Value=float(.84+.24*Noise)+.36f*Mask.Dust-.27f*Mask.Drag-.16f*Mask.Polish;
        FLinearColor Tint=FLinearColor(.365f,.123f,.054f)*Value;
        Tint=FMath::Lerp(Tint,FLinearColor(.246f,.127f,.061f),FMath::Clamp(Mask.Crescent,0.f,1.f));
        Tint=FMath::Lerp(Tint,FLinearColor(.76f,.69f,.56f),FMath::Clamp(Mask.Chalk,0.f,1.f));
        V.Color=Tint.ToFColor(true);
        V.UV1=FVector2D::ZeroVector;
    }
}
