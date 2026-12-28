// Inside FVergeDetail. Preserve the actual cutout material, hierarchy and fade
// band. Only the shadow copy can choose a coarser minimum geometric LOD.
using FTreeISM=UInstancedStaticMeshComponent;

int32 ShadowLevel(FTreeISM* Source,const TCHAR* Switch,const TCHAR* Tuning,int32 DefaultLOD) const
{
	if (!bLocalCasters || !Source || !Source->CastShadow || !Source->GetStaticMesh()) return INDEX_NONE;
	const auto* Args=FCommandLine::Get();
	if (FParse::Param(Args,TEXT("P2OriginalCasters"))) return INDEX_NONE;
	if (!FParse::Param(Args,TEXT("Performance02")) && !FParse::Param(Args,TEXT("P2Proxies")) &&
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
	if (FParse::Param(FCommandLine::Get(),TEXT("P2BarkShadow"))) Group->bDisallowNanite=true;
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
	TMap<FTreeISM*,FTreeISM*> Pairs;
	auto Pair=[&](FTreeISM* Source)->FTreeISM*
	{
		if (!Source) return nullptr;
		if (auto** Found=Pairs.Find(Source)) return *Found;
		return Pairs.Add(Source,CreateShadow(Source,Level));
	};
	for (int32 I=First;I<Pages.Num();++I)
	{
		auto& Page=Pages[I];
		Page.Shadow=Pair(Page.Near.Get());
		Page.OtherShadow=Pair(Page.OtherNear.Get());
	}
	UE_LOG(LogTemp,Display,TEXT("P2 shadow stream=%s lod=%d groups=%d authored=%d"),
		*Pages[First].Near->GetStaticMesh()->GetName(),Level,Pairs.Num(),Count);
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
