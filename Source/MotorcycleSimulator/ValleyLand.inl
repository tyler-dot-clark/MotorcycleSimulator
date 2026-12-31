// Sparse 2 m cells. Unknown ground always uses the existing Living County recipe.
namespace ValleyLand
{
    static bool Enabled()
    {
        static const bool Live=FParse::Param(FCommandLine::Get(),TEXT("ValleyLife")) &&
            FParse::Param(FCommandLine::Get(),TEXT("GapCombined")) && FApp::IsGame();
        return Live;
    }
    static bool Farm=false;
    static bool Crops=false;
    static TMap<FIntPoint,uint8> Cover;
    static void Read()
    {
        if (!Enabled()) return;
        TArray<uint8> Bytes;
        if (!FFileHelper::LoadFileToArray(Bytes,*(Saddle::Directory()/TEXT("ValleyLand.bin"))) ||
            Bytes.IsEmpty() || Bytes.Num()%12)
        {
            UE_LOG(LogTemp,Error,TEXT("ValleyLife missing cover"));
            return;
        }
        Cover.Empty(Bytes.Num()/12);
        for (int32 I=0;I<Bytes.Num();I+=12)
        {
            int32 Cell[3];
            FMemory::Memcpy(Cell,Bytes.GetData()+I,12);
            Cover.Add(FIntPoint(Cell[0],Cell[1]),uint8(Cell[2]));
        }
        UE_LOG(LogTemp,Display,TEXT("ValleyLife ground=%d"),Cover.Num());
    }
    uint8 Use(double X,double Y)
    {
        return Cover.IsEmpty()?0:Cover.FindRef(FIntPoint(FMath::FloorToInt(X*.5),FMath::FloorToInt(Y*.5)));
    }
    static void Tint(FVector P,FLinearColor& C,double V)
    {
        uint8 K=Use(P.X,P.Y);
        if (!K || K>6 || (Enabled() && (K==2 || K==3))) return;
        static const FLinearColor Tone[]={{0,0,0},{.157f,.207f,.066f},{.225f,.199f,.077f},
            {.129f,.198f,.046f},{.206f,.151f,.094f},{.101f,.163f,.041f},{.238f,.19f,.129f}};
        const double Strip=K==2 ? .091*FMath::Sin(P.X*.782+P.Y*1.119) : .025*FMath::Sin(P.X*.52-P.Y*.3);
        C=FMath::Lerp(C,Tone[K]*float(.855+.29*V+Strip),.79f);
    }
}
namespace ValleyVerge
{
    enum : uint32 { SealBoundary=1, AxisWear=2 };
    struct FSample { uint32 Index; float Distance,Blend,Wear,Influence; uint32 Flags; };
    static_assert(sizeof(FSample)==24);
    using FSet=TMap<uint32,FSample>;
    static void Read(FSet& Out,size_t VertexCount)
    {
        if (!ValleyLand::Enabled()) return;
        TArray<uint8> Bytes;
        uint32 Count=0,CRC=0,Stride=0;
        if (FFileHelper::LoadFileToArray(Bytes,*(Saddle::Directory()/TEXT("ValleyVerge.bin"))) &&
            Bytes.Num()>=16)
        {
            if (FMemory::Memcmp(Bytes.GetData(),"VERGE001",8)==0) Stride=20;
            else if (FMemory::Memcmp(Bytes.GetData(),"VERGE002",8)==0) Stride=sizeof(FSample);
            FMemory::Memcpy(&Count,Bytes.GetData()+8,4);
            FMemory::Memcpy(&CRC,Bytes.GetData()+12,4);
        }
        if (!Stride || !Count || Count>VertexCount || 16+uint64(Count)*Stride!=uint64(Bytes.Num()) ||
            FCrc::MemCrc32(Bytes.GetData()+16,Bytes.Num()-16)!=CRC)
        {
            UE_LOG(LogTemp,Error,TEXT("ValleyLife apron check failed"));
            return;
        }
        Out.Reserve(Count);
        for (uint32 I=0;I<Count;++I)
        {
            FSample Row{};
            FMemory::Memcpy(&Row,Bytes.GetData()+16+Stride*I,Stride);
            if (Row.Index>=VertexCount || Row.Flags>3 || !(FMath::Abs(Row.Distance)<=3. && Row.Influence>0. && Row.Influence<=1. &&
                Row.Blend>=0. && Row.Blend<=1. && Row.Wear>=0. && Row.Wear<=1.))
            {
                Out.Reset();
                UE_LOG(LogTemp,Error,TEXT("ValleyLife bad apron record %u"),I);
                return;
            }
            Out.Add(Row.Index,Row);
        }
        UE_LOG(LogTemp,Display,TEXT("ValleyLife blended apron samples=%d crc=%u"),Out.Num(),CRC);
    }
    static void Apply(FProcMeshVertex& V,const FSample& R,bool Loose,bool Sealed)
    {
        // Both batches meet at the same zero of the aggregate chip mask.
        // Keep the paved side's offset, width, wheel tracks and lane paint.
        const bool Joint=(R.Flags&SealBoundary)!=0;
        if (Sealed)
        {
            if (Joint) V.UV2.X=0.;
            return;
        }
        // One distance and one weight on both sides of a gravel/grass seam.
        // No internal turf ring at a join between lane, shoulder and parking.
        const double Mix=R.Influence;
        V.UV3=FMath::Lerp(V.UV3,FVector2D(R.Distance,R.Blend),Mix);
        if (!Loose) return;
        // A centre/edge-only half lane has no intermediate tyre vertices.
        // Keep its per-pixel wear function outside detailed turn geometry.
        if (R.Flags&AxisWear)
        {
            if (Joint) V.UV2.X=0.;
            return;
        }
        // The loose terminal encoding in M_LaneAggregate is independent of
        // station coordinates. Preserve the original wear outside this district.
        V.UV1=FMath::Lerp(V.UV1,FVector2D::ZeroVector,Mix);
        V.UV2=FMath::Lerp(V.UV2,FVector2D(Joint ? 0. : -4.,-1.-R.Wear),Mix);
    }
}
