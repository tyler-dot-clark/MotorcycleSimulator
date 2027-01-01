// The graph can change from road to court without crossing a material edge.
// Keep both draw batches on one continuous verge and tyre wear field.
namespace MillFinish
{
    struct FEntry
    {
        uint32 Index;
        float Depth, Verge, Joint, Wear, Amount;
    };
    static_assert(sizeof(FEntry)==24);
    using FTable=TMap<uint32,FEntry>;

    static bool Read(FTable& Table,size_t Vertices)
    {
        if (!FParse::Param(FCommandLine::Get(),TEXT("Miltown"))) return true;
        TArray<uint8> Data;
        if (!FFileHelper::LoadFileToArray(Data,*(Saddle::Directory()/TEXT("MillFinish.bin"))) ||
            Data.Num()<20 || FMemory::Memcmp(Data.GetData(),"MILLUV01",8)!=0) return false;
        uint32 H[3];
        FMemory::Memcpy(H,Data.GetData()+8,12);
        if (H[1]!=Vertices || !H[0] || H[0]>Vertices || 20+uint64(H[0])*sizeof(FEntry)!=uint64(Data.Num()) ||
            H[2]!=FCrc::MemCrc32(Data.GetData()+20,Data.Num()-20)) return false;
        Table.Reserve(H[0]);
        for (uint32 I=0;I<H[0];++I)
        {
            FEntry Row;
            FMemory::Memcpy(&Row,Data.GetData()+20+I*sizeof(Row),sizeof(Row));
            if (Row.Index>=Vertices || !(FMath::Abs(Row.Depth)<=2.f && Row.Verge>=0.f && Row.Verge<=1.f &&
                Row.Joint>=0.f && Row.Joint<=4.f && Row.Wear>=0.f && Row.Wear<=1.f &&
                Row.Amount>=0.f && Row.Amount<=1.f)) return false;
            Table.Add(Row.Index,Row);
        }
        UE_LOG(LogTemp,Display,TEXT("Miltown shared court finish samples=%d crc=%u"),Table.Num(),H[2]);
        return uint32(Table.Num())==H[0];
    }

    static void Apply(FProcMeshVertex& V,const FEntry& Row,uint32 SurfaceId)
    {
        if (SurfaceId>3) return;
        const double T=Row.Amount;
        V.UV3=FMath::Lerp(V.UV3,FVector2D(Row.Depth,Row.Verge),T);
        // Carry the identical verge coverage over the narrow earth strip.
        // Its soil contact and the outside grass retain independent bases.
        if (!SurfaceId || SurfaceId==3) return;
        // A road's lateral stripe would continue across its adjoining asphalt pad.
        // Gate dust by the true asphalt/gravel joint instead. Neutralise both
        // lane coordinates, including on the gravel shoulder shared with a pad.
        V.UV1=FMath::Lerp(V.UV1,FVector2D::ZeroVector,T);
        const FVector2D Finish=SurfaceId==1 ? FVector2D(Row.Joint,0.) : FVector2D(-Row.Joint,-1.-Row.Wear);
        V.UV2=FMath::Lerp(V.UV2,Finish,T);
    }
}
