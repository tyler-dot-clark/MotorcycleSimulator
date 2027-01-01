// XY uses the two original IEEE-754 bit patterns. Never bind edits by tree array position.
namespace ValleyWoods
{
    static TMap<uint64,FSite> Changes;
    static uint64 Identity(const FSite& Row)
    {
        uint64 XY;
        FMemory::Memcpy(&XY,&Row,sizeof(XY));
        return XY;
    }
    static bool Apply(FSite& Row)
    {
        if (Changes.IsEmpty()) return false;
        const auto* Edit=Changes.Find(Identity(Row));
        if (!Edit) return false;
        Row=*Edit;
        return Row.Code==255;
    }
    static bool Start(TArray<uint8>& Source,uint32& Total)
    {
        Changes.Reset();
        if (!FParse::Param(FCommandLine::Get(),TEXT("ValleyLife"))) return true;
        TArray<uint8> Data;
        if (!FFileHelper::LoadFileToArray(Data,*(Saddle::Directory()/(FParse::Param(FCommandLine::Get(),TEXT("Circle02")) ? TEXT("Circle02/ValleyWoods.bin") : TEXT("ValleyWoods.bin")))) ||
            Data.Num()<24 || FMemory::Memcmp(Data.GetData(),"VLWOODS1",8)!=0) return false;
        uint32 Header[4];
        FMemory::Memcpy(Header,Data.GetData()+8,sizeof(Header));
        const uint32 Update=Header[1],New=Header[2];
        if (Header[0]!=Total || 24+(uint64(Update)+New)*sizeof(FSite)!=uint64(Data.Num()) ||
            FCrc::MemCrc32(Data.GetData()+24,Data.Num()-24)!=Header[3]) return false;
        Changes.Reserve(Update);
        for (uint32 I=0; I<Update; ++I)
        {
            FSite Item;
            FMemory::Memcpy(&Item,Data.GetData()+24+I*sizeof(FSite),sizeof(FSite));
            Changes.Add(Identity(Item),Item);
        }
        if (uint32(Changes.Num())!=Update) return false;
        int32 Trimmed=0,Changed=0;
        for (uint32 I=0; I<Total; ++I)
        {
            auto* Address=Source.GetData()+12+I*sizeof(FSite);
            uint64 Key;
            FMemory::Memcpy(&Key,Address,sizeof(Key));
            if (const auto* Edit=Changes.Find(Key))
            {
                FMemory::Memcpy(Address,Edit,sizeof(FSite));
                if (Edit->Code==255) ++Trimmed; else ++Changed;
            }
        }
        Source.Append(Data.GetData()+24+Update*sizeof(FSite),int32(New*sizeof(FSite)));
        Total+=New;
        FMemory::Memcpy(Source.GetData()+8,&Total,sizeof(Total));
        UE_LOG(LogTemp,Display,TEXT("Valley woods edited=%d removed=%d changed=%d new=%d"),Changes.Num(),Trimmed,Changed,int32(New));
        return true;
    }
}
