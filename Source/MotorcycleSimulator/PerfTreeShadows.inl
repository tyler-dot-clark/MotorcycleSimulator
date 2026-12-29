// Inside FVergeDetail. Preserve the actual cutout material, hierarchy and fade
// band. Only the shadow copy can choose a coarser minimum geometric LOD.
using FTreeISM=UInstancedStaticMeshComponent;

// Only hidden stem proxies with both authored levels participate. A clock
// mode change must also restore the approved fixed-light silhouette.
TArray<TWeakObjectPtr<FTreeISM>> CycleStems;

void UpdateCycleStems()
{
	if (CycleStems.IsEmpty()) return;
	const int32 Level=CountyGraphics::Current().Cycle ? 3 : 2;
	int32 ChangedStems=0;
	for (auto& Weak:CycleStems)
	{
		if (auto* Proxy=Weak.Get(); Proxy && Proxy->MinLOD!=Level)
		{
			Proxy->MinLOD=Level;
			Proxy->MarkRenderStateDirty();
			++ChangedStems;
		}
	}
	if (ChangedStems) UE_LOG(LogTemp,Display,TEXT("P021 stem shadows changed=%d lod=%d"),ChangedStems,Level);
}

int32 ShadowLevel(FTreeISM* Source,const TCHAR* Switch,const TCHAR* Tuning,int32 DefaultLOD) const
{
	if (!bLocalCasters || !Source || !Source->CastShadow || !Source->GetStaticMesh()) return INDEX_NONE;
	const auto* Args=FCommandLine::Get();
	if (FParse::Param(Args,TEXT("P2OriginalCasters"))) return INDEX_NONE;
	if (!Saddle::Performance02() && !FParse::Param(Args,TEXT("P2Proxies")) &&
		!FParse::Param(Args,Switch)) return INDEX_NONE;
	// #73/#74 have only the original mesh. Never replace them by another species.
	const int32 LastLOD=Source->GetStaticMesh()->GetNumLODs()-1;
	int32 Level=DefaultLOD;
	FParse::Value(Args,Tuning,Level);
	Level=FMath::Min(Level,LastLOD);
	if (Level<=(Source->bOverrideMinLOD ? Source->MinLOD : 0)) return INDEX_NONE;
	return Level;
}

static void ConfigureShadow(FTreeISM* Source,FTreeISM* Group,int32 Level)
{
	Group->SetRelativeTransform(Source->GetRelativeTransform());
	Group->InstancingRandomSeed=Source->InstancingRandomSeed;
	Group->bOverrideMinLOD=true;
	Group->MinLOD=Level;
	Group->SetHiddenInGame(true);
	Group->SetCastHiddenShadow(true);
	Group->SetRenderInMainPass(false);
	Group->SetRenderInDepthPass(false);
	Group->SetHiddenInSceneCapture(true);
	Group->SetAffectDynamicIndirectLighting(false);
	Group->SetAffectDistanceFieldLighting(false);
}

static bool ShadowPairValid(FTreeISM* Source,FTreeISM* Proxy)
{
	return Source && !Source->CastShadow && Proxy && Proxy->IsRegistered() &&
		Source->GetStaticMesh()==Proxy->GetStaticMesh() && Proxy->CastShadow &&
		Proxy->bCastHiddenShadow && Proxy->bHiddenInGame && Proxy->bHiddenInSceneCapture &&
		!Proxy->bRenderInMainPass && !Proxy->bRenderInDepthPass;
}

static FTreeISM* CreateShadow(FTreeISM* Source,int32 Level)
{
	auto* Proxy=LocalCaster(Source,Level);
	if (!Proxy->IsRegistered())
	{
		UE_LOG(LogTemp,Error,TEXT("P2 shadow registration failed, keeping original"));
		return nullptr;
	}
	Source->SetCastShadow(false);
	ensure(ShadowPairValid(Source,Proxy));
	return Proxy;
}

