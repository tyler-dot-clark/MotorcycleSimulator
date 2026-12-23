// Only the M5 Development Editor path consumes this data. Reopened cells must
// still match the startup index even when the directory changes on disk.
namespace FireTower
{
    struct FJunction
    {
        FireTowerData::Mesh Branch;
        TArray<FFeature> Works;
        TArray<FVector> Plants;
        int32 EdgeId=INDEX_NONE;
        double Tie=0., Apron=0., Radius=0., Width=0., Envelope=0.;
        TArray<uint8> Index;
    };
    static FJunction Joint;

    bool M5()
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        static const bool bOn=M6() || (!Saddle::Enabled() && Enabled() && FCString::Strifind(FCommandLine::Get(),TEXT("-FireTowerM5=")));
        return bOn;
#else
        return false;
#endif
    }
    double JunctionStation() { return Joint.Tie; }
    int32 SpurEdge() { return Joint.EdgeId; }
    const FireTowerData::Mesh& Spur() { return Joint.Branch; }
    const TArray<FFeature>& Features() { return Joint.Works; }
    const TArray<FVector>& PlantFaces() { return Joint.Plants; }

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static bool ReadJoined(const FString& Dir,int32 Id,TArray<uint8>& Bytes)
    {
        static const TCHAR* const Names[]={TEXT("NW.cell"),TEXT("NE.cell"),TEXT("SW.cell"),TEXT("SE.cell"),
            TEXT("QT.route"),TEXT("WO.route"),TEXT("plant.bin"),TEXT("works.bin")};
        if (Id<0 || Id>=8 || Joint.Index.Num()!=192) return false;
        uint32 Size=0;
        const auto* Pin=Joint.Index.GetData()+24*Id;
        FMemory::Memcpy(&Size,Pin,4);
        const FString File=Dir/Names[Id];
        return Size>0 && Size<100000000 && IFileManager::Get().FileSize(*File)==Size &&
            FFileHelper::LoadFileToArray(Bytes,*File) && Bytes.Num()==int32(Size) &&
            FMemory::Memcmp(FSHA1::HashBuffer(Bytes.GetData(),Size).Hash,Pin+4,20)==0;
    }

    static bool LoadJunction(const FString& Dir)
    {
        using Reader=FireTowerData::Resident::Reader;
        TArray<uint8> Bytes;
        const FString IndexPath=Dir/TEXT("M5.index");
        if (M6())
        {
            if (!LoadGeneration(Dir,Joint.Index)) return false;
        }
        else if (IFileManager::Get().FileSize(*IndexPath)!=192 || !FFileHelper::LoadFileToArray(Joint.Index,*IndexPath) ||
            Joint.Index.Num()!=192 || !FSHA1::HashBuffer(Joint.Index.GetData(),192).ToString().Equals(
                TEXT("EB87BEB9FB1D7DBA626C888D55156A656C710804"),ESearchCase::IgnoreCase)) return false;
        if (!ReadJoined(Dir,5,Bytes)) return false;
        Reader R{Bytes.GetData(),SIZE_T(Bytes.Num())};
        if (!R.Header("WOROUT05") || R.Remaining<40) return false;
        auto Get=[&](auto& Value)
        {
            if (R.Remaining<sizeof(Value)) return false;
            FMemory::Memcpy(&Value,R.P,sizeof(Value));
            R.P+=sizeof(Value); R.Remaining-=sizeof(Value);
            return true;
        };
        auto& Route=Joint.Branch.Samples;
        if (!Get(Joint.Tie) || !Get(Joint.Apron) || !Get(Joint.Radius) || !Get(Joint.Width) || !Get(Joint.Envelope)
            || !R.Array(Route) || R.Remaining || Route.size()<2 || Route.front().S!=0. ||
            Joint.Apron<=0. || Joint.Apron>=Joint.Envelope || Joint.Width<=0. ||
            Joint.Radius<Joint.Width*.5 || Route.back().S<Joint.Apron+4.*Joint.Radius) return false;
        double Prior=-1.;
        for (const auto& P:Route)
        {
            if (!(P.S>Prior) || FVector(P.X,P.Y,P.Z).ContainsNaN() ||
                !(FMath::Abs(P.TX*P.TX+P.TY*P.TY-1.)<1.e-5)) return false;
            Prior=P.S;
        }
        if (M6())
        {
            const FVector Expected=ExpectedCrossing();
            const auto K=Spur().At(Expected.Z);
            if (FMath::Abs(ExpectedLength()-Route.back().S)>.0001 ||
                FMath::Abs(K.X-Expected.X)>.001 || FMath::Abs(K.Y-Expected.Y)>.001 ||
                FMath::Abs(Joint.Tie-1317.851234)>.001 || Joint.Radius!=7. || Joint.Width!=5.2 ||
                Joint.Apron!=6. || Joint.Envelope!=16.) return false;
        }
        if (!ReadJoined(Dir,6,Bytes)) return false;
        R={Bytes.GetData(),SIZE_T(Bytes.Num())};
        uint32 Count=0;
        if (!Get(Count) || R.Remaining!=72ull*Count) return false;
        static_assert(sizeof(FVector)==24);
        Joint.Plants.SetNumUninitialized(Count*3);
        if (Count) FMemory::Memcpy(Joint.Plants.GetData(),R.P,R.Remaining);
        if (!ReadJoined(Dir,7,Bytes)) return false;
        R={Bytes.GetData(),SIZE_T(Bytes.Num())};
        if (!R.Header("WOWORK05") || !Get(Count) || Count>1024) return false;
        for (uint32 I=0;I<Count;++I)
        {
            uint32 Type,Side,N;
            if (!Get(Type) || Type>2 || !Get(Side) || Side>1 || !Get(N) || N<2 || N>100000) return false;
            auto& Item=Joint.Works.AddDefaulted_GetRef();
            Item.Type=Type==0 ? TEXT("wall"):Type==1 ? TEXT("rail"):TEXT("clearing");
            Item.Side=Side ? TEXT("right"):TEXT("left");
            Item.Points.SetNum(N);
            for (FVector& P:Item.Points)
                if (!Get(P) || P.ContainsNaN()) return false;
        }
        return !R.Remaining;
    }
