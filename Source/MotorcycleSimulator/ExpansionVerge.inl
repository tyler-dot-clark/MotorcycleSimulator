// SaddleWoods, opt-in only. Seed reads own no actor or mesh references.
// Rebuild only these accents. The existing skyline and stem colliders stay resident.
struct FVergePage
{
    int32 Id=0, Epoch=0, ReadEpoch=0, Cursor=0;
    uint32 Digest=0;
    FAccent Forms[7];
    TFuture<TArray<uint8>> Read;
    TArray<uint8> Seeds;

    void Tick()
    {
        const int32 Generation=Saddle::Generation(Id);
        if (Epoch && Epoch!=Generation)
        {
            for (auto& Form:Forms)
            {
                if (Form.Group) Form.Group->ClearInstances();
                Form.Poses.Empty();
            }
            Seeds.Empty();
            Cursor=Epoch=0;
            UE_LOG(LogTemp,Display,TEXT("Expansion verge release id=%d instances=0"),Id);
        }
        if (Read.IsValid())
        {
            if (!Read.IsReady()) return;
            auto Bytes=Read.Consume();
            if (!Generation || Generation!=ReadEpoch) return;
            if (Bytes.IsEmpty() || Bytes.Num()%sizeof(FSite) || FCrc::MemCrc32(Bytes.GetData(),Bytes.Num())!=Digest)
            {
                UE_LOG(LogTemp,Warning,TEXT("Expansion verge invalid seed data id=%d, retaining original floor"),Id);
                return;
            }
            Seeds=MoveTemp(Bytes);
        }
        if (!Generation) return;
        if (!Epoch)
        {
            Epoch=ReadEpoch=Generation;
            const FString File=Saddle::Directory()/FString::Printf(TEXT("District/%d.bin"),Id);
            Read=Async(EAsyncExecution::ThreadPool,[File] {
                TArray<uint8> Bytes;
                if (IFileManager::Get().FileSize(*File)>16*1024*1024 || !FFileHelper::LoadFileToArray(Bytes,*File)) Bytes.Empty();
                return Bytes;
            });
            return;
        }
        if (Seeds.IsEmpty()) return;
        const auto& Surface=FireTower::Data();
        // Cap both input scans and projection work per tick. Seed by position
        // so travel direction and unrelated additions never reseed the stand.
        int32 Budget=48;
        const int32 Stop=FMath::Min(Cursor+900,int32(Seeds.Num()/sizeof(FSite)));
        for (;Cursor<Stop && Budget>0;++Cursor)
        {
            FSite Row;
            FMemory::Memcpy(&Row,Seeds.GetData()+Cursor*sizeof(Row),sizeof(Row));
            if (Row.Code>=32 || Row.Distance<4.8 || Row.Distance>35. || Row.Stand>7) continue;
            --Budget;
            FRandomStream R(int32(FCrc::MemCrc32(&Row,2*sizeof(float))));
            const bool Dry=Row.Stand==5 || Row.Stand==6;
            const int32 Type=!Dry && Row.Distance>7. && R.FRand()<.78f ? 0 : R.FRand()<.52f ? 3:5;
            const FVector Anchor=Horizontal(R.FRand()*UE_TWO_PI)*R.FRandRange(.7f,2.2f);
            for (int32 J=0;J<5;++J)
            {
                auto& Form=Forms[Type+R.RandRange(0,Type ? 1:2)];
                const FVector Shift=Anchor+Horizontal(R.FRand()*UE_TWO_PI)*R.FRandRange(.1f,1.f);
                FVector P=FVector(Row.X,Row.Y,0.)+Shift;
                if (!Form.Group || Row.Distance-Shift.Size2D()<3.8 || Saddle::Cell(P)!=Id) continue;
                FireTowerData::Hit Hit;
                if (!Surface.Query(P.X,P.Y,Hit) || Hit.Kind || Hit.Role || Hit.NZ<.95) continue;
                const auto& Face=Surface.Faces[Hit.FaceIndex];
                if (Saddle::Cover(Face.A)>2 || Saddle::Cover(Face.B)>2 || Saddle::Cover(Face.C)>2) continue;
                P.Z=Hit.Z-.012;
                const double Scale=FMath::Min(.76/Form.Span,double(R.FRandRange(.78f,1.35f)));
                const auto Rot=FRotationMatrix::MakeFromZX(FVector(Hit.NX,Hit.NY,Hit.NZ),Horizontal(R.FRand()*UE_TWO_PI));
                Form.Poses.Emplace(Rot.ToQuat(),P*100.,FVector(Scale));
            }
        }
        // Submit one species per frame, once. No changes to nav or physics.
        if (Cursor<int32(Seeds.Num()/sizeof(FSite))) return;
        for (auto& Form:Forms)
        {
            if (!Form.Poses.Num()) continue;
            Form.Group->AddInstances(Form.Poses,false,false,false);
            Form.Poses.Empty();
            UE_LOG(LogTemp,Display,TEXT("Expansion verge id=%d epoch=%d mesh=%s mat=%s instances=%d"),
                Id,Epoch,*Form.Group->GetStaticMesh()->GetName(),*GetNameSafe(Form.Group->GetMaterial(0)),Form.Group->GetInstanceCount());
            return;
        }
        Seeds.Empty();
    }
};
struct FVergeDistricts
{
    TArray<FVergePage> Pages;
    void Start(FFlintScene& S)
    {
        Pages.Empty();
        TArray<FString> Lines;
        FFileHelper::LoadFileToStringArray(Lines,*(Saddle::Directory()/TEXT("Expansion.txt")));
        for (const auto& Line:Lines)
        {
            const int32 Id=FCString::Atoi(*Line);
            FString Stamp;
            uint32 Digest=0;
            if (!FFileHelper::LoadFileToString(Stamp,*(Saddle::Directory()/FString::Printf(TEXT("District/%d.crc"),Id))) ||
                !LexTryParseString(Digest,*Stamp)) continue;
            auto& Page=Pages.AddDefaulted_GetRef();
            Page.Id=Id;
            Page.Digest=Digest;
            AccentMeshes(S,Page.Forms);
        }
    }
    void Tick() { for (auto& Page:Pages) Page.Tick(); }
};
static FVergeDistricts DistrictVerge;
