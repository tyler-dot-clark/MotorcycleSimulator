#include "BikeVisuals.h"
#include "CountyClock.h"
#include "CountySky.h"
#include "County.h"
#include "CountyGraphics.h"
#include "WheelDynamics.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SpotLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Scene.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"
#include <initializer_list>
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/DateTime.h"
#include "UObject/ConstructorHelpers.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "MotorcyclePawn.h"
#include "Saddle.h"
#include "FireTower.h"
#include "Rendering/MotionVectorSimulation.h"
#include "ImageUtils.h"
#include "TextureResource.h"
#include "UnrealClient.h"
#include "SceneViewExtension.h"
#include "EngineModule.h"
#include "RendererInterface.h"
#include "SceneManagement.h"
#include "UObject/GCObject.h"

// Owned on the game thread by the bike. The renderer shares only the global
// distance field with the rider. Keep independent temporal and occlusion state.
struct FRearLightGrid final : FGCObject
{
	TWeakObjectPtr<USceneCaptureComponent2D> Capture;
	FSceneViewStateInterface* Local=nullptr;
	uint32 RiderKey=0;
	virtual FString GetReferencerName() const override { return TEXT("FRearLightGrid"); }
	virtual void AddReferencedObjects(FReferenceCollector& Collector) override
	{
		if (Local) Local->AddReferencedObjects(Collector);
	}
	virtual ~FRearLightGrid() override
	{
		if (Local) Local->Destroy();
	}
	void Bind(FSceneView& Rear)
	{
		const auto* Camera=Capture.Get();
		const auto* Family=Camera ? Camera->MainViewFamily : nullptr;
		if (!Family || Family->Views.Num()!=1 || !Rear.bIsSceneCapture || !Rear.State ||
			Family->Scene!=Rear.Family->Scene) return;
		const auto* Rider=Family->Views[0];
		if (!Rider || !Rider->State || Rider->bIsSceneCapture ||
			FVector::DistSquared(Rider->ViewLocation,Rear.ViewLocation)>FMath::Square(250.)) return;
		if (!Local || RiderKey!=Rider->State->GetViewKey())
		{
			if (Local) Local->Destroy();
			RiderKey=Rider->State->GetViewKey();
			Local=GetRendererModule().AllocateViewState(Rear.GetFeatureLevel(),Rider->State);
			UE_LOG(LogTemp,Display,TEXT("P02 paired distance field rider=%u rear=%u"),RiderKey,Local->GetViewKey());
		}
		Rear.State=Local;
	}
};

// Only this capture receives the extension. Keep the full light distance,
// with a separate split budget for the narrow glass.
class FRearCascades final : public ISceneViewExtension
{
	bool bReported=false;
	int32 Limit=1;
public:
	TWeakPtr<FRearLightGrid> Grid;
	virtual void SetupView(FSceneViewFamily&, FSceneView& View) override
	{
		if (auto Pinned=Grid.Pin()) Pinned->Bind(View);
	}
	FRearCascades()
	{
		if (Saddle::Performance02()) Limit=2;
		FParse::Value(FCommandLine::Get(),TEXT("P2GlassSplits="),Limit);
		Limit=FMath::Clamp(Limit,1,4);
	}
	virtual void PreRenderView_RenderThread(FRDGBuilder&,FSceneView& View) override
	{
		if (!View.bIsSceneCapture) return;
		View.MaxShadowCascades=FMath::Min(Limit,View.MaxShadowCascades);
		if (!bReported)
		{
			UE_LOG(LogTemp,Display,TEXT("P02 rear cascade limit=%d"),View.MaxShadowCascades);
			bReported=true;
		}
	}
};
#endif

namespace BikeArt
{
	constexpr float FrontRadius = 30.f;
	constexpr float RearRadius = 31.5f;
	const FVector Headstock(100.*WheelDynamics::SteeringXM, 0, 100);
	const FVector FrontHub(100.*WheelDynamics::HalfSpanM, 0, FrontRadius);
	const FVector RearHub(-100.*WheelDynamics::HalfSpanM, 0, RearRadius);
	const FVector ArmPivot(100.*WheelDynamics::SwingPivotXM, 0, 40);
	constexpr int32 BlueLamp = 13, LeftLamp = 14, RightLamp = 15;
	constexpr float BlinkPeriod = .7f;
	constexpr float LowOuterDegrees = 38.f, HighOuterDegrees = 16.f;
	const FVector BeamOrigin(33, 0, -8); // 9 cm ahead of glass to clear fender at full compression
	const FLinearColor MainOn(5.f, 4.9f, 4.6f), MainOff(.07f, .08f, .09f);
	const FLinearColor AmberOn(6.f, 1.45f, .015f), AmberOff(.14f, .035f, .003f);
	const FLinearColor RunningRed(.58f, .002f, .001f), BrakeRed(7.f, .075f, .015f);

	// Vertical extent of the rounded tread in Wheel() when the axle is banked.
	double TreadHeight(double AxleZ, double Radius, double HalfWidth)
	{
		const double Radial = FMath::Sqrt(FMath::Max(0., 1.-AxleZ*AxleZ));
		const double Side = FMath::Abs(AxleZ)*HalfWidth;
		return FMath::Max(FMath::Max(Radius*Radial, (Radius-.2)*Radial+.25*Side),
			FMath::Max((Radius-.8)*Radial+.52*Side, (Radius-2.)*Radial+.78*Side));
	}
	const FColor Rubber(23, 25, 29);
	const FColor Graphite(50, 56, 65);
	const FColor Alloy(168, 182, 194);
	const FColor Copper(135, 104, 78);
	const FColor Brass(188, 144, 91);
	const FColor Amber(254, 131, 28);
	const FColor Frost(206, 211, 213);
	const FColor Red(255, 42, 27);
	const FColor Grip(43, 45, 49);
	const FColor Gunmetal(78, 84, 89);
	const FColor Steel(122, 132, 143);
	const FColor Glass(111, 137, 153);
	const FColor Satin(29,32,36);
	const FColor RimBlack(16,18,21);
	const FColor Etch(200,208,209);
	const FColor SwitchRed(185,24,20);