void ShadowCrowns(FTreeISM* Source,const TArray<FTransform>& Poses)
{
	if (Poses.IsEmpty()) return;
	const int32 Level=ShadowLevel(Source,TEXT("P2Crowns"),TEXT("P2CrownLOD="),1);
	if (Level==INDEX_NONE) return;
	// Large district-wide bounds touch every shadow cascade, even when
	// almost all trees are outside its footprint. Split just the hidden
	// shadow copies. Retain every original transform, mask and LOD.
	if (Saddle::Expansion02())
	{
		constexpr double BlockCm=44800.;
		TMap<FIntPoint,TArray<FTransform>> Blocks;
		for (const auto& Pose:Poses)
		{
			const auto P=Pose.GetLocation();
			Blocks.FindOrAdd(FIntPoint(FMath::FloorToInt(P.X/BlockCm),
				FMath::FloorToInt(P.Y/BlockCm))).Add(Pose);
		}
		// Submit higher terrain first. Opaque depth from the upper canopy
	// can reject covered samples without thinning or changing the masks.
	for (auto& Block:Blocks)
		Block.Value.Sort([](const FTransform& A,const FTransform& B)
		{
			return A.GetLocation().Z > B.GetLocation().Z;
		});
	TArray<FTreeISM*> CopiesByBlock;
		CopiesByBlock.Reserve(Blocks.Num());
		int32 TotalBound=0;
		for (const auto& Block:Blocks)
		{
			auto* Group=LocalCaster(Source,Level);
			CopiesByBlock.Add(Group);
			if (!Group->IsRegistered()) break;
			Group->AddInstances(Block.Value,false,false,false);
			TotalBound+=Group->GetInstanceCount();
		}
		if (TotalBound==Source->GetInstanceCount())
		{
			Source->SetCastShadow(false);
			for (auto* Group:CopiesByBlock) ensure(ShadowPairValid(Source,Group));
			UE_LOG(LogTemp,Display,TEXT("P2 shadow crown=%s lod=%d live=%d blocks=%d"),
				*Source->GetStaticMesh()->GetName(),Level,TotalBound,Blocks.Num());
			return;
		}
		for (auto* Group:CopiesByBlock) Group->DestroyComponent();
		UE_LOG(LogTemp,Warning,TEXT("Expansion crown grouping incomplete, retaining shared caster"));
	}
	if (auto* Proxy=CreateShadow(Source,Level))
	{
		Proxy->AddInstances(Poses,false,false,false);
		ensure(Proxy->GetInstanceCount()==Source->GetInstanceCount());
		UE_LOG(LogTemp,Display,TEXT("P2 shadow crown=%s lod=%d live=%d"),
			*Source->GetStaticMesh()->GetName(),Level,Proxy->GetInstanceCount());
	}
}

// Wait until all fixed-sun regions have inherited the P01 casting flag.
// Pair both variants so mode changes can atomically migrate active IDs.
void BindShadows(int32 First,int32 Level,int32 Count)
{
	const bool TrackStem=Saddle::Performance021() && Pages.IsValidIndex(First) &&
		Pages[First].Layer==Stem && Level==2 && !FParse::Param(FCommandLine::Get(),TEXT("P2Regions"));
	TMap<FTreeISM*,FTreeISM*> Pairs;
	auto Pair=[&](FTreeISM* Source)->FTreeISM*
	{
		if (!Source) return nullptr;
		if (auto** Found=Pairs.Find(Source)) return *Found;
		const bool Eligible=TrackStem && Source->GetStaticMesh()->GetNumLODs()>3;
		auto* Proxy=CreateShadow(Source,Eligible && CountyGraphics::Current().Cycle ? 3 : Level);
		if (Eligible && Proxy) CycleStems.Add(Proxy);
		return Pairs.Add(Source,Proxy);
	};
	for (int32 I=First;I<Pages.Num();++I)
	{
		auto& Page=Pages[I];
		Page.Shadow=Pair(Page.Near.Get());
		Page.OtherShadow=Pair(Page.OtherNear.Get());
	}
	const auto* FirstProxy=Pages[First].Shadow.Get();
	UE_LOG(LogTemp,Display,TEXT("P2 shadow stream=%s lod=%d groups=%d authored=%d"),
		*Pages[First].Near->GetStaticMesh()->GetName(),FirstProxy ? FirstProxy->MinLOD : INDEX_NONE,Pairs.Num(),Count);
}

static void RetireShadow(FPage& Page)
{
	if (auto* Proxy=Page.Shadow.Get())
	{
		Proxy->RemoveInstancesById(Page.ShadowIds,false);
		Page.ShadowIds.Reset();
	}
}

static void LoadShadow(FPage& Page)
{
	if (auto* Proxy=Page.Shadow.Get())
	{
		Page.ShadowIds=Proxy->AddInstancesById(Page.Poses,false,false);
		ensure(Page.ShadowIds.Num()==Page.Poses.Num());
	}
}
