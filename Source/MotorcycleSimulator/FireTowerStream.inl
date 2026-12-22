// Editor-only M3. The game thread publishes a decoded leaf only after both
// the live deck probe and the scenery registrations have succeeded.
#pragma once
#include "Async/Async.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/PlatformMemory.h"
#include "RenderCommandFence.h"
#include "WheelDynamics.h"
#include "FireTowerStreamLand.inl"
#include "FireTowerStreamPlants.inl"

namespace TowerStream
{
using FLeaf=FireTowerData::Mesh;
enum class EState { Active, Retiring, Fence, Empty, Reading, Building, Failed };

struct FPayload
{
    FLeaf Leaf;
    double DecodeMs=0.;
    bool bValid=false;
};

struct FSlot
{
    FLand Land;
    TArray<UActorComponent*> Parts;
    TArray<TWeakObjectPtr<UActorComponent>> Old;
    FRenderCommandFence Fence;
    TFuture<TUniquePtr<FPayload>> Task;
    TUniquePtr<FPayload> Pending;
    EState State=EState::Empty;
    int32 Generation=1;
    double Start=0., Latency=0., DecodeMs=0., WorkMs=0., MaxSlice=0.;
    bool bLand=false;
    bool bObsolete=false;
    const TCHAR* Reason=TEXT("startup");
    double Distance=0.;
};

struct FSession
{
    FFlintImpl Scene;
    FireTowerBridge::FStreamPlants Plants;
    FLeaf& Root;
    FSlot Cells[4];
    double Station=12.;
    int32 Cycle=0;
    bool bCollect=false;
    bool bHeld=false;
    int32 Fault=0;
    int32 LastTire[2]={-1,-1};
    int32 LastGeneration[2]={};
    int32 LastKey[2]={-1,-1},LastDir[2]={};
    double LastD[2]={};
    int32 ExpectedParts=0;
    uint64 ExpectedBytes=0;
    explicit FSession(FFlintImpl& Impl)
        : Scene(Impl.Owner,Impl.Cube,Impl.Round,Impl.Surface), Root(FireTower::StreamRoot())
    {
        for (int32 I=0;I<int32(ECountyLayer::Count);++I) Scene.Layers[I]=Impl.Layers[I];
    }
    static const TCHAR* Name(int32 Id)
    {
        static constexpr const TCHAR* Labels[]={TEXT("NW"),TEXT("NE"),TEXT("SW"),TEXT("SE")};
        return Labels[Id];
    }
    uint64 Bytes(int32 Id) const
    {
        return Root.Tiles[Id].LeafBytes()+Cells[Id].Land.Bytes+Plants.LiveBytes(Id);
    }
    void Record(int32 Id,const TCHAR* Event) const
    {
        const auto& C=Cells[Id];
        int32 Instances=0;
        for (auto* Part:C.Parts)
            if (auto* Group=Cast<UInstancedStaticMeshComponent>(Part)) Instances+=Group->GetInstanceCount();
        UE_LOG(LogTemp,Display,TEXT("TowerStream event=%s tile=%s gen=%d reason=%s station=%.3f distance=%.2f parts=%d instances=%d bytes=%llu faces=%d panels=%d elapsedMs=%.3f decodeMs=%.3f workMs=%.3f maxSliceMs=%.3f"),
            Event,Name(Id),C.Generation,C.Reason,Station,C.Distance,C.Parts.Num(),Instances,Bytes(Id),
            C.Land.Faces,C.Land.Panels,1000.*(FPlatformTime::Seconds()-C.Start),C.DecodeMs,C.WorkMs,C.MaxSlice);
    }
    bool Deck(int32 Id,bool bLive) const
    {
        // Interior road witnesses well away from both cuts.
        constexpr double Stations[]={250.,4600.,12.,4000.};
        const auto P=Root.At(Stations[Id]);
        if (int32(FireTowerData::Owner(P.X,P.Y))!=Id) return false;
        const FVector Mid=FVector(P.X,P.Y,P.Z)*100., Up(0,0,45.);
        FHitResult Hit;
        const FCollisionQueryParams Params(SCENE_QUERY_STAT(TowerStreamDeck),true);
        const bool Found=Scene.Owner.GetWorld()->LineTraceSingleByChannel(Hit,Mid+Up,Mid-Up,ECC_Visibility,Params);
        if (!bLive) return !Found;
        return Found && Hit.GetComponent() && Hit.GetComponent()->ComponentHasTag(
            FName(*FString::Printf(TEXT("QT_%s"),Name(Id)))) && FMath::Abs(Hit.ImpactPoint.Z-Mid.Z)<.1;
    }
    bool Assemble(int32 Id,const FLeaf& Leaf)
    {
        auto& C=Cells[Id];
        if (!C.bLand)
        {
            C.bLand=C.Land.Step(Scene,Root,Leaf,Id,C.Parts);
            return false;
        }
        return Plants.AddOne(Id,C.Parts);
    }
    bool Activate(int32 Id)
    {
        auto& C=Cells[Id];
        if (C.Parts.IsEmpty() || !Deck(Id,true) ||
            C.Parts.ContainsByPredicate([](auto* Part){return !Part || !Part->IsRegistered();}))
        {
            UE_LOG(LogTemp,Error,TEXT("TowerStream activation probe failed %s"),Name(Id));
            C.State=EState::Failed;
            return false;
        }
        if (C.Pending) Root.Tiles[Id]=std::move(C.Pending->Leaf);
        C.Pending.Reset();
        C.Land.ShowFar(false);
        Plants.ShowFar(Id,false);
        C.State=EState::Active;
        C.Latency=1000.*(FPlatformTime::Seconds()-C.Start);
        Record(Id,TEXT("active"));
        return true;
    }
    bool Begin(FFlintImpl& Impl)
    {
        if (!Plants.Capture(Impl)) return false;
        Station=FireTower::Direction()==1 ? 12. : Root.Samples.back().S-12.;
        const auto P=Root.At(Station);
        for (int32 Id=0;Id<4;++Id)
        {
            auto& C=Cells[Id];
            C.Distance=Separation(FVector(P.X,P.Y,P.Z),Id);
            C.Start=FPlatformTime::Seconds();
            C.Land.Prepare(Scene,Root,Id);
            UE_LOG(LogTemp,Display,TEXT("TowerStream planning tile=%s recipeBytes=%llu"),Name(Id),Plants.RecipeBytes(Id));
            while (!Assemble(Id,Root.Tiles[Id])) {}
            if (!Activate(Id)) return false;
            if (FParse::Param(FCommandLine::Get(),TEXT("FireTowerM2Check")) && !Plants.Verify(Id,true)) return false;
        }
        ExpectedParts=Cells[1].Parts.Num();
        ExpectedBytes=Bytes(1);
        return true;
    }
    void Release(int32 Id,const TCHAR* Why)
    {
        auto& C=Cells[Id];
        check(C.State==EState::Active);
        C.Start=FPlatformTime::Seconds();
        C.Reason=Why;
        C.MaxSlice=C.WorkMs=C.DecodeMs=0.;
        Record(Id,TEXT("release_requested"));
        C.Land.ShowFar(true);
        Plants.ShowFar(Id,true);
        C.Land.Cancel();
        Plants.ResetCell(Id);
        C.bLand=false;
        C.Old.Reset();
        Root.Tiles[Id]=FLeaf{};
        C.State=EState::Retiring;
    }
    void Request(int32 Id,const TCHAR* Why)
    {
        auto& C=Cells[Id];
        check(C.State==EState::Empty);
        ++C.Generation;
        C.Start=FPlatformTime::Seconds();
        C.Reason=Why;
        C.MaxSlice=C.WorkMs=C.DecodeMs=0.;
        C.State=EState::Reading;
        C.bObsolete=false;
        Record(Id,TEXT("request"));
        FString Path=FireTower::CellDirectory();
        const int32 Mode=Id==1 ? Fault:0;
        if (Mode==2 || Mode==3)
            FParse::Value(FCommandLine::Get(),Mode==2 ? TEXT("FireTowerM3Missing="):TEXT("FireTowerM3Corrupt="),Path);
        C.Task=Async(EAsyncExecution::ThreadPool,[Id,Mode,Dir=MoveTemp(Path)]{
            const double Start=FPlatformTime::Seconds();
            if (Mode==1 || Mode==4) FPlatformProcess::Sleep(.40f);
            auto Payload=MakeUnique<FPayload>();
            Payload->bValid=FireTower::ReadCell(Dir,Id,Payload->Leaf);
            Payload->DecodeMs=(FPlatformTime::Seconds()-Start)*1000.;
            return Payload;
        });
    }
    void Pump(int32 Id,double Deadline)
    {
        auto& C=Cells[Id];
        const double BeginTime=FPlatformTime::Seconds();
        if (C.State==EState::Retiring)
        {
            do
            {
                auto* Part=C.Parts.Pop(EAllowShrinking::No);
                C.Old.Add(Part);
                Part->DestroyComponent();
            } while (C.Parts.Num() && FPlatformTime::Seconds()<Deadline);
            if (C.Parts.IsEmpty())
            {
                C.Fence.BeginFence();
                C.State=EState::Fence;
            }
        }
        if (C.State==EState::Fence && C.Fence.IsFenceComplete())
        {
            C.State=EState::Empty;
            Record(Id,TEXT("released"));
        }
        if (C.State==EState::Reading && C.Task.IsReady())
        {
            C.Pending=C.Task.Consume();
            C.DecodeMs=C.Pending->DecodeMs;
            if (C.bObsolete)
            {
                C.Pending.Reset();
                C.State=EState::Empty;
                Record(Id,TEXT("stale"));
                return;
            }
            if (!C.Pending->bValid)
            {
                C.Pending.Reset();
                C.State=EState::Failed;
                Record(Id,TEXT("rejected"));
                return;
            }
            C.State=EState::Building;
            Record(Id,TEXT("ready"));
        }
        bool Done=false;
        if (C.State==EState::Building && FPlatformTime::Seconds()<Deadline)
        {
            do { Done=Assemble(Id,C.Pending->Leaf); }
            while (!Done && FPlatformTime::Seconds()<Deadline);
        }
        const double Ms=1000.*(FPlatformTime::Seconds()-BeginTime);
        C.WorkMs+=Ms;
        C.MaxSlice=FMath::Max(C.MaxSlice,Ms);
        if (Done)
        {
            const double Commit=FPlatformTime::Seconds();
            Activate(Id);
            UE_LOG(LogTemp,Display,TEXT("TowerStream commit tile=%s gen=%d ms=%.3f"),Name(Id),C.Generation,(FPlatformTime::Seconds()-Commit)*1000.);
        }
    }
#include "FireTowerStreamPolicy.inl"
    bool Inspect(bool Live)
    {
        const auto& C=Cells[1];
        FireTowerData::Hit H;
        const auto P=Root.At(4600.), SW=Root.At(12.);
        const bool Cpu=Root.Query(P.X,P.Y,H) && H.Kind==1;
        const bool Collision=Deck(1,true);
        const bool SceneOk=Plants.Verify(1,Live);
        const bool Home=Root.Query(SW.X,SW.Y,H) && H.Kind==1 && Deck(2,true);
        const bool Dead=C.Old.Num()==ExpectedParts && !C.Old.ContainsByPredicate(
            [](const auto& Ptr){return Ptr.GetEvenIfUnreachable()!=nullptr;});
        UE_LOG(LogTemp,Display,TEXT("TowerStream cycle=%d state=%s tile=NE gen=%d cpu=%d collision=%d scene=%d sw=%d dead=%d parts=%d bytes=%llu ramMiB=%.2f elapsedMs=%.3f"),
            Cycle,Live ? TEXT("restored"):TEXT("absent"),C.Generation,int32(Cpu),int32(Collision),int32(SceneOk),int32(Home),
            int32(Dead),C.Parts.Num(),Bytes(1),FPlatformMemory::GetStats().UsedPhysical/1048576.,
            Live ? C.Latency : (FPlatformTime::Seconds()-C.Start)*1000.);
        return Dead && Home && SceneOk && Cpu==Live && (Live ? Collision : Deck(1,false)) &&
            C.Parts.Num()==(Live ? ExpectedParts : 0) && Bytes(1)==(Live ? ExpectedBytes : 0);
    }
    int32 RunCycles()
    {
        auto& C=Cells[1];
        if (C.State==EState::Active)
        {
            if (Cycle && !Inspect(true)) return -1;
            if (Cycle==11) return 1;
            ++Cycle;
            C.Distance=std::hypot(FireTowerData::CutX-Root.At(12.).X,Root.At(12.).Y-FireTowerData::CutY);
            Release(1,TEXT("cycle"));
            bCollect=false;
        }
        if (C.State==EState::Failed || FPlatformTime::Seconds()-C.Start>20.) return -1;
        if (C.State==EState::Empty)
        {
            if (!bCollect)
            {
                // Test only. Normal play defers reclamation to the engine.
                GEngine->ForceGarbageCollection(true);
                bCollect=true;
                return 0;
            }
            if (C.Old.ContainsByPredicate([](const auto& P){ return P.GetEvenIfUnreachable()!=nullptr; })) return 0;
            if (!Inspect(false)) return -1;
            Request(1,TEXT("cycle"));
        }
        Pump(1,FPlatformTime::Seconds()+.001);
        return 0;
    }
};

static TUniquePtr<FSession> Session;
static bool Start(FFlintImpl& Impl)
{
    Session=MakeUnique<FSession>(Impl);
    FWorldDelegates::OnWorldCleanup.AddWeakLambda(&Impl.Owner,[World=Impl.Owner.GetWorld()](UWorld* Closing,bool,bool)
    {
        if (Closing==World) Session.Reset();
    });
    return Session->Begin(Impl);
}
}
int32 FireTower::CycleTest()
{
    return TowerStream::Session ? TowerStream::Session->RunCycles() : -1;
}
bool FireTower::AdvanceStream(FVector P,FVector V,double S,const FVector* Destination)
{
    return TowerStream::Session && TowerStream::Session->Advance(P,V,S,Destination);
}
void FireTower::UseTires(FVector P,FVector Forward,double S)
{
    if (TowerStream::Session) TowerStream::Session->Tires(P,Forward,S);
}
bool FireTower::ActiveCell(int32 Id)
{
    return TowerStream::Session && TowerStream::Session->Cells[Id].State==TowerStream::EState::Active;
}
int32 FireTower::CellGeneration(int32 Id)
{
    return Id>=0 && Id<4 && ActiveCell(Id) ? TowerStream::Session->Cells[Id].Generation : 0;
}
#include "FireTowerJunctionCycle.inl"
bool FireTower::VacantCell(int32 Id)
{
    return TowerStream::Session && TowerStream::Session->Cells[Id].State==TowerStream::EState::Empty;
}
bool FireTower::SceneCheck(int32 Id,bool bLive)
{
    return TowerStream::Session && TowerStream::Session->Plants.Verify(Id,bLive) && TowerStream::Session->Deck(Id,bLive);
}