	// A single rear camera serves both cropped mirror panes. The chassis supplies
	// lean and suspension pitch. This is a convex-mirror approximation with no eye
	// parallax. Never draw the bike, instruments or mirrors back into this view.
	USceneCaptureComponent2D* RearCamera(USceneComponent* Chassis,TObjectPtr<UMaterialInstanceDynamic>& FillMID)
	{
		auto* Capture = NewObject<USceneCaptureComponent2D>(Chassis->GetOwner());
		Capture->SetupAttachment(Chassis);
		Capture->SetRelativeLocationAndRotation({36.,0.,134.},FRotator(-3.,180.,0.));
		Capture->bCaptureEveryFrame=false;
		Capture->bCaptureOnMovement=false;
		Capture->bUseRayTracingIfEnabled=false;
		Capture->FOVAngle=70.f;
		Capture->MaxViewDistanceOverride=36000.f;
		Capture->LODDistanceFactor=2.5f;
		Capture->CaptureSource=SCS_SceneColorHDRNoAlpha;
		Capture->HiddenActors.Add(Chassis->GetOwner());
		// Under a canopy the low-cost capture can lose all diffuse light.
		// Fill only the rear feed from its own base color before the glass tint.
		if (auto* Fill=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flint/M_RearFill.M_RearFill")))
		{
			Capture->CaptureSource=SCS_FinalColorHDR;
			// Manual CaptureScene has no view state by default. UE requires
			// one to bind the post-process material between 20 Hz samples.
			Capture->bAlwaysPersistRenderingState=true;
			Capture->PostProcessBlendWeight=1.f;
			auto& Settings=Capture->PostProcessSettings;
			FillMID=UMaterialInstanceDynamic::Create(Fill,Capture);
			Settings.AddBlendable(FillMID.Get(),1.f);
			Settings.bOverride_AutoExposureBias=true;
			Settings.AutoExposureBias=0.f;
			Settings.bOverride_BloomIntensity=true;
			Settings.BloomIntensity=0.f;
			Settings.bOverride_VignetteIntensity=true;
			Settings.VignetteIntensity=0.f;
			UE_LOG(LogTemp,Display,TEXT("County rear shadow fill ready"));
		}
		else UE_LOG(LogTemp,Error,TEXT("County rear shadow fill missing"));
		Capture->ShowFlags.SetAntiAliasing(false);
		Capture->ShowFlags.SetDynamicShadows(false);
		Capture->ShowFlags.SetLumenGlobalIllumination(false);
		Capture->ShowFlags.SetLumenReflections(false);
		Capture->ShowFlags.SetScreenSpaceReflections(false);
		Capture->ShowFlags.SetCloud(false);
		auto* Target=NewObject<UTextureRenderTarget2D>(Capture);
		Target->ClearColor=FLinearColor(.11f,.17f,.22f);
		Target->RenderTargetFormat=RTF_RGBA16f;
		Target->InitAutoFormat(576,176);
		Target->UpdateResourceImmediate();
		Capture->TextureTarget=Target;
		Capture->RegisterComponent();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		if (Saddle::Enabled())
		{
			// OnRegister rebuilds ShowFlags from the archetype and persisted
			// settings. Inspect the control *after* that reset. Keep the same
			// post chain, history and tint, testing only the redundant shadow pass.
			const bool OriginalShadows=Capture->ShowFlags.DynamicShadows;
			auto Trial=[](const TCHAR* Name){return FParse::Param(FCommandLine::Get(),Name);};
			const bool LeanRear=Trial(TEXT("CountyTest")) && Trial(TEXT("P2Rear"));
			const bool Direct=Trial(TEXT("P2Direct"));
			const bool NoField=Trial(TEXT("P2RearField"));
			if (LeanRear || Direct || NoField)
			{
				auto Overrides=Capture->GetShowFlagSettings();
				auto Disable=[&](const TCHAR* Name)
				{
					auto& Entry=Overrides.AddDefaulted_GetRef();
					Entry.ShowFlagName=Name;
					Entry.Enabled=false;
				};
				if (LeanRear) Disable(TEXT("DynamicShadows"));
				if (Direct)
				{
					Disable(TEXT("MotionBlur"));
					Disable(TEXT("LumenGlobalIllumination"));
					Disable(TEXT("LumenReflections"));
					Disable(TEXT("ScreenSpaceReflections"));
					Disable(TEXT("DepthOfField"));
				}
				if (NoField) Disable(TEXT("DistanceFieldAO"));
				Capture->SetShowFlagSettings(Overrides);
				UE_LOG(LogTemp,Display,TEXT("P02 rear direct=%d distanceAO=%d"),
					int32(Direct),int32(Capture->ShowFlags.DistanceFieldAO));
			}
			const auto& Flags=Capture->ShowFlags;
			UE_LOG(LogTemp,Display,TEXT("P2Rear enabled=%d registeredShadows=%d shadows=%d aa=%d ssr=%d lumenGI=%d lumenRefl=%d cloud=%d post=%d source=%d size=%dx%d fov=%.2f reachCm=%.1f lod=%.2f persist=%d fill=%d"),
				int32(LeanRear),int32(OriginalShadows),int32(Flags.DynamicShadows),int32(Flags.AntiAliasing),
				int32(Flags.ScreenSpaceReflections),int32(Flags.LumenGlobalIllumination),int32(Flags.LumenReflections),
				int32(Flags.Cloud),int32(Flags.PostProcessing),int32(Capture->CaptureSource),
				Target->SizeX,Target->SizeY,Capture->FOVAngle,Capture->MaxViewDistanceOverride,
				Capture->LODDistanceFactor,int32(Capture->bAlwaysPersistRenderingState),int32(FillMID!=nullptr));
		}
#endif
		return Capture;
	}

	USceneComponent* Pivot(USceneComponent* Parent, const FVector& Offset)
	{
		USceneComponent* Joint = NewObject<USceneComponent>(Parent->GetOwner());
		Joint->SetupAttachment(Parent);
		Joint->SetRelativeLocation(Offset);
		Joint->RegisterComponent();
		return Joint;
	}

	// Sections have their own paint and no collision. All positions are in assembly-local cm.
	struct FSurface
	{
		TArray<FVector> Points;
		TArray<FVector> Normals;
		TArray<int32> Triangles;

		void Polygon(FVector A, FVector B, FVector C, FVector Out, const FVector* D = nullptr)
		{
			const FVector N = FVector::CrossProduct(B-A, C-A).GetSafeNormal();
			const bool bFlip = FVector::DotProduct(N, Out) > 0.;
			const int32 I = Points.Num();
			Points.Append({A, B, C});
			if (D) Points.Add(*D);
			for (int32 J = I; J < Points.Num(); ++J) Normals.Add(bFlip ? N : -N);
			if (bFlip) Triangles.Append({I, I+2, I+1});
			else Triangles.Append({I, I+1, I+2});
			if (D)
			{
				if (bFlip) Triangles.Append({I, I+3, I+2});
				else Triangles.Append({I, I+2, I+3});
			}
		}

		void Quad(FVector A, FVector B, FVector C, FVector D, FVector Out)
		{
			Polygon(A, B, C, Out, &D);
		}
	};

	struct FStation { double X, Width, Bottom, Top; };
	struct FSection { double Radius, Lateral; };

	// Batch repeated detail by shape and finish within each moving assembly.
	struct FParts
	{
		USceneComponent* Parent;
		UStaticMesh* Block;
		UStaticMesh* Round;
		UStaticMesh* Ball;
		UMaterialInterface* Surface;
		TMap<FColor, UMaterialInstanceDynamic*> Finishes;
		TArray<UInstancedStaticMeshComponent*> Batches;
		TMap<FColor, FSurface> Sections;
		bool bEnhanced=false;
		UMaterialInterface* RearImage=nullptr;
		UMaterialInterface* Lens=nullptr;

		UMaterialInstanceDynamic* Material(FColor Tint)
		{
			UMaterialInstanceDynamic*& Finish = Finishes.FindOrAdd(Tint);
			if (!Finish)
			{
				Finish = UMaterialInstanceDynamic::Create(Surface, Parent->GetOwner());
				FLinearColor Pigment=FLinearColor::FromSRGBColor(Tint);
				float Roughness=Tint==Rubber ? .92f : .38f;
				if (bEnhanced)
				{
					const bool bMachined=Tint==Alloy || Tint==Steel || Tint==Brass || Tint==Copper;
					const bool bSoft=Tint==Rubber || Tint==Grip;
					const bool bPaint=Tint==Frost || Tint==Red;
					if (Tint==Graphite || Tint==Gunmetal || Tint==Grip)
						Pigment=FLinearColor(.57f*Pigment.R,.57f*Pigment.G,.57f*Pigment.B);
					if (Tint==Frost) Pigment=FLinearColor(.464f,.519f,.538f);
					Roughness=bMachined ? .245f : bSoft ? .71f : bPaint ? .18f : Tint==Glass ? .15f :
						Tint==Satin ? .31f : Tint==RimBlack ? .235f : .42f;
					Finish->SetScalarParameterValue(TEXT("Metallic"),
						bMachined ? .81f : Tint==Gunmetal ? .63f : bPaint ? .32f : .04f);
				}
				Finish->SetVectorParameterValue(TEXT("Color"),Pigment);
				Finish->SetScalarParameterValue(TEXT("Roughness"),Roughness);
			}
			return Finish;
		}

		void Flush()
		{
			auto* Mesh = NewObject<UProceduralMeshComponent>(Parent->GetOwner());
			Mesh->SetupAttachment(Parent);
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Mesh->SetGenerateOverlapEvents(false);
			Mesh->SetCanEverAffectNavigation(false);
			int32 I = 0;
			for (const auto& Entry : Sections)
			{
				const auto& Geo = Entry.Value;
				TArray<FVector2D> UV;
				if (bEnhanced)
				{
					UV.Reserve(Geo.Points.Num());
					for (const FVector& P : Geo.Points)
						UV.Add(FVector2D(P.X+.4*P.Z,P.Y-.38*P.Z)*.016);
				}
				Mesh->CreateMeshSection(I, Geo.Points, Geo.Triangles, Geo.Normals, UV, {}, {}, false);
				Mesh->SetMaterial(I++, Material(Entry.Key));
			}
			Mesh->RegisterComponent();
			Sections.Reset();
		}

		// Loft a series of flattened tank or saddle cross sections along X.
		void Shell(FColor Tint, std::initializer_list<FStation> Shape, double Squareness = .65)
		{
			auto& Mesh = Sections.FindOrAdd(Tint);
			const int32 Slices=bEnhanced ? 64 : 32;
			const auto Point = [Squareness,Slices](const FStation& P, int32 I)
			{
				const double Angle = I * UE_DOUBLE_PI / (.5*Slices);
				const auto Curve = [Squareness](double T) { return FMath::Sign(T) * FMath::Pow(FMath::Abs(T), Squareness); };
				return FVector(P.X, .5 * P.Width * Curve(FMath::Cos(Angle)),
					.5 * (P.Top + P.Bottom + (P.Top - P.Bottom) * Curve(FMath::Sin(Angle))));
			};
			const auto Cap = [&](const FStation& P, double Sign)
			{
				const FVector Center(P.X, 0., .5*(P.Top+P.Bottom));
				for (int32 I = 0; I < Slices; ++I)
					Mesh.Polygon(Point(P,I), Point(P,I+1), Center, {Sign,0,0});
			};
			// Use both neighbouring cross-sections to carry highlights across the
			// tank. Keep the end faces sharp where the separate trim meets them.
			const auto Normal=[&](const FStation* P,int32 I)
			{
				const auto* Prev=P==Shape.begin() ? P : P-1;
				const auto* Next=P+1==Shape.end() ? P : P+1;
				const FVector Span=Point(*Next,I)-Point(*Prev,I);
				const FVector Arc=Point(*P,I+1)-Point(*P,I-1);
				return FVector::CrossProduct(Arc,Span).GetSafeNormal();
			};
			Cap(*Shape.begin(), -1.);
			Cap(*(Shape.end()-1), 1.);
			const auto* A = Shape.begin();
			for (const auto& B : Shape)
			{
				if (&B == A) continue;
				for (int32 I = 0; I < Slices; ++I)
				{
					const FVector N = Point(B,I) - FVector(B.X,0,.5*(B.Top+B.Bottom));
					Mesh.Quad(Point(*A,I), Point(B,I), Point(B,I+1), Point(*A,I+1), N);
					if (bEnhanced)
					{
						Mesh.Normals.Last(3)=Normal(A,I);
						Mesh.Normals.Last(2)=Normal(&B,I);
						Mesh.Normals.Last(1)=Normal(&B,I+1);
						Mesh.Normals.Last()=Normal(A,I+1);
					}
				}
				A = &B;
			}
		}

		// Revolve a closed profile around the wheel axle.
		void Ring(FColor Tint, std::initializer_list<FSection> Shape)
		{
			auto& Mesh = Sections.FindOrAdd(Tint);
			const auto Point = [](FSection P, int32 I)
			{
				const double Angle = I * UE_DOUBLE_PI / 48.;
				return FVector(P.Radius * FMath::Sin(Angle), P.Lateral, P.Radius * FMath::Cos(Angle));
			};
			FSection A = *(Shape.end()-1);
			for (const auto& B : Shape)
			{
				for (int32 I = 0; I < 96; ++I)
				{
					const double T = (I+.5)*UE_DOUBLE_PI/48.;
					const double N = B.Lateral-A.Lateral;
					Mesh.Quad(Point(A,I),Point(B,I),Point(B,I+1),Point(A,I+1),
						{N*FMath::Sin(T), A.Radius-B.Radius, N*FMath::Cos(T)});
				}
				A = B;
			}
		}

		// Convex inset or applique in any local plane. Wind toward the visible side.
		void Panel(FColor Tint, FVector Out, std::initializer_list<FVector> Boundary)
		{
			auto& Mesh = Sections.FindOrAdd(Tint);
			FVector Center = FVector::ZeroVector;
			for (const FVector& P : Boundary) Center += P;
			Center /= double(Boundary.size());
			FVector A = *(Boundary.end()-1);
			for (const FVector& B : Boundary)
			{
				Mesh.Polygon(A, B, Center, Out);
				A = B;
			}
		}

		// Rounded housings are built once into the assembly's shared paint sections.
		// Each face wraps around a smaller box. Neighbours share positions and normals.
		void Casting(FColor Tint,FVector Center,FVector Size,const FRotator& Angle,double Radius)
		{
			auto& Mesh=Sections.FindOrAdd(Tint);
			const FQuat Rotation=Angle.Quaternion();
			const FVector Half=Size*.5;
			const double R=FMath::Min(Radius,.89*Half.GetMin());
			const FVector Core=Half-FVector(R);
			auto Coord=[&](int32 Axis,int32 Index)
			{
				const double C=Core[Axis], H=Half[Axis];
				const double Steps[]={-H,-C-.41*R,-C,C,C+.41*R,H};
				return Steps[Index];
			};
			for (int32 Axis=0;Axis<3;++Axis)
			for (double Side : {-1.,1.})
			{
				const int32 U=(Axis+1)%3, V=(Axis+2)%3;
				FVector Grid[6][6], Normals[6][6];
				for (int32 I=0;I<6;++I)
				for (int32 J=0;J<6;++J)
				{
					FVector Q;
					Q[Axis]=Side*Half[Axis];
					Q[U]=Coord(U,I);
					Q[V]=Coord(V,J);
					const FVector Anchor=Q.ComponentMin(Core).ComponentMax(-Core);
					const FVector N=(Q-Anchor).GetSafeNormal();
					Grid[I][J]=Center+Rotation.RotateVector(Anchor+N*R);
					Normals[I][J]=Rotation.RotateVector(N);
					if (I && J)
					{
						Mesh.Quad(Grid[I-1][J-1],Grid[I][J-1],Grid[I][J],Grid[I-1][J],Normals[I][J]);
						Mesh.Normals.Last(3)=Normals[I-1][J-1];
						Mesh.Normals.Last(2)=Normals[I][J-1];
						Mesh.Normals.Last(1)=Normals[I][J];
						Mesh.Normals.Last()=Normals[I-1][J];
					}
				}
			}
		}

		void Add(UStaticMesh* Shape, FColor Tint, FVector Center, FVector Size, FRotator Angle = FRotator::ZeroRotator)
		{
			if (bEnhanced && Shape==Block && Size.GetMin()>=.5)
			{
				Casting(Tint,Center,Size,Angle,.18*Size.GetMin());
				return;
			}
			auto* Finish = Material(Tint);
			UInstancedStaticMeshComponent** Found = Batches.FindByPredicate([&](UInstancedStaticMeshComponent* Batch)
			{
				return Batch->GetAttachParent() == Parent && Batch->GetStaticMesh() == Shape && Batch->GetMaterial(0) == Finish;
			});
			UInstancedStaticMeshComponent* Batch = Found ? *Found : nullptr;
			if (!Batch)
			{
				Batch = NewObject<UInstancedStaticMeshComponent>(Parent->GetOwner());
				Batch->SetupAttachment(Parent);
				Batch->SetStaticMesh(Shape);
				Batch->SetMaterial(0, Finish);
				Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Batch->SetGenerateOverlapEvents(false);
				Batch->SetCanEverAffectNavigation(false);
				Batches.Add(Batch);
			}
			Batch->AddInstance(FTransform(Angle, Center, Size / 100.0));
		}

		void Tube(FColor Tint, FVector A, FVector B, double Diameter)
		{
			const FVector Axis = B - A;
			Add(Round, Tint, (A + B) * 0.5, {Diameter, Diameter, Axis.Size()}, FRotationMatrix::MakeFromZ(Axis).Rotator());
		}

		void Wheel(USceneComponent* Hub, bool bFront)
		{
			Parent = Hub;
			const double W = bFront ? 6. : 9.;
			const double R = bFront ? FrontRadius : RearRadius;
			Ring(Rubber, {{21,-W*.7},{23,-W*.92},{24.5,-W},{26,-W*.99},{R-2,-W*.78},
				{R-.8,-W*.52},{R-.2,-W*.25},{R,0},{R-.2,W*.25},{R-.8,W*.52},{R-2,W*.78},
				{26,W*.99},{24.5,W},{23,W*.92},{21,W*.7}});
			const double Lip = W*.86;
			Ring(Red, {{22.7,-Lip},{22.7,Lip},{21,Lip},{20.7,Lip-.3},{20,Lip*.6},{20,-Lip*.6},{21,-Lip}});
			for (double S : {-1.,1.})
			{
				const double Edge = S*Lip;
				Ring(Red, {{22.9,Edge-.35},{22.9,Edge+.35},{21.7,Edge+.35},{21.7,Edge-.35}});
				if (!bFront && S < 0.) continue;
				const double D = bFront ? S*6.7 : 10.;
				const double Outer = bFront ? 14.1 : 12.25;
				Ring(Alloy, {{Outer,D-.28},{Outer,D+.28},{Outer-3.6,D+.28},{Outer-3.6,D-.28}});
				Tube(Graphite,{0,D-.45,0},{0,D+.45,0},2*Outer-7);
				for (int32 I=0; I<36; ++I)
				{
					const FRotator A(I*10.,0,0);
					const double Radius = Outer - .8 - (I%3);
					Tube(Rubber,A.RotateVector({0,D-.31,Radius}),A.RotateVector({0,D+.31,Radius}),.51);
					if (I%6==0)
					{
						Tube(Alloy,A.RotateVector({0,D-.6,6}),A.RotateVector({0,D+.6,6}),1.5);
					}
				}
			}
			Tube(Red, {0,-5,0},{0,5,0},10);
			Tube(Alloy, {0,-11,0},{0,11,0},5);
			Tube(Graphite, {0,-11.5,0},{0,11.5,0},3);
			for (int32 I=0; I<5; ++I)
			{
				const FRotator A(I*72.,0,0);
				for (double S : {-1.,1.})
				{
					const FVector Root = A.RotateVector({0,0,3});
					const FVector End = A.RotateVector({S*5.5,S*1.2,20});
					Add(Block, Red, (Root+End)*.5, {1.6,3.2,(End-Root).Size()+1},
						FRotationMatrix::MakeFromZ(End-Root).Rotator());
				}
			}
			Flush();
		}

		void Chassis()
		{
			// Layered tank and knee pockets, stepped saddle and short tail.
			Shell(Rubber,{{-25,1,72,73},{-19,24,67,82},{4,34,62,91},{30,34,64,93},{41,1,77,78}});
			Shell(Frost,{{-19,1,79,80},{-15,18,75,85},{-6,28,74,94},{6,42,72,99},
				{19,46,73,100},{29,43,75,99},{36,30,80,96},{40,2,86,88}});
			Shell(Graphite,{{-13,1,85,86},{1,10,95,98.1},{13,13,98,100.6},{27,12,97,100.1},{37,1,93,94}});
			Tube(Rubber,{15,0,98},{15,0,100.8},13);
			Tube(Alloy,{15,0,100.8},{15,0,101.2},12.2);
			Tube(Graphite,{15,0,101.2},{15,0,101.4},8.2);
			Add(Block,Alloy,{15,0,101.6},{6,4,.5});
			Add(Block,Rubber,{14,0,101.95},{.5,2,.3});
			for (int32 I=0; I<7; ++I)
			{
				const FVector Bolt = FRotator(0,I*360./7,0).RotateVector({5,0,0});
				Tube(Graphite,FVector(15,0,101.2)+Bolt,FVector(15,0,101.4)+Bolt,.7);
				if (bEnhanced)
					Tube(Steel,FVector(15,0,101.38)+Bolt,FVector(15,0,101.47)+Bolt,.41);
			}
			if (bEnhanced)
			{
				Tube(Gunmetal,{15,0,100.79},{15,0,100.99},12.66);
				Add(Block,Steel,{18.1,0,101.56},{.65,4.52,.53});
				Tube(Graphite,{18.11,-2.29,101.73},{18.11,2.29,101.73},.42);
				for (double S : {-1.,1.})
					Add(Block,Steel,{18.11,2.28*S,101.68},{.66,.41,.62});
			}

			Shell(Graphite,{{-92,1,87,88},{-78,22,78,88},{-56,27,72,85},{-25,21,59,76},{-13,1,66,70}});
			Shell(Frost,{{-91,2,87,89},{-79,25,82,89},{-60,29,76,85},{-37,22,69,74},{-29,1,72,73}});
			Shell(Rubber,{{-61,2,83,85},{-54,31,77,87},{-46,32,75,82},{-31,29,74,80.5},
				{-21,25,75,82},{-14,19,79,85},{-11,2,82,83}});
			Shell(Rubber,{{-88,1,89,90},{-81,22,87,92},{-66,28,84,92},{-56,27,82,88},{-54,1,85,86}});
			Add(Block, FColor(100,8,9), {-90,0,87},{4,17,3},FRotator(-19,0,0));
			Tube(Graphite,{-80,0,80},{-101,0,64},4);
			Add(Block,Rubber,{-102,0,62},{1,18,10},FRotator(25,0,0));

			// Water-cooled parallel twin, radiator, cases and twin downpipes.
			Add(Block,Graphite,{7,0,49},{26,32,31},FRotator(-21,0,0));
			Add(Block,Rubber,{12,0,61},{25,34,10},FRotator(-21,0,0));
			Add(Block,Graphite,{35,0,60},{6,38,22},FRotator(14,0,0));
			for (int32 I=0; I<12; ++I)
				Add(Block,Rubber,{36+5.*I/11.,0,69.-I*1.6},{1,34,.7},FRotator(14,0,0));
			Tube(Rubber,{-5,-18,36},{-5,18,36},33);
			Tube(Graphite,{8,-18,32},{8,18,32},22);
			Tube(Graphite,{-15,-16,37},{-15,16,37},25);
			for (double S : {-1.,1.})
			{
				const FVector Side(0,S,0);
				// Forward air scoop, grille and diagonal Ice Fluo accent.
				Panel(Graphite,Side,{{0,S*20,76},{16,S*23.6,91},{36,S*21,90},{42,S*19,78},{30,S*21,63},{15,S*22,67}});
				Panel(Rubber,Side,{{10,S*23,76},{23,S*24,86},{35,S*22,85},{29,S*23,69},{19,S*23,69}});
				for (int32 I=0; I<5; ++I)
					Tube(Graphite,{19.+I*2.6,S*23.6,71},{23.+I*2.6,S*24,84},.75);
				Panel(Red,Side,{{0,S*21,84},{14,S*23.7,95},{30,S*22.5,94},{14,S*24,92}});
				Tube(Rubber,{19,S*22,89},{19,S*24,89},6.5);
				Tube(Alloy,{19,S*24,89},{19,S*24.2,89},5.4);
				Tube(Graphite,{19,S*24.2,89},{19,S*24.4,89},4.6);
				for (int32 I=0; I<3; ++I)
				{
					const FVector V = FRotator(I*60.,0,0).RotateVector({0,0,2});
					const FVector Origin(19,S*24.5,89);
					Tube(Alloy,Origin-V,Origin+V,.3);
				}
				Tube(Copper,{-5,17*S,36},{-5,19*S,36},26);
				Tube(Graphite,{-5,19*S,36},{-5,19.4*S,36},22);
				Tube(Copper,{-5,19.4*S,36},{-5,19.8*S,36},21);
				Tube(Rubber,{-5,19.8*S,36},{-5,20*S,36},9);
				for (int32 I=0; I<10; ++I)
				{
					const FVector Bolt = FRotator(I*36.,0,0).RotateVector({0,0,12});
					Tube(Alloy,FVector(-5,S*19,36)+Bolt,FVector(-5,S*19.5,36)+Bolt,1);
				}
				const FVector Pipe[] = {{18,S*6,52},{28,S*6,48},{31,S*6,43},{30,S*6,29},
					{26,S*6,22},{18,S*6,18},{-12,S*5,18}};
				for (int32 I=1; I<UE_ARRAY_COUNT(Pipe); ++I)
				{
					Tube(Brass,Pipe[I-1],Pipe[I],4.3);
					Add(Ball,Brass,Pipe[I],{4.3,4.3,4.3});
				}
				// Structural tubes and footrest plates.
				Tube(Graphite,{-23,S*13,40},{-28,S*14,70},4);
				Tube(Rubber,{-23,S*13,40},{-5,S*17,68},5);
				Tube(Rubber,{-5,S*17,68},{39,S*6,85},5);
				Tube(Graphite,{-28,S*14,70},{-64,S*9,82},4);
				Tube(Alloy,{-23,S*12,38},{-23,S*18,38},8);
				Tube(Rubber,{-26,S*13,34},{-26,S*26,34},3.5);
				Tube(Alloy,{-47,S*14,53},{-60,S*12,77},2);
				Tube(Alloy,{-47,S*14,53},{-41,S*12,71},2);
				Tube(Alloy,{-47,S*14,53},{-47,S*21,53},2);
				Tube(Rubber,{-99,0,68},{-99,S*15,68},1.6);
				Add(Ball,Graphite,{-99,S*15,68},{5,6,3});
			}
			Tube(Graphite,{-50,0,58},{-20,0,63},9);
			for (int32 I=0; I<9; ++I)
				Tube(Red,{-46.+2*I,0,59.+I*.33},{-45.+2*I,0,59.15+I*.33},10);
			Tube(Graphite,{6,0,20},{-24,6,20},14);
			Tube(Alloy,{-11,7,20},{-38,17,26},13);
			Tube(Rubber,{-23,14,23},{-38,18,26},13.4);
			Tube(Alloy,{-37,17,26},{-41,19,27},10);
			Tube(Rubber,{-40,19,27},{-42,19.4,27.2},7);
			Flush();
		}

		// Kept in chassis coordinates so a single transform pivots the complete assembly.
		void RearArm()
		{
			for (double S : {-1.,1.})
			{
				Tube(Graphite,{-23,S*13,40},{-70,S*12,RearRadius},7);
				Tube(Graphite,{-31,S*13,50},{-64,S*12,33},4);
				Tube(Graphite,{-25,S*13,39},{-31,S*13,50},6);
			}
			Tube(Graphite,{-69,-10,RearRadius},{-69,-10.7,RearRadius},21);
			Tube(Alloy,{-70,-11,42},{-20,-11,45},1.6);
			Tube(Alloy,{-70,-11,21},{-20,-11,31},1.6);
		}

		// Lower fork, fender and calipers follow axle travel, independently of wheel spin.
		void Sliders()
		{
			Shell(Frost,{{3,1,-42,-41},{9,15,-41,-38},{17,16,-38,-34},{28,16,-36,-33},
				{40,16,-38,-35},{48,14,-41,-39},{51,2,-41,-40}});
			for (double S : {-1.,1.})
			{
				const FVector Axle(28,S*10,FrontRadius-100.);
				Tube(Graphite,Axle-FVector(-1,0,3),{15,S*10,-37},6.4);
				Tube(Rubber,{15,S*10,-37},{14,S*10,-34},6.7);
				Tube(Graphite,{16,S*10,-38},{8,S*9,-39},3);
				Tube(Alloy,Axle-FVector(0,S*2,0),Axle+FVector(0,S*3.5,0),4);
				Add(Block,Rubber,{17,S*8,-63},{7,5,12},FRotator(19,0,0));
				for (double Z : {-65.,-60.})
					Tube(Graphite,{17,S*8,Z},{17,S*11,Z},4);
			}
			Flush();
		}

		// Sheathed cables are sampled once in steering coordinates. Short swages
		// and clips sit proud of the sheath without any animated spline rebuild.
		void Loom(FVector A,FVector Control,FVector B,double Diameter)
		{
			FVector Last=A;
			for (int32 I=1;I<=10;++I)
			{
				const double T=I*.1;
				const FVector P=FMath::Lerp(FMath::Lerp(A,Control,T),FMath::Lerp(Control,B,T),T);
				const FVector Tangent=(P-Last).GetSafeNormal();
				Tube(Rubber,Last-Tangent*.07,P+Tangent*.07,Diameter);
				if (I==1 || I==10) Tube(Steel,Last,Last+Tangent*.94,Diameter*1.32);
				if (I==4) Tube(Graphite,Last,Last+Tangent*.48,Diameter*1.27);
				Last=P;
			}
		}

		void Socket(FVector Base,double Diameter)
		{
			// Recessed steel washer, domed fastener lip and dark six-sided socket.
			const FVector Up=FVector::UpVector*Diameter;
			Tube(RimBlack,Base-Up*.08,Base+Up*.07,Diameter*1.48);
			Tube(Steel,Base+Up*.06,Base+Up*.14,Diameter*1.31);
			Tube(Alloy,Base+Up*.13,Base+Up*.32,Diameter);
			const FVector Top=Base+Up*.323;
			auto Corner=[&](int32 I)
			{
				const double A=I*UE_DOUBLE_PI/3.;
				return Top+FVector(FMath::Cos(A),FMath::Sin(A),0.)*(Diameter*.34);
			};
			auto& Inset=Sections.FindOrAdd(RimBlack);
			for (int32 I=0;I<6;++I)
				Inset.Polygon(Top,Corner(I),Corner(I+1),FVector::UpVector);
		}

		void GripSleeve(FVector End,FVector Axis)
		{
			// Knurled rubber blocks are shallow, interrupted and staggered instead
			// of a stack of metallic rings. Bake both hands into one paint batch.
			const FVector U=Axis.Cross(FVector::UpVector).GetSafeNormal();
			const FVector V=Axis.Cross(U);
			auto Dir=[&](double I)
			{
				const double T=I*UE_DOUBLE_PI/8.;
				return U*FMath::Cos(T)+V*FMath::Sin(T);
			};
			auto& Knurl=Sections.FindOrAdd(Grip);
			for (int32 Row=0;Row<14;++Row)
			for (int32 I=0;I<16;++I)
			{
				const FVector Center=End-Axis*(.98+Row*.78);
				const double Turn=I+.5*(Row%2);
				const FVector N=Dir(Turn), A=Dir(Turn-.46), B=Dir(Turn+.46);
				const FVector Mid=Center+N*1.896;
				const FVector Points[]={Center+Axis*.52+N*1.79,Center+A*1.818,
					Center-Axis*.52+N*1.79,Center+B*1.818};
				for (int32 K=0;K<4;++K)
					Knurl.Polygon(Points[K],Points[(K+1)%4],Mid,N);
			}
			Tube(RimBlack,End-Axis*.63,End-Axis*.12,3.88);
			Tube(Satin,End-Axis*11.56,End-Axis*11.14,3.96);
			Tube(Satin,End+Axis*.58,End+Axis*.86,3.72);
			Tube(Steel,End+Axis*2.47,End+Axis*2.57,3.64);
			Tube(RimBlack,End+Axis*2.59,End+Axis*2.71,3.66);
		}

		void Lever(double S)
		{
			// Variable width cast lever ending in a small ball. All stations use
			// the same section clock so the satin edge follows the bend.
			struct FLeverPoint { FVector P; double W,H; };
			const FLeverPoint Profile[]={
				{{-5,S*21,13},1.21,.81},{{-4.5,S*23,13},1.31,.84},
				{{-4.1,S*25,12.8},1.11,.72},{{-4.3,S*26.6,12.6},.93,.58},
				{{-5.2,S*28.5,12.28},.82,.54},{{-7.84,S*33.36,11.41},.71,.47},
				{{-8.64,S*34.88,11.2},.68,.47},{{-9,S*36,11},.86,.63}};
			auto& Metal=Sections.FindOrAdd(Alloy);
			auto Edge=[](int32 J)
			{
				const double A=J*UE_DOUBLE_PI/8.;
				return FVector(FMath::Cos(A),0.,FMath::Sin(A));
			};
			auto Point=[&](const FLeverPoint& Station,int32 J)
			{
				return Station.P+Edge(J)*FVector(Station.W,1.,Station.H);
			};
			for (int32 I=1;I<UE_ARRAY_COUNT(Profile);++I)
			for (int32 J=0;J<16;++J)
			{
				const auto& A=Profile[I-1];
				const auto& B=Profile[I];
				Metal.Quad(Point(A,J),Point(B,J),Point(B,J+1),Point(A,J+1),Edge(J));
				const FVector Side=(B.P-A.P).GetSafeNormal();
				auto Normal=[&](int32 K)
				{
					return FVector::VectorPlaneProject(Edge(K)*FVector(1.,1.,1.5),Side).GetSafeNormal();
				};
				Metal.Normals.Last(3)=Metal.Normals.Last(2)=Normal(J);
				Metal.Normals.Last(1)=Metal.Normals.Last()=Normal(J+1);
			}
			Casting(Satin,{-5.1,S*22.7,12.96},{3.55,3.33,2.23},FRotator::ZeroRotator,.72);
			Socket({-4.83,S*23.36,14.04},1.21);
			Tube(RimBlack,{-5.,S*22.41,13.0},{-4.32,S*24.12,13.},1.99);
		}

		void BarDetails(double S,FVector End,FVector Axis,FRotator SwitchAngle)
		{
			const bool bThrottle=S>0.;
			GripSleeve(End,Axis);
			Lever(S);
			// Local axis points toward the rider. A small gap separates the two
			// halves of the switch housing. Labels are strokes on the rocker face.
			auto At=[&](double Depth,double Out,double Height)
			{
				return FVector(-15.1,S*22,12.74)+SwitchAngle.RotateVector({-Depth,S*Out,Height});
			};
			auto Mark=[&](double Depth,double X,double Z,double W,double H)
			{
				Casting(Etch,At(Depth,X,Z),{.06,W,H},SwitchAngle,.025);
			};
			Casting(Satin,At(-.12,0.,0.),{3.68,4.75,5.94},SwitchAngle,.85);
			Casting(RimBlack,At(1.64,0.,-.15),{.68,4.38,5.17},SwitchAngle,.31);
			Casting(bThrottle ? SwitchRed : Graphite,At(2.01,0.,1.13),{.86,3.25,2.41},SwitchAngle,.35);
			for (double D : {.42,.71})
				Casting(bThrottle ? Red : Gunmetal,At(2.45,0.,D),{.11,2.49,.15},SwitchAngle,.054);
			if (bThrottle)
			{
				Mark(2.45,0.,1.75,.12,.49);
				for (int32 J=0;J<10;++J)
				{
					const double A=(J+1)*UE_DOUBLE_PI/6.;
					const double B=A+UE_DOUBLE_PI/6.;
					Tube(Etch,At(2.46,.52*FMath::Sin(A),1.5+.48*FMath::Cos(A)),
						At(2.46,.52*FMath::Sin(B),1.5+.48*FMath::Cos(B)),.105);
				}
			}
			else
			{
				for (double D : {1.21,1.53,1.85}) Mark(2.45,.52,D,.88,.105);
				Mark(2.45,-.46,1.54,.65,.83);
			}
			Casting(Graphite,At(2.13,0.,-.96),{.73,2.83,1.19},SwitchAngle,.29);
			Mark(2.51,0.,-.91,1.04,.14);
			if (!bThrottle)
			{
				Casting(Graphite,At(1.69,0.,-2.48),{1.6,2.81,1.29},SwitchAngle,.36);
				Casting(Amber,At(2.42,0.,-2.38),{.37,1.65,.44},SwitchAngle,.16);
			}
			Tube(Gunmetal,{-5,S*21,11.6},{-5,S*21,14.29},4.02);
			Tube(Steel,{-5,S*21,14.29},{-5,S*21,14.77},3.34);
			Tube(Gunmetal,{-5,S*21,18.4},{-5,S*21,19.01},2.44);
			Tube(Rubber,{-5,S*21,18.98},{-5,S*21,19.41},1.95);
			Tube(Gunmetal,End+Axis*2.98,End+Axis*3.27,3.34);
			Tube(Rubber,End+Axis*3.27,End+Axis*3.4,1.69);
			for (double D : {.21,11.67})
				Tube(Grip,End-Axis*D,End-Axis*(D+.23),3.92);
			Tube(Gunmetal,End-Axis*12.24,End-Axis*12.68,4.97);
			const FVector Bend(-12,S*20,13);
			Loom(Bend+FVector(-1,0,1),{-16,S*13,10},{-5,S*7,4},.64);
			Loom({-6,S*20,14},{2,S*15,19},{5,S*10,-3},.78);
			Loom({-14,S*22,11},{-10,S*11,6},{1,S*8,-5},.48);
			if (bThrottle) Loom({-15,23,12},{-5,24,6},{5,9,-3},.57);
		}

		void LiveGlass(double S,FVector Center,FVector Face,std::initializer_list<FVector> Outline)
		{
			Panel(Glass,Face,Outline);
			if (!RearImage) return;
			auto& Geo=Sections.FindChecked(Glass);
			auto* Pane=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
			Pane->SetupAttachment(Parent);
			Pane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Pane->SetGenerateOverlapEvents(false);
			Pane->SetCanEverAffectNavigation(false);
			Pane->SetCastShadow(false);
			TArray<FVector2D> UV;
			// Looking backwards inverts camera right. Reverse U in each mirror
			// and overlap the center 12% so both panes show the lane behind.
			for (const FVector& P : Geo.Points)
				UV.Add(FVector2D(.5-S*.205-.037*(P.Y-Center.Y),.55-.105*(P.Z-Center.Z)));
			Pane->CreateMeshSection(0,Geo.Points,Geo.Triangles,Geo.Normals,UV,{},{},false);
			Pane->SetMaterial(0,RearImage);
			Pane->RegisterComponent();
			Sections.Remove(Glass);
		}

		// Coordinates relative to the steering head. The lamp tapers towards the chin.
		void FrontEnd()
		{
			const FVector Forward = FVector::ForwardVector;
			Add(Block,Graphite,{0,0,1},{9,25,4});
			Add(Block,Graphite,{9,0,-21},{9,25,4});
			// Lamp surround, light buckets and stacked reflector detail.
			Add(Block,Rubber,{12,0,-10},{12,19,18},FRotator(-16,0,0));
			Panel(Graphite,Forward,{{19,0,3},{18,13,1},{18,15,-7},{16,8,-21},{14,0,-25},{16,-8,-21},{18,-15,-7},{18,-13,1}});
			Panel(Alloy,Forward,{{21,0,0},{21,11,-3},{20,10,-10},{17,5,-20},{16,0,-21},{17,-5,-20},{20,-10,-10},{21,-11,-3}});
			Panel(Satin,Forward,{{21.5,0,-3},{21.5,10,-5},{20.5,9,-10},{17.8,4,-18},{17,0,-19},
				{17.8,-4,-18},{20.5,-9,-10},{21.5,-10,-5}});
			Tube(Graphite,{20.8,-9,-10},{20.8,9,-10},.9);
			Tube(Alloy,{20.5,0,-8},{22,0,-8},7);
			Tube(RimBlack,{22,0,-8},{22.2,0,-8},5.5);
			Tube(Alloy,{18,0,-14.6},{20.3,0,-14.6},5.7);
			Tube(Graphite,{20.3,0,-14.6},{20.5,0,-14.6},4.9);
			Tube(Rubber,{-9,-12,8},{-9,12,8},2.8);
			for (double S : {-1.,1.})
			{
				Panel(Frost,Forward,{{19,S*4,1},{18,S*14,3},{19,S*15,-9},{17,S*8,-20},{20,S*12,-5}});
				Panel(Rubber,{0,S,0},{{6,S*12,1},{18,S*14,3},{19,S*15,-9},{15,S*9,-20},{8,S*11,-16}});
				Tube(Graphite,{15,S*10,-3},{12,S*21,-3},1.6);
				Add(Ball,Graphite,{12,S*21,-3},{5,7,3});
				for (int32 Rib=0; Rib<4; ++Rib)
					Tube(Steel,{21.9,S*(4.+Rib*.9),-5.4},{20.2,S*(3.2+Rib*.8),-12.8},.28);
				// Upper tubes end inside the sliders even at maximum visual compression.
				Tube(Alloy,{22,S*10,-55},{-2,S*10,5},4.1);
				Tube(Alloy,{-2,S*10,5},{-2.3,S*10,5.7},4.6);
				Tube(Rubber,{-2.3,S*10,5.7},{-2.4,S*10,5.9},3.2);
				Tube(Alloy,{-2.4,S*10,5.9},{-2.5,S*10,6.1},1.8);
				Tube(Graphite,{0,S*6,0},{-9,S*6,8},4);
				if (bEnhanced)
				{
					Casting(Satin,{-9,S*6,7.26},{7.4,4.24,2.91},FRotator::ZeroRotator,.74);
					Casting(RimBlack,{-9,S*6,8.18},{7.35,4.17,.24},FRotator::ZeroRotator,.11);
					Casting(Graphite,{-9,S*6,9.24},{7.4,4.22,2.03},FRotator::ZeroRotator,.69);
					for (double X : {-11.,-7.}) Socket({X,S*6,10.26},1.31);
					Casting(Satin,{-9,S*6,10.28},{1.45,2.85,.22},FRotator::ZeroRotator,.1);
					for (double Y : {3.38,3.64})
						Tube(Gunmetal,{-9,S*Y,8},{-9,S*(Y+.12),8},2.87);
					Tube(Satin,{-9,S*8.2,8},{-9,S*8.45,8},2.93);
				}
				else
				{
					Add(Block,Graphite,{-9,S*6,9},{7,4,2.6});
					for (double X : {-11.,-7.})
					{
						Tube(Alloy,{X,S*6,10},{X,S*6,10.7},1.4);
						Tube(Rubber,{X,S*6,10.7},{X,S*6,10.8},.75);
					}
				}
				// Tubular bar, rubber controls, switch housings and lever ends.
				const FVector Bend(-12, S*20, 13);
				const FVector End(-18, S*37, 11);
				const FVector Direction = (End-Bend).GetSafeNormal();
				Tube(Graphite,{-9,S*11,8},Bend,2.7);
				Tube(Graphite,Bend,End,2.7);
				Tube(Rubber,End-Direction*12.5,End,3.6);
				if (!bEnhanced)
					for (double D=1; D<12; D+=.75)
						Tube(Graphite,End-Direction*D,End-Direction*(D+.16),3.77);
				Tube(Rubber,End-Direction*13,End-Direction*12,4.8);
				Tube(Alloy,End,End+Direction*.65,3.8);
				Tube(Graphite,End+Direction*.65,End+Direction*3,3.6);
				Tube(Rubber,End-Direction*18,End-Direction*13,6.9);
				const FRotator SwitchAngle(0,S*20,0);
				if (!bEnhanced)
				{
					Add(Block,S>0 ? Red : Graphite,{-15,S*22,14},{2.4,3.9,2.5},SwitchAngle);
					Add(Block,Graphite,{-16,S*22,11.6},{2,3.3,1.7},SwitchAngle);
					Add(Block,S>0 ? Alloy : Amber,{-17,S*22,11.6},{.14,1.7,.38},SwitchAngle);
					Tube(Alloy,{-5,S*21,13},{-4,S*26,12.8},1.6);
					Tube(Alloy,{-4,S*26,12.8},{-9,S*36,11},1.25);
				}
				Tube(Graphite,Bend,{-5,S*21,13},3.6);
				Add(Ball,Alloy,{-9,S*36,11},{2.3,2.3,2.3});
				Tube(Rubber,{-5,S*21,14},{-5,S*21,18},2.8);
				Tube(Alloy,{-5,S*21,17.9},{-5,S*21,18.4},2.2);
				if (bEnhanced)
				{
					BarDetails(S,End,Direction,SwitchAngle);
					Tube(Satin,{-5,S*21,19.23},{-4.7,S*21.5,19.87},1.81);
					Tube(Satin,{-3,S*35.44,31.82},{-3,S*37.94,33.02},1.55);
					Add(Ball,Satin,{-3,S*25,27},{1.39,1.39,1.4});
				}
				// Retain a clear view between the stems.
				Tube(Graphite,{-5,S*21,17},{-3,S*25,27},1.25);
				Tube(Graphite,{-3,S*25,27},{-3,S*38,33},1.1);
				const FVector Face(-1,-S*.22,.12);
				const FVector Center(-3,S*39,34);
				Add(Ball,Rubber,Center,{4.6,16,9},FRotator(-7,S*13,-S*9));
				auto Mirror = [&](FColor Color, double Depth, double Scale)
				{
					auto At = [&](double Y, double Z)
					{
						return Center + FVector(-Depth+(-.22*Y+.12*Z)*Scale,S*Y*Scale,Z*Scale);
					};
					const std::initializer_list<FVector> Shape={At(-8,-1),At(-6,3),At(4,5.4),
						At(8,4),At(7,-2),At(3,-4),At(-6,-4)};
					if (Color==Glass) LiveGlass(S,Center,Face,Shape);
					else Panel(Color,Face,Shape);
				};
				Mirror(Rubber,2.7,1.);
				if (bEnhanced) Mirror(Gunmetal,2.81,.921);
				Mirror(Glass,2.94,.86);
				// Routed control cables.
				Tube(Rubber,{-10,S*19,13},{1,S*17,10},.8);
				Tube(Rubber,{1,S*17,10},{7,S*9,4},.8);
				Tube(Graphite,{7,S*9,4},{12,S*8,-22},.8);
			}
			Add(Block,bEnhanced ? Satin : Graphite,{-6,17,16},{6,8,5});
			Add(Block,Rubber,{-6,17,18.6},{6.4,8.4,1});
			for (double S : {-1.,1.}) Tube(Alloy,{-6,17+S*3,19},{-6,17+S*3,19.2},.8);
			if (bEnhanced)
			{
				// Recessed brake fluid inspection window and reservoir lid.
				Tube(Rubber,{-9,17,16.1},{-9.3,17,16.1},2.75);
				Tube(Steel,{-9.3,17,16.1},{-9.4,17,16.1},2.33);
				Tube(Copper,{-9.4,17,16.1},{-9.48,17,16.1},1.91);
				Casting(Satin,{-6.,17.,18.66},{6.52,8.57,.56},FRotator::ZeroRotator,.24);
				Casting(Gunmetal,{-6.,17.,18.24},{6.34,8.37,.14},FRotator::ZeroRotator,.06);
				Casting(RimBlack,{-6.,17.,19.11},{4.99,4.81,.13},FRotator::ZeroRotator,.06);
				Tube(Brass,{-9.48,17,16.1},{-9.51,17,16.1},1.42);
				Add(Block,Satin,{-9.54,17,16.1},{.13,2.09,.14});
				Add(Block,Etch,{-9.06,15.02,15.55},{.18,1.13,.11});
				Add(Block,Etch,{-9.06,15.02,16.64},{.18,1.13,.11});
				// Raised warning plate and countersunk cross-head screws.
				for (int32 I=-3;I<=3;++I)
					Add(Block,Graphite,{-6.+I*.59,17,19.18},{.17,I%2 ? 3.87 : 3.12,.081});
				for (double S : {-1.,1.})
				{
					for (double A : {24.,114.})
						Add(Block,RimBlack,{-6,17+S*3,19.21},{.67,.14,.07},FRotator(0.,A,0.));
					Loom({-10.,S*12.1,9.3},{-16.,S*7.,4.},{1.,S*3.7,3.},.85);
					Tube(Satin,{-8.43,S*9.75,8},{-9.4,S*9.75,8},2.61);
				}
			}
			Flush();
		}

		UProceduralMeshComponent* Dashboard(UMaterialInterface* Light, UTexture2D* White, TArray<FVector>& Segments, bool bReplica)
		{
			if (!bReplica)
			{
				Tube(Graphite,{0,0,2},{-1,0,16},5);
				if (bEnhanced)
				{
					// Fork-top and split instrument bracket beneath the display.
					Casting(Satin,{-5.2,0.,2.1},{7.3,16.2,2.8},FRotator(-6.,0.,0.),.94);
					Tube(RimBlack,{-5.4,0.,3.43},{-5.4,0.,4.31},5.6);
					Socket({-5.4,0.,4.22},3.33);
					for (double S : {-1.,1.})
					{
						Tube(Satin,{-4.,3.5*S,3.4},{-.8,8.92*S,15.5},1.75);
						Tube(RimBlack,{-1.,8.93*S,13.4},{.34,8.93*S,13.4},2.44);
						Tube(Grip,{-5.8,5.79*S,3.52},{-5.8,5.79*S,4.33},2.96);
						Socket({-5.8,5.79*S,4.33},1.6);
					}
				}
			}
			const FVector Center(-2,0,17.5);
			const FRotator Facing(22,180,0);
			const FVector Out = Facing.Vector();
			const auto At = [&](double Depth, double Right, double Up)
			{
				return Center + Facing.RotateVector({Depth,-Right,Up});
			};

			if (!bReplica)
			{
				// Stepped, beveled molded case. Coordinates in the face plane, in cm.
				const FVector2D Outline[] = {
					{-13.8,2.8},{-10.2,5.6},{-9.6,5.8},{9.6,5.8},{10.2,5.6},{13.8,2.8},
					{13.9,2.1},{13.1,-3.6},{12.6,-4.1},{4,-5.95},{-4,-5.95},{-12.6,-4.1},
					{-13.1,-3.6},{-13.9,2.1}};
				const auto Rim = [&](double D0, double S0, double D1, double S1, FColor Tint)
				{
					auto& Side = Sections.FindOrAdd(Tint);
					FVector2D A = Outline[UE_ARRAY_COUNT(Outline)-1];
					for (const FVector2D& B : Outline)
					{
						Side.Quad(At(D0,A.X*S0,A.Y*S0),At(D0,B.X*S0,B.Y*S0),
							At(D1,B.X*S1,B.Y*S1),At(D1,A.X*S1,A.Y*S1),
							Facing.RotateVector({S0-S1,A.Y-B.Y,B.X-A.X}));
						A = B;
					}
				};
				Rim(-2.4,.84,-1,1,Rubber);
				if (bEnhanced)
				{
					Rim(-1,1,1.58,1,Satin);
					Rim(1.58,1,1.71,1.004,RimBlack);
					Rim(1.71,1.004,1.86,1,Graphite);
					Rim(1.86,1,2.31,.989,Satin);
					Rim(2.31,.989,2.49,.972,Graphite);
					Rim(2.49,.972,2.5,.964,RimBlack);
					Rim(2.5,.964,2.35,.955,Satin);
					// The LCD sits behind a raised lip. It follows the glass rather
					// than crossing the printed tachometer or the indicator lamps.
					const FVector2D Window[]={{-12.,-2.5},{-4.,-3.8},{4.,-3.8},{12.,-2.5},
						{12.6,2.4},{9.7,4.7},{-9.7,4.7},{-12.6,2.4}};
					auto& Lip=Sections.FindOrAdd(RimBlack);
					FVector2D Prev=Window[UE_ARRAY_COUNT(Window)-1];
					for (const FVector2D& P : Window)
					{
						const FVector A=At(2.56,Prev.X,Prev.Y), B=At(2.56,P.X,P.Y);
						Lip.Quad(A,B,At(2.37,P.X,P.Y),At(2.37,Prev.X,Prev.Y),
							Facing.RotateVector({0.,Prev.X, -Prev.Y}));
						Lip.Quad(A,B,At(2.36,P.X*1.015,P.Y*1.035),At(2.36,Prev.X*1.015,Prev.Y*1.035),Out);
						Prev=P;
					}
				}
				else
				{
					Rim(-1,1,1.9,1,Graphite);
					Rim(1.9,1,2.3,.97,Rubber);
					Rim(2.3,.97,2.35,.955,Graphite);
				}
				for (double D : {-2.4,2.35})
				{
					const double Scale = D<0 ? .84 : .955;
					auto& Cover = Sections.FindOrAdd(Rubber);
					FVector2D A = Outline[UE_ARRAY_COUNT(Outline)-1];
					for (const FVector2D& B : Outline)
					{
						Cover.Polygon(At(D,0,0),At(D,A.X*Scale,A.Y*Scale),At(D,B.X*Scale,B.Y*Scale), D<0 ? -Out : Out);
						A = B;
					}
				}

				Panel(Rubber,Out,{At(2.43,-2.6,4.9),At(2.43,-1.35,3.55),At(2.43,1.35,3.55),At(2.43,2.6,4.9)});
				Tube(Alloy,At(2.45,0,4.48),At(2.5,0,4.48),1.4);
				Tube(Rubber,At(2.5,0,4.48),At(2.55,0,4.48),1.16);
				for (int32 I=0; I<3; ++I)
				{
					const double A = I*UE_DOUBLE_PI/3.;
					const double Y = .48*FMath::Sin(A), Z = .48*FMath::Cos(A);
					Tube(Alloy,At(2.57,-Y,4.48-Z),At(2.57,Y,4.48+Z),.11);
				}
				for (double S : {-1.,1.})
				{
					if (bEnhanced)
					{
						Casting(RimBlack,At(2.51,S*.94,-4.75),{.4,1.86,1.33},Facing,.18);
						Casting(Gunmetal,At(2.73,S*.94,-4.75),{.36,1.71,.96},Facing,.17);
						for (double Offset : {-.17,.17})
							Add(Block,Graphite,At(2.92,S*.94,-4.75+Offset),{.09,1.16,.14},Facing);
					}
					else
					{
						Add(Block,Graphite,At(2.51,S*.94,-4.75),{.4,1.86,1.1},Facing);
						Add(Block,Alloy,At(2.74,S*.94,-4.75),{.12,1.72,.92},Facing);
					}
					for (int32 I=0; I<5; ++I)
					{
						const double X=S*(4.+I*1.62), Y=-4.62+.32*I;
						if (bEnhanced)
						{
							Tube(Gunmetal,At(2.36,X,Y),At(2.397,X,Y),1.13);
							Tube(RimBlack,At(2.398,X,Y),At(2.432,X,Y),1.01);
							Tube(Satin,At(2.432,X,Y),At(2.449,X,Y),.78);
						}
						else Tube(Graphite,At(2.36,X,Y),At(2.42,X,Y),.96);
					}
				}
				Flush();

			}
			// Use the engine's unlit material to keep the LCD legible in shade and sun.
			auto* Screen = NewObject<UProceduralMeshComponent>(Parent->GetOwner());
			Screen->SetupAttachment(Parent);
			// The molded r09 window is 17.41 by 5.04 cm with only 0.13 cm of lens clearance.
			if (bReplica)
			{
				const FVector Cluster(-14.71,0,13.78);
				Screen->SetRelativeLocationAndRotation(Cluster+Facing.RotateVector({.055,0.,.075}),Facing);
				Screen->SetRelativeScale3D({.56,.692,.586});
			}
			else Screen->SetRelativeLocationAndRotation(At(2.39,0,0),Facing);
			Screen->SetGenerateOverlapEvents(false);
			Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Screen->SetCanEverAffectNavigation(false);
			Screen->SetCastShadow(false);
			const auto Ink = [&](FLinearColor Tint)
			{
				auto* Finish = UMaterialInstanceDynamic::Create(Light,Screen);
				Finish->SetTextureParameterValue(TEXT("Texture"),White);
				Finish->SetVectorParameterValue(TEXT("Color"),Tint);
				return Finish;
			};
			auto* Ivory = Ink({1.64f,1.57f,1.87f});
			const auto Layer = [&](int32 Index, const FSurface& Geo, UMaterialInterface* Mat)
			{
				Screen->CreateMeshSection(Index,Geo.Points,Geo.Triangles,Geo.Normals,{},{},{},false);
				Screen->SetMaterial(Index,Mat);
			};
			const auto Lamp = [&](int32 Index, double X, double Z, FLinearColor Tint)
			{
				FSurface Geo;
				// Center indicators on the modeled r09 telltale sockets, inside the lens.
				if (bReplica)
				{
					const int32 SocketIndex=Index==BlueLamp ? 1 : Index==2 || Index==3 ? 2 : 3;
					X=FMath::Sign(X)*(2.873+1.4367*SocketIndex)/.692;
					Z=(-2.734+.246*SocketIndex-.075)/.586;
				}
				const double Depth=bReplica ? .134 : .08;
				for (int32 I=0; I<16; ++I)
				{
					auto Point = [&](int32 J)
					{
						const double A = J*UE_DOUBLE_PI/8.;
						return FVector(Depth,-X+(bReplica ? .35 : .42)*FMath::Sin(A),Z+.42*FMath::Cos(A));
					};
					Geo.Polygon({Depth,-X,Z},Point(I),Point(I+1),FVector::ForwardVector);
				}
				Layer(Index,Geo,Ink(Tint));
			};
			Lamp(2,8.86,-3.66,{.025f,3.f,.14f});
			Lamp(3,-8.86,-3.66,{3.f,.028f,.006f});
			// Blue-to-violet backlight with a warmer cast toward the speedometer.
			const FLinearColor Indigo=bEnhanced ? FLinearColor(.01f,.016f,.128f) : FLinearColor(.016f,.023f,.175f);
			const FLinearColor Violet=bEnhanced ? FLinearColor(.033f,.012f,.116f) : FLinearColor(.047f,.016f,.145f);
			const double Edges[] = {-12.,-9.7,-6.85,-4.,0.,4.,6.85,9.7,12.};
			const auto Bottom = [](double X) { return -3.8+.1625*FMath::Max(0.,FMath::Abs(X)-4.); };
			for (int32 I=0; I<UE_ARRAY_COUNT(Edges)-1; ++I)
			{
				const double A = Edges[I], B = Edges[I+1];
				FSurface Face;
				if (A == -12.)
					Face.Quad({0,-A,Bottom(A)},{0,-B,Bottom(B)},{0,-B,4.7},{0,12.6,2.4},FVector::ForwardVector);
				else if (B == 12.)
					Face.Quad({0,-A,Bottom(A)},{0,-B,Bottom(B)},{0,-12.6,2.4},{0,-A,4.7},FVector::ForwardVector);
				else
					Face.Quad({0,-A,Bottom(A)},{0,-B,Bottom(B)},{0,-B,4.7},{0,-A,4.7},FVector::ForwardVector);
				Layer(4+I,Face,Ink(FMath::Lerp(Indigo,Violet,I/7.f)));
			}

			// Dynamic quads have fixed topology. An unlit segment retracts behind the glass.
			FSurface Live, Print;
			const auto Rect = [](FSurface& Into, double X, double Y, double W, double H, double Slant = 0.)
			{
				Into.Quad({.06,-X,Y},{.06,-X-W,Y},{.06,-X-W-H*Slant,Y+H},{.06,-X-H*Slant,Y+H},FVector::ForwardVector);
			};
			const auto Digit = [&](double X, double Y, double W, double H)
			{
				const double T = FMath::Max(.195,.185*W), B = H*.5 - T*1.05;
				const auto Bar = [&](double U, double V, double Width, double Height)
				{
					Rect(Live,X+U+.145*V,Y+V,Width,Height,.145);
				};
				Bar(.55*T,H-T,W-1.1*T,T);
				Bar(W-T,H*.5+.28*T,T,B);
				Bar(W-T,.77*T,T,B);
				Bar(.55*T,0,W-1.1*T,T);
				Bar(0,.77*T,T,B);
				Bar(0,H*.5+.28*T,T,B);
				Bar(.55*T,(H-T)*.5,W-1.1*T,T);
			};
			for (int32 I=0; I<3; ++I) Digit(8.02-I*2.93,.15,2.58,3.30);
			Digit(-1.18,.29,1.97,2.51);
			for (int32 I=0; I<4; ++I) Digit(-3.61-I*1.49-(I ? .39 : 0.),-.45,1.25,1.47);
			Rect(Print,-3.95,-.45,.22,.22);
			for (int32 I=0; I<4; ++I) Digit(-4.99-I*1.22-(I>=2 ? .34 : 0.),3.08,1.01,1.23);
			for (double Z : {3.3,3.84}) Rect(Print,-6.48,Z,.18,.19);

			// Follow the chamfered lower edge of the LCD.
			const auto ScaleY = [](double X) { return -2.72 + .155*FMath::Max(0.,FMath::Abs(X)-4.); };
			for (int32 I=0; I<48; ++I)
			{
				const double X = -10.8+I*.45;
				const double Y = ScaleY(X+.18);
				Rect(Live,X,Y,.365,-1.28-Y,.09);
			}
			Layer(0,Live,Ivory);
			Segments = MoveTemp(Live.Points);

			// Printed full tank graphic only. This ride does not simulate fuel consumption.
			for (int32 I=0; I<6; ++I)
				Rect(Print,-10.54+I*1.07,1.42,.94,1.22,.11);
			Rect(Print,-10.63,1.15,7.77,.115);
			Rect(Print,-3.84,1.47,.57,.99);
			Rect(Print,-3.18,1.47,.16,.70);
			Rect(Print,-3.22,2.12,.14,.37,-.64);
			Rect(Print,-3.38,1.47,.31,.11);

			// Chamfered gear bezel and the tapered light panel underneath.
			Rect(Print,-1.33,3.03,2.66,.15);
			Rect(Print,-1.33,-.08,2.66,.15);
			for (double S : {-1.,1.})
			{
				Rect(Print,S*1.56-.075,.22,.15,2.67);
				Rect(Print,S*1.57-.09,2.86,.18,.32,-S*.9);
				Rect(Print,S*1.28-.09,-.08,.18,.32,S*.9);
			}
			Print.Quad({.06,2.89,-.92},{.06,-2.89,-.92},{.06,-1.25,-.23},{.06,1.25,-.23},FVector::ForwardVector);
			Rect(Print,-11.4,-1.19,22.8,.14);
			Layer(1,Print,Ivory);
			if (Lens && !bReplica)
			{
				FSurface Cover;
				const FVector Perimeter[]={{.175,12.,-2.5},{.175,4.,-3.8},{.175,-4.,-3.8},{.175,-12.,-2.5},
					{.175,-12.6,2.4},{.175,-9.7,4.7},{.175,9.7,4.7},{.175,12.6,2.4}};
				for (int32 I=1; I<UE_ARRAY_COUNT(Perimeter)-1; ++I)
					Cover.Polygon(Perimeter[0],Perimeter[I],Perimeter[I+1],FVector::ForwardVector);
				TArray<FVector2D> UV;
				for (const FVector& P : Cover.Points) UV.Add({.5-P.Y/25.2,.55-P.Z/8.6});
				Screen->CreateMeshSection(12,Cover.Points,Cover.Triangles,Cover.Normals,UV,{},{},false);
				Screen->SetMaterial(12,Lens);
			}
			Lamp(BlueLamp,5.62,-4.30,{.006f,.13f,4.f});
			Lamp(LeftLamp,-10.48,-3.34,{.025f,3.f,.14f});
			Lamp(RightLamp,10.48,-3.34,{.025f,3.f,.14f});
			for (int32 I : {BlueLamp,LeftLamp,RightLamp}) Screen->SetMeshSectionVisible(I,false);
			Screen->RegisterComponent();

			const auto Label = [&](double X, double Y, float Size, const FString& Value, bool bReverse=false)
			{
				auto* Text = NewObject<UTextRenderComponent>(Parent->GetOwner());
				Text->SetupAttachment(Screen);
				Text->SetRelativeLocation({bReplica ? .12 : .14,-X,Y});
				Text->SetTextRenderColor(bReverse ? FColor(17,10,45) : FColor(250,248,255));
				Text->SetWorldSize(Size);
				Text->SetHorizontalAlignment(EHTA_Center);
				Text->SetVerticalAlignment(EVRTA_TextCenter);
				Text->SetText(FText::AsCultureInvariant(Value));
				Text->RegisterComponent();
			};
			Label(0,-.59,1.05f,TEXT("GEAR"),true);
			Label(9.58,-.54,1.18f,TEXT("MPH"));
			Label(-10.08,.22,.96f,TEXT("TRIP"));
			Label(-10.,1.98,.96f,TEXT("E"),true);
			Label(-4.66,1.98,.96f,TEXT("F"),true);
			for (int32 I=0; I<=12; ++I)
			{
				const double X = -10.8+I*1.8;
				Label(X,ScaleY(X)-.36,.9f,FString::FromInt(I));
			}
			return Screen;
		}
	};
}

UBikeVisuals::UBikeVisuals()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Block(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Rod(TEXT("/Engine/BasicShapes/Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Surface(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	Cube = Block.Object;
	Cylinder = Rod.Object;
	Sphere = Ball.Object;
	Paint = Surface.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Light(TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Solid(TEXT("/Engine/EngineResources/WhiteSquareTexture"));
	Backlight = Light.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Pattern(TEXT("/Game/County/M_Headlight.M_Headlight"));
	Reflector = Pattern.Object;
	White = Solid.Object;
}

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
void UBikeVisuals::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RearCascades.Reset();
	RearGrid.Reset();
	P2Delivery.Reset();
	Super::EndPlay(EndPlayReason);
}
#endif

void UBikeVisuals::BeginPlay()
{
	Super::BeginPlay();

	using namespace BikeArt;
	RestOrigin = GetRelativeLocation();
	Steering = Pivot(this, Headstock);
	ForkSlider = Pivot(Steering, FVector::ZeroVector);
	Swingarm = Pivot(this, FVector::ZeroVector);
	FrontWheel = Pivot(ForkSlider, FrontHub - Headstock);
	RearWheel = Pivot(Swingarm, RearHub);

	FParts Parts{this, Cube, Cylinder, Sphere, Paint, {}, {}, {}};
	if (County::Enabled() && County::Enhanced())
	{
		auto* Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flint/M_CountyBike.M_CountyBike"));
		if (Finish) Parts.Surface=Finish;
		Parts.Lens=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flint/M_CountyLens.M_CountyLens"));
		Parts.bEnhanced=true;
		if (CountyGraphics::RequestMirrors())
		{
			if (auto* Rear=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flint/M_CountyRear.M_CountyRear")))
			{
				RearView=RearCamera(this,RearFill);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
				if (Saddle::Enabled() && (FParse::Param(FCommandLine::Get(),TEXT("P2GlassShadow")) ||
					Saddle::Performance02()))
				{
					auto RearExtension=MakeShared<FRearCascades,ESPMode::ThreadSafe>();
					if ((Saddle::Performance02() &&
						!FParse::Param(FCommandLine::Get(),TEXT("P2Separate"))) ||
						FParse::Param(FCommandLine::Get(),TEXT("P2ShareOrigin")))
					{
						RearView->bMainViewFamily=true;
						RearGrid=MakeShared<FRearLightGrid>();
						RearGrid->Capture=RearView.Get();
						RearExtension->Grid=RearGrid;
					}
					RearCascades=RearExtension;
					RearView->SceneViewExtensions.Add(RearCascades);
				}
#endif
				auto* Reflection=UMaterialInstanceDynamic::Create(Rear,this);
				RearGlass=Reflection;
				Reflection->SetTextureParameterValue(TEXT("RearCamera"),RearView->TextureTarget.Get());
				Parts.RearImage=Reflection;
			}
		}
		CountyGraphics::RegisterMirrors(RearView.Get());
		UE_LOG(LogTemp,Display,TEXT("County cockpit finish=%d lens=%d mirrors=%s"),Finish!=nullptr,Parts.Lens!=nullptr,
			RearView ? TEXT("live 576x176") : TEXT("static"));
	}
	const auto Emitter = [this](FLinearColor Color)
	{
		auto* Mat = UMaterialInstanceDynamic::Create(Backlight,this);
		Mat->SetTextureParameterValue(TEXT("Texture"),White);
		Mat->SetVectorParameterValue(TEXT("Color"),Color);
		return Mat;
	};
	HighEmitter=Emitter(MainOff);
	TailEmitter=Emitter(RunningRed);
	LeftEmitter=Emitter(AmberOff);
	RightEmitter=Emitter(AmberOff);
	if (FParse::Param(FCommandLine::Get(),TEXT("MT07R09")) &&
		(!Parts.bEnhanced || Parts.Surface==Paint || !MountReplica(Parts.Surface,Parts.Lens)))
		UE_LOG(LogTemp,Warning,TEXT("MT07 r09 unavailable, keeping original bike"));
	if (!HasReplica())
	{
		Parts.Chassis();
		Parts.Parent = Swingarm;
		Parts.RearArm();
		Parts.Parent = ForkSlider;
		Parts.Sliders();
		Parts.Parent = Steering;
		Parts.FrontEnd();
		Parts.Wheel(FrontWheel, true);
		Parts.Wheel(RearWheel, false);
	}
	Parts.Parent=Steering;
	Display=Parts.Dashboard(Backlight,White,Segments,HasReplica());
	CreateLighting(Parts.Lens);
	if (Parts.bEnhanced)
	{
		for (const auto& Pair : Parts.Finishes) BodyFinishes.Add(Pair.Value);
		SetSkyGlint(1.f-.985f*CountyClock::Darkness(GetWorld()));
	}
	for (UInstancedStaticMeshComponent* Batch : Parts.Batches)
	{
		Batch->RegisterComponent();
	}
}

// The fake off-screen sky reflection is independent of the real lights,
// instrument lens, and mirror capture. Endpoints always apply exactly.
void UBikeVisuals::SetSkyGlint(float Amount)
{
	if (Amount==LastGlint || (Amount>0.f && Amount<1.f && FMath::Abs(Amount-LastGlint)<.001f)) return;
	LastGlint=Amount;
	static const FName Glint(TEXT("SkyGlint"));
	for (auto& Finish : BodyFinishes)
		if (Finish) Finish->SetScalarParameterValue(Glint,Amount);
}

void UBikeVisuals::CreateLighting(UMaterialInterface* Lens)
{
	using namespace BikeArt;
	// The headstock follows the sprung chassis and the steering axis. Keep glass, emitters
	// and projection together here, independent of rider look and fork slider travel.
	if (!HasReplica())
	{
		const auto Optics = [this](USceneComponent* Mount)
		{
			auto* Mesh = NewObject<UProceduralMeshComponent>(GetOwner());
			Mesh->SetupAttachment(Mount);
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Mesh->SetGenerateOverlapEvents(false);
			Mesh->SetCanEverAffectNavigation(false);
			Mesh->SetCastShadow(false);
			return Mesh;
		};
		auto* Front = Optics(Steering);
		auto* Rear = Optics(this);
		const auto Fit = [](UProceduralMeshComponent* Mesh, const FSurface& Surface, UMaterialInterface* Material)
		{
			const int32 Index = Mesh->GetNumSections();
			TArray<FVector2D> UV;
			for (const FVector& P : Surface.Points) UV.Add({.5+P.Y/23.,-P.Z/22.});
			Mesh->CreateMeshSection(Index,Surface.Points,Surface.Triangles,Surface.Normals,UV,{},{},false);
			Mesh->SetMaterial(Index,Material);
		};
		const auto Dome = [](FSurface& Into, FVector Centre, double Width, double Height, double Depth)
		{
			const FVector Out = Depth > 0 ? FVector::ForwardVector : -FVector::ForwardVector;
			const auto Rim = [&](int32 I)
			{
				const double A = I*UE_DOUBLE_PI/12.;
				return Centre + FVector(0,Width*FMath::Cos(A),Height*FMath::Sin(A));
			};
			for (int32 I=0; I<24; ++I)
				Into.Polygon(Centre+FVector(Depth,0,0),Rim(I),Rim(I+1),Out);
		};

		FSurface Dipped, Main, Stop;
		Dome(Dipped,{22.28,0,-8},2.5,2.5,.9);
		Dome(Main,{20.6,0,-14.6},2.16,2.16,.82);
		for (double S : {-1.,1.})
		{
			Dipped.Quad({22,S*2,-2.2},{21.9,S*10,-4.1},{21.94,S*9.6,-4.96},{22,S*2.7,-3.03},FVector::ForwardVector);
			Stop.Quad({-92.8,0,87.1},{-92.8,S*8,87.93},{-92.8,S*7.6,88.78},{-92.8,0,88.21},-FVector::ForwardVector);
			for (int32 I=0; I<8; ++I)
				Dome(Stop,{-92.76,S*(.5+I),86.5+I*.11},.34,.31,-.15);
		}
		auto* Dip=UMaterialInstanceDynamic::Create(Backlight,this);
		Dip->SetTextureParameterValue(TEXT("Texture"),White);
		Dip->SetVectorParameterValue(TEXT("Color"),FLinearColor(2.55f,2.42f,2.25f));
		Fit(Front,Dipped,Dip);
		Fit(Front,Main,HighEmitter);
		Fit(Rear,Stop,TailEmitter);
		if (Lens)
		{
			FSurface Cover;
			const FVector Edge[]={{22.5,0,0},{22.5,11,-3},{22,10,-10},{19,5,-20},{18,0,-22},
				{19,-5,-20},{22,-10,-10},{22.5,-11,-3}};
			FVector Prev = Edge[UE_ARRAY_COUNT(Edge)-1];
			for (const FVector& P : Edge)
			{
				Cover.Polygon({24,0,-9},Prev,P,FVector::ForwardVector);
				Prev=P;
			}
			Fit(Front,Cover,Lens);
		}
		for (double S : {-1.,1.})
		{
			auto* Mat = S < 0 ? LeftEmitter.Get() : RightEmitter.Get();
			FSurface Nose, Tail;
			Dome(Nose,{13.8,S*21,-3},3.15,1.38,1.42);
			Dome(Tail,{-100.8,S*15,68},2.76,1.38,-1.42);
			Fit(Front,Nose,Mat);
			Fit(Rear,Tail,Mat);
		}
		Front->RegisterComponent();
		Rear->RegisterComponent();

	}
	// Both optics share the fork's +X axis. Pitching a wide circular flood down
	// rotates it partly onto the raked steering axis, reducing its yaw at lock.
	// Put the cutoff, hot spot and spread in angular space inside each cone.
	const auto Projector = [this](float RangeM, float Outer, bool bMain)
	{
		auto* Light = NewObject<USpotLightComponent>(GetOwner());
		Light->SetupAttachment(Steering);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetRelativeLocation(BeamOrigin);
		Light->SetCastShadows(false);
		Light->SetSpecularScale(0.f);
		Light->SetVolumetricScatteringIntensity(0.f);
		Light->SetIntensityUnits(ELightUnits::Unitless);
		Light->SetUseInverseSquaredFalloff(false);
		Light->SetLightFalloffExponent(2.f);
		Light->SetIntensity(0.f);
		Light->SetLightColor({1.f,.955f,.875f});
		Light->SetAttenuationRadius(RangeM*100.f);
		Light->SetInnerConeAngle(Outer*.81f);
		Light->SetOuterConeAngle(Outer);
		if (auto* Mask=Reflector ? UMaterialInstanceDynamic::Create(Reflector,Light) : nullptr)
		{
			(bMain ? HighMask : LowMask)=Mask;
			Mask->SetScalarParameterValue(TEXT("ConeTangent"),FMath::Tan(FMath::DegreesToRadians(Outer)));
			Mask->SetScalarParameterValue(TEXT("MainWeight"),bMain ? 1.f : 0.f);
			Light->SetLightFunctionMaterial(Mask);
			Light->SetLightFunctionFadeDistance(RangeM*200.f);
			Light->SetLightFunctionDisabledBrightness(0.f);
		}
		Light->SetVisibility(!bMain);
		Light->RegisterComponent();
		return Light;
	};
	LowBeam = Projector(LowRangeM,LowOuterDegrees,false);
	HighBeam = Projector(HighRangeM,HighOuterDegrees,true);
	ApplyOptics();
}

void UBikeVisuals::ApplyOptics()
{
	OpticsRevision=CountyGraphics::Revision();
	if (!LowMask || !HighMask) return;
	const auto S=CountyGraphics::Current();
	const auto Slope=[](float Degrees){ return FMath::Tan(FMath::DegreesToRadians(Degrees)); };
	LowBeam->SetIntensity(LowIntensity*S.LowGain*.01f);
	HighBeam->SetIntensity(HighIntensity*S.HighGain*.01f);
	LowMask->SetScalarParameterValue(TEXT("WidthTangent"),Slope(S.LowSpread));
	LowMask->SetScalarParameterValue(TEXT("Cut"),Slope(.1f*S.LowCutoff));
	HighMask->SetScalarParameterValue(TEXT("WidthTangent"),Slope(S.HighSpread));
	HighMask->SetScalarParameterValue(TEXT("Aim"),Slope(-.1f*S.HighPitch));
}

void UBikeVisuals::SetLighting(bool bHigh, int32 Signal, bool bBraking, float Seconds, bool bEnabled)
{
	using namespace BikeArt;
	if (!LowBeam) return;
	if (OpticsRevision!=CountyGraphics::Revision()) ApplyOptics();
	static const auto* Quality=IConsoleManager::Get().FindConsoleVariable(TEXT("r.LightFunctionQuality"));
	bEnabled &= LowMask && HighMask && (!Quality || Quality->GetInt()>0);
	if (LowBeam->IsVisible() != bEnabled) LowBeam->SetVisibility(bEnabled);
	if (HighBeam->IsVisible() != (bEnabled && bHigh)) HighBeam->SetVisibility(bEnabled && bHigh);
	if (bHighLit != bHigh)
	{
		bHighLit = bHigh;
		HighEmitter->SetVectorParameterValue(TEXT("Color"),bHigh ? MainOn : MainOff);
		Display->SetMeshSectionVisible(BlueLamp,bHigh);
	}
	if (bBrakeLit != bBraking)
	{
		bBrakeLit = bBraking;
		TailEmitter->SetVectorParameterValue(TEXT("Color"),bBraking ? BrakeRed : RunningRed);
	}
	if (Signal != SelectedSignal)
	{
		SelectedSignal = Signal;
		BlinkSeconds = 0.f;
	}
	else if (Signal && Seconds > 0.f) BlinkSeconds = FMath::Fmod(BlinkSeconds+Seconds,BlinkPeriod);
	const int32 Active = BlinkSeconds < .5f*BlinkPeriod ? Signal : 0;
	if (Active != LitSignal)
	{
		LitSignal = Active;
		LeftEmitter->SetVectorParameterValue(TEXT("Color"),Active < 0 ? AmberOn : AmberOff);
		RightEmitter->SetVectorParameterValue(TEXT("Color"),Active > 0 ? AmberOn : AmberOff);
		Display->SetMeshSectionVisible(LeftLamp,Active < 0);
		Display->SetMeshSectionVisible(RightLamp,Active > 0);
	}
}

#if WITH_DEV_AUTOMATION_TESTS
bool UBikeVisuals::CheckLighting(bool bHigh, int32 Signal, bool bBraking) const
{
	using namespace BikeArt;
	if (!Steering || Steering->GetAttachParent()!=this || !Display || !LowBeam || !HighBeam) return false;
	const auto Mounted = [this](const USpotLightComponent* Light)
	{
		// Compare the entire optical basis against the displayed fork slider.
		// The wheel can spin about its axle but that axle must agree too.
		const FVector Origin = Steering->GetComponentTransform().TransformPosition(BeamOrigin);
		return Light->IsRegistered() && Light->GetAttachParent()==Steering
			&& Light->GetComponentQuat().Equals(ForkSlider->GetComponentQuat(),.0001)
			&& Light->GetRightVector().Equals(FrontWheel->GetRightVector(),.0001)
			&& Light->GetComponentLocation().Equals(Origin,.01);
	};
	const auto Emits = [](UMaterialInstanceDynamic* Mat, FLinearColor Expected)
	{
		return Mat && Mat->K2_GetVectorParameterValue(TEXT("Color")).Equals(Expected,.001f);
	};
	const int32 Active = BlinkSeconds < .5f*BlinkPeriod ? Signal : 0;
	const auto S=CountyGraphics::Current();
	const bool Result=Mounted(LowBeam) && Mounted(HighBeam)
		&& FMath::IsNearlyEqual(LowBeam->Intensity,LowIntensity*S.LowGain*.01f)
		&& FMath::IsNearlyEqual(HighBeam->Intensity,HighIntensity*S.HighGain*.01f)
		&& LowBeam->Intensity > 0.f && HighBeam->Intensity > 0.f && HighBeam->AttenuationRadius > LowBeam->AttenuationRadius
		&& LowMask && HighMask && LowMask->K2_GetScalarParameterValue(TEXT("Cut"))>0.f
		&& LowBeam->IsVisible() && HighBeam->IsVisible()==bHigh && Display->IsMeshSectionVisible(BlueLamp)==bHigh
		&& Emits(HighEmitter,bHigh ? MainOn : MainOff) && Emits(TailEmitter,bBraking ? BrakeRed : RunningRed)
		&& Signal==SelectedSignal && Display->IsMeshSectionVisible(LeftLamp)==(Active<0)
		&& Display->IsMeshSectionVisible(RightLamp)==(Active>0)
		&& Emits(LeftEmitter,Active < 0 ? AmberOn : AmberOff) && Emits(RightEmitter,Active > 0 ? AmberOn : AmberOff);
	if (!Result) UE_LOG(LogTemp,Display,TEXT("Ride21 observer mount=%d/%d low=%d high=%d/%d blue=%d emit=%d tail=%d/%d blink=%d/%d lamps=%d/%d indicators=%d/%d"),
		Mounted(LowBeam),Mounted(HighBeam),LowBeam->IsVisible(),HighBeam->IsVisible(),bHigh,Display->IsMeshSectionVisible(BlueLamp),
		Emits(HighEmitter,bHigh ? MainOn : MainOff),bBrakeLit,Emits(TailEmitter,bBraking ? BrakeRed : RunningRed),Signal,SelectedSignal,
		Display->IsMeshSectionVisible(LeftLamp),Display->IsMeshSectionVisible(RightLamp),
		Emits(LeftEmitter,Active < 0 ? AmberOn : AmberOff),Emits(RightEmitter,Active > 0 ? AmberOn : AmberOff));
	return Result;
}
#endif

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#if WITH_DEV_AUTOMATION_TESTS
#include "PerfRear.inl"
#endif
#include "SaddleRear.inl"
#endif

// Cosmetic r09 contact only. The hub is already driven by the suspension.
// Refine the loaded pose against the actual local road plane, including bank.
void UBikeVisuals::SeatReplicaTires(const FWheelState* State,bool bRigid)
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	using namespace BikeArt;
	const bool bGround=!bRigid && State && FireTower::Enabled();
	for (int32 I=0; I<2; ++I)
	{
		const bool Front=I==0;
		auto* Shade=Front ? FrontShade.Get() : RearShade.Get();
		const auto* End=bGround ? (Front ? &State->Front : &State->Rear) : nullptr;
		if (!End || !End->bContact || End->GapM>.0005)
		{
			if (Shade) Shade->SetVisibility(false);
			continue;
		}
		const auto* Hub=Front ? FrontWheel.Get() : RearWheel.Get();
		const FVector Center=Hub->GetComponentLocation();
		const FVector Axle=Hub->GetRightVector();
		const double Radius=Front ? FrontRadius : RearRadius;
		// The r09 tire meridian is an ellipse centered on a 25.44 cm ring.
		const double Crown=Radius-25.44, Width=.994*(Front ? 6. : 9.);
		FVector Patch=Center-FVector::UpVector*Radius;
		FVector Normal=FVector::UpVector;
		double Error=0.;
		bool Valid=true;
		for (int32 Pass=0; Pass<2; ++Pass)
		{
			FireTowerData::Hit H;
			if (!FireTower::Data().Query(Patch.X*.01,Patch.Y*.01,H,Patch.Z*.01) || H.NZ<.72)
			{ Valid=false; break; }
			const FVector Road(Patch.X,Patch.Y,H.Z*100.);
			Normal=FVector(H.NX,H.NY,H.NZ);
			const double Side=Normal.Dot(Axle);
			const FVector Radial=Normal-Side*Axle;
			const double Extent=FMath::Sqrt(Crown*Crown*Radial.SizeSquared()+Width*Width*Side*Side);
			Patch=Center-25.44*Radial.GetSafeNormal()-(Crown*Crown*Radial+Width*Width*Side*Axle)/Extent;
			Error=(Patch-Road).Dot(Normal);
		}
		if (!Valid || FMath::Abs(Error)>1.5)
		{
			if (Shade) Shade->SetVisibility(false);
			continue;
		}
		// A small visual contact patch substitutes for deformable rubber.
		// Ease out at steps so a neighboring surface cannot pull the suspension.
		const double Weight=1.-FMath::SmoothStep(.65,1.5,FMath::Abs(Error));
		// The nominal loaded radius is 5 mm inside the free crown.
		const double Flatten=.50*FMath::Sqrt(FMath::Clamp(End->LoadN/1200.,0.,1.));
		const double Correction=FMath::Clamp(-(Error+Flatten)*Weight,-.85,.85);
		if (Front)
		{
			const FVector SlideAxis=(Headstock-FrontHub).GetSafeNormal();
			const double Alignment=Normal.Dot(Steering->GetComponentQuat().RotateVector(SlideAxis));
			if (Alignment>.4)
				ForkSlider->SetRelativeLocation(ForkSlider->GetRelativeLocation()+SlideAxis*(Correction/Alignment));
		}
		else
		{
			const FQuat Swing=Swingarm->GetRelativeRotation().Quaternion();
			const FVector Arm=Swing.RotateVector(RearHub-ArmPivot);
			const double Rate=Normal.Dot(GetComponentQuat().RotateVector(FVector(-Arm.Z,0.,Arm.X)));
			if (FMath::Abs(Rate)>15.)
			{
				const double Angle=Correction/Rate;
				const auto Adjusted=FRotator(FMath::RadiansToDegrees(Angle),0.,0.).Quaternion()*Swing;
				Swingarm->SetRelativeLocationAndRotation(ArmPivot-Adjusted.RotateVector(ArmPivot),Adjusted);
				RearDegrees-=float(FMath::RadiansToDegrees(Angle));
			}
		}
		if (Shade)
		{
			const bool Visible=FMath::Abs(Error)<.85 && End->LoadN>10.;
			Shade->SetVisibility(Visible);
			if (Visible)
			{
				const FVector Drift=Hub->GetComponentLocation()-Center;
				const FVector Floor=Patch+Drift-Normal*(Error+Drift.Dot(Normal));
				Shade->SetWorldLocationAndRotation(Floor+Normal*.18,FRotationMatrix::MakeFromZY(Normal,Axle).ToQuat());
			}
		}
	}
	if (EngineShade)
	{
		bool Visible=FrontShade->IsVisible() && RearShade->IsVisible();
		if (Visible)
		{
			const FVector A=FrontShade->GetComponentLocation(), B=RearShade->GetComponentLocation();
			const FVector Mid=(A+B)*.5;
			FireTowerData::Hit H;
			// Don't bridge a step, a gap or a sharp crest with a flat shadow.
			Visible=FireTower::Data().Query(Mid.X*.01,Mid.Y*.01,H,Mid.Z*.01) &&
				H.NZ>.72 && FMath::Abs(H.Z*100.-Mid.Z)<1.5;
			if (Visible)
			{
				const FVector N(H.NX,H.NY,H.NZ);
				EngineShade->SetWorldLocationAndRotation(FVector(Mid.X,Mid.Y,H.Z*100.)+N*.18,
					FRotationMatrix::MakeFromZX(N,A-B).ToQuat());
			}
		}
		EngineShade->SetVisibility(Visible);
	}
#endif
}


void UBikeVisuals::UpdatePose(float LeanDegrees, float BarDegrees, float DistanceCm, int32 Mph, int32 Rpm, int32 Gear,
	const FWheelState* Wheels, bool bRigidPose)
{
	if (!Steering)
	{
		return;
	}
	using namespace BikeArt;
	const FVector Axis = (Headstock - FrontHub).GetSafeNormal();
	const FQuat Bars(Axis, FMath::DegreesToRadians(BarDegrees));
	Steering->SetRelativeRotation(Bars);

	// Preserve tire slip and lock. Wrapping the physical angle before changing
	// radii would introduce a visible step each revolution.
	const auto VisualPhase=[this](const FWheelEnd& End, double RadiusCm)
	{
		return HasReplica() ? FMath::Fmod(End.TreadTravelM*100./RadiusCm,2.*UE_DOUBLE_PI) : End.Angle;
	};
	if (bRigidPose && Wheels)
	{
		// The body solver already placed and oriented the whole chassis. Never
		// reconstruct the last road lean, suspension stroke or heave a second time.
		SetRelativeLocationAndRotation(RestOrigin, FQuat::Identity);
		ForkSlider->SetRelativeLocation(Axis*(100.*Wheels->RigidForkM));
		const FQuat Swing=FRotator(FMath::RadiansToDegrees(Wheels->RigidSwingRad),0.,0.).Quaternion();
		Swingarm->SetRelativeLocationAndRotation(ArmPivot-Swing.RotateVector(ArmPivot),Swing);
		FrontDegrees = float(FMath::RadiansToDegrees(-VisualPhase(Wheels->Front,FrontRadius)));
		RearDegrees = float(FMath::RadiansToDegrees(-VisualPhase(Wheels->Rear,RearRadius)));
	}
	else if (Wheels)
	{
		// Reconstruct the pose from completed state. No suspension forces or time integration here.
		const double FrontPatch = Wheels->Front.RoadOffsetM+Wheels->Front.GapM;
		const double RearPatch = Wheels->Rear.RoadOffsetM+Wheels->Rear.GapM;
		const double Front = Wheels->Front.CompressionM-FrontPatch;
		const double Rear = Wheels->Rear.CompressionM-RearPatch;
		const double PitchLimit = Wheels->bRoadModel ? 14. : 4.5;
		const double HeightLimit = Wheels->bRoadModel ? 30. : 4.;
		const double Pitch = Wheels->bCoupled ? FMath::RadiansToDegrees(Wheels->PitchRad) :
			FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Rear-Front, WheelDynamics::WheelbaseM)), -PitchLimit, PitchLimit);
		const FQuat Body = FRotator(Pitch, 0., LeanDegrees).Quaternion();

		// Place hubs on their sampled patches plus lift by sliding along the fork and rotating
		// the swingarm around its pin. Up is the ground normal in chassis coordinates.
		const FVector Up = Body.UnrotateVector(FVector::UpVector);
		const FVector ForkUp = Bars.UnrotateVector(Up);
		const double FrontZ = TreadHeight(ForkUp.Y, FrontRadius, 6.) + 100.*FrontPatch;
		const double RearZ = TreadHeight(Up.Y, RearRadius, 9.) + 100.*RearPatch;
		double Heave = FMath::Clamp(-50.*(Front+Rear), -HeightLimit, HeightLimit);
		double Forward = 0.;
		if (Wheels->bCoupled)
		{
			// The model describes motion at ground level. Recover the midpoint from both
			// ends, allowing for the rounded tires' changing vertical radius in a bank.
			// Rotate about the loaded hub on lift so the planted tire stays under the bike.
			Heave = .5*(FrontZ + RearZ - Up.Dot(FrontHub+RearHub))
				- 50.*(Wheels->Front.CompressionM+Wheels->Rear.CompressionM);
			const FVector& Hub = Pitch >= 0. ? RearHub : FrontHub;
			Forward = Hub.X-Body.RotateVector(Hub).X;
		}
		SetRelativeLocationAndRotation(RestOrigin + FVector(Forward,0.,Heave), Body);

		// Near a pitch/roll fall the fork can lie almost parallel to the pavement.
		// Bound the cosmetic slider stroke instead of extending through the triple clamp.
		const double Slide = (FrontZ-Heave-Up.Dot(FrontHub))/FMath::Max(.1,Up.Dot(Axis));
		ForkSlider->SetRelativeLocation(Axis*(Wheels->bCoupled ? FMath::Clamp(Slide,-12.,12.) : Slide));

		const FVector Arm = RearHub-ArmPivot;
		const double Radius = Arm.Size()*FMath::Sqrt(Up.X*Up.X+Up.Z*Up.Z);
		const double ArmAngle = FMath::Atan2(Up.Dot(Arm), Up.X*Arm.Z-Up.Z*Arm.X)
			- FMath::Asin(FMath::Clamp((RearZ-Heave-Up.Dot(ArmPivot))/Radius, -1., 1.));
		const FQuat Swing = FRotator(FMath::RadiansToDegrees(ArmAngle),0.,0.).Quaternion();
		Swingarm->SetRelativeLocationAndRotation(ArmPivot-Swing.RotateVector(ArmPivot), Swing);

		// Cancel the moving parent's pitch so a locked wheel stays locked during dive.
		const FVector ArmUp = Swing.UnrotateVector(Up);
		FrontDegrees = float(FMath::RadiansToDegrees(FMath::Atan2(-ForkUp.X,ForkUp.Z)-VisualPhase(Wheels->Front,FrontRadius)));
		RearDegrees = float(FMath::RadiansToDegrees(FMath::Atan2(-ArmUp.X,ArmUp.Z)-VisualPhase(Wheels->Rear,RearRadius)));
	}
	else
	{
		SetRelativeRotation(FRotator(0, 0, LeanDegrees));
		FrontDegrees = FMath::UnwindDegrees(FrontDegrees - FMath::RadiansToDegrees(DistanceCm / FrontRadius));
		RearDegrees = FMath::UnwindDegrees(RearDegrees - FMath::RadiansToDegrees(DistanceCm / RearRadius));
	}
	if (HasReplica()) SeatReplicaTires(Wheels,bRigidPose);
	FrontWheel->SetRelativeRotation(FRotator(FrontDegrees,0,0));
	RearWheel->SetRelativeRotation(FRotator(RearDegrees,0,0));