#endif

    // One interior junction on QT. Keep its surveyed D and both QT directions
    // intact rather than reindexing or shortening the accepted through road.
    static bool AppendBranch(FCounty& Map,int32 Through)
    {
        const auto At=Data().At(Joint.Tie);
        const auto& First=Spur().Samples.front();
        const FVector P(At.X,At.Y,At.Z);
        if (!P.Equals(FVector(First.X,First.Y,First.Z),.001)) return false;
        FCountyEdge Branch;
        Branch.Id=TEXT("WO-01");
        Branch.Name=TEXT("West Overlook");
        for (const auto& K : Spur().Samples)
            Branch.Samples.Add(FFlintPoint{FVector(K.X,K.Y,K.Z),FVector(K.TX,K.TY,0.),FVector(-K.TY,K.TX,0.),K.S});
        Branch.Length=Branch.Samples.Last().D;
        Branch.A=Map.Nodes.AddDefaulted();
        Branch.B=Map.Nodes.AddDefaulted();
        auto& Node=Map.Nodes[Branch.A];
        Node.Id=TEXT("QT-WO"); Node.Name=TEXT("West Overlook turnoff"); Node.P=P;
        Node.Edges.Add(Through);
        auto& End=Map.Nodes[Branch.B];
        End.Id=TEXT("WO-END"); End.Name=Branch.Name; End.P=Branch.Samples.Last().P;
        Map.Length+=Branch.Length;
        Joint.EdgeId=Map.Edges.Add(MoveTemp(Branch));
        Node.Edges.Add(Joint.EdgeId); End.Edges.Add(Joint.EdgeId);
        UE_LOG(LogTemp,Display,TEXT("FireTowerM5 QTCELL05 QT-WO QT=%d S=%.6f WO-01=%d length=%.6f width=%.2f pad=%.2f features=%d"),
            Through,Joint.Tie,Joint.EdgeId,Spur().Samples.back().S,Joint.Width,Joint.Radius*2.,Joint.Works.Num());
        return true;
    }
}
