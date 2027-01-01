// Inside Saddle. One gameplay writer, immutable source after IndexNetwork.
// The shared surface still feeds rendering. Only a validated leaf may support wheels.
bool Expansion02()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static const bool Requested=FParse::Param(FCommandLine::Get(),TEXT("Expansion02"));
    return Requested && IsPilot() && Performance02();
#else
    return false;
#endif
}

bool Roads01()
{
    static const bool Requested=FParse::Param(FCommandLine::Get(),TEXT("Roads01"));
    return Requested && Expansion02();
}

#include "LivingData.inl"

static TMap<FString,uint32> TrialInputs;
bool CheckInput(const TCHAR* Name,uint32 Observed,uint32 Legacy)
{
    if (!Expansion02()) return Observed==Legacy;
    const auto* Digest=TrialInputs.Find(Name);
    return Digest && *Digest==Observed;
}

bool Expansion()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static const bool Requested=FParse::Param(FCommandLine::Get(),TEXT("Expansion01"));
    return Expansion02() || (Requested && IsPilot() && Performance02());
#else
    return false;
#endif
}

namespace District
{
using FMesh=FireTowerData::Mesh;
struct FPage
{
    int32 Id=0,Bytes=0;
    uint32 CRC=0;
    double Start=0.,RetryAt=0.;
    bool Failed=false,Obsolete=false,Held=false,Injected=false;
    TFuture<TUniquePtr<FMesh>> Task;
};
static TArray<FPage> Pages;
// The disk page belongs to the unchanged parent. Validate its original
// contact kind, then publish the same verified delta used by the root.
static TMap<uint32,uint32> OriginalKinds;

static TUniquePtr<FMesh> Decode(const FString& File,int32 Id,int32 SizeBytes,uint32 Digest,
    const FMesh& Root,const TArray<uint32>& Source,bool Damage)
{
    TArray<uint8> Raw;
    if (IFileManager::Get().FileSize(*File)!=SizeBytes || !FFileHelper::LoadFileToArray(Raw,*File) ||
        Raw.Num()!=SizeBytes) return nullptr;
    if (Damage) Raw.Last()^=1; // Only the test copy. Never change an on-disk page.
    if (FCrc::MemCrc32(Raw.GetData(),Raw.Num())!=Digest ||
        FMemory::Memcmp(Raw.GetData(),"EXPAND01",8)!=0) return nullptr;
    const uint8* Cursor=Raw.GetData()+8;
    auto Read=[&](auto& Value){FMemory::Memcpy(&Value,Cursor,sizeof(Value)); Cursor+=sizeof(Value);};
    int32 Owner,Count;
    Read(Owner); Read(Count);
    if (Owner!=Id || Count!=Source.Num()) return nullptr;
    auto Leaf=MakeUnique<FMesh>();
    Leaf->Faces.reserve(Count);
    Leaf->Parents.reserve(Count);
    Leaf->Tags.reserve(Count);
    TMap<uint32,uint32> Local;
    Local.Reserve(Count/2+64);
    for (uint32 Expected:Source)
    {
        uint32 Parent,Kind;
        Read(Parent);
        if (Parent!=Expected) return nullptr;
        const auto& F=Root.Faces[Parent];
        uint32 V[]={F.A,F.B,F.C};
        FireTowerData::Vertex XYZ[3];
        Read(XYZ);
        for (int32 J=0;J<3;++J)
        {
            double Station,Offset;
            Read(Station); Read(Offset);
            const uint32 Key=V[J];
            if (FMemory::Memcmp(&XYZ[J],&Root.Vertices[Key],sizeof(XYZ[J])) ||
                Station!=Root.Stations[Key] || Offset!=Root.Deck[Key].Offset) return nullptr;
            if (const auto* Existing=Local.Find(Key)) V[J]=*Existing;
            else
            {
                V[J]=Local.Add(Key,uint32(Leaf->Vertices.size()));
                Leaf->Vertices.push_back(XYZ[J]);
                Leaf->Stations.push_back(Station);
                Leaf->Deck.push_back({0,0,Offset});
            }
        }
        Read(Kind);
        if (const uint32* Original=OriginalKinds.Num() ? OriginalKinds.Find(Parent) : nullptr)
        {
            if (Kind!=(*Original & 255u) || F.Kind!=(*Original >> 8)) return nullptr;
            Kind=F.Kind;
        }
        else if (Kind!=F.Kind) return nullptr;
        Leaf->Faces.push_back({V[0],V[1],V[2],Kind});
        Leaf->Parents.push_back(Parent);
        Leaf->Tags.push_back(Root.Tags[Parent]);
    }
    if (!FireTowerData::SaddleImport::Index(*Leaf)) return nullptr;
    return Leaf;
}

static bool Configure()
{
    TArray<FString> Lines;
    if (Expansion02())
    {
        if (Roads01())
        {
            if (FParse::Param(FCommandLine::Get(),TEXT("LivingCounty01")) && !LivingData::Load()) return false;
            // Bind the visible treatments to the same terrain and contact manifest.
            const TCHAR* Names[]={TEXT("ExpansionInputs.txt"),TEXT("RoadsPaint.bin"),TEXT("RoadsSigns.txt"),
                                  TEXT("RoadsLot.txt"),TEXT("ParkingProbe.txt"),TEXT("RoadsControls.txt")};
            TArray<FString> Checks;
            if (!FFileHelper::LoadFileToStringArray(Checks,*(Directory()/TEXT("Roads01.txt"))) ||
                Checks.Num()!=UE_ARRAY_COUNT(Names)) return false;
            for (int32 I=0;I<Checks.Num();++I)
            {
                TArray<FString> Tokens;
                TArray<uint8> Raw;
                uint32 CRC;
                if (Checks[I].ParseIntoArrayWS(Tokens)!=2 || Tokens[0]!=Names[I] ||
                    !LexTryParseString(CRC,*Tokens[1]) || !FFileHelper::LoadFileToArray(Raw,*(Directory()/Names[I])) ||
                    !Raw.Num() || FCrc::MemCrc32(Raw.GetData(),Raw.Num())!=CRC)
                {
                    UE_LOG(LogTemp,Error,TEXT("Roads01 invalid input %s"),Names[I]);
                    return false;
                }
            }
        }
        TrialInputs.Reset();
        if (!FFileHelper::LoadFileToStringArray(Lines,*(Directory()/TEXT("ExpansionInputs.txt")))) return false;
        for (const FString& Row:Lines)
        {
            TArray<FString> Fields;
            uint32 CRC;
            if (Row.ParseIntoArrayWS(Fields)!=2 || !LexTryParseString(CRC,*Fields[1]) || TrialInputs.Contains(Fields[0])) return false;
            TrialInputs.Add(Fields[0],CRC);
        }
        if (!TrialInputs.Contains(TEXT("Landing.bin"))) return false;
        Lines.Reset();
    }
    if (!FFileHelper::LoadFileToStringArray(Lines,*(Directory()/TEXT("Expansion.txt"))) || Lines.IsEmpty()) return false;
    for (const FString& Line:Lines)
    {
        TArray<FString> Fields;
        if (Line.ParseIntoArrayWS(Fields)!=4) return false;
        FPage Page;
        int32 Count;
        if (!LexTryParseString(Page.Id,*Fields[0]) || !LexTryParseString(Count,*Fields[1]) ||
            !LexTryParseString(Page.Bytes,*Fields[2]) || !LexTryParseString(Page.CRC,*Fields[3]) ||
            !ContactPages.Contains(Page.Id) || ContactPages.FindChecked(Page.Id).SourceFaces.Num()!=Count ||
            Page.Bytes!=16+128LL*Count || Pages.ContainsByPredicate([&](const FPage& P){return P.Id==Page.Id;})) return false;
        ContactPages.FindChecked(Page.Id).bExternal=true;
        Pages.Add(MoveTemp(Page));
    }
    FCoreDelegates::OnEnginePreExit.AddLambda([]{
        for (auto& Page:Pages) if (Page.Task.IsValid()) Page.Task.Wait();
    });
    return true;
}

static bool Tick(FVector Current,FVector Velocity,const FVector* Pending)
{
    bool Allowed=true;
    int32 Reading=0;
    for (const auto& P:Pages) Reading+=P.Task.IsValid();
    const double Clock=FPlatformTime::Seconds();
    // Give cold contact reads another 120 m on the extended district.
    // Keep the 65 m release band, the read cap and the hard stop separate.
    // A pending recovery still waits for exactly its original support set.
    static const bool Circuit=FParse::Param(FCommandLine::Get(),TEXT("Expansion03"));
    const double Prefetch=Circuit ? 290. : 170.;
    for (auto& Page:Pages)
    {
        auto& Slot=ContactPages.FindChecked(Page.Id);
        const FVector Center(West+(Page.Id%100+.5)*Size,-North+(Page.Id/100+.5)*Size,0.);
        const auto Range=[&](FVector P){
            return FMath::Max(FMath::Abs(P.X-Center.X),FMath::Abs(P.Y-Center.Y))-.5*Size;
        };
        const double Now=Range(Current),Ahead=Range(Current+Velocity*2.);
        const double Guard=40.+Velocity.Size2D()*.35;
        const bool Travel=Pending && Range(*Pending)<170.;
        const bool Need=Slot.bPinned || Travel || Now<FMath::Max(Prefetch,Guard+Velocity.Size2D()) || Ahead<120.;
        const bool Far=!Need && Now>Prefetch+65. && Ahead>185.;
        if (Page.Task.IsValid())
        {
            Page.Obsolete|=Far;
            if (Page.Task.IsReady())
            {
                auto Next=Page.Task.Consume();
                const double Publish=FPlatformTime::Seconds();
                if (Page.Obsolete)
                {
                    UE_LOG(LogTemp,Display,TEXT("Expansion cancel id=%d"),Page.Id);
                }
                else if (!Next)
                {
                    Page.Failed=true;
                    Page.RetryAt=Publish+2.;
                    UE_LOG(LogTemp,Error,TEXT("Expansion refused id=%d invalid page, retaining verified support"),Page.Id);
                }
                else
                {
                    Page.Failed=false;
                    Slot.Leaf=MoveTemp(*Next);
                    Slot.bLive=true;
                    ++Slot.Epoch;
                    const double End=FPlatformTime::Seconds();
                    UE_LOG(LogTemp,Display,TEXT("Expansion active id=%d generation=%d bytes=%llu latencyMs=%.3f publishMs=%.4f margin=%.2f"),
                        Page.Id,Slot.Epoch,CellBytes(Page.Id),1000.*(End-Page.Start),1000.*(End-Publish),Now);
                }
            }
        }
        if (Far && Slot.bLive)
        {
            Slot.bLive=false;
            Slot.Leaf=FMesh{};
            UE_LOG(LogTemp,Display,TEXT("Expansion release id=%d generation=%d bytes=%llu"),Page.Id,Slot.Epoch,CellBytes(Page.Id));
        }
        if (Need && !Slot.bLive && !Page.Task.IsValid() && (!Page.Failed || (Expansion02() && Clock>=Page.RetryAt))
            && (Reading<3 || Slot.bPinned || Now<Guard))
        {
            ++Reading;
            Page.Start=FPlatformTime::Seconds();
            Page.Obsolete=false;
            const FString File=Directory()/FString::Printf(TEXT("Expansion-%d.bin"),Page.Id);
            int32 Delay=0;
            if (FParse::Param(FCommandLine::Get(),TEXT("CountyTest")))
                FParse::Value(FCommandLine::Get(),TEXT("ExpansionDelayMs="),Delay);
            UE_LOG(LogTemp,Display,TEXT("Expansion request id=%d disk=%d margin=%.2f"),Page.Id,Page.Bytes,Now);
            const bool Damage=!Page.Injected && Page.Id==2005 && Pending &&
                FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
                FParse::Param(FCommandLine::Get(),TEXT("ExpansionDamage"));
            Page.Injected|=Damage;
            Page.Task=Async(EAsyncExecution::ThreadPool,[File,Id=Page.Id,Length=Page.Bytes,CRC=Page.CRC,
                Root=&FireTower::Data(),Source=&Slot.SourceFaces,Delay,Damage]{
                if (Delay>0) FPlatformProcess::Sleep(FMath::Min(Delay,2000)*.001f);
                return Decode(File,Id,Length,CRC,*Root,*Source,Damage);
            });
        }
        const bool Wait=!Slot.bLive && (Slot.bPinned || Travel || Now<Guard);
        if (Wait!=Page.Held)
        {
            UE_LOG(LogTemp,Display,TEXT("Expansion hold id=%d active=%d margin=%.2f"),Page.Id,int32(Wait),Now);
            Page.Held=Wait;
        }
        Allowed&=!Wait;
    }
    return Allowed;
}
}
