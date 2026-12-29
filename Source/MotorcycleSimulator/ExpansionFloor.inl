// Included after FWoodsBudget06. Keep the exact transforms, even at the
// far side of the county. Cold pages are a process-local lossless backing
// store, never a second set of writable GIS or on-disk user content.
struct FExpansionFloor
{
    struct FRange
    {
        FBatch* Batch;
        int32 Count;
    };
    struct FCold
    {
        TArray<uint8> Data;
        TArray<int32> Sizes;
        int32 Bytes=0;
        uint32 CRC=0;
    };
    using FArrays=TArray<TArray<FTransform>>;
    struct FChunk
    {
        FIntVector Key{0,0,0};
        int32 Band=0,Generation=0;
        TArray<FRange> Entries;
        TSharedPtr<FCold,ESPMode::ThreadSafe> Cold;
        TFuture<FArrays> Task;
        double Start=0.;
        bool bResident=false,bCancelled=false,bInvalid=false;
    };
    TArray<FChunk> Chunks;
    FVector Last=FVector::ZeroVector;
    int64 Live=0,Peak=0;
    int32 Pending=0;
    bool bRescan=false;
    bool bFirst=true;

    void Build()
    {
        *this=FExpansionFloor{};
        const double Start=FPlatformTime::Seconds();
        TMap<FIntVector,int32> Indices;
        for (auto& Pair:Floor.Patches)
        {
            const auto K=Pair.Key;
            // 10 x 24m blades, 2 x 125m brush, original crown squares.
            const int32 Width=K.Z==BladeM ? 240 : K.Z==DetailM ? 250 : K.Z;
            FIntVector Key(FMath::FloorToInt32(double(K.X*K.Z)/Width),
                FMath::FloorToInt32(double(K.Y*K.Z)/Width),Width);
            if (!Indices.Contains(Key))
            {
                Indices.Add(Key,Chunks.Num());
                auto& C=Chunks.AddDefaulted_GetRef();
                C.Key=Key;
                C.Band=K.Z;
            }
            auto& C=Chunks[Indices.FindChecked(Key)];
            for (auto& Plant:Pair.Value.Plants)
                if (Plant.Value.Poses.Num()) C.Entries.Add({&Plant.Value,Plant.Value.Poses.Num()});
        }
        // The placement table has finished growing. Each batch belongs to
        // exactly one worker. No component or UObject access on these tasks.
        ParallelFor(Chunks.Num(),[this](int32 Index)
        {
            auto& C=Chunks[Index];
            TArray<FTransform> Raw;
            auto Src=MakeShared<FCold,ESPMode::ThreadSafe>();
            Raw.Reset();
            for (auto& E:C.Entries)
            {
                Raw.Append(E.Batch->Poses);
                Src->Sizes.Add(E.Count);
            }
            if (Raw.IsEmpty()) return;
            Src->Bytes=int32(sizeof(FTransform))*Raw.Num();
            Src->CRC=FCrc::MemCrc32(Raw.GetData(),Src->Bytes);
            int64 Space=0;
            if (!FCompression::CompressMemoryBound(NAME_LZ4,Space,Src->Bytes) || Space>MAX_int32) return;
            Src->Data.SetNumUninitialized(int32(Space));
            if (!FCompression::CompressMemory(NAME_LZ4,Src->Data.GetData(),Space,Raw.GetData(),Src->Bytes)) return;
            Src->Data.SetNum(int32(Space));
            Src->Data.Shrink();
            C.Cold=Src;
            for (auto& E:C.Entries) E.Batch->Poses.Empty();
        });
        int64 Total=0,Stored=0;
        for (const auto& C:Chunks)
        {
            if (!C.Cold) continue;
            Total+=C.Cold->Bytes;
            Stored+=C.Cold->Data.Num();
        }
        UE_LOG(LogTemp,Display,TEXT("Expansion woodland pages=%d raw=%lld backing=%lld startupMs=%.2f"),
            Chunks.Num(),Total,Stored,(FPlatformTime::Seconds()-Start)*1000.);
    }

