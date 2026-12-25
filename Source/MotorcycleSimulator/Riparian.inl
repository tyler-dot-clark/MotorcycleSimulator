// Included inside MapCPlaces. Resolve a placement only after the authored bed,
// access and footprint have been committed. Registry axes +X long, +Z up.
namespace Shore
{
	enum EKind { Cobble=1, Shingle=2 };
	enum class EContact { Decorative, IndependentCore };
	struct FModel
	{
		EKind Role;
		const TCHAR* Path;
		FVector ExpectedM; // nominal placement dimensions, also used by procedural art
		FRotator Orientation=FRotator::ZeroRotator; // imported mesh -> role frame
		FVector PivotM=FVector::ZeroVector; // residual correction after centering bounds
		double MinScale=.5, MaxScale=1.5;
		bool FollowBed=true;
		EContact Collision=EContact::Decorative;
		bool Cast=false;
		int32 FadeStartCm=0, FadeEndCm=0; // default uses mesh-native LOD; no extra cull
	};

	// One registration point. No optional content is required to load the ride.
	static const FModel Models[]={
		{Cobble,TEXT(""),{.39,.28,.19}},
		{Shingle,TEXT(""),{.105,.073,.051}}
	};

	static void Stone(FFlintScene& S,const FTransform& Frame,uint32 Key,bool Cast)
	{
		TGuardValue<ECountyLayer> Layer(S.Layer,ECountyLayer::Rock);
		TGuardValue<bool> Shade(S.bCastLandscapeShadows,Cast);
		FRandomStream Draw(int32(Key & 0x7fffffff));
		FVector Rim[8],Lip[8];
		const FLinearColor Color=FLinearColor(.21f,.181f,.139f)*Draw.FRandRange(.58f,1.29f);
		const FVector Peak=Frame.TransformPosition({.081,-.05,.5});
		for (int32 I=0;I<8;++I)
		{
			const double A=I*(UE_DOUBLE_PI/4.);
			const double R=I%2 ? Draw.FRandRange(.437f,.55f) : .5;
			const FVector Side(R*FMath::Cos(A),R*FMath::Sin(A),0.);
			Rim[I]=Frame.TransformPosition(Side-FVector(0.,0.,.50));
			Lip[I]=Frame.TransformPosition(Side*Draw.FRandRange(.60f,.88f)+
				FVector(.026,0.,Draw.FRandRange(.22f,.44f)));
		}
		for (int32 I=0;I<8;++I)
		{
			const int32 J=(I+1)%8;
			S.Quad(Rim[I],Rim[J],Lip[J],Lip[I],Color);
			S.Tri(Lip[I],Lip[J],Peak,Color);
		}
	}

	static UInstancedStaticMeshComponent* Resolve(FFlintScene& S,const FModel& Model,FBox& Fit)
	{
		const bool Demo=Model.Role==Cobble && FParse::Param(FCommandLine::Get(),TEXT("ShoreMesh"));
		const TCHAR* Path=Demo ? TEXT("/Engine/BasicShapes/Sphere.Sphere") : Model.Path;
		if (Model.Role==Cobble && FParse::Param(FCommandLine::Get(),TEXT("ShoreMissing")))
			Path=TEXT("/Game/Local/ShoreMissing.ShoreMissing");
		if (!*Path) return nullptr;
		auto* Asset=LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_Quiet|LOAD_NoWarn);
		if (Asset && Asset->GetRenderData() && !Asset->GetRenderData()->LODResources.IsEmpty())
		{
			Fit=Asset->GetBoundingBox();
			const FVector Size=Fit.GetSize();
			if (Fit.IsValid && !Size.ContainsNaN() && Size.GetMin()>.01 &&
				Model.FadeStartCm>=0 && Model.FadeEndCm>=Model.FadeStartCm)
			{
				auto* Group=S.Impl.Part<UInstancedStaticMeshComponent>();
				Group->SetStaticMesh(Asset);
				Group->SetCastShadow(Model.Cast);
				if (Model.FadeEndCm>0) Group->SetCullDistances(Model.FadeStartCm,Model.FadeEndCm);
				if (Demo)
				{
					auto* Finish=UMaterialInstanceDynamic::Create(S.Impl.Surface,Group);
					Finish->SetVectorParameterValue(TEXT("Color"),FLinearColor(.152f,.134f,.105f));
					Finish->SetScalarParameterValue(TEXT("Roughness"),.86f);
					Group->SetMaterial(0,Finish);
				}
				return Group;
			}
		}
		UE_LOG(LogTemp,Display,TEXT("Shore role %d unavailable, using procedural fallback"),int32(Model.Role));
		return nullptr;
	}

	// Asset dimensions are measured in local cm. Fit exact signed axis swaps
	// (e.g. Y-long, Z-up) and reject rotations that overrun the placement.
	static bool FitMesh(const FModel& Model,const FBox& Bounds,const FTransform& Frame,
		FTransform& MeshPose,double& ErrorCm)
	{
		const FQuat Axis=Model.Orientation.Quaternion();
		const FVector Want=Frame.GetScale3D()*100.;
		const FVector Scale=Axis.UnrotateVector(Want).GetAbs()/Bounds.GetSize();
		const FQuat Facing=Frame.GetRotation()*Axis;
		const FVector Center=Frame.GetLocation()*100.;
		MeshPose=FTransform(Facing,Center+Frame.GetRotation().RotateVector(Model.PivotM*100.)-
			Facing.RotateVector(Bounds.GetCenter()*Scale),Scale);
		const FBox Corrected=Bounds.TransformBy(FTransform(Axis,Model.PivotM*100.-
			Axis.RotateVector(Bounds.GetCenter()*Scale),Scale));
		ErrorCm=(Corrected.GetSize()-Want).GetAbsMax();
		return ErrorCm<.1 && !MeshPose.ContainsNaN() &&
			(Corrected.GetCenter()/Want).GetAbsMax()<=.10;
	}
}

