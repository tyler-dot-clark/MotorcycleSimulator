// Inside FFireTowerVerification. Game-thread observations, no fences or I/O
// while riding. The lap wall interval ends at entry, before the work timed
// on that row. Engine counters are latest available, not synchronized scopes.
struct FProbeEvents
{
    struct FRow
    {
        uint64 Frame=0,Executed=0,Lost=0;
        int32 Road=0,Cell=0,Front=0,Rear=0,Mirror=0,Added=0,Removed=0,Blocks=0,GC=0;
        double Station=0.,Wall=0.,Work=0.,Pin=0.,Advance=0.,Check=0.,View=0.,Environment=0.;
        double Collection=0.,Game=0.,GameWait=0.,Render=0.,RenderWait=0.,Swap=0.;
    };
    static constexpr int32 History=32,Capacity=8192;
    FRow Ring[History]{};
    TArray<FRow> Selected;
    int32 Seen=0,Tail=0,Overflow=0,Collections=0;
    double GCStart=0.,GCMs=0.;
    FDelegateHandle BeforeGC,AfterGC;

    FProbeEvents()
    {
        Selected.Reserve(Capacity);
        BeforeGC=FCoreUObjectDelegates::GetPreGarbageCollectDelegate().AddLambda([this]()
        {
            if (IsInGameThread()) GCStart=FPlatformTime::Seconds();
        });
        AfterGC=FCoreUObjectDelegates::GetPostGarbageCollect().AddLambda([this]()
        {
            if (IsInGameThread() && GCStart>0.)
            {
                GCMs+=1000.*(FPlatformTime::Seconds()-GCStart);
                ++Collections;
                GCStart=0.;
            }
        });
    }
    ~FProbeEvents()
    {
        FCoreUObjectDelegates::GetPreGarbageCollectDelegate().Remove(BeforeGC);
        FCoreUObjectDelegates::GetPostGarbageCollect().Remove(AfterGC);
    }
    FRow& Begin(double Wall,int32 SignedRoad,double Station,int32 Cell,const FSimulationTime& Ledger)
    {
        FRow& Row=Ring[Seen%History];
        Row=FRow{};
        Row.Frame=GFrameCounter;
        Row.Road=SignedRoad;
        Row.Station=Station;
        Row.Cell=Cell;
        Row.Wall=Wall;
        Row.Executed=Ledger.Executed;
        Row.Lost=Ledger.Discarded;
        Row.Game=FPlatformTime::ToMilliseconds(GGameThreadTime);
        Row.GameWait=FPlatformTime::ToMilliseconds(GGameThreadWaitTime);
        Row.Render=FPlatformTime::ToMilliseconds(GRenderThreadTime);
        Row.RenderWait=FPlatformTime::ToMilliseconds(GRenderThreadWaitTime);
        Row.Swap=FPlatformTime::ToMilliseconds(GSwapBufferTime);
        return Row;
    }
    void Record(double Start,const FSimulationTime& Ledger)
    {
        FRow& Row=Ring[Seen%History];
        Row.Work=1000.*(FPlatformTime::Seconds()-Start);
        Row.Executed=Ledger.Executed-Row.Executed;
        Row.Lost=Ledger.Discarded-Row.Lost;
        Row.GC=Collections;
        Row.Collection=GCMs;
        Collections=0;
        GCMs=0.;
        Row.Mirror=int32(Saddle::MirrorFrame==GFrameCounter);
        Row.Blocks=Saddle::ResidentBlocks;
        if (Saddle::ForestFrame==GFrameCounter)
        {
            Row.Added=Saddle::ForestAdded;
            Row.Removed=Saddle::ForestRemoved;
        }
        ++Seen;
        static const bool bMotionProbe=FParse::Param(FCommandLine::Get(),TEXT("MotionProbe"));
        const bool Trigger=bMotionProbe || Row.Wall>33.3 || Row.Work>33.3 || Row.Lost ||
            (FMath::Abs(Row.Road)==63 && FMath::Abs(Row.Station-128.)<=8.);
        if (Trigger || Tail)
        {
            for (int32 I=Trigger && !Tail ? FMath::Max(0,Seen-History) : Seen-1; I<Seen; ++I)
            {
                const FRow& Prior=Ring[I%History];
                if (Selected.Num() && Prior.Frame<=Selected.Last().Frame) continue;
                if (Selected.Num()<Capacity) Selected.Add(Prior);
                else ++Overflow;
            }
            Tail=Trigger ? 24 : Tail-1;
        }
    }
    bool Save(const FString& LapFile) const
    {
        FString Csv=TEXT("ueFrame,road,station,cell,wallMs,workMs,pinMs,advanceMs,checkMs,viewMs,environmentMs,steps,lost,frontContact,rearContact,mirror,added,removed,blocks,gcCount,gcMs,gameMs,gameWaitMs,renderMs,renderWaitMs,swapMs\n");
        for (const FRow& R:Selected)
            Csv.Appendf(TEXT("%llu,%d,%.4f,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%llu,%llu,%d,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n"),
                R.Frame,R.Road,R.Station,R.Cell,R.Wall,R.Work,R.Pin,R.Advance,R.Check,R.View,R.Environment,
                R.Executed,R.Lost,R.Front,R.Rear,R.Mirror,R.Added,R.Removed,R.Blocks,R.GC,R.Collection,
                R.Game,R.GameWait,R.Render,R.RenderWait,R.Swap);
        UE_LOG(LogTemp,Display,TEXT("P021 events frames=%d rows=%d overflow=%d"),Seen,Selected.Num(),Overflow);
        return FFileHelper::SaveStringToFile(Csv,*(FPaths::ProjectSavedDir()/(FString(TEXT("P021_"))+LapFile)),
            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) && !Overflow;
    }
};
