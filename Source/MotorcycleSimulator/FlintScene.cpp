#include "FlintScene.h"
#include "CountyFixtures.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Waterfront.h"
#include "AtlasSurvey.h"
#include "CrashBrush.h"
#include "Valley.h"
#include "County.h"
#include "MotorWorks.h"
#include "WorksArt.h"
#include "CountyGraphics.h"
#include "Engine/Texture2D.h"
#include "Components/VolumetricCloudComponent.h"
#include "StaticMeshAttributes.h"
#include "MeshDescription.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "FireTower.h"
#include "Saddle.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Misc/FileHelper.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Dom/JsonObject.h"
#include "Misc/PackageName.h"
#include "Serialization/JsonSerializer.h"
#endif
#include "FireTowerMesh.h"
#include "FireTowerScene.inl"
#include "FireTowerRoadside.inl"
#include "FireTowerScenery.inl"

void BuildCountyMeadows(FFlintScene& S);

// Group irregular geometry into cullable landscape tiles. Repeated details share an instanced batch.
struct FFlintImpl
{
#if WITH_EDITOR
	TUniquePtr<FAtlasSurvey> Survey;
#endif
	AActor& Owner;
	UStaticMesh* Cube;
	UStaticMesh* Round;
	UMaterialInterface* Surface;
	TMap<FIntVector,FProcMeshSection> Tiles;
	TMap<uint64,UInstancedStaticMeshComponent*> Batches;
	bool bSignSheet=false;
	UInstancedStaticMeshComponent* Obstacles=nullptr;
	TArray<TPair<FVector,double>> Plots;
	TMap<FName,UInstancedStaticMeshComponent*> Plants;
	UMaterialInterface* Foliage=nullptr;
	UMaterialInterface* FineLeaves=nullptr;
	UMaterialInterface* Layers[int32(ECountyLayer::Count)]{};
	const bool bArt=County::Enhanced();

	// Accumulate root positions once. A low-frequency occlusion field holds
	// woodland shade even past the range of individual virtual shadow pages.
	static constexpr int32 CoverPixels=4096;
	TArray<uint8> Cover;
	TMap<FName,double> ShadeRadius;

	void StampCanopy(FVector P,double Radius,double Strength)
	{
		const double X=(P.X+3900.)/2.25-.5, Y=(P.Y+4100.)/2.25-.5;
		const double R=FMath::Clamp(Radius/2.25,1.05,6.);
		const double Inverse=1./(R*R);
		const int32 Left=FMath::Max(0,FMath::CeilToInt(X-R));
		const int32 Top=FMath::Max(0,FMath::CeilToInt(Y-R));
		for (int32 B=Top;B<=Y+R && B<CoverPixels;++B)
		for (int32 A=Left;A<=X+R && A<CoverPixels;++A)
		{
			const double Inside=1.-(FMath::Square(A-X)+FMath::Square(B-Y))*Inverse;
			if (Inside<=0.) continue;
			uint8& V=Cover[B*CoverPixels+A];
			V+=uint8((255-V)*Strength*Inside*Inside);
		}
	}

	void FinishCanopy(UMaterialInstanceDynamic* Field=nullptr)
	{
		auto*& Floor=Layers[int32(ECountyLayer::Ground)];
		if (Cover.IsEmpty() || (!Floor && !Field)) return;
		auto* Map=UTexture2D::CreateTransient(CoverPixels,CoverPixels,PF_G8,NAME_None,
			TConstArrayView64<uint8>(Cover.GetData(),Cover.Num()));
		if (!Map)
		{
			UE_LOG(LogTemp,Error,TEXT("County root shade allocation failed"));
			return;
		}
		Map->SRGB=false;
		Map->AddressX=TA_Clamp;
		Map->AddressY=TA_Clamp;
		Map->UpdateResource();
		auto* Mat=Field ? Field : UMaterialInstanceDynamic::Create(Floor,&Owner);
		Mat->SetTextureParameterValue(TEXT("RootShade"),Map);
		if (!Field) Floor=Mat;
		else if (Mat->K2_GetTextureParameterValue(TEXT("RootShade"))!=Map)
			UE_LOG(LogTemp,Error,TEXT("ValleyLife field root mask was not bound"));
		UE_LOG(LogTemp,Display,TEXT("County root shade %dx%d"),CoverPixels,CoverPixels);
		Cover.Empty();
	}

	void LoadFinishes()
	{
		if (!bArt) return;
		if (!Saddle::Enabled() && FApp::CanEverRender() && !FParse::Param(FCommandLine::Get(),TEXT("nullrhi")))
			Cover.SetNumZeroed(CoverPixels*CoverPixels);
		const TCHAR* Names[]={TEXT(""),TEXT("Ground"),County::Showcase() ? TEXT("ShowcaseRoad") : TEXT("Asphalt"),
			County::Showcase() ? TEXT("Verge") : TEXT("Gravel"),TEXT("Rock"),
			County::Showcase() ? TEXT("RiverLight") : TEXT("Water"),TEXT("Wood"),TEXT("Concrete"),TEXT("Brick"),TEXT("Metal")};
		static_assert(UE_ARRAY_COUNT(Names)==int32(ECountyLayer::Count));
		for (int32 I=1;I<UE_ARRAY_COUNT(Names);++I)
		{
			Layers[I]=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/County/M_%s.M_%s"),Names[I],Names[I]));
			if (!Layers[I]) UE_LOG(LogTemp,Error,TEXT("County missing finish %s"),Names[I]);
		}
	}
	int32 Instances=0;
	int32 Faces=0;
#if WITH_DEV_AUTOMATION_TESTS
	int32 SeamPairs=0;
#endif

	FFlintImpl(AActor& In,UStaticMesh* Box,UStaticMesh* Cylinder,UMaterialInterface* Material)
		: Owner(In),Cube(Box),Round(Cylinder),Surface(Material) {}

