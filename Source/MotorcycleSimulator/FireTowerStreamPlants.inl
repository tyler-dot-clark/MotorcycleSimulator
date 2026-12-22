#pragma once
#if WITH_EDITOR
namespace FireTowerBridge
{
    // Capture the original ordered pass once. The seed list contains placement
    // metadata, never renderer, physics or registered instance resources.
    // Core IDs come from the original pass, not the order tiles come online.
    struct FStreamPlants
    {
        using FGroup=UInstancedStaticMeshComponent;
        using FCore=UCrashScenery::FCore;
        struct FSeed
        {
            FVector Cm;
            FVector3f Size;
            FQuat4f Rotation;
            explicit FSeed(const FTransform& T)
                : Cm(T.GetTranslation()),Size(T.GetScale3D()),Rotation(T.GetRotation()) {}
            FTransform Frame() const { return {FQuat(Rotation).GetNormalized(),Cm,FVector(Size)}; }
        };
        enum class EKind : uint8 { Tree, Low, Structure, Proxy };
        struct FBatch
        {
            // Shape and render settings are shared by species. The palette
            // entry never points at a streamed detail group.
            TWeakObjectPtr<FGroup> Palette;
            EKind Kind=EKind::Tree;
            TArray<FSeed> Seeds;
            TArray<FCore> Cores;
        };
        struct FSlot
        {
            TArray<FBatch> Batches;
            TArray<FBoxSphereBounds> Brush;
            TArray<TWeakObjectPtr<FGroup>> Live;
            int32 Inserted=0, Distant=0;
            FVector ProbeCm=FVector::ZeroVector;
            uint32 ProbeId=0;
        };
        FSlot Slots[4];
        TWeakObjectPtr<UCrashScenery> Contact;
        static FName Tag(int32 Id) { return FName(*FString::Printf(TEXT("QT_Plants_%d"),Id)); }

        uint64 RecipeBytes(int32 Id) const
        {
            const auto& S=Slots[Id];
            uint64 Total=S.Batches.GetAllocatedSize()+S.Brush.GetAllocatedSize()+S.Live.GetAllocatedSize();
            for (const auto& B:S.Batches) Total+=B.Seeds.GetAllocatedSize()+B.Cores.GetAllocatedSize();
            return Total;
        }

        // Logical bytes of live ISM matrices, mapped contacts and soft
        // bounds. Excludes UE object, map slack, Chaos and GPU allocation.
        uint64 LiveBytes(int32 Id) const
        {
            const auto& S=Slots[Id];
            uint64 Total=S.Inserted*sizeof(FBoxSphereBounds);
            for (int32 I=0; I<S.Live.Num(); ++I)
                Total+=S.Live[I]->GetInstanceCount()*sizeof(FInstancedStaticMeshInstanceData)
                    +S.Batches[I].Cores.Num()*sizeof(FCore);
            return Total;
        }

        static FIntPoint Bin(FVector P)
        {
            return {FMath::FloorToInt32(P.X/8.),FMath::FloorToInt32(P.Y/8.)};
        }

