// Included in SaddleWoods after the original #04 study. Keep separate from
// the source plant and crash registries. V05 keeps the original crown cards.
struct FVergePilot
{
	struct FBatch
	{
		UInstancedStaticMeshComponent* Component=nullptr;
		TArray<FTransform> Poses;
		int32 Sites[2]={};

		void Add(const FTransform& Pose,int32 Area)
		{
			Poses.Add(Pose);
			++Sites[Area];
		}

		void Submit()
		{
			if (Poses.IsEmpty()) return;
			Component->AddInstances(Poses,false,false,false);
			UE_LOG(LogTemp,Display,TEXT("Veg04 bound mesh=%s material=%s far=%s lods=%d farm=%d workshop=%d live=%d"),
				*Component->GetStaticMesh()->GetPathName(),*Component->GetMaterial(0)->GetPathName(),
				*GetPathNameSafe(Component->GetNumMaterials()>1 ? Component->GetMaterial(1):nullptr),
				Component->GetStaticMesh()->GetNumLODs(),Sites[0],Sites[1],Component->GetInstanceCount());
		}
	};

	struct FTree
	{
		FBatch Trunk,Branches;
		double Radius=0.,Height=0.;
	};
	FTree Trees[8];
	UInstancedStaticMeshComponent* FarStem=nullptr;
	Vegetation04::FWindow Areas[2];
	int32 Original[2]={},Replaced[2]={},Fallback[2]={};
	bool bEnabled=false;
	bool bCounty=false;
	int32 Converted=0,Missing=0;

	template<typename T>
	static T* Asset(const FString& Relative)
	{
		const FString Path=TEXT("/Game/Study/")+Relative;
		return FPackageName::DoesPackageExist(Path) ?
			LoadObject<T>(nullptr,*(Path+TEXT(".")+FPaths::GetCleanFilename(Path))) : nullptr;
	}

