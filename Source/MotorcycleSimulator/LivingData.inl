// Inside Saddle. The immutable guest layers belong to a single editor -game world.
// Contact, grass and rendering all address the same district in east/south metres.
namespace LivingData
{
    struct FTile
    {
        uint8 Ground[32*32]{};
        TArray<int32> Drives;
    };
    static TMap<FIntPoint,FTile> Tiles;
    static TArray<FVector> Drives;
    static TArray<FVector3f> Rows;
    static TArray<FLivingPart> Parts;
    static bool Ready=false;
    static FIntPoint Cell(double X,double Y)
    {
        return {int32(FMath::FloorToInt(X/64.)),int32(FMath::FloorToInt(Y/64.))};
    }
    static bool Load()
    {
        Ready=false;
        Tiles.Reset(); Drives.Reset(); Rows.Reset(); Parts.Reset();
        FString Root;
        if (!FParse::Value(FCommandLine::Get(),TEXT("LivingData="),Root)) return false;
        const TCHAR* Files[]={TEXT("Surface.bin"),TEXT("Parish.txt"),TEXT("Roads01.txt"),
                              TEXT("Parts.bin"),TEXT("Drive.bin"),TEXT("Rows.bin"),TEXT("Cover.bin")};
        TArray<FString> Checks;
        if (!FFileHelper::LoadFileToStringArray(Checks,*(Root/TEXT("County.txt"))) ||
            Checks.Num()!=UE_ARRAY_COUNT(Files)) return false;
        for (int32 I=0;I<Checks.Num();++I)
        {
            TArray<FString> Tokens;
            TArray<uint8> Data;
            uint32 Expected;
            if (Checks[I].ParseIntoArrayWS(Tokens)!=2 || Tokens[0]!=Files[I] ||
                !LexTryParseString(Expected,*Tokens[1]) ||
                !FFileHelper::LoadFileToArray(Data,*((I<3 ? Directory():Root)/Files[I])) ||
                !Data.Num() || FCrc::MemCrc32(Data.GetData(),Data.Num())!=Expected)
            {
                UE_LOG(LogTemp,Error,TEXT("LivingCounty01 mismatched input %s"),Files[I]);
                return false;
            }
            if (I<3) continue;
            if (I==3)
            {
                static_assert(sizeof(FLivingPart)==32);
                if (Data.Num()%32) return false;
                Parts.SetNumUninitialized(Data.Num()/32);
                FMemory::Memcpy(Parts.GetData(),Data.GetData(),Data.Num());
                for (const auto& P:Parts)
                    if (!(P.Kind>=0 && P.Kind<=12 && FMath::Abs(P.X)<=12000 && FMath::Abs(P.Y)<=12000 &&
                          FMath::IsNearlyEqual(P.DX*P.DX+P.DY*P.DY,1.f,.001f))) return false;
            }
            if (I==4)
            {
                static_assert(sizeof(FVector)==24);
                if (Data.Num()%72) return false;
                Drives.SetNumUninitialized(Data.Num()/24);
                FMemory::Memcpy(Drives.GetData(),Data.GetData(),Data.Num());
                for (int32 J=0;J<Drives.Num();J+=3)
                {
                    FBox Box(ForceInit);
                    for (int32 K=0;K<3;++K)
                    {
                        if (Drives[J+K].ContainsNaN() || Drives[J+K].GetAbsMax()>12001.) return false;
                        Box+=Drives[J+K];
                    }
                    if (Box.GetSize().GetMax()>60.) return false;
                    const FIntPoint A=Cell(Box.Min.X,Box.Min.Y),B=Cell(Box.Max.X,Box.Max.Y);
                    for (int32 X=A.X;X<=B.X;++X)
                        for (int32 Y=A.Y;Y<=B.Y;++Y)
                            Tiles.FindOrAdd(FIntPoint(X,Y)).Drives.Add(J);
                }
            }
            if (I>=5)
            {
                static_assert(sizeof(FVector3f)==12);
                if (Data.Num()%12) return false;
                TArray<FVector3f> Values;
                Values.SetNumUninitialized(Data.Num()/12);
                FMemory::Memcpy(Values.GetData(),Data.GetData(),Data.Num());
                if (I==5)
                {
                    for (const FVector3f& V:Values)
                        if (V.ContainsNaN() || V.GetAbsMax()>12001.f || V.Z<1000.f || V.Z>=7000.f) return false;
                    Rows=MoveTemp(Values);
                }
                else for (const FVector3f& V:Values)
                {
                    if (V.ContainsNaN() || V.GetAbsMax()>6001.f || V.Z<1.f || V.Z>8.f) return false;
                    const auto Addr=Cell(V.X*2.,V.Y*2.);
                    Tiles.FindOrAdd(Addr).Ground[(int32(V.X)&31)+32*(int32(V.Y)&31)]=uint8(V.Z);
                }
            }
        }
        Ready=true;
        UE_LOG(LogTemp,Display,TEXT("LivingCounty01 loaded parts=%d driveTriangles=%d rowGroups=%d backingKiB=%lld"),
            Parts.Num(),Drives.Num()/3,Rows.Num(),int64((Tiles.GetAllocatedSize()+Parts.GetAllocatedSize()+Drives.GetAllocatedSize()+Rows.GetAllocatedSize())/1024));
        return true;
    }
}
bool LivingCounty() {return LivingData::Ready;}
const TArray<FLivingPart>& LivingParts() {return LivingData::Parts;}
const TArray<FVector3f>& LivingRowsData() {return LivingData::Rows;}
const TArray<FVector>& LivingGravel() {return LivingData::Drives;}

uint8 LivingUse(double X,double Y)
{
    if (LivingData::Ready)
        if (const auto* Tile=LivingData::Tiles.Find(LivingData::Cell(X,Y)))
            return Tile->Ground[(FMath::FloorToInt(X*.5)&31)+32*(FMath::FloorToInt(Y*.5)&31)];
    return 0;
}
bool OnPrivateDrive(double X,double Y)
{
    if (!LivingData::Ready) return false;
    const auto* Tile=LivingData::Tiles.Find(LivingData::Cell(X,Y));
    if (!Tile) return false;
    auto Edge=[X,Y](const FVector& A,const FVector& B)
    {
        return (B.X-A.X)*(Y-A.Y)-(B.Y-A.Y)*(X-A.X);
    };
    for (const int32 I:Tile->Drives)
    {
        const FVector* V=&LivingData::Drives[I];
        if (Edge(V[0],V[1])>=-1.e-8 && Edge(V[1],V[2])>=-1.e-8 && Edge(V[2],V[0])>=-1.e-8) return true;
    }
    return false;
}
