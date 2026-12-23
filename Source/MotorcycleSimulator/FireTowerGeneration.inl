// Development Editor only. Resolve the selection once. All worker reads use the
// immutable directory and copies of its pins, even if another edit is published.
namespace FireTower
{
    bool M6()
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        static const bool bSelected=!Saddle::Enabled() && Enabled() && (FCString::Strifind(FCommandLine::Get(),TEXT("-FireTowerM6=")) ||
            FParse::Param(FCommandLine::Get(),TEXT("FireTowerM6")));
        return bSelected;
#else
        return false;
#endif
    }
    static FVector InputCrossing=FVector::ZeroVector;
    static double InputLength=0.;
    FVector ExpectedCrossing() {return InputCrossing;}
    double ExpectedLength() {return InputLength;}
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static TArray<uint8> PlantSchedule;
    static FString SelectedGeneration()
    {
        FString Base, Selection;
        const auto* Args=FCommandLine::Get();
        if (FCString::Strifind(Args,TEXT("-FireTowerM5=")) ||
            !FParse::Value(Args,TEXT("FireTowerM6="),Base) || Base.IsEmpty()) return {};
        const FString Path=Base/TEXT("Current.txt");
        if (IFileManager::Get().FileSize(*Path)!=82 || !FFileHelper::LoadFileToString(Selection,*Path) ||
            Selection.Len()!=82 || Selection[40]!='\n' || Selection[81]!='\n') return {};
        for (int32 I=0;I<81;++I)
            if (I!=40 && !FChar::IsHexDigit(Selection[I])) return {};
        return Base/TEXT("generations")/Selection.Left(40);
    }

    // FTRIDE06. Four SHA-256 provenance keys, source-derived survey, then
    // length + digest in fixed NW,NE,SW,SE,QT,WO,plant,works,schedule order.
    static bool LoadGeneration(const FString& Dir,TArray<uint8>& Pins)
    {
        TArray<uint8> Bytes;
        const FString Index=Dir/TEXT("M6.index");
        const FString Id=FPaths::GetCleanFilename(Dir);
        if (IFileManager::Get().FileSize(*Index)!=376 || !FFileHelper::LoadFileToArray(Bytes,*Index) ||
            Bytes.Num()!=376 || FMemory::Memcmp(Bytes.GetData(),"FTRIDE06",8)!=0 ||
            !FSHA1::HashBuffer(Bytes.GetData(),376).ToString().Equals(Id,ESearchCase::IgnoreCase)) return false;
        double Survey[3];
        FMemory::Memcpy(Survey,Bytes.GetData()+136,sizeof(Survey));
        InputLength=Survey[0];
        InputCrossing=FVector(Survey[2],FireTowerData::CutY,Survey[1]);
        if (!FMath::IsFinite(InputLength) || InputCrossing.ContainsNaN() ||
            !(Survey[1]>0. && Survey[1]<InputLength)) return false;
        Pins.Append(Bytes.GetData()+160,192);
        // These slots must always match D. QT also has its own decode gate.
        auto Fixed=[&](int32 Slot, uint32 Size,const TCHAR* Digest)
        {
            const uint8* P=Pins.GetData()+Slot*24;
            return FMemory::Memcmp(P,&Size,4)==0 && BytesToHex(P+4,20).Equals(Digest,ESearchCase::IgnoreCase);
        };
        if (!Fixed(1,901660,TEXT("4A3BAB9CC6DAD937635EF776DB24ED82527D7B4D")) ||
            !Fixed(3,4946444,TEXT("464B20794E3C9DFBD359EC9358BDC58B94447926")) ||
            !Fixed(4,2826584,TEXT("4E264F487E094CA701D7A75FC48DBA656033695C"))) return false;
        uint32 Size=0;
        FMemory::Memcpy(&Size,Bytes.GetData()+352,4);
        const FString File=Dir/TEXT("TowerM6Seed.bin");
        if (!Size || Size>16000000 || IFileManager::Get().FileSize(*File)!=Size ||
            !FFileHelper::LoadFileToArray(PlantSchedule,*File) || PlantSchedule.Num()!=int32(Size) ||
            FMemory::Memcmp(FSHA1::HashBuffer(PlantSchedule.GetData(),Size).Hash,Bytes.GetData()+356,20)!=0) return false;
        UE_LOG(LogTemp,Display,TEXT("FireTowerM6 generation=%s length=%.6f crossing=%.6f worldX=%.6f"),*Id,InputLength,Survey[1],Survey[2]);
        return true;
    }
#endif
    bool ReadM6Seed(TArray<uint8>& Bytes)
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        Bytes=PlantSchedule;
        return M6() && !Bytes.IsEmpty();
#else
        return false;
#endif
    }
}