	if (HasReplica())
	{
		PoseControls(Gear);
		PoseTag(Mph,GetWorld()->GetTimeSeconds());
	}
	TripCm += FMath::Abs(DistanceCm);
	UpdateDisplay(Mph,Rpm,Gear);
	if (!BodyFinishes.IsEmpty()) SetSkyGlint(1.f-.985f*CountyClock::Darkness(GetWorld()));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	if (Saddle::Enabled())
	{
		SaddleRear(BarDegrees,LeanDegrees,bRigidPose);
		return;
	}
#endif
	if (RearView)
	{
		const double Now=FPlatformTime::Seconds();
		const FVector P=GetComponentLocation();
		// One deferred view at most per frame. Refresh immediately after station jumps.
		if (Now>=NextRearFrame || FVector::DistSquared(P,LastRearLocation)>FMath::Square(1200.))
		{
			const float Fill=CountySky::RearDaylight(GetWorld());
			RearGlass->SetScalarParameterValue(TEXT("Daylight"),Fill);
			if (RearFill) RearFill->SetScalarParameterValue(TEXT("Daylight"),Fill);
			RearView->SetRelativeRotation(FRotator(-3.,180.+BarDegrees*1.5,0.));
			RearView->CaptureSceneDeferred();
			NextRearFrame=Now+CountyGraphics::MirrorInterval();
#if WITH_DEV_AUTOMATION_TESTS
			ScheduledMirrorInterval=NextRearFrame-Now;
#endif
			LastRearLocation=P;
		}
	}
}

