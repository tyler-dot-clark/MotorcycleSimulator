// Included inside SaddleWoods, Development Editor only. Keep the skyline on
// screen. Stream only the movable ISM copies, never the authoritative roots.
struct FVergeDetail
{
	enum ELayer { Tips, Accent, Stem, Layers };
	static constexpr int32 CellM=64;
	static constexpr int32 Budget=192,StemM=620;
	struct FPage
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Near,Far;
		TWeakObjectPtr<UInstancedStaticMeshComponent> OtherNear,OtherFar;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Shadow,OtherShadow;
		TArray<FTransform> Poses,Distant;
		TArray<FPrimitiveInstanceId> Ids,ShadowIds;
		FVector2D Center;
		ELayer Layer=Tips;
		double LoadM=0.;
		bool bNear=false;
	};
	TArray<FPage> Pages;
	TMap<FIntPoint,TArray<int32>> Grid;
	TSet<int32> Active;
	TArray<int32> Changes;
	FVector Last=FVector::ZeroVector;
	bool bEnabled=false,bAudit=false,bStarted=false,bPending=false;
	int32 Live[Layers]={},Total[Layers]={},Copies=0;
	uint32 Digest=0;
	bool bLocalCasters=false,bGrouped=false;
	uint32 DisplayRevision=0;
	TMap<FIntPoint,UInstancedStaticMeshComponent*> FarRegions;
	struct FAnchor
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Mesh;
		FPrimitiveInstanceId Id;
		FTransform Pose;
	};
	TArray<FAnchor> Anchors;

	static FIntPoint Cell(FVector P)
	{
		return {FMath::FloorToInt32(P.X/CellM),FMath::FloorToInt32(P.Y/CellM)};
	}

	void Start()
	{
		CycleStems.Reset();
		bEnabled=Vegetation04::Enabled() && FParse::Param(FCommandLine::Get(),TEXT("TreeStreakFix")) &&
			FParse::Param(FCommandLine::Get(),TEXT("Vegetation05"));
		bAudit=FParse::Param(FCommandLine::Get(),TEXT("CountyTest"));
		bLocalCasters=bEnabled && FParse::Param(FCommandLine::Get(),TEXT("Vegetation06")) &&
			FParse::Param(FCommandLine::Get(),TEXT("Performance01"));
		bGrouped=bLocalCasters && GroupCasters();
		DisplayRevision=CountyGraphics::Revision();
		if (bEnabled && bAudit && FParse::Param(FCommandLine::Get(),TEXT("VergeScale"))) Copies=4;
	}

	// Moving a distant instance invalidates the whole primitive in the shadow cache.
	// Keep rigid groups spatially local. Pages, IDs and loading radii are unchanged.
	static UInstancedStaticMeshComponent* LocalCaster(UInstancedStaticMeshComponent* Source,int32 ShadowLOD=INDEX_NONE)
	{
		auto* Group=NewObject<UInstancedStaticMeshComponent>(Source->GetOwner(),NAME_None,RF_Transient);
		Group->SetupAttachment(Source->GetAttachParent());
		Group->SetMobility(Source->Mobility);
		Group->SetGenerateOverlapEvents(false);
		Group->SetCanEverAffectNavigation(false);
		Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Group->SetStaticMesh(Source->GetStaticMesh());
		Group->SetVisibleInRayTracing(false);
		Group->SetRemoveSwap();
		Group->bOverrideMinLOD=Source->bOverrideMinLOD;
		Group->MinLOD=Source->MinLOD;
		Group->SetCastShadow(Source->CastShadow);
		Group->ShadowCacheInvalidationBehavior=Source->ShadowCacheInvalidationBehavior;
		for (int32 I=0;I<Source->GetNumMaterials();++I) Group->SetMaterial(I,Source->GetMaterial(I));
		if (ShadowLOD!=INDEX_NONE) ConfigureShadow(Source,Group,ShadowLOD);
		CountyGraphics::CopyPlantBand(Source,Group);
		Group->RegisterComponent();
		return Group;
	}

	#include "PerfTreeShadows.inl"

	// Each source component owns one form, material, shadow and quality band.
	// The order within a page is stable even after ISM remove-swap.
	void Queue(UInstancedStaticMeshComponent* Mesh,const TArray<FTransform>& Poses,ELayer Layer,
		UInstancedStaticMeshComponent* Far=nullptr,double HeightM=0.,int32 ShadowLOD=INDEX_NONE)
	{
		if (Poses.IsEmpty()) return;
		Mesh->SetRemoveSwap();
		// 1.19 is the maximum CountyGraphics band. Include mesh extent,
		// mirrors, a movement stride and ample time to drain the queue.
		// In expanded woods each nearby tree has an 8–10k triangle trunk.
		// Keep the permanent bark support and full canopy past the close band.
		const double Radius=Layer==Stem ? (FParse::Param(FCommandLine::Get(),TEXT("Vegetation06")) ? 155. : StemM)
			: Layer==Tips ? 345. : 200.;
		const int32 First=Pages.Num();
		// The seven small shade-pocket groups otherwise all cross zero on
		// the same frame. Keep one real authored instance in each so UE can
		// build the scene proxies during setup. Same band, no extra plants.
		const bool Anchor=Layer==Accent && Saddle::Performance02() &&
			!FParse::Param(FCommandLine::Get(),TEXT("P2ColdAccents"));
		if (Anchor)
		{
			Anchors.Add(FAnchor{Mesh,Mesh->AddInstanceById(Poses[0]),Poses[0]});
			++Live[Layer];
		}
		TMap<FIntPoint,int32> Current;
		TMap<FIntPoint,UInstancedStaticMeshComponent*> Regions;
		for (int32 Copy=0;Copy<=Copies;++Copy)
		{
			// QA only. Repeat the actual detail distribution in remote cells.
			// No duplication of permanent scenery or collision in the ride.
			for (int32 J=Anchor && Copy==0 ? 1:0;J<Poses.Num();++J)
			{
				auto Pose=Poses[J];
				if (Copy) Pose.AddToTranslation(FVector(800000.+(Copy-1)*300.,(Copy-1)*500.,0.));
				const FIntPoint Key=Cell(Pose.GetLocation()*.01);
				auto& Index=Current.FindOrAdd(Key,INDEX_NONE);
				if (Index==INDEX_NONE || Pages[Index].Poses.Num()>=64)
				{
					Index=Pages.AddDefaulted();
					auto& Page=Pages[Index];
					Page.Layer=Layer;
					Page.Near=Mesh;
					// Performance 02 uses shared near groups at every clock setting.
                    // Do not allocate thousands of unused companion proxies.
                    if (bLocalCasters && (!Saddle::Expansion02() || bGrouped) && (Layer==Tips || Layer==Stem))
					{
						const FIntPoint Region=Layer==Tips ? Key :
							FIntPoint(FMath::FloorToInt(Key.X/3.),FMath::FloorToInt(Key.Y/3.));
						auto*& Group=Regions.FindOrAdd(Region);
						if (!Group) Group=Regions.Num()==1 ? Mesh : LocalCaster(Mesh);
						if (Group!=Mesh)
						{
							Page.OtherNear=Group;
							if (bGrouped) Swap(Page.Near,Page.OtherNear);
						}
					}
					// Stress copies measure detail residency in isolation.
					if (!Copy) Page.Far=Far;
					if (!Copy && Far && bLocalCasters && Layer==Stem)
					{
						// The distant trunk mesh is shared by all species.
						const FIntPoint Region(FMath::FloorToInt(Key.X/4.),FMath::FloorToInt(Key.Y/4.));
						auto*& Proxy=FarRegions.FindOrAdd(Region);
						if (!Proxy) Proxy=FarRegions.Num()==1 ? Far : LocalCaster(Far);
						// Keep the distant support in independent blocks. Exchanging a
                        // few nearby stems must never rebuild the countywide buffer.
                        if (Saddle::Expansion02()) Page.Far=Proxy;
                        else if (Proxy!=Far)
						{
							Page.OtherFar=Proxy;
							if (bGrouped) Swap(Page.Far,Page.OtherFar);
						}
					}
					Page.LoadM=Radius;
					Page.Center=FVector2D(Key.X+.5,Key.Y+.5)*CellM;
					Grid.FindOrAdd(Key).Add(Index);
				}
				auto& Page=Pages[Index];
				Page.Poses.Add(Pose);
				if (Page.Far.IsValid())
				{
					// At >620 m the original masked crown stays in place. Its
					// subpixel support uses the engine cylinder and same bark.
					const auto Scale=Pose.GetScale3D();
					const double Height=HeightM*Scale.Z*.74;
					Page.Distant.Emplace(Pose.GetRotation(),Pose.GetLocation()+FVector(0.,0.,Height*50.),
						FVector(.38*Scale.X,.38*Scale.Y,Height));
				}
			}
		}
		if (ShadowLOD!=INDEX_NONE) BindShadows(First,ShadowLOD,Poses.Num());
		for (int32 I=First;I<Pages.Num();++I)
		{
			auto& Page=Pages[I];
			if (auto* Proxy=Page.Far.Get()) Page.Ids=Proxy->AddInstancesById(Page.Distant,false,false);
		}
		Total[Layer]+=Poses.Num();
		if (!Regions.IsEmpty()) UE_LOG(LogTemp,Display,TEXT("Performance01 layer=%d grouped=%d groups=%d trees=%d"),int32(Layer),int32(bGrouped),Regions.Num(),Poses.Num());
		if (bAudit)
			UE_LOG(LogTemp,Display,TEXT("V05 source=%s layer=%d authored=%d material=%s pages=%d lods=%d tris=%d"),
				*Mesh->GetStaticMesh()->GetName(),int32(Layer),Poses.Num(),*GetPathNameSafe(Mesh->GetMaterial(0)),
				Pages.Num()-First,Mesh->GetStaticMesh()->GetNumLODs(),Mesh->GetStaticMesh()->GetNumTriangles(0));
	}

	static double Distance2(const FPage& Page,FVector P)
	{
		const auto Offset=(Page.Center-FVector2D(P.X,P.Y)).GetAbs();
		return FVector2D(FMath::Max(0.,Offset.X-CellM*.5),FMath::Max(0.,Offset.Y-CellM*.5)).SizeSquared();
	}

	// Changing sun direction invalidates the directional cache every frame.
	// Prefer the original large batches in that mode. Exchange bindings only
	// on a settings change, preserving the live set and all pending work.
	void SetGrouped(bool bUseRegions)
	{
		if (bGrouped==bUseRegions) return;
		const double Start=FPlatformTime::Seconds();
		int32 Moved=0;
		for (auto& Page:Pages)
		{
			auto* Old=(Page.bNear ? Page.Near : Page.Far).Get();
			if (Page.OtherNear.IsValid())
			{
				Swap(Page.Near,Page.OtherNear);
				if (Page.bNear) RetireShadow(Page);
				Swap(Page.Shadow,Page.OtherShadow);
				if (Page.bNear) LoadShadow(Page);
			}
			if (Page.OtherFar.IsValid()) Swap(Page.Far,Page.OtherFar);
			auto* Next=(Page.bNear ? Page.Near : Page.Far).Get();
			if (!Old || Old==Next) continue;
			Old->RemoveInstancesById(Page.Ids,false);
			Page.Ids=Next->AddInstancesById(Page.bNear ? Page.Poses : Page.Distant,false,false);
			Moved+=Page.Ids.Num();
		}
		bGrouped=bUseRegions;
		UE_LOG(LogTemp,Display,TEXT("Performance01 grouped=%d rebound=%d ms=%.3f"),
			int32(bGrouped),Moved,1000.*(FPlatformTime::Seconds()-Start));
	}

	bool GroupCasters() const
	{
		if (FParse::Param(FCommandLine::Get(),TEXT("P2Regions"))) return true;
		if (Saddle::Performance02()) return false;
		return !CountyGraphics::Current().Cycle;
	}

	void Tick(FVector P)
	{
		if (!bEnabled || Pages.IsEmpty()) return;
		if (bLocalCasters && DisplayRevision!=CountyGraphics::Revision())
		{
			DisplayRevision=CountyGraphics::Revision();
			SetGrouped(GroupCasters());
			UpdateCycleStems();
		}
		const double Travel2=FVector::DistSquared2D(Last,P);
		if (bStarted && !bPending && Travel2<64.) return;
		const double StartTime=FPlatformTime::Seconds();
		const bool Jump=!bStarted || Travel2>40.*40.;
		Last=P;
		bStarted=true;
		Changes.Reset();
		const auto Key=Cell(P);
		// Search a fixed neighbourhood, then only live pages for retirement.
		constexpr int32 Reach=1+StemM/CellM;
		for (int32 X=Key.X-Reach;X<=Key.X+Reach;++X)
			for (int32 Y=Key.Y-Reach;Y<=Key.Y+Reach;++Y)
				if (const auto* List=Grid.Find({X,Y}))
					for (int32 I:*List)
						if (!Pages[I].bNear && Distance2(Pages[I],P)<=FMath::Square(Pages[I].LoadM)) Changes.Add(I);
		for (int32 I:Active)
			if (Distance2(Pages[I],P)>FMath::Square(Pages[I].LoadM+72.)) Changes.Add(I);

		int32 Added=0,Removed=0,Cost=0;
		bPending=false;
		for (int32 I:Changes)
		{
			auto& Page=Pages[I];
			auto* Mesh=Page.Near.Get();
			if (!Mesh) continue;
			auto* Far=Page.Far.Get();
			const int32 Count=Page.Poses.Num(),Writes=Count*(Far ? 2:1);
			// On travel rebuild in the same tick before the destination renders.
			if (!Jump && Cost+Writes>Budget) { bPending=true; break; }
			Cost+=Writes;
			if (Page.bNear)
			{
				Mesh->RemoveInstancesById(Page.Ids,false);
				Page.Ids.Reset();
				RetireShadow(Page);
				if (Far) Page.Ids=Far->AddInstancesById(Page.Distant,false,false);
				Active.Remove(I);
				Live[Page.Layer]-=Count;
				Removed+=Count;
			}
			else
			{
				if (Far) Far->RemoveInstancesById(Page.Ids,false);
				Page.Ids=Mesh->AddInstancesById(Page.Poses,false,false);
				LoadShadow(Page);
				Active.Add(I);
				Live[Page.Layer]+=Count;
				Added+=Count;
			}
			Page.bNear=!Page.bNear;
			Digest^=GetTypeHash(I+1)*2654435761u;
		}
		if (bAudit && (Jump || Cost))
		{
			const double Ms=1000.*(FPlatformTime::Seconds()-StartTime);
			UE_LOG(LogTemp,Display,TEXT("V05 update jump=%d x=%.1f y=%.1f add=%d release=%d writes=%d tips=%d accents=%d trunks=%d pending=%d digest=%08x ms=%.4f"),
				Jump,P.X,P.Y,Added,Removed,Cost,Live[Tips],Live[Accent],Live[Stem],bPending,Digest,Ms);
		}
	}

	// Isolated stress probe only. Exercise the real ISM ID map, including
	// swapped indices, with no simulated ride or relocation of the player.
	void Audit()
	{
		if (!Copies || Pages.IsEmpty()) return;
		const auto* Lane=Saddle::ByRoad(202);
		if (!Lane) return;
		const auto Q=FireTower::Data().At(Lane->Begin+142.);
		const FVector Home(Q.X,Q.Y,Q.Z);
		const FVector Dense=Home+FVector(8000.,0.,0.);
		const FVector Empty=Home-FVector(8000.,0.,0.);
		const FVector Stops[]={Home,Dense,Empty,Home};
		int32 Errors=0;
		uint32 Initial=0;
		for (int32 Step=0;Step<4;++Step)
		{
			Tick(Stops[Step]);
			if (bLocalCasters && Step<2) SetGrouped(!bGrouped);
			TMap<UInstancedStaticMeshComponent*,int32> Expected;
			int32 Verified=0;
			for (const auto& Anchor:Anchors)
			{
				auto* Mesh=Anchor.Mesh.Get();
				FTransform Actual;
				if (!Mesh || !Mesh->IsValidId(Anchor.Id) ||
					!Mesh->GetInstanceTransform(Mesh->GetInstanceIndexForId(Anchor.Id),Actual) ||
					!Actual.GetLocation().Equals(Anchor.Pose.GetLocation(),.15) ||
					!Actual.GetRotation().Equals(Anchor.Pose.GetRotation(),.001) ||
					!Actual.GetScale3D().Equals(Anchor.Pose.GetScale3D(),.001)) ++Errors;
				else ++Verified;
				if (Mesh) ++Expected.FindOrAdd(Mesh);
			}
			for (const auto& Page:Pages)
			{
				auto* NearMesh=Page.Near.Get();
				auto* FarMesh=Page.Far.Get();
				Expected.FindOrAdd(NearMesh);
				if (FarMesh) Expected.FindOrAdd(FarMesh);
				if (auto* Other=Page.OtherNear.Get()) Expected.FindOrAdd(Other);
				if (auto* Other=Page.OtherFar.Get()) Expected.FindOrAdd(Other);
				if (auto* Other=Page.OtherShadow.Get()) Expected.FindOrAdd(Other);
				if (auto* Shadow=Page.Shadow.Get())
				{
					const int32 Count=Page.bNear ? Page.Poses.Num() : 0;
					Expected.FindOrAdd(Shadow)+=Count;
					if (Page.ShadowIds.Num()!=Count || !ShadowPairValid(NearMesh,Shadow)) ++Errors;
					else for (int32 I=0;I<Count;++I)
					{
						FTransform Actual;
						const auto Id=Page.ShadowIds[I];
						if (!Shadow->IsValidId(Id) || !Shadow->GetInstanceTransform(Shadow->GetInstanceIndexForId(Id),Actual) ||
							!Actual.Equals(Page.Poses[I],.001)) ++Errors;
					}
				}
				auto* Mesh=Page.bNear ? NearMesh:FarMesh;
				const auto& Poses=Page.bNear ? Page.Poses:Page.Distant;
				if (Page.Ids.Num()!=Poses.Num()) { ++Errors; continue; }
				if (!Mesh) continue;
				Expected.FindChecked(Mesh)+=Poses.Num();
				for (int32 I=0;I<Poses.Num();++I)
				{
					FTransform Actual;
					if (!Mesh->IsValidId(Page.Ids[I]) ||
						!Mesh->GetInstanceTransform(Mesh->GetInstanceIndexForId(Page.Ids[I]),Actual) ||
						!Actual.GetLocation().Equals(Poses[I].GetLocation(),.15) ||
						!Actual.GetRotation().Equals(Poses[I].GetRotation(),.001) ||
						!Actual.GetScale3D().Equals(Poses[I].GetScale3D(),.001)) ++Errors;
					else ++Verified;
				}
			}
			for (const auto& Pair:Expected)
				if (!Pair.Key || Pair.Key->GetInstanceCount()!=Pair.Value) ++Errors;
			if (!Step) Initial=Digest;
			if ((Step==2 && Active.Num()) || (Step==3 && Initial!=Digest)) ++Errors;
			UE_LOG(LogTemp,Display,TEXT("V05 stress step=%d verified=%d errors=%d residentMiB=%.2f"),
				Step,Verified,Errors,FPlatformMemory::GetStats().UsedPhysical/1048576.);
		}
		if (Errors) UE_LOG(LogTemp,Error,TEXT("V05 detail residency mismatch"));
	}
};
static FVergeDetail Detail05;