	void Begin(FFlintScene& S,const FOakStudy& Oaks)
	{
		bEnabled=Vegetation04::Enabled();
		UE_LOG(LogTemp,Display,TEXT("Veg04 active=%d baseline=Roadside01"),bEnabled);
		if (!bEnabled) return;
		bCounty=Detail05.bEnabled && FParse::Param(FCommandLine::Get(),TEXT("Vegetation06"));
		Areas[0].Bind(FireTower::Data(),false);
		Areas[1].Bind(FireTower::Data(),true);
		auto* OakBark=Oaks.Shade->GetStaticMesh()->GetMaterial(0);
		if (Detail05.bEnabled && OakBark)
		{
			if (auto* Shape=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")))
			{
				FarStem=FOakStudy::Group(S,Shape,true,false,true);
				FarStem->SetMaterial(0,OakBark);
			}
			else UE_LOG(LogTemp,Warning,TEXT("V05 missing distant support, retaining detailed trunks"));
		}
		for (int32 I=0;I<8;++I)
		{
			const int32 Id=I<4 ? 56:72;
			const int32 Letter='A'+I%4;
			auto* Trunk=Asset<UStaticMesh>(FString::Printf(TEXT("Parts/M%d_Trunk_%c"),Id,Letter));
			auto* Crown=Asset<UStaticMesh>(FString::Printf(TEXT("Parts/Cards%d%c"),Id,Letter));
			auto* Leaf=Asset<UMaterialInterface>(FString::Printf(TEXT("Materials/M_Projection%d"),Id));
			if (!OakBark || !Trunk || !Crown || !Leaf || Crown->GetMaterial(0)!=Leaf ||
				!FPackageName::DoesPackageExist(FString::Printf(TEXT("/Game/Study/Textures/T_Projection%d"),Id)))
			{
				UE_LOG(LogTemp,Warning,TEXT("Veg04 unavailable %d%c, keep Roadside01 for those roots"),Id,Letter);
				continue;
			}
			const FBox Bounds=Trunk->GetBoundingBox()+Crown->GetBoundingBox();
			auto& T=Trees[I];
			T.Height=Bounds.Max.Z*.01;
			T.Radius=Bounds.Min.GetAbs().ComponentMax(Bounds.Max.GetAbs()).Size2D()*.01;
			if (T.Height<6. || T.Radius<1.) continue;
			T.Trunk.Component=FOakStudy::Group(S,Trunk,true,false,true);
			T.Trunk.Component->SetMaterial(0,OakBark);
			T.Branches.Component=FOakStudy::Group(S,Crown,true,false,true);
			if (bCounty)
			{
				const FString Path=FString::Printf(TEXT("/Game/Study06/Materials/M_Grove%d"),Id);
				if (FPackageName::DoesPackageExist(Path))
					if (auto* Grove=LoadObject<UMaterialInterface>(nullptr,*Path))
						T.Branches.Component->SetMaterial(0,Grove);
			}
		}
	}

	bool Replace(const FSite& Row,const FVector& P,double Radius,bool bOpen,int32& Selected)
	{
		if (!bEnabled) return false;
		const int32 Area=Areas[0].Weight(P.X,P.Y)>0. ? 0:1;
		const double Edge=Areas[Area].Weight(P.X,P.Y);
		if (Edge<=0.) return false;
		const uint32 Key=Farm3ECover::SeedAt(0x046257u,Row.X,Row.Y);
		const double Patch=FMath::Sin(.086*P.X+.041*P.Y)+.63*FMath::Cos(.074*P.Y-.029*P.X);
		const bool bLeader=Row.Code==7 || Row.Code==8;
		const bool bPine=Row.Distance>(Area ? 45. : 16.) && (Patch>.65 || (bLeader && Patch>-.45));
		const bool bKeep=bOpen || Row.Distance<6.5 || Radius<2.4 ||
			(Key%1000)>=Edge*(bLeader ? 1000. : bPine ? 962.:Area ? 780.:810.);
		if (!bKeep)
		{
			const int32 Choice=(bPine ? 4:0)+int32((Key>>13)%4);
			auto& T=Trees[Choice];
			if (T.Trunk.Component && T.Branches.Component)
			{
				// Never widen the stem's approved opening. Cap vertical stretch
				// on smaller crowns while keeping the taller rear tree line.
				const double Spread=FMath::Min(1.23,Radius/T.Radius);
				// A mature tree's surveyed height can be six times its reserved
				// radius. Avoid stretching a sparse crown into a pole in open sky.
				const double Slenderness=(bPine ? 3.92:2.72)*(.89+.11*(Key%127)/126.);
				const double Height=FMath::Min3(1.24,FMath::Min(double(Row.Height),Radius*Slenderness)/T.Height,
					Spread*(bPine ? 1.12:1.27));
				const FTransform Pose(FRotator(0.,Row.Yaw,0.),P*100.-Up*9.,FVector(Spread,Spread,Height));
				T.Trunk.Add(Pose,Area);
				T.Branches.Add(Pose,Area);
				Selected=Choice;
				++Replaced[Area];
				return true;
			}
			++Fallback[Area];
		}
		++Original[Area];
		return false;
	}

	// Apply only after the exact old pilot decision and the selected natural
	// oaks. Stand composition is continuous across roads and page borders.
	bool Expand(const FSite& Row,const FVector& P,double R,double H,int32& Choice)
	{
		if (!bCounty) return false;
		const uint32 Seed=Farm3ECover::SeedAt(0x61b035u,Row.X,Row.Y);
		const double Grove=FMath::Sin(.023*P.X+.011*P.Y)+.66*FMath::Cos(.031*P.Y-.014*P.X)
			+.28*FMath::Sin(.073*P.Y+.053*P.X);
		const bool Leader=Row.Code==7 || Row.Code==8;
		const double PineRate=P.Z<198. ? .045 : Row.Stand==64 || Row.Distance<12. ? .11 :
			Grove>.91 ? .77 : Grove<-.83 ? .15 : .38;
		const bool Pine=(Seed%10000)*.0001 < FMath::Min(.9,PineRate+(Leader ? .12:0.));
		const int32 Pick=(Pine ? 4:0)+int32((Seed>>16)%4);
		auto& T=Trees[Pick];
		if (!T.Trunk.Component || !T.Branches.Component)
		{
			++Missing;
			UE_LOG(LogTemp,Warning,TEXT("Veg06 fallback x=%.3f y=%.3f variant=%d"),P.X,P.Y,Pick);
			return false;
		}
		const double Age=.9+.1*((Seed>>20)%251)/250.;
		const double Spread=FMath::Min3(1.26,R/T.Radius,double(Row.Height)/T.Height*1.2)*Age;
		const double Height=FMath::Min3(1.29,Spread*(Pine ? 1.12:1.26),
			FMath::Min(double(Row.Height),H*(Pine ? 1.28:1.1))/T.Height);
		const FTransform Pose(FRotator(0.,Row.Yaw,0.),P*100.-Up*9.,FVector(Spread,Spread,Height));
		T.Trunk.Poses.Add(Pose);
		T.Branches.Poses.Add(Pose);
		Choice=Pick;
		++Converted;
		return true;
	}

	void Finish()
	{
		if (!bEnabled) return;
		if (bCounty) UE_LOG(LogTemp,Display,TEXT("Veg06 converted=%d fallback=%d"),Converted,Missing);
		for (auto& T:Trees)
		{
			if (FarStem)
				Detail05.Queue(T.Trunk.Component,T.Trunk.Poses,FVergeDetail::Stem,FarStem,T.Height);
			else T.Trunk.Submit();
			T.Branches.Submit();
		}
		for (int32 I=0;I<2;++I)
			UE_LOG(LogTemp,Display,TEXT("Veg04 site=%s source04=%d replacements=%d fallback=%d"),
				I ? TEXT("Workshop"):TEXT("FarmLane"),Original[I],Replaced[I],Fallback[I]);
	}
};
