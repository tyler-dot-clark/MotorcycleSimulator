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
    static FPowerNetwork Power;
    // POWER01 is independent of the original seven-file bake. Validate the whole
    // graph before making any node available to the scene.
    static bool ReadPower(const FString& Root,const FString& Path)
    {
        TArray<uint8> County,Raw;
        if (Path.IsEmpty() || FPaths::IsRelative(Path) ||
            !FFileHelper::LoadFileToArray(County,*(Root/TEXT("County.txt"))) ||
            !FFileHelper::LoadFileToArray(Raw,*Path) || Raw.IsEmpty() || Raw.Num()>8*1024*1024 ||
            Raw.Last()!='\n') return false;
        const int32 Offset=Raw.Find(uint8('\n'))+1;
        FString Text;
        FFileHelper::BufferToString(Text,Raw.GetData(),Raw.Num());
        TArray<FString> Lines,T;
        int32 N,M;
        uint32 BakeCRC,DataCRC;
        Text.ParseIntoArrayLines(Lines);
        if (!Offset || Lines.IsEmpty() || Lines[0].ParseIntoArrayWS(T)!=5 || T[0]!=TEXT("POWER01") ||
            !LexTryParseString(BakeCRC,*T[1]) || !LexTryParseString(DataCRC,*T[2]) ||
            !LexTryParseString(N,*T[3]) || !LexTryParseString(M,*T[4]) ||
            N<2 || N>40000 || M<1 || M>80000 || Lines.Num()!=1+N+M ||
            BakeCRC!=FCrc::MemCrc32(County.GetData(),County.Num()) ||
            DataCRC!=FCrc::MemCrc32(Raw.GetData()+Offset,Raw.Num()-Offset)) return false;

        FPowerNetwork ParsedPower;
        TMap<uint32,const FLivingPart*> Services;
        for (const auto& P:Parts)
        {
            if (P.Kind!=10) continue;
            if (!(P.Seed>=0 && P.Seed<=16777215) || Services.Contains(uint32(P.Seed))) return false;
            Services.Add(uint32(P.Seed),&P);
        }
        TMap<FString,int32> IDs;
        TArray<int32> Queue;
        TBitArray<> Fed(false,N);
        int32 Legacy=0;
        for (int32 I=0;I<N;++I)
        {
            FPowerNode V;
            if (Lines[I+1].ParseIntoArrayWS(T)!=9 || IDs.Contains(T[0]) ||
                !LexTryParseString(V.Kind,*T[1]) || V.Kind<0 || V.Kind>5 ||
                !LexTryParseString(V.Seed,*T[2]) || !LexTryParseString(V.P.X,*T[3]) ||
                !LexTryParseString(V.P.Y,*T[4]) || !LexTryParseString(V.P.Z,*T[5]) ||
                !LexTryParseString(V.H,*T[6]) || !LexTryParseString(V.Arm.X,*T[7]) ||
                !LexTryParseString(V.Arm.Y,*T[8]) || V.P.ContainsNaN() || V.P.GetAbsMax()>16000. ||
                V.Arm.ContainsNaN() || !(V.H>0. && V.H<=40.) ||
                (!V.IsMast() && (V.H<8.3 || !FMath::IsNearlyEqual(V.Arm.SizeSquared(),1.,.001)))) return false;
            if (V.Kind==1 || V.Kind==3)
            {
                const FLivingPart* Site=Services.FindRef(V.Seed);
                if (!Site) return false;
                const double D=V.IsMast() ? Site->W : 0.;
                if (FVector::Dist2D(V.P,FVector(Site->X+Site->DX*D,Site->Y+Site->DY*D,0.))>.05) return false;
                if (V.Kind==1) ++Legacy;
            }
            else if (V.Seed!=0) return false;
            if (V.Kind==2) { Queue.Add(I); Fed[I]=true; }
            IDs.Add(T[0],I);
            ParsedPower.Nodes.Add(V);
        }
        if (Legacy!=Services.Num() || Queue.Num()!=1 || M!=N-1) return false;
        TArray<TArray<int32>> Links;
        Links.SetNum(N);
        TSet<uint64> Pairs;
        for (int32 I=0;I<M;++I)
        {
            int32 Type;
            double Sag;
            if (Lines[1+N+I].ParseIntoArrayWS(T)!=4 || !LexTryParseString(Type,*T[2]) ||
                (Type!=0 && Type!=1) || !LexTryParseString(Sag,*T[3]) || !(Sag>0. && Sag<10.)) return false;
            const int32* A=IDs.Find(T[0]);
            const int32* B=IDs.Find(T[1]);
            if (!A || !B || *A==*B) return false;
            const uint64 Key=(uint64(FMath::Min(*A,*B))<<32)|uint64(FMath::Max(*A,*B));
            const auto& From=ParsedPower.Nodes[*A];
            const auto& To=ParsedPower.Nodes[*B];
            if (Pairs.Contains(Key) || From.IsMast() || To.IsMast()!=(Type==1) ||
                FVector::Dist2D(From.P,To.P)>85. || FVector::Dist2D(From.P,To.P)<.5 || (To.IsMast() && !Links[*B].IsEmpty())) return false;
            if (To.Kind==3 && (From.Kind!=1 || From.Seed!=To.Seed || !Services.Remove(To.Seed))) return false;
            Pairs.Add(Key);
            Links[*A].Add(*B);
            Links[*B].Add(*A);
            ParsedPower.Spans.Add(FPowerSpan{*A,*B,Sag,Type==1});
        }
        for (int32 I=0;I<Queue.Num();++I)
        {
            if (Links[Queue[I]].IsEmpty()) return false;
            for (int32 J:Links[Queue[I]])
                if (!Fed[J]) { Fed[J]=true; Queue.Add(J); }
        }
        if (Queue.Num()!=N || !Services.IsEmpty()) return false;
        #include "ValleyFeeds.inl"
        #include "MillPower.inl"
        Power=MoveTemp(ParsedPower);
        UE_LOG(LogTemp,Display,TEXT("Living012 power accepted nodes=%d edges=%d legacy=%d countyCRC=%u payloadCRC=%u"),
            N,M,Legacy,BakeCRC,DataCRC);
        return true;
    }
    static bool Ready=false;
    static FIntPoint Cell(double X,double Y)
    {
        return {int32(FMath::FloorToInt(X/64.)),int32(FMath::FloorToInt(Y/64.))};
    }
    static void IndexDrive(int32 J,const FBox& Box)
    {
        const FIntPoint A=Cell(Box.Min.X,Box.Min.Y),B=Cell(Box.Max.X,Box.Max.Y);
        for (int32 X=A.X;X<=B.X;++X)
            for (int32 Y=A.Y;Y<=B.Y;++Y)
                Tiles.FindOrAdd(FIntPoint(X,Y)).Drives.Add(J);
    }
    static bool Load()
    {
        Ready=false;
        Power=FPowerNetwork{};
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
                    IndexDrive(J,Box);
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
        FString PowerPath;
        const bool bRequested=FParse::Param(FCommandLine::Get(),TEXT("LivingCounty012"));
        const bool bHasPath=FParse::Value(FCommandLine::Get(),TEXT("LivingPower="),PowerPath);
        if (bRequested!=bHasPath || (bRequested && !ReadPower(Root,PowerPath)))
        {
            UE_LOG(LogTemp,Error,TEXT("Living012 rejected network: check switches, bake, checksums and connectivity"));
            return false;
        }
        Ready=true;
        UE_LOG(LogTemp,Display,TEXT("LivingCounty01 loaded parts=%d driveTriangles=%d rowGroups=%d backingKiB=%lld"),
            Parts.Num(),Drives.Num()/3,Rows.Num(),int64((Tiles.GetAllocatedSize()+Parts.GetAllocatedSize()+Drives.GetAllocatedSize()+Rows.GetAllocatedSize())/1024));
        return true;
    }
}
bool LivingCounty() {return LivingData::Ready;}
const FPowerNetwork& LivingPower() {return LivingData::Power;}
const TArray<FLivingPart>& LivingParts() {return LivingData::Parts;}
const TArray<FVector3f>& LivingRowsData() {return LivingData::Rows;}
const TArray<FVector>& LivingGravel() {return LivingData::Drives;}

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
// Called once per validated pilot lot before DriveFinish and plant generation.
// Identical draped triangles feed the drawn gravel and FireTowerContact::Probe.
void AddRanchSurface(TConstArrayView<FVector> Gravel,const FTransform& Frame,const FBox& Footprint)
{
    const int32 Base=LivingData::Drives.Num();
    LivingData::Drives.Append(Gravel.GetData(),Gravel.Num());
    FBox Area=Footprint.TransformBy(Frame);
    for (int32 J=Base;J<LivingData::Drives.Num();J+=3)
    {
        const FBox Tri(&LivingData::Drives[J],3);
        LivingData::IndexDrive(J,Tri);
        Area+=Tri;
    }
    // Same 2 m exclusion grid as the base county. Leave neighboring fields alone.
    const auto Local=Footprint.ExpandBy(1.45);
    for (int32 X=FMath::FloorToInt(Area.Min.X*.5)-1;X<=FMath::CeilToInt(Area.Max.X*.5);++X)
        for (int32 Y=FMath::FloorToInt(Area.Min.Y*.5)-1;Y<=FMath::CeilToInt(Area.Max.Y*.5);++Y)
        {
            const FVector P(2.*X+1.,2.*Y+1.,Frame.GetTranslation().Z);
            const bool bHouse=Local.IsInsideXY(Frame.InverseTransformPosition(P));
            if (bHouse || OnPrivateDrive(P.X,P.Y))
                LivingData::Tiles.FindOrAdd(LivingData::Cell(P.X,P.Y)).Ground[(X&31)+32*(Y&31)]=bHouse ? 7:8;
        }
}
#endif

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