        bool Capture(FFlintImpl& Impl)
        {
            auto* Map=Impl.Owner.GetWorld()->GetSubsystem<UCrashScenery>();
            if (!Map || !Impl.Obstacles) return false;
            Contact=Map;
            auto Split=[&](FGroup* Source,EKind Kind)
            {
                const bool Solid=Kind==EKind::Proxy || Kind==EKind::Structure;
                // Bound the number of bodies initialized by one Register call.
                const int32 Limit=Solid ? 192 : 1024;
                const auto* Rows=Map->Solids.Find(Source);
                if (Solid && (!Rows || Rows->Num()!=Source->GetInstanceCount())) return false;
                FBatch* Open[4]{};
                for (int32 I=0; I<Source->GetInstanceCount(); ++I)
                {
                    FTransform T;
                    if (!Source->GetInstanceTransform(I,T)) return false;
                    const FVector P=T.GetTranslation()*.01;
                    const auto Id=FireTowerData::Owner(P.X,P.Y);
                    auto& Slot=Slots[Id];
                    auto*& Batch=Open[Id];
                    if (!Batch || Batch->Seeds.Num()==Limit)
                    {
                        Batch=&Slot.Batches.AddDefaulted_GetRef();
                        Batch->Palette=Source;
                        Batch->Kind=Kind;
                    }
                    Batch->Seeds.Emplace(T);
                    if (!Solid) continue;
                    const auto& Core=(*Rows)[I];
                    if (!Core.Id) return false;
                    Batch->Cores.Add(Core);
                    if (Core.bTrunk && !Slot.ProbeId && FMath::Abs(P.X-FireTowerData::CutX)>32.
                        && FMath::Abs(P.Y-FireTowerData::CutY)>32.)
                    {
                        Slot.ProbeCm=T.GetTranslation();
                        Slot.ProbeId=Core.Id;
                    }
                }
                Map->Solids.Remove(Source);
                // Keep continuous wall, rail and tower visuals in the shared
                // skyline. Their solid cores are exclusively owned by tiles.
                Source->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                if (Kind!=EKind::Structure) Source->ClearInstances();
                Source->RegisterComponent();
                return true;
            };
            for (const auto& Pair:Impl.Plants)
            {
                const FString Name=Pair.Key.ToString();
                FGroup* Group=Pair.Value;
                // These M2 species already represent distant trees out to
                // 1.4/3.5 km. Never replace visible ones with a cheaper model.
                if (Name.StartsWith(TEXT("CountyCanopy")) || Name.StartsWith(TEXT("ValleyTreeFar")))
                {
                    Group->RegisterComponent();
                    for (int32 I=0; I<Group->GetInstanceCount(); ++I)
                    {
                        FTransform T;
                        if (!Group->GetInstanceTransform(I,T)) return false;
                        const auto P=T.GetTranslation()*.01;
                        ++Slots[FireTowerData::Owner(P.X,P.Y)].Distant;
                    }
                }
                else if (!Split(Group,Name.StartsWith(TEXT("ValleyTree")) ? EKind::Tree : EKind::Low)) return false;
            }
            if (!Split(Impl.Obstacles,EKind::Proxy)) return false;
            for (const auto& Pair:Impl.Batches)
            {
                if (Pair.Value->GetCollisionEnabled()==ECollisionEnabled::NoCollision)
                    Pair.Value->RegisterComponent();
                else if (!Split(Pair.Value,EKind::Structure)) return false;
            }
            Impl.Obstacles=nullptr;
            Impl.Plants.Empty();
            Impl.Batches.Empty();
            // Keep 8 m soft-contact bins indivisible to preserve overlap
            // ordering near a cut. The center owns the entire bin.
            for (const auto& Pair:Map->Cells)
                Slots[FireTowerData::Owner(Pair.Key.X*8.+4.,Pair.Key.Y*8.+4.)].Brush.Append(Pair.Value);
            Map->Cells.Empty();
            for (auto& Slot:Slots)
            {
                if (!Slot.ProbeId || Slot.Batches.IsEmpty()) return false;
                Slot.Brush.Shrink();
                Slot.Live.Reserve(Slot.Batches.Num());
                for (auto& B:Slot.Batches)
                {
                    B.Seeds.Shrink();
                    B.Cores.Shrink();
                }
            }
            return true;
        }