	template<typename T> T* Part(bool bBlock=false)
	{
		auto* Group=NewObject<T>(&Owner);
		Group->SetupAttachment(Owner.GetRootComponent());
		Group->SetMobility(EComponentMobility::Static);
		Group->SetGenerateOverlapEvents(false);
		Group->SetCanEverAffectNavigation(false);
		Group->SetCollisionProfileName(bBlock ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		return Group;
	}

	void Add(const FTransform& Transform,FLinearColor Color,bool bRound,bool bBlock,ECountyLayer Layer,ECountyLayer Contact=ECountyLayer::Base)
	{
#if WITH_EDITOR
		if(Survey) Survey->Shape(Transform,Color,bRound);
#endif
		if (Contact==ECountyLayer::Base) Contact=Layer;
		if (!bArt || Layer<ECountyLayer::Wood) Layer=ECountyLayer::Base;
		const uint64 Key=uint64(Color.ToFColor(true).ToPackedRGBA()) | (uint64(bRound)<<32) | (uint64(bBlock)<<33) | (uint64(Layer)<<34) | (uint64(bSignSheet)<<42);
		auto*& Group=Batches.FindOrAdd(Key);
		if (!Group)
		{
			Group=Part<UInstancedStaticMeshComponent>(bBlock);
			if (bSignSheet) Group->SetLightingChannels(true,true,false);
			Group->SetStaticMesh(bRound ? Round : Cube);
			UMaterialInstanceDynamic* Mat=UMaterialInstanceDynamic::Create(Layers[int32(Layer)] ? Layers[int32(Layer)] : Surface,Group);
			Mat->SetVectorParameterValue(TEXT("Color"),Color);
			Mat->SetScalarParameterValue(TEXT("Roughness"),.81f);
			Group->SetMaterial(0,Mat);
		}
		const int32 Index=Group->AddInstance(Transform);
		if (bBlock) UCrashScenery::Register(*Group,Index,Contact);
		++Instances;
	}

	void Polygon(FVector A,FVector B,FVector C,const FVector* D,FLinearColor Color,bool bCast,ECountyLayer Layer,
		FVector Lane=FVector::ZeroVector,const FVector* VergeDistance=nullptr,
		const FireTowerData::Mesh::Basis* Parent=nullptr)
	{
#if WITH_EDITOR
		if(Survey && Layer!=ECountyLayer::Water && Layer!=ECountyLayer::Rock)
			Survey->Draw(A,B,C,D ? *D:C,Color.ToFColor(true),Survey->Roads ? 1:2);
#endif
		if (!bArt) Layer=ECountyLayer::Base;
		// A cut can change the first corner, tangent and even the safe-normal
		// threshold. Evaluate the original face's affine texture projection.
		auto Vector=[](FireTowerData::Vertex V){ return FVector(V.X,V.Y,V.Z); };
		const FVector Origin=Parent ? Vector(Parent->Anchor) : A;
		const FVector N=Parent ? Vector(Parent->Normal) : FVector::CrossProduct(B-A,C-A).GetSafeNormal();
		if (N.IsNearlyZero()) return;
		// Separate the large receiving surfaces and skyline from nearby shadow casters.
		const FIntVector Key(FMath::FloorToInt(Origin.X/160.),FMath::FloorToInt(Origin.Y/160.),bSignSheet ? -2 : 2*int32(Layer)+int32(bCast));
		FProcMeshSection& Section=Tiles.FindOrAdd(Key);
		const int32 I=Section.ProcVertexBuffer.Num();
		const FColor Tint=Color.ToFColor(true);
		const FProcMeshTangent Tangent(Parent ? Vector(Parent->Tangent) : (B-A).GetSafeNormal(),false);
		auto AddVertex=[&](FVector V)
		{
			auto& Item=Section.ProcVertexBuffer.AddDefaulted_GetRef();
			Item.Position=V*100.;
			Item.Normal=N;
			Item.Tangent=Tangent;
			Item.Color=Tint;
			// Paving vertices A/B share the left offset and C/D the right.
			// Clipped yard shoulders use independent offsets at all three corners.
			// Map the two-metre transition onto the existing gravel/turf shader.
			if (VergeDistance && Lane.Z>0. && (Layer==ECountyLayer::Asphalt || Layer==ECountyLayer::Gravel))
				Item.UV1=FVector2D((*VergeDistance)[Section.ProcVertexBuffer.Num()-I-1],Lane.Z);
			else if (VergeDistance && Layer==ECountyLayer::Gravel && County::Showcase())
				Item.UV1=FVector2D(3.925+(*VergeDistance)[Section.ProcVertexBuffer.Num()-I-1]*1.22,3.81);
			else if (Layer==ECountyLayer::Asphalt || (Layer==ECountyLayer::Gravel && County::Showcase()))
				Item.UV1=FVector2D(Section.ProcVertexBuffer.Num()-I<=2 ? Lane.X : Lane.Y,Lane.Z);
			Item.UV0=FVector2D(V.X-160.*Key.X,V.Y-160.*Key.Y);
			// Project steep County faces onto their dominant vertical plane.
			// Planar XY would stretch a single texel over an entire cliff.
			if (County::Enabled() && FMath::Abs(N.Z)<.64)
				Item.UV0=FVector2D(FMath::Abs(N.X)>FMath::Abs(N.Y) ? V.Y : V.X,V.Z*2.8);
			if (Layer==ECountyLayer::Water)
			{
				const double Depth=FMath::Max(0.,V.Z-FCounty::Get().Ground(V));
				const double Wake=FMath::Min(FMath::Min(FMath::Abs(V.Y),FMath::Abs(V.Y-720.)),
					FMath::Min(FMath::Abs(V.Y-1450.),FMath::Abs(V.Y-2640.)));
				const double Pier=FMath::Abs(FMath::Abs(V.X)-12.);
				Item.UV1=FVector2D(Depth,(1.-FMath::SmoothStep(0.,17.,Wake))*(1.-FMath::SmoothStep(0.,6.,Pier)));
			}
			if (Layer==ECountyLayer::Rock || Layer==ECountyLayer::Gravel)
			{
				const bool bSteep=FMath::Abs(N.Z)<.64;
				const bool bYZ=bSteep && FMath::Abs(N.X)>FMath::Abs(N.Y);
				// Mesh UVs can be packed as half floats. At county distances adjacent
				// shoulder vertices then quantize to one texel. Rebase the whole face
				// by integer repeats to preserve world phase, even across tile borders.
				// Metres per repeat match the two solid() graphs in CreateCountyArt.py.
				const double Period=Layer==ECountyLayer::Rock ? 4.2 : 3.4;
				auto Local=[Period](double Coord,double Anchor)
				{
					return Coord-Period*FMath::FloorToDouble(Anchor/Period);
				};
				Item.UV0=FVector2D(bYZ ? Local(V.Y,Origin.Y) : Local(V.X,Origin.X),
					bSteep ? Local(-V.Z,-Origin.Z) : Local(V.Y,Origin.Y));
				Item.Tangent=FProcMeshTangent(FVector::VectorPlaneProject(bYZ ? FVector::RightVector : FVector::ForwardVector,N).GetSafeNormal(),false);
			}
			// The ground shader interprets world UVs as grit. Reflective film
			// needs a uniform finish even at a grazing angle.
			if (bSignSheet) Item.UV0=FVector2D(.37,.57);
			Section.SectionLocalBox+=Item.Position;
		};
		AddVertex(A); AddVertex(B); AddVertex(C);
		Section.ProcIndexBuffer.Append({uint32(I),uint32(I+2),uint32(I+1)});
		++Faces;
		if (D)
		{
			AddVertex(*D);
			Section.ProcIndexBuffer.Append({uint32(I),uint32(I+3),uint32(I+2)});
			++Faces;
		}
	}

	void Register(UMaterialInterface* Landscape)
	{
		if (Obstacles)
		{
			Obstacles->RegisterComponent();
			UE_LOG(LogTemp,Display,TEXT("County static crash proxies=%d"),Obstacles->GetInstanceCount());
		}
		for (auto& Pair : Plants) Pair.Value->RegisterComponent();
		for (auto& Pair : Batches) Pair.Value->RegisterComponent();
		for (auto& Pair : Tiles)
		{
			auto* Mesh=Part<UProceduralMeshComponent>();
			Mesh->SetCastShadow(Pair.Key.Z>0 && (Pair.Key.Z&1));
			const bool Sheet=Pair.Key.Z==-2;
			if (Sheet) Mesh->SetLightingChannels(true,true,false);
			auto* Finish=Layers[Sheet ? 0 : Pair.Key.Z<0 ? int32(ECountyLayer::Ground) : Pair.Key.Z/2];
			Mesh->SetMaterial(0,Finish ? Finish : Landscape);
			Mesh->SetProcMeshSection(0,Pair.Value);
#if WITH_DEV_AUTOMATION_TESTS
			if (Sheet && FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
				FParse::Param(FCommandLine::Get(),TEXT("ExpansionViews")) && Pair.Value.ProcVertexBuffer.Num())
			{
				const auto& V=Pair.Value.ProcVertexBuffer[0];
				UE_LOG(LogTemp,Display,TEXT("Guide surface %s pos=%s normal=%s tint=%s"),
					*GetNameSafe(Mesh->GetMaterial(0)),*V.Position.ToString(),*V.Normal.ToString(),*V.Color.ToString());
			}
#endif
			Mesh->RegisterComponent();
			Pair.Value=FProcMeshSection{};
		}
	}
};

#include "SaddleScene.inl"
#include "FireTowerResidentScene.inl"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "FireTowerStream.inl"
#endif

// One transient mesh per botanical variant. Each occurrence then costs a transform.
void FFlintScene::Plant(FName Model, const FTransform& Transform, const TArray<FVector>& Vertices, const TArray<FLinearColor>& Colors,
	FName RenderGroup)
{
	// Loose brush and broad meadow patches are also emitted outside the nursery.
	if (County::Enabled() && !FireTower::Enabled() && Works::Clear(Transform.GetLocation(),2.)) return;
#if WITH_EDITOR
	if(Impl.Survey) Impl.Survey->Tree(Model,Transform,Vertices);
#endif
	// Only split the render batch. Survey, shade stamps and crash registration
	// continue to use the original model and transform.
	auto*& Group=Impl.Plants.FindOrAdd(RenderGroup.IsNone() ? Model : RenderGroup);
	if (!Group)
	{
		check(Vertices.Num()==Colors.Num() && Vertices.Num()%3==0);
		FMeshDescription Mesh;
		FStaticMeshAttributes Attr(Mesh);
		Attr.Register();
		auto Pos=Attr.GetVertexPositions();
		auto UV=Attr.GetVertexInstanceUVs();
		UV.SetNumChannels(Impl.bArt ? 3 : 2);
		auto Tint=Attr.GetVertexInstanceColors();
		auto Normals=Attr.GetVertexInstanceNormals();
		auto Tangents=Attr.GetVertexInstanceTangents();
		auto Signs=Attr.GetVertexInstanceBinormalSigns();
		const FPolygonGroupID Slot=Mesh.CreatePolygonGroup();
		const FString Key=Model.ToString();
		const bool bGrass=Key.StartsWith(TEXT("ValleyGrass"));
		const bool bCrowns=Impl.bArt && Key.StartsWith(TEXT("CountyCanopy"));
		TMap<FVector,FVector> SharedNormals;
		if (bCrowns)
		{
			for (int32 I=0;I<Vertices.Num();I+=3)
			{
				if (!FMath::IsNearlyEqual(Colors[I].A,.32f)) continue;
				const FVector FaceNormal=FVector::CrossProduct(Vertices[I+1]-Vertices[I],Vertices[I+2]-Vertices[I]).GetSafeNormal();
				for (int32 J=0;J<3;++J) SharedNormals.FindOrAdd(Vertices[I+J],FVector::ZeroVector)+=FaceNormal;
			}
		}
		for (int32 I=0;I<Vertices.Num();I+=3)
		{
			const FVector Edge=Vertices[I+1]-Vertices[I];
			const FVector N=FVector::CrossProduct(Edge,Vertices[I+2]-Vertices[I]).GetSafeNormal();
			if (N.IsNearlyZero()) continue;
			FVertexInstanceID Face[3];
			for (int32 K=0;K<3;++K)
			{
				const FVertexID V=Mesh.CreateVertex();
				const FVector P=Vertices[I+K];
				Pos[V]=FVector3f(P*100.);
				const auto ID=Mesh.CreateVertexInstance(V);
				Face[K==0 ? 0 : 3-K]=ID;
				FLinearColor Color=Colors[I+K];
				if (Impl.bArt && Color.A<0.f)
				{
					const int32 Marker=FMath::RoundToInt(-1.f-Color.A);
					// Markers 16–31 share the atlas tile and select its central fold.
					const int32 Corner=Marker%4, Tile=(Marker/4)%4;
					const float U=Marker>=16 ? .25f : (Corner==1 || Corner==2 ? .499f : .001f);
					const float VCoord=Corner<2 ? .499f : .001f;
					UV.Set(ID,0,FVector2f(U+.5f*(Tile%2),VCoord+.5f*(Tile/2)));
					UV.Set(ID,2,FVector2f(P.Z,Tile==3 ? 1.f : .75f));
					Color.A=1.f;
				}
				else
				{
					if (Impl.bArt) UV.Set(ID,2,FVector2f(P.Z,Color.A));
					UV.Set(ID,0,Impl.bArt && Color.A<.1f ? FVector2f(P.X+.49*P.Y,P.Z) : FVector2f(P.X+P.Z,P.Y-P.Z));
				}
				Tint[ID]=FVector4f(Color);
				UV.Set(ID,1,FVector2f(K==1 ? 1.f : 0.f,K==2 ? 1.f : 0.f));
				// Light a volume across cutout sprays, keeping real bark normals.
				FVector Shade=N;
				if (Impl.bArt && bGrass) Shade=FVector(.13*P.X,.13*P.Y,1.).GetSafeNormal();
				else if (bCrowns && FMath::IsNearlyEqual(Color.A,.32f))
					Shade=(SharedNormals.FindRef(P).GetSafeNormal()+FVector::UpVector*.55).GetSafeNormal();
				else if (Impl.bArt && Colors[I+K].A<0.f)
					Shade=FVector(P.X,P.Y,1.5+.42*P.Z).GetSafeNormal();
				FVector Tangent=FVector::VectorPlaneProject(Edge,Shade).GetSafeNormal();
				if (Tangent.IsNearlyZero()) Tangent=FVector::CrossProduct(Shade,FMath::Abs(Shade.Z)>.9 ? FVector::RightVector : FVector::UpVector).GetSafeNormal();
				Normals[ID]=FVector3f(Shade);
				Tangents[ID]=FVector3f(Tangent);
				Signs[ID]=1.f;
			}
			Mesh.CreateTriangle(Slot,Face);
		}
		auto* Asset=NewObject<UStaticMesh>(&Impl.Owner,NAME_None,RF_Transient);
		const bool bFrame=Key.StartsWith(TEXT("SaddleFrameValleyTree"));
		const bool bFill=Key.StartsWith(TEXT("SaddleFillValleyTree"));
		const bool bBrushFrame=Key.StartsWith(TEXT("SaddleBrushFrame"));
		const bool bBrushPart=bBrushFrame || Key.StartsWith(TEXT("SaddleBrushFill"));
		const bool bDetail=Impl.FineLeaves && (((bFrame || bFill || Key.StartsWith(TEXT("ValleyTree"))) && !Key.Contains(TEXT("ValleyTreeFar")))
			|| bBrushPart || Key.StartsWith(TEXT("ValleyShrub")));
		UMaterialInterface* PlantMaterial=bDetail ? Impl.FineLeaves : Impl.Foliage;
		if (Key.StartsWith(TEXT("ValleyGrassClip")) && FPackageName::DoesPackageExist(TEXT("/Game/County/M_RoadsideBlade")))
			PlantMaterial=CountyGraphics::LeafMaterial(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/County/M_RoadsideBlade.M_RoadsideBlade")));
		if (Key.StartsWith(TEXT("CountyCanopyRoadside")) && FPackageName::DoesPackageExist(TEXT("/Game/County/M_RoadsideBough")))
		{
			PlantMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/County/M_RoadsideBough.M_RoadsideBough"));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
			if (!RenderGroup.IsNone())
			{
				const FString Name=FParse::Param(FCommandLine::Get(),TEXT("TreeStreakFlip")) ?
					TEXT("M_RoadsideBoughFlip"):TEXT("M_RoadsideBoughVolume");
				const FString Path=TEXT("/Game/County/")+Name;
				auto* Alt=FPackageName::DoesPackageExist(Path) ? LoadObject<UMaterialInterface>(nullptr,*(Path+TEXT(".")+Name)):nullptr;
				if (Alt) PlantMaterial=Alt;
				else UE_LOG(LogTemp,Warning,TEXT("Missing %s, using Roadside control"),*Name);
			}
#endif
		}
		FStaticMaterial Material(PlantMaterial);
		// Cooked fast builds resolve section indices by name. An unnamed
		// polygon group otherwise falls back to the opaque default material.
		Attr.GetPolygonGroupMaterialSlotNames()[Slot]=Material.MaterialSlotName;
		// Fast runtime builds in cooked games lack the editor's UV density
		// calculation. Supply the metre-based projection's cm per UV as a
		// streaming estimate, also for atlas cards with per-spray variation.
		if (!FPlatformProperties::HasEditorOnlyData())
			Material.UVChannelData=FMeshUVChannelInfo(100.f);
		Asset->GetStaticMaterials().Add(Material);
		UStaticMesh::FBuildMeshDescriptionsParams Params;
		Params.bFastBuild=true;
		Params.bCommitMeshDescription=false;
		const bool bBuilt=Asset->BuildFromMeshDescriptions({&Mesh},Params);
		const auto* Data=Asset->GetRenderData();
		if (!bBuilt || !Data || Data->LODResources.IsEmpty() || Data->LODResources[0].Sections.Num()!=1 ||
			Data->LODResources[0].Sections[0].MaterialIndex!=0)
			UE_LOG(LogTemp,Error,TEXT("Invalid foliage mesh or material section for %s"),*Key);
		Group=Impl.Part<UInstancedStaticMeshComponent>();
		Group->SetStaticMesh(Asset);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		if (Key.StartsWith(TEXT("CountyCanopyRoadside")) && FParse::Param(FCommandLine::Get(),TEXT("TreeStreakViews")))
			UE_LOG(LogTemp,Display,TEXT("Crown batch=%s live=%s lods=%d material=%s"),
				*(RenderGroup.IsNone() ? Model:RenderGroup).ToString(),*Group->GetStaticMesh()->GetPathName(),
				Group->GetStaticMesh()->GetNumLODs(),*GetPathNameSafe(Group->GetMaterial(0)));
#endif
		Group->SetVisibleInRayTracing(false);
		if (Impl.bArt) Group->SetWorldPositionOffsetDisableDistance(4200);
		const bool Grass=bGrass;
		const bool bCanopy=Key.StartsWith(TEXT("CountyCanopy"));
		// Only the fill owns the original root's baked shade stamp.
		if (!Impl.Cover.IsEmpty() && !Grass && !bBrushFrame)
			Impl.ShadeRadius.Add(Model,(bBrushPart || Key.StartsWith(TEXT("ValleyShrub"))) ? 3.6 : 8.3);
		if (bCanopy || (County::Enabled() && Grass)) Group->SetCastShadow(false);
		// The inner crown is hidden within the full stand before its first fade
		// (400 m x 0.51 even on the lowest preset). Keep the distant silhouette.
		if (Saddle::Enabled() && Key.StartsWith(TEXT("CountyCanopyInner")))
			Group->InstanceMinDrawDistance=18000;
		const bool bBrush=bBrushPart || Key.StartsWith(TEXT("ValleyShrub"));
		const bool bFar=Key.StartsWith(TEXT("ValleyTreeFar"));
		if (Impl.bArt)
		{
			// Start/end in centimetres. M_Leaves and M_Twigs both consume
			// PerInstanceFadeAmount, including opaque cores and trunks.
			if (Key.StartsWith(TEXT("ValleyGrassLivingCore"))) CountyGraphics::AddPlants(Group,true,31000,46000);
            else if (Key.StartsWith(TEXT("ValleyGrassLivingDetail"))) CountyGraphics::AddPlants(Group,true,3150,5900);
            else if (Key.StartsWith(TEXT("ValleyGrassClipField"))) CountyGraphics::AddPlants(Group,true,8200,16000);
			else if (Key.StartsWith(TEXT("ValleyGrassClipRun"))) CountyGraphics::AddPlants(Group,true,2100,5880,true);
			else if (Key.StartsWith(TEXT("ValleyGrassClip"))) CountyGraphics::AddPlants(Group,true,1050,2940);
			else if (Saddle::Enabled() && Grass && !Key.StartsWith(TEXT("ValleyGrassHeavy"))) CountyGraphics::AddPlants(Group,true,5700,8500);
			// Only the opt-in Hymnal nursery emits these names. Keep even
			// the highest tree preset (158 * 1.19 m) inside 205 m minus the
			// 8 m patch stride and plant bounds. Resolve infill over the core.
			// A subset of existing clump triangles shares the long crown
			// pages. 346 m x 1.19 + 8 m stride + bounds stays below 450 m.
			else if (bBrushFrame) CountyGraphics::AddPlants(Group,false,24200,34600);
			else if (bBrush && Key.EndsWith(TEXT("WoodFork"))) CountyGraphics::AddPlants(Group,false,12900,15800);
			else if (bBrush && Key.EndsWith(TEXT("WoodLimb"))) CountyGraphics::AddPlants(Group,false,12100,15500);
			else if (bBrush && Key.EndsWith(TEXT("WoodYoung"))) CountyGraphics::AddPlants(Group,false,11600,15300);
			else if (bBrush && Key.EndsWith(TEXT("WoodCore"))) CountyGraphics::AddPlants(Group,false,11200,15000);
			else if (bBrush && Key.EndsWith(TEXT("WoodThorn"))) CountyGraphics::AddPlants(Group,false,9600,14700);
			else if (bBrush && Key.EndsWith(TEXT("WoodEdge"))) CountyGraphics::AddPlants(Group,false,10100,14300);
			else if (Key==TEXT("ValleyShrubC1Dogwood") && FParse::Param(FCommandLine::Get(),TEXT("Hemingway01")))
            {
                CountyGraphics::AddPlants(Group,false,29000,35500);
                UE_LOG(LogTemp,Display,TEXT("Hemingway crown range %d to %d cm"),Group->InstanceStartCullDistance,Group->InstanceEndCullDistance);
            }
            else if (Saddle::Enabled() && bBrush) CountyGraphics::AddPlants(Group,false,7100,11800);
			// A tall verge tree can intercept low sun well beyond the
			// visible gravel. Carry only its porous frame that far. Keep
			// secondary woods on the shorter silhouette band.
			else if (bFrame && bDetail) CountyGraphics::AddPlants(Group,false,27000,35000);
			else if (bFrame) CountyGraphics::AddPlants(Group,false,17600,24600);
			else if (bFill || (Saddle::Enabled() && Key.StartsWith(TEXT("ValleyTree")))) CountyGraphics::AddPlants(Group,false,9200,14500);
			else if (Saddle::Enabled() && Key.StartsWith(TEXT("CountyCanopyStand")))
				CountyGraphics::AddPlants(Group,false,40000,58000);
			else if (Key.StartsWith(TEXT("CountyCanopyRidge"))) CountyGraphics::AddPlants(Group,Grass,400000,540000);
			else if (bCanopy) CountyGraphics::AddPlants(Group,Grass,250000,350000);
			else if (Grass) CountyGraphics::AddPlants(Group,Grass,9500,14500);
			else if (bBrush) CountyGraphics::AddPlants(Group,Grass,19500,30500);
			else if (bFar) CountyGraphics::AddPlants(Group,Grass,95000,140000);
			else CountyGraphics::AddPlants(Group,Grass,44000,64000);
		}
		else Group->SetCullDistances(0,bCanopy ? 180000 : Grass ? 8500 : bBrush ? 16000 :
			County::Enabled() && !bFar ? 37500 : 75000);
	}
	if (const auto* World=Impl.Owner.GetWorld())
		if (auto* Map=World->GetSubsystem<UCrashScenery>()) Map->Plant(Model,Transform,Vertices);
	FTransform Frame=Transform;
	if (const double* Radius=Impl.ShadeRadius.Find(Model))
		Impl.StampCanopy(Transform.GetTranslation(),*Radius*Transform.GetScale3D().X,*Radius<4. ? .56 : .91);
	Frame.ScaleTranslation(100.);
	Group->AddInstance(Frame);
	++Impl.Instances;
}

// Query-only cores for composite scenery. Do not draw these in the aerial
// survey or let their tops catch the older downward Visibility support test.
void FFlintScene::Obstacle(FVector P,FVector Size,double Yaw,ECountyLayer Contact)
{
	auto*& Group=Impl.Obstacles;
	if (!Group)
	{
		Group=Impl.Part<UInstancedStaticMeshComponent>();
		Group->SetStaticMesh(Impl.Cube);
		Group->SetCastShadow(false);
		Group->SetHiddenInGame(true);
		Group->SetVisibility(false);
		Group->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Group->SetCollisionObjectType(ECC_WorldStatic);
		Group->SetCollisionResponseToAllChannels(ECR_Ignore);
		Group->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
		Group->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
	}
	const int32 Index=Group->AddInstance(FTransform(FRotator(0.,Yaw,0.),100.*P,Size));
	UCrashScenery::Register(*Group,Index,Contact,Contact==ECountyLayer::Wood);
}

void FFlintScene::Box(FVector P,FVector Size,FLinearColor Color,double Yaw,bool bBlock,ECountyLayer Contact)
{
	Impl.Add(FTransform(FRotator(0,Yaw,0),100.*P,Size),Color,false,bBlock,Layer,Contact);
}

void FFlintScene::Beam(FVector A,FVector B,double Width,double Height,FLinearColor Color,bool bBlock,ECountyLayer Contact)
{
	Impl.Add(FTransform((B-A).Rotation(),50.*(A+B),FVector((B-A).Size(),Width,Height)),Color,false,bBlock,Layer,Contact);
}

void FFlintScene::Cylinder(FVector P,double Radius,double Height,FLinearColor Color,bool bBlock)
{
	Impl.Add(FTransform(FQuat::Identity,100.*P,FVector(2.*Radius,2.*Radius,Height)),Color,true,bBlock,Layer);
}

void FFlintScene::Rod(FVector A,FVector B,double Radius,FLinearColor Color)
{
	const FQuat Rotation=FQuat::FindBetweenNormals(FVector::UpVector,(B-A).GetSafeNormal());
	Impl.Add(FTransform(Rotation,50.*(A+B),FVector(2.*Radius,2.*Radius,(B-A).Size())),Color,true,false,Layer);
}

void FFlintScene::Tri(FVector A,FVector B,FVector C,FLinearColor Color)
{
	Impl.Polygon(A,B,C,nullptr,Color,bCastLandscapeShadows,Layer);
}

void Works::Verge(FFlintScene& S,FVector A,FVector B,FVector C,FLinearColor Tint,FVector Distances)
{
	S.Impl.Polygon(A,B,C,nullptr,Tint,S.bCastLandscapeShadows,ECountyLayer::Gravel,FVector::ZeroVector,&Distances);
}

void FFlintScene::Quad(FVector A,FVector B,FVector C,FVector D,FLinearColor Color)
{
	Impl.Polygon(A,B,C,&D,Color,bCastLandscapeShadows,Layer);
}

void FFlintScene::Paving(FVector A,FVector B,FVector C,FVector D,FLinearColor Color,FVector Lane)
{
	Impl.Polygon(A,B,C,&D,Color,bCastLandscapeShadows,Layer,Lane);
}

void FFlintScene::PavingTriangle(FVector A,FVector B,FVector C,FLinearColor Color,FVector Offsets,double Edge)
{
	Impl.Polygon(A,B,C,nullptr,Color,bCastLandscapeShadows,Layer,FVector(0.,0.,Edge),&Offsets);
}

AActor& FFlintScene::Owner() const
{
	return Impl.Owner;
}

void FFlintScene::Text(FVector P,double FacingYaw,double Height,const FString& Value,FLinearColor Color,double FitWidthM)
{
	auto* Sign=Impl.Part<UTextRenderComponent>();
	Sign->SetRelativeLocationAndRotation(100.*P,FRotator(0,FacingYaw,0));
	if (Impl.bSignSheet) Sign->SetLightingChannels(true,true,false);
	Sign->SetHorizontalAlignment(EHTA_Center);
	Sign->SetVerticalAlignment(EVRTA_TextCenter);
	Sign->SetText(FText::FromString(Value));
	Sign->SetWorldSize(float(100.*Height));
	if (FitWidthM>0.)
	{
		// Fit the actual font metrics inside the arrow and frame clearances.
		const double Width=Sign->GetTextLocalSize().Y;
		if (Width>FitWidthM*100.) Sign->SetWorldSize(float(100.*Height*(FitWidthM*100./Width)));
	}
	Sign->SetTextRenderColor(Color.ToFColor(true));
	Sign->SetCastShadow(false);
	Sign->SetCullDistance(23000.);
	Sign->RegisterComponent();
#if WITH_DEV_AUTOMATION_TESTS
	if (Impl.bSignSheet && FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
		FParse::Param(FCommandLine::Get(),TEXT("ExpansionViews")))
	{
		UE_LOG(LogTemp,Display,TEXT("Guide audit %s forward=%s ink=%s sizeCm=%.2f text=%s baseOverride=%s brick=%s wood=%s"),
			*Value,*Sign->GetForwardVector().ToString(),*Color.ToString(),Sign->WorldSize,
			*GetNameSafe(Sign->GetMaterial(0)),*GetNameSafe(Impl.Layers[0]),
			*GetNameSafe(Impl.Layers[int32(ECountyLayer::Brick)]),*GetNameSafe(Impl.Layers[int32(ECountyLayer::Wood)]));
	}
#endif
}

void FFlintScene::Reserve(FVector P,double Radius) { Impl.Plots.Emplace(P,Radius*Radius); }

bool FFlintScene::Settlement(FVector P) const
{
	for (const auto& Lot : Impl.Plots)
		if (FVector::DistSquared2D(P,Lot.Key)<Lot.Value) return true;
	return false;
}

static void FlintFields(FFlintScene& S)
{
	// Share the five-metre bank samples with the river mesh. Long strips of cut hay between farms.
	const FLinearColor Grass(.141f,.221f,.049f);
	for (double Side : {-1.,1.})
	{
		for (int32 Y=-1800;Y<2300;Y+=5)
		{
			const double A=S.RiverX(Y)+Side*32.;
			const double B=S.RiverX(Y+5)+Side*32.;
			const double End=Side*3500.;
			const double Row=double(Y);
			const float Luma=(Y/5)%2==0 ? 1.f : .984f;
			S.Quad({A,Row,-.08},{End,Row,-.08},{End,Row+5.,-.08},{B,Row+5.,-.08},Grass*Luma);
		}
	}
}

void CreateFlintScene(AActor& Owner,UStaticMesh* Cube,UStaticMesh* Cylinder,UMaterialInterface* Base)
{
	const double Start=FPlatformTime::Seconds();
	if (auto* Sun=Owner.FindComponentByClass<UDirectionalLightComponent>())
	{
		Sun->SetRelativeRotation(FRotator(-26,58,0));
		Sun->SetLightColor(FLinearColor(1.f,.84f,.64f));
		Sun->SetLightSourceAngle(1.2f);
		Sun->SetSpecularScale(.18f);
		Sun->SetIntensity(6.5f);
	}
	if (auto* Sky=Owner.FindComponentByClass<USkyLightComponent>()) Sky->SetIntensity(1.5f);
	auto* Fog=NewObject<UExponentialHeightFogComponent>(&Owner);
	Fog->SetupAttachment(Owner.GetRootComponent());
	Fog->SetFogDensity(.008f);
	Fog->SetStartDistance(8000.f);
	Fog->SetFogHeightFalloff(.15f);
	Fog->SetFogInscatteringColor(FLinearColor(.43f,.61f,.77f));
	Fog->RegisterComponent();

	// The flat, seamless support plane is separate from pavement and markings. Guardrails
	// use Chaos collision. A distance limit stops the bike before it can explore off-road.
	FFlintImpl Impl(Owner,Cube,Cylinder,Base);
	Impl.LoadFinishes();
	const FFlintRoute& Route=FFlintRoute::Get();
	if (Route.bValley || County::Enabled())
	{
		const bool bShow=County::Showcase();
		UStaticMeshComponent* Dome=nullptr;
		const TCHAR* Panorama=TEXT("/Game/County/M_CountySky.M_CountySky");
		auto* SkyMaterial=Impl.bArt ? LoadObject<UMaterialInterface>(nullptr,Panorama) : nullptr;
		if (SkyMaterial)
		{
			Dome=Impl.Part<UStaticMeshComponent>();
			Dome->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));
			Dome->SetRelativeScale3D(FVector(72000.));
			Dome->SetCastShadow(false);
			Dome->SetVisibleInRayTracing(false);
			Dome->SetMaterial(0,SkyMaterial);
			Dome->RegisterComponent();
			UE_LOG(LogTemp,Display,TEXT("County clear sky panorama ready"));
		}
		else
		{
			if (Impl.bArt) UE_LOG(LogTemp,Error,TEXT("County sky material missing"));
			auto* Clouds=NewObject<UVolumetricCloudComponent>(&Owner);
			Clouds->SetupAttachment(Owner.GetRootComponent());
			Clouds->SetMaterial(LoadObject<UMaterialInterface>(nullptr,
				TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst")));
			Clouds->RegisterComponent();
		}
		if (auto* Sun=Owner.FindComponentByClass<UDirectionalLightComponent>())
		{
			Sun->SetRelativeRotation(FRotator(-31.,42.,0.));
			Sun->SetLightColor(FLinearColor(1.f,.89f,.71f));
			Sun->SetIntensity(7.2f);
		}
		Fog->SetFogDensity(County::Enabled() ? .008f : .014f);
		if (Impl.bArt)
		{
			if (auto* Sun=Owner.FindComponentByClass<UDirectionalLightComponent>()) Sun->ContactShadowLength=.025f;
			auto* Grade=NewObject<UPostProcessComponent>(&Owner);
			Grade->SetupAttachment(Owner.GetRootComponent());
			Grade->bUnbound=true;
			auto& Settings=Grade->Settings;
			Settings.bOverride_ColorSaturation=true;
			Settings.ColorSaturation=FVector4(1.,.94,.99,.89);
			Settings.bOverride_AmbientOcclusionIntensity=true;
			Settings.AmbientOcclusionIntensity=.92f;
			Settings.bOverride_AmbientOcclusionRadius=true;
			Settings.AmbientOcclusionRadius=115.f;
			Settings.bOverride_ColorContrast=true;
			Settings.ColorContrast=FVector4(1.,1.,1.,1.045);
			Settings.bOverride_AutoExposureBias=true;
			Settings.AutoExposureBias=.79f;
			Settings.bOverride_VignetteIntensity=true;
			Settings.VignetteIntensity=.18f;
			Settings.bOverride_BloomIntensity=true;
			Settings.BloomIntensity=.225f;
			Settings.bOverride_MotionBlurAmount=true;
			Settings.MotionBlurAmount=0.f;
			if (bShow)
			{
				Settings.bOverride_ReflectionMethod=true;
				Settings.ReflectionMethod=EReflectionMethod::ScreenSpace;
				Settings.bOverride_ScreenSpaceReflectionQuality=true;
				Settings.ScreenSpaceReflectionQuality=78.f;
				Settings.bOverride_ScreenSpaceReflectionMaxRoughness=true;
				Settings.ScreenSpaceReflectionMaxRoughness=.55f;
				Settings.bOverride_ScreenSpaceReflectionIntensity=true;
				Settings.ScreenSpaceReflectionIntensity=95.f;
				Settings.ColorContrast=FVector4(1.,1.,1.,1.023);
				Settings.bOverride_ColorGainShadows=true;
				Settings.ColorGainShadows=FVector4(.968,1.,1.031,1.083);
				Settings.VignetteIntensity=.235f;
			}
			Grade->RegisterComponent();
			CountyGraphics::Begin(Owner,Dome,Grade);
		}
	}
	else
	{
		auto* Ground=Impl.Part<UStaticMeshComponent>(true);
		Ground->SetStaticMesh(Cube);
		Ground->SetRelativeLocation(FVector(30000,30000,-50));
		Ground->SetRelativeScale3D(FVector(2650,1500,1));
		Ground->SetHiddenInGame(true);
		Ground->SetCastShadow(false);
		Ground->RegisterComponent();
	}
	FFlintScene S{Impl,Route.Road,Route.Length};
#if WITH_EDITOR
	if(County::Enabled() && FParse::Param(FCommandLine::Get(),TEXT("AtlasSurvey")))
	{
		Impl.Survey=MakeUnique<FAtlasSurvey>();
		Impl.Survey->Roads=true;
	}
#endif
	UMaterialInterface* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flint/M_Flint.M_Flint"));
	if (!Material)
	{
		UE_LOG(LogTemp,Error,TEXT("Flint Bend surface material missing"));
		return;
	}
	if (Route.bValley || County::Enabled())
	{
		// A query-only ribbon under both contact patches. Sweeps ignore the ribbon
		// and still hit the structural barriers. Render geometry stays collision free.
		TArray<FVector> Verts;
		TArray<int32> Indices;
		auto RegisterSupport=[&]()
		{
			if (Saddle::Enabled()) return static_cast<UProceduralMeshComponent*>(nullptr);
			if (FireTower::Enabled())
			{
				// Cook the single ribbon in local coordinates. Each triangle belongs
				// to exactly one strip. Adjacent strips share a row, never a face.
				const auto& Tile=FireTower::Data();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
				if (FireTower::Streaming()) return static_cast<UProceduralMeshComponent*>(nullptr);
#endif
				if (!Tile.Tiles.empty()) return FireTowerBridge::CookCells(Impl,Tile);
				const int32 Rows=int32(Tile.Samples.size());
				constexpr int32 Stride=96;
				TArray<TArray<int32>> Strips;
				Strips.SetNum(FMath::DivideAndRoundUp(Rows-1,Stride));
				for (int32 I=0;I<Indices.Num();I+=3)
				{
					const int32 Strip=Tile.Location(FMath::Min3(Indices[I],Indices[I+1],Indices[I+2])).Row/Stride;
					const int32 Base=Tile.RowStart(Strip*Stride);
					for (int32 J=0;J<3;++J) Strips[Strip].Add(Indices[I+J]-Base);
				}
				UProceduralMeshComponent* First=nullptr;
				for (int32 I=0;I<Strips.Num();++I)
				{
					const int32 Base=Tile.RowStart(I*Stride);
					const int32 Num=Tile.RowStart(FMath::Min(Rows,I*Stride+Stride+1))-Base;
					const FVector Anchor=Verts[(Base+int32(Tile.RowStart(I*Stride+1)))/2];
					TArray<FVector> Local;
					Local.Reserve(Num);
					for (int32 J=0;J<Num;++J) Local.Add(Verts[Base+J]-Anchor);
					auto* Panel=Impl.Part<UProceduralMeshComponent>();
					Panel->SetRelativeLocation(Anchor);
					Panel->bUseAsyncCooking=false;
					Panel->bUseComplexAsSimpleCollision=true;
					Panel->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
					Panel->SetCollisionResponseToAllChannels(ECR_Ignore);
					Panel->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
					Panel->SetHiddenInGame(true);
					Panel->SetCastShadow(false);
					Panel->CreateMeshSection(0,Local,Strips[I],{},{},{},{},true);
					Panel->RegisterComponent();
					if (!First) First=Panel;
				}
				return First;
			}
			auto* Support=Impl.Part<UProceduralMeshComponent>();
			Support->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Support->SetCollisionResponseToAllChannels(ECR_Ignore);
			Support->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
			Support->SetHiddenInGame(true);
			Support->SetCastShadow(false);
			Support->CreateMeshSection(0,Verts,Indices,{},{},{},{},true);
			Support->RegisterComponent();
			return Support;
		};
		if (FireTower::Enabled())
		{
			if (!FireTower::Ready() || (!Saddle::Enabled() && FireTower::Data().Tiles.empty() &&
				!FireTowerBridge::BuildSupport(Verts,Indices,FireTower::Data())))
			{
				UE_LOG(LogTemp,Error,TEXT("Fire Tower support ribbon unavailable, aborting ride"));
				FPlatformMisc::RequestExit(false);
				return;
			}
			if (!Verts.IsEmpty())
				UE_LOG(LogTemp,Display,TEXT("Fire Tower support vertices=%d faces=%d"),Verts.Num(),Indices.Num()/3);
		}
		else if (County::Enabled())
		{
			const auto& Map=FCounty::Get();
			Works::Support(Verts,Indices);
			auto* YardDeck=RegisterSupport();
			const FVector Pad=Works::P(196.75,541.25)*100., Lift(0.,0.,30.);
			FHitResult Down,Above;
			const FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(WorksSupport),false);
			const bool bDown=YardDeck->LineTraceComponent(Down,Pad+Lift,Pad-Lift,TraceParams);
			const bool bUp=YardDeck->LineTraceComponent(Above,Pad-Lift,Pad+Lift,TraceParams);
			UE_LOG(LogTemp,Display,TEXT("Motor Works support vertices=%d faces=%d bounds=%s down=%d up=%d normalZ=%.4f"),
				Verts.Num(),Indices.Num()/3,*YardDeck->Bounds.GetBox().ToString(),bDown,bUp,Down.ImpactNormal.Z);
			Verts.Reset();
			Indices.Reset();
			for (const auto& N : Map.Nodes)
			{
				const int32 I=Verts.Add(N.P*100.);
				for (auto V : N.Polygon) Verts.Add(V*100.);
				for (int32 K=0;K<N.Polygon.Num();++K)
					Indices.Append({I,I+1+(K+1)%N.Polygon.Num(),I+1+K});
				S.Reserve(N.P,32.);
			}
			for (const auto& E : Map.Edges)
			{
				for (int32 J=1;J<E.Samples.Num()-1;++J)
				{
					const auto& A=E.Samples[J];
					const int32 I=Verts.Num();
					Verts.Add((A.P-A.R*County::HalfWidth)*100.);
					Verts.Add((A.P+A.R*County::HalfWidth)*100.);
					if (J>1) Indices.Append({I-2,I-1,I,I,I-1,I+1});
				}
				if (E.bLot)
				{
					const auto A=E.At(36.), B=E.At(92.);
					const FVector P=A.P+A.R*5.5, Q=B.P+B.R*5.5, R=B.P+B.R*33., T=A.P+A.R*33.;
					const int32 I=Verts.Num();
					Verts.Append({P*100.,Q*100.,R*100.,T*100.});
					Indices.Append({I,I+2,I+1,I,I+3,I+2});
					TGuardValue<ECountyLayer> Lot(S.Layer,ECountyLayer::Asphalt);
					S.Quad(P,Q,R,T,{.156f,.152f,.143f});
					const FVector Lip(0.,0.,.21);
					for (auto Side : {TPair<FVector,FVector>(Q,R),TPair<FVector,FVector>(R,T),TPair<FVector,FVector>(T,P)})
						S.Quad(Side.Key,Side.Value,Side.Value-Lip,Side.Key-Lip,{.088f,.078f,.064f});
					// County::BuildRoads adds shared shoulder geometry around this apron.
					S.Reserve((P+R)*.5,36.);
				}
			}
		}
		else for (const auto& A : Route.Road)
		{
			const int32 I=Verts.Num();
			const int32 J=(I+2)%(Route.Road.Num()*2);
			Verts.Add((A.P-A.R*5.5)*100.);
			Verts.Add((A.P+A.R*5.5)*100.);
			Indices.Append({I,I+1,J,J,I+1,J+1});
		}
		RegisterSupport();
		Impl.Foliage=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flint/M_ValleyLeaves.M_ValleyLeaves"));
		if (Impl.bArt) Impl.Foliage=CountyGraphics::LeafMaterial(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/County/M_Leaves.M_Leaves")));
		if (County::Showcase())
		{
			Impl.FineLeaves=CountyGraphics::LeafMaterial(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/County/M_Twigs.M_Twigs")));
			if (!Impl.FineLeaves)
			{
				UE_LOG(LogTemp,Error,TEXT("County fine leaves missing"));
			}
			else
			{
				UE_LOG(LogTemp,Display,TEXT("County Showcase detail twigs and worn pavement"));
			}
		}
		if (!Impl.Foliage)
		{
			UE_LOG(LogTemp,Error,TEXT("Valley foliage material missing"));
			return;
		}
		if (Saddle::Enabled())
		{
			SaddleScene::Build(S,Material);
			UE_LOG(LogTemp,Display,TEXT("Saddle scene ready instances=%d build=%.3fs"),Impl.Instances,FPlatformTime::Seconds()-Start);
			return;
		}
		if (FireTower::Enabled())
		{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
			if (!FireTower::Streaming())
#endif
				FireTowerBridge::BuildScene(S,FireTower::Data());
			S.bCastLandscapeShadows=true;
			const auto Structures=FireTowerBridge::BuildRoadside(S,FireTower::Data());
			UE_LOG(LogTemp,Display,TEXT("Fire Tower rails=%d (%.2fm) walls=%d (%.2fm)"),
				Structures.Rails,Structures.RailMetres,Structures.Walls,Structures.WallMetres);
			FireTowerBridge::BuildScenery(S,FireTower::Data());
			County::BuildForest(S);
			Impl.FinishCanopy();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
			if (FireTower::Streaming())
			{
				FireTowerBridge::AuditOwners(S,Structures,true);
				const int32 Models=Impl.Plants.Num();
				if (!Impl.bArt) Impl.Layers[0]=Material;
				if (!TowerStream::Start(Impl))
				{
					UE_LOG(LogTemp,Error,TEXT("FireTowerM3 failed initial activation"));
					FPlatformMisc::RequestExit(false);
					return;
				}
				Impl.Register(Material); // horizon and shared summit details
				int32 Faces=Impl.Faces, Chunks=Impl.Tiles.Num();
				for (const auto& C:TowerStream::Session->Cells)
				{
					Faces+=C.Land.Faces;
					Chunks+=C.Land.Chunks;
				}
				UE_LOG(LogTemp,Display,TEXT("Fire Tower triangles=%d chunks=%d instances=%d models=%d setup=%.3fs"),
					Faces,Chunks,Impl.Instances,Models,FPlatformTime::Seconds()-Start);
				return;
			}
#endif
			Impl.Register(Material);
			FireTowerBridge::AuditOwners(S,Structures);
			UE_LOG(LogTemp,Display,TEXT("Fire Tower triangles=%d chunks=%d instances=%d models=%d setup=%.3fs"),
				Impl.Faces,Impl.Tiles.Num(),Impl.Instances,Impl.Plants.Num(),FPlatformTime::Seconds()-Start);
			return;
		}
		if (County::Enabled())
		{
			UE_LOG(LogTemp,Display,TEXT("County graphics %s"),County::Showcase() ? TEXT("Showcase") : Impl.bArt ? TEXT("High") : TEXT("Performance"));
			County::BuildTerrain(S);
#if WITH_DEV_AUTOMATION_TESTS
			UE_LOG(LogTemp,Display,TEXT("County landscape checked %d shared vertex pairs"),Impl.SeamPairs);
#endif
			County::BuildRoads(S);
			Works::Build(S);
#if WITH_EDITOR
			if(Impl.Survey) Impl.Survey->Roads=false;
#endif
			S.bCastLandscapeShadows=true;
			County::BuildPlaces(S);
			County::BuildDetails(S);
			{
				TGuardValue<ECountyLayer> Rock(S.Layer,ECountyLayer::Rock);
				County::BuildRock(S);
			}
			County::BuildForest(S);
#if WITH_EDITOR
			Impl.Survey.Reset();
#endif
			BuildCountyMeadows(S);
			Impl.FinishCanopy();
			Impl.Register(Material);
			UE_LOG(LogTemp,Display,TEXT("County world triangles=%d chunks=%d instances=%d models=%d setup=%.3fs"),
				Impl.Faces,Impl.Tiles.Num(),Impl.Instances,Impl.Plants.Num(),FPlatformTime::Seconds()-Start);
			return;
		}
		Valley::BuildLand(S);
		Valley::BuildRoad(S);
		S.bCastLandscapeShadows=true;
		Valley::BuildFarms(S);
		Valley::BuildGroves(S);
		Impl.Register(Material);
		UE_LOG(LogTemp,Display,TEXT("Valley length=%.2fm segments=%d triangles=%d chunks=%d instances=%d models=%d setup=%.3fs"),
			Route.Length,Route.Road.Num(),Impl.Faces,Impl.Tiles.Num(),Impl.Instances,Impl.Plants.Num(),FPlatformTime::Seconds()-Start);
		return;
	}
	FlintFields(S);
	BuildFlintWater(S);
	S.bCastLandscapeShadows=true;
	BuildFlintHomes(S);
	S.bCastLandscapeShadows=false;
	BuildFlintRoad(S);
	BuildFlintGroves(S);
	Impl.Register(Material);
	UE_LOG(LogTemp,Display,TEXT("Flint Bend length=%.2fm segments=%d triangles=%d chunks=%d instances=%d batches=%d setup=%.3fs"),
		Route.Length,Route.Road.Num(),Impl.Faces,Impl.Tiles.Num(),Impl.Instances,Impl.Batches.Num(),FPlatformTime::Seconds()-Start);
}

void FFlintScene::GroundTile(FIntPoint Index,int32 Width,int32 Height,FProcMeshSection&& Section)
{
#if WITH_DEV_AUTOMATION_TESTS
	// In row-major order, the north and west neighbours are still in CPU memory.
	// Compare actual submitted edge attributes, including partial tiles.
	auto Compare=[&](const FProcMeshVertex& A,const FProcMeshVertex& B)
	{
		++Impl.SeamPairs;
		if (A.Position!=B.Position || A.Normal!=B.Normal || A.Color!=B.Color ||
			A.UV0!=B.UV0 || A.UV1!=B.UV1)
		{
			UE_LOG(LogTemp,Error,TEXT("County ground seam mismatch at tile %d %d"),Index.X,Index.Y);
		}
	};
	if (Index.X)
	{
		const auto& Left=Impl.Tiles.FindChecked(FIntVector(Index.X-1,Index.Y,-1)).ProcVertexBuffer;
		const int32 Stride=Left.Num()/Height;
		for (int32 J=0;J<Height;++J) Compare(Left[(J+1)*Stride-1],Section.ProcVertexBuffer[J*Width]);
	}
	if (Index.Y)
	{
		const auto& Above=Impl.Tiles.FindChecked(FIntVector(Index.X,Index.Y-1,-1)).ProcVertexBuffer;
		for (int32 I=0;I<Width;++I) Compare(Above[Above.Num()-Width+I],Section.ProcVertexBuffer[I]);
	}
#endif
	Impl.Faces+=Section.ProcIndexBuffer.Num()/3;
	Impl.Tiles.Add(FIntVector(Index.X,Index.Y,-1),MoveTemp(Section));
}