// Isolated, parked view tests. Never retire an occupied quadrant.
int32 FireTower::StageCell(int32 Id,bool bLoad,FVector P,double S)
{
    auto& Map=*TowerStream::Session;
    using E=TowerStream::EState;
    Map.Station=S;
    auto& C=Map.Cells[Id];
    C.Distance=Map.Separation(P,Id);
    if (C.State==E::Failed || (!bLoad && C.Distance<64.)) return -1;
    if (C.State==(bLoad ? E::Active : E::Empty)) return SceneCheck(Id,bLoad) ? 1 : -1;
    if (C.State==E::Active) Map.Release(Id,TEXT("fixture"));
    else if (C.State==E::Empty) Map.Request(Id,TEXT("fixture"));
    Map.Pump(Id,FPlatformTime::Seconds()+.002);
    return 0;
}

void FireTower::FaultSource(int32 Mode)
{
    auto& Map=*TowerStream::Session;
    auto& C=Map.Cells[1];
    if (C.State==TowerStream::EState::Failed) C.State=TowerStream::EState::Empty;
    Map.Fault=Mode;
    Map.bHeld=false;
}
bool FireTower::FaultHold() { return TowerStream::Session->bHeld; }
bool FireTower::FaultGate() { return TowerStream::Session && TowerStream::Session->Fault>=2; }
bool FireTower::FaultRejected() { return TowerStream::Session->Cells[1].State==TowerStream::EState::Failed; }