        bool AddOne(int32 Id,TArray<UActorComponent*>& Parts)
        {
            auto& Slot=Slots[Id];
            auto* Map=Contact.Get();
            if (Slot.Live.Num()<Slot.Batches.Num())
            {
                const auto& B=Slot.Batches[Slot.Live.Num()];
                FGroup* Template=B.Palette.Get();
                auto* Owner=Template->GetOwner();
                FGroup* Group=NewObject<FGroup>(Owner);
                Group->ComponentTags.Add(Tag(Id));
                Group->SetupAttachment(Owner->GetRootComponent());
                Group->SetMobility(EComponentMobility::Static);
                Group->SetGenerateOverlapEvents(false);
                Group->SetCanEverAffectNavigation(false);
                Group->SetCollisionProfileName(B.Kind==EKind::Structure ?
                    UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
                Group->SetStaticMesh(Template->GetStaticMesh());
                Group->SetHiddenInGame(true);
                if (B.Cores.IsEmpty())
                {
                    Group->SetCastShadow(Template->CastShadow);
                    // The foliage material belongs to the shared species
                    // static mesh, including its live wind and tint controls.
                    if (Group->GetMaterial(0)!=Template->GetMaterial(0))
                        Group->SetMaterial(0,Template->GetMaterial(0));
                    Group->SetVisibleInRayTracing(false);
                    Group->SetWorldPositionOffsetDisableDistance(Template->GetWorldPositionOffsetDisableDistance());
                    CountyGraphics::CopyPlantBand(Template,Group);
                }
                else
                {
                    Group->SetCastShadow(false);
                    Group->SetVisibility(false);
                    if (B.Kind==EKind::Proxy)
                    {
                        Group->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                        Group->SetCollisionObjectType(ECC_WorldStatic);
                        Group->SetCollisionResponseToAllChannels(ECR_Ignore);
                        Group->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
                        Group->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
                    }
                    Map->Solids.Add(Group,B.Cores);
                }
                TArray<FTransform> Items;
                Items.Reserve(B.Seeds.Num());
                for (const auto& Seed:B.Seeds) Items.Add(Seed.Frame());
                Group->AddInstances(Items,false,false,false);
                Group->RegisterComponent();
                Slot.Live.Add(Group);
                Parts.Add(Group);
            }
            const int32 End=FMath::Min(Slot.Inserted+256,Slot.Brush.Num());
            while (Slot.Inserted<End)
            {
                const auto& Bounds=Slot.Brush[Slot.Inserted++];
                Map->Cells.FindOrAdd(Bin(Bounds.Origin)).Add(Bounds);
            }
            return Slot.Live.Num()==Slot.Batches.Num() && Slot.Inserted==Slot.Brush.Num();
        }

        void ShowFar(int32 Id,bool bShow)
        {
            auto& Slot=Slots[Id];
            for (int32 I=0; I<Slot.Live.Num(); ++I)
                if (Slot.Batches[I].Cores.IsEmpty()) Slot.Live[I]->SetHiddenInGame(bShow);
        }

        void ResetCell(int32 Id)
        {
            auto& Slot=Slots[Id];
            auto* Map=Contact.Get();
            for (int32 I=0; I<Slot.Live.Num(); ++I)
            {
                FGroup* Group=Slot.Live[I].Get();
                if (Slot.Batches[I].Cores.IsEmpty()) CountyGraphics::RemovePlantBand(Group);
                else Map->Solids.Remove(Group);
            }
            for (int32 I=0; I<Slot.Inserted; ++I) Map->Cells.Remove(Bin(Slot.Brush[I].Origin));
            Slot.Inserted=0;
            Slot.Live.Reset();
        }

        // Test-only audit. Check the registered scene, not just the recipe
        // counters, and fire a real pawn-channel trace through an isolated
        // trunk at the same position on both sides of the lifecycle.
        bool Verify(int32 Id,bool bLive) const
        {
            const auto& Slot=Slots[Id];
            auto* Map=Contact.Get();
            if (!Map || Slot.Batches.IsEmpty() || !Slot.Batches[0].Palette.IsValid()) return false;
            int32 Groups=0, Trees=0, Under=0, Solids=0, Trunks=0, Brush=0;
            TSet<uint32> CoreIds;
            const auto Name=Tag(Id);
            TInlineComponentArray<FGroup*> All;
            Slot.Batches[0].Palette->GetOwner()->GetComponents(All);
            for (auto* G:All)
                if (G->ComponentHasTag(Name) && G->IsRegistered()) ++Groups;
            if (Groups!=Slot.Live.Num() || Groups!=(bLive ? Slot.Batches.Num() : 0)) return false;
            for (int32 I=0; I<Groups; ++I)
            {
                const auto& B=Slot.Batches[I];
                auto* Group=Slot.Live[I].Get();
                if (!Group || !Group->IsRegistered() || Group->GetInstanceCount()!=B.Seeds.Num()
                    || !B.Palette.IsValid() || Group->GetStaticMesh()!=B.Palette->GetStaticMesh()) return false;
                FHitResult H;
                H.Component=Group;
                for (int32 J=0; J<B.Seeds.Num(); ++J)
                {
                    FTransform Actual;
                    if (!Group->GetInstanceTransform(J,Actual) || !Actual.Equals(B.Seeds[J].Frame(),1.e-5)) return false;
                    if (B.Kind==EKind::Tree) ++Trees;
                    else if (B.Kind==EKind::Low) ++Under;
                    else
                    {
                        H.Item=J;
                        const auto Core=UCrashScenery::Resolve(H);
                        const auto& Expected=B.Cores[J];
                        if (!Core.Id || CoreIds.Contains(Core.Id) || Core.Id!=Expected.Id
                            || Core.bTrunk!=Expected.bTrunk || Core.Material!=Expected.Material) return false;
                        CoreIds.Add(Core.Id);
                        ++Solids;
                        if (Core.bTrunk) ++Trunks;
                    }
                }
            }
            for (const auto& Pair:Map->Cells)
                if (FireTowerData::Owner(Pair.Key.X*8.+4.,Pair.Key.Y*8.+4.)==uint32(Id)) Brush+=Pair.Value.Num();
            FHitResult Hit;
            const FVector Delta(65.,0.,0.);
            const bool bBlocked=Map->GetWorld()->LineTraceSingleByChannel(Hit,Slot.ProbeCm-Delta,Slot.ProbeCm+Delta,ECC_Pawn);
            const uint32 Found=UCrashScenery::Resolve(Hit).Id;
            UE_LOG(LogTemp,Display,TEXT("FireTowerM3 scenery tile=%d live=%d detailTrees=%d under=%d distant=%d trunks=%d solids=%d brush=%d groups=%d probe=%u found=%u"),
                Id,int32(bLive),Trees,Under,Slot.Distant,Trunks,Solids,Brush,Groups,Slot.ProbeId,Found);
            return bBlocked==bLive && Found==(bLive ? Slot.ProbeId : 0u)
                && Brush==(bLive ? Slot.Brush.Num() : 0) && (!bLive || (Trees>0 && Trees+Slot.Distant==Trunks));
        }
    };
}
#endif