    static FArrays Expand(const FCold& Src)
    {
        TArray<uint8> Raw;
        Raw.SetNumUninitialized(Src.Bytes);
        if (!FCompression::UncompressMemory(NAME_LZ4,Raw.GetData(),int64(Src.Bytes),Src.Data.GetData(),Src.Data.Num()) ||
            FCrc::MemCrc32(Raw.GetData(),Src.Bytes)!=Src.CRC) return {};
        FArrays Result;
        Result.Reserve(Src.Sizes.Num());
        const uint8* Ptr=Raw.GetData();
        for (int32 Count:Src.Sizes)
        {
            auto& Set=Result.AddDefaulted_GetRef();
            Set.SetNumUninitialized(Count);
            FMemory::Memcpy(Set.GetData(),Ptr,Count*sizeof(FTransform));
            Ptr+=Count*sizeof(FTransform);
        }
        return Result;
    }

    void Tick(const FVector& P)
    {
        if (!bFirst && !Pending && !bRescan && FVector::DistSquared2D(P,Last)<64.) return;
        Last=P;
        bRescan=false;
        int32 Changes=0;
        bool Refresh=false;
        for (auto& C:Chunks)
        {
            if (!C.Cold || C.bInvalid) continue;
            const double Slack=FWoodsBudget06::Distance(C.Key,P)-FWoodsBudget06::Band(C.Band);
            if (C.bResident)
            {
                if (Slack<225.) continue;
                if (Changes>=2) { bRescan=true; continue; }
                // Never release a batch still addressed by the V06 scheduler.
                if (C.Entries.ContainsByPredicate(
                    [](const FRange& E){return !E.Batch->Active.IsEmpty();})) { bRescan=true; continue; }
                for (auto& E:C.Entries) E.Batch->Poses.Empty();
                C.bResident=false;
                Live-=C.Cold->Bytes;
                ++Changes;
                UE_LOG(LogTemp,Display,TEXT("Expansion forest release key=%s epoch=%d live=%lld peak=%lld"),
                    *C.Key.ToString(),C.Generation,Live,Peak);
                continue;
            }
            if (!C.Task.IsValid() && Slack<155.)
            {
                if (!bFirst && Pending>=4) { bRescan=true; continue; }
                C.Start=FPlatformTime::Seconds();
                C.bCancelled=false;
                ++Pending;
                C.Task=Async(EAsyncExecution::ThreadPool,[Src=C.Cold]{ return Expand(*Src); });
            }
            if (!C.Task.IsValid()) continue;
            C.bCancelled|=Slack>225.;
            // Prime the initial view before the first V06 submission.
            // Only at world construction. No wait during riding or recovery.
            if (bFirst && Slack<24.) C.Task.Wait();
            if (!C.Task.IsReady() || (Changes>=2 && Slack>30.)) continue;
            auto Buffers=C.Task.Consume();
            --Pending;
            if (C.bCancelled) { bRescan=true; continue; }
            if (Buffers.Num()!=C.Entries.Num())
            {
                C.bInvalid=true;
                UE_LOG(LogTemp,Error,TEXT("Expansion forest corrupt key=%s"),*C.Key.ToString());
                continue;
            }
            for (int32 J=0;J<Buffers.Num();++J) C.Entries[J].Batch->Poses=MoveTemp(Buffers[J]);
            C.bResident=true;
            ++C.Generation;
            ++Changes;
            Refresh|=Slack<24.;
            Live+=C.Cold->Bytes;
            Peak=FMath::Max(Peak,Live);
            UE_LOG(LogTemp,Display,TEXT("Expansion forest load key=%s epoch=%d bytes=%d live=%lld slack=%.1f latencyMs=%.3f"),
                *C.Key.ToString(),C.Generation,C.Cold->Bytes,Live,Slack,(FPlatformTime::Seconds()-C.Start)*1000.);
        }
        bFirst=false;
        if (Refresh && Floor.bStarted) WoodsBudget06.Refresh(P);
    }
};
static FExpansionFloor ExpansionFloor;