void UBikeVisuals::UpdateDisplay(int32 Mph, int32 Rpm, int32 Gear)
{
	// Trip counts actual distance, excluding wheelspin, resets and station jumps.
	const int32 Trip = int32(TripCm / 16093.44) % 10000;
	const int32 Bars = FMath::Clamp(Rpm/250,0,48);
	const int32 Clock=CountyClock::Display(CountyClock::Hour(GetWorld()));
	const bool bStopped = Rpm == 0 && Gear >= 0;
	if (Display->IsMeshSectionVisible(3) != bStopped) Display->SetMeshSectionVisible(3,bStopped);
	if (DisplayedGear == Gear && DisplayedMph == Mph && DisplayedBars == Bars &&
		DisplayedTrip == Trip && DisplayedClock == Clock) return;
	if (DisplayedGear != Gear) Display->SetMeshSectionVisible(2,Gear == 0);
	DisplayedGear = Gear;
	DisplayedMph = Mph;
	DisplayedBars = Bars;
	DisplayedTrip = Trip;
	DisplayedClock = Clock;

	int32 Vertex = 0;
	const auto Illuminate = [&](bool bLit)
	{
		for (int32 I=0; I<4; ++I) Segments[Vertex++].X = bLit ? .06 : -.08;
	};
	const auto Digit = [&](uint8 Mask)
	{
		for (int32 I=0; I<7; ++I) Illuminate((Mask & (1<<I)) != 0);
	};
	const auto Number = [&](int32 Value, int32 Places, int32 Minimum)
	{
		constexpr uint8 Glyphs[] = {0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
		for (int32 I=0; I<Places; ++I)
		{
			Digit(Value>0 || I<Minimum ? Glyphs[Value%10] : 0);
			Value /= 10;
		}
	};
	Number(FMath::Clamp(Mph,0,999),3,1);
	if (Gear <= 0) Digit(Gear<0 ? 0x77 : 0x40); // A for legacy, dash and green lamp in neutral.
	else Number(Gear,1,1);
	Number(Trip,4,2);
	Number(Clock,4,3);
	for (int32 I=0; I<48; ++I) Illuminate(I < Bars);
	check(Vertex == Segments.Num());
	Display->UpdateMeshSection(0,Segments,{},{},{},{});
}