static void Riparian(FFlintScene& S)
{
	TArray<TArray<double>> Rows;
	if (!Load(TEXT("Shore.txt"),6,Rows))
	{
		UE_LOG(LogTemp,Error,TEXT("Missing or invalid shoreline placements"));
		return;
	}
	for (const auto& Model:Shore::Models)
	{
		FBox Bounds(ForceInit);
		auto* Group=Shore::Resolve(S,Model,Bounds);
		uint32 Digest=0;
		int32 Total=0,Replaced=0,Bad=0;
		double Worst=0.;
		for (const auto& Row:Rows)
		{
			if (Row[0]!=double(Model.Role)) continue;
			FireTowerData::Hit Bed;
			if (Row[1]<0 || Row[1]>MAX_uint32 || Row[5]<Model.MinScale || Row[5]>Model.MaxScale ||
				!FireTower::Data().Query(Row[2],Row[3],Bed) || Bed.Kind==1 || Bed.Kind==2)
			{
				++Bad;
				continue;
			}
			++Total;
			const uint32 Key=uint32(Row[1]);
			const FVector Up=Model.FollowBed ? FVector(Bed.NX,Bed.NY,Bed.NZ) : FVector::UpVector;
			const FQuat Facing=FRotationMatrix::MakeFromZX(Up,FRotator(0.,Row[4],0.).Vector()).ToQuat();
			const FVector Size=Model.ExpectedM*Row[5];
			const FVector P=FVector(Row[2],Row[3],Bed.Z)+Up*(Size.Z*.09);
			const FTransform Frame(Facing,P,Size);
			Digest=FCrc::MemCrc32(Row.GetData(),Row.Num()*sizeof(double),Digest);
			Digest=FCrc::MemCrc32(&Bed.Z,sizeof(Bed.Z),Digest);
			// Collision belongs to the placement, never the artist's triangles.
			if (Model.Collision==Shore::EContact::IndependentCore)
				S.Obstacle(P,Size*.62,Row[4],ECountyLayer::Rock);
			FTransform Pose;
			double Error=0.;
			if (Group && Shore::FitMesh(Model,Bounds,Frame,Pose,Error))
			{
				Group->AddInstance(Pose);
				Worst=FMath::Max(Worst,Error);
				++Replaced;
			}
			else Shore::Stone(S,Frame,Key,Model.Cast);
		}
		if (Group) Group->RegisterComponent();
		if (Bad) UE_LOG(LogTemp,Error,TEXT("Shore rejected %d placements"),Bad);
		UE_LOG(LogTemp,Display,TEXT("Shore role=%d count=%d meshes=%d procedural=%d poseCRC=%08x boundsErrorCm=%.6f"),
			int32(Model.Role),Total,Replaced,Total-Replaced,Digest,Worst);
	}
}
