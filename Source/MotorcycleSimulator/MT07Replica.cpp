#include "BikeVisuals.h"
#include "Garage05.h"
#include "WheelDynamics.h"
#include "CountyGraphics.h"
#include "MotorcyclePawn.h"
#include "AssistedRide.h"
#include "Engine/World.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Dom/JsonObject.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#if WITH_EDITOR && PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include <bcrypt.h>
#endif

// Private editor ride. The approved table is in linear space (Materials.json).
namespace Replica09
{
	struct FPaint
	{
		FLinearColor Graphite, Ice;
		float Metal, Matte;
	};
	const FPaint Paints[] = {
		{{.0409152f,.06662594f,.09989873f},{.69387174f,.73046076f,.7011019f},.59f,.254f},
		{{.00518152f,.00651209f,.00913406f},{.9734453f,.03560131f,.00749903f},.39f,.222f},
		{{.01161224f,.01850022f,.02955684f},{.03433981f,.03954624f,.04817183f},.37f,.243f},
		{{.0409152f,.06662594f,.09989873f},{.96468627f,.0409152f,.00802319f},.59f,.254f}
	};

#if WITH_EDITOR && PLATFORM_WINDOWS
	// Only this exact kit is supported. Check before parsing fields or allocating meshes.
	bool LoadChecked(const TCHAR* Name,int32 Bytes,const FString& Expected,TArray<uint8>& Data)
	{
		const FString Path = FPaths::ProjectDir() /
			(FParse::Param(FCommandLine::Get(), TEXT("Garage05")) ?
				TEXT("Saved/Garage05/Kit-Air") : TEXT("../Kit-Air")) / Name;
		if (IFileManager::Get().FileSize(*Path)!=Bytes || !FFileHelper::LoadFileToArray(Data,*Path) || Data.Num()!=Bytes) return false;
		uint8 Sum[32];
		return BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,Data.GetData(),Data.Num(),Sum,sizeof(Sum))==0 &&
			BytesToHex(Sum,sizeof(Sum)).Equals(Expected,ESearchCase::IgnoreCase);
	}

	// Serialized positions, outward normals and UV0 are already in Unreal basis.
	bool Section(UProceduralMeshComponent* Mesh, UMaterialInterface* Mat,const TArray<uint8>& Raw,
		int32 Offset,int32 Count,int32 Faces,UMaterialInterface* Upper,const uint8* Access,UMaterialInterface* Diffuser)
	{
		if (!Mat || Count<3 || Count>500000 || Faces<1 || Faces>260000 ||
			Offset<0 || Offset>Raw.Num()-Count*32-Faces*12) return false;
		TArray<FVector> V,N;
		TArray<FVector2D> UV,Local;
		TArray<FColor> C;
		C.Reserve(Count); Local.Reserve(Count);
		TArray<int32> I,Low;
		V.Reserve(Count); N.Reserve(Count); UV.Reserve(Count);
		for (int32 J=0;J<Count;++J)
		{
			float F[8];
			FMemory::Memcpy(F,Raw.GetData()+Offset+J*32,32);
			V.Emplace(F[0],F[1],F[2]);
			N.Emplace(F[3],F[4],F[5]);
			UV.Emplace(F[6],F[7]);
			Local.Emplace(F[0]+.47*F[1],F[2]-.83*F[1]);
			C.Emplace(Access[J],Access[J],Access[J],255);
		}
		// Only the hash-checked r09 steering insert has these 81 five-sided ribs per wing.
		// Keep the molded profile, but light subpixel clear ribs with the guide behind
		// them so that camera motion cannot alternate between steel and the bright LED.
		constexpr int32 RibFirst=132103, RibCount=2*81*16;
		TArray<FVector> RibPositions,RibNormals;
		TArray<int32> RibIndices;
		I.Reserve(Faces*3);
		for (int32 J=0;J<Faces;++J)
		{
			int32 T[3];
			FMemory::Memcpy(T,Raw.GetData()+Offset+Count*32+J*12,12);
			for (int32 A : T) if (!V.IsValidIndex(A)) return false;
			if(Diffuser && J>=RibFirst && J<RibFirst+RibCount)
			{
				for(int32 Index:T)
				{
					RibIndices.Add(RibPositions.Add(V[Index]));
					RibNormals.Add(N[Index]);
				}
				continue;
			}
			// Two physically separate projector lenses share a single art slot.
			(Upper && V[T[0]].Z>-15.5 ? Low : I).Append(T,3);
		}
		auto Bind=[&](const TArray<int32>& Ids,UMaterialInterface* M)
		{
			int32 Slot=Mesh->GetNumSections();
			Mesh->CreateMeshSection(Slot,V,Ids,N,UV,Local,{},{},C,{},false);
			Mesh->SetMaterial(Slot,M);
			return Mesh->GetMaterial(Slot)==M && Mesh->GetProcMeshSection(Slot)!=nullptr;
		};
		if(I.IsEmpty() || !Bind(I,Mat) || (Upper && (Low.IsEmpty() || !Bind(Low,Upper)))) return false;
		if(Diffuser)
		{
			if(RibIndices.Num()!=RibCount*3)return false;
			const int32 Slot=Mesh->GetNumSections();
			Mesh->CreateMeshSection(Slot,RibPositions,RibIndices,RibNormals,{},{},{},{},{},{},false);
			Mesh->SetMaterial(Slot,Diffuser);
			if(Mesh->GetMaterial(Slot)!=Diffuser || !Mesh->GetProcMeshSection(Slot))return false;
			UE_LOG(LogTemp,Display,TEXT("Garage lamp diffuser triangles=%d"),RibCount);
		}
		return true;
	}
#endif
}

void UBikeVisuals::SetIceFluo(bool bIce)
{
	if (!HasReplica() || bIce==bIcePaint) return;
	bIcePaint=bIce;
	for (int32 I=0;I<ReplicaPaint.Num();++I)
	{
		const auto& P=Replica09::Paints[I];
		ReplicaPaint[I]->SetVectorParameterValue(TEXT("Color"),bIce ? P.Ice : P.Graphite);
	}
	UE_LOG(LogTemp,Display,TEXT("MT07 r09 finish=%s"),bIce ? TEXT("ice_fluo") : TEXT("graphite"));
}

bool UBikeVisuals::MountReplica(UMaterialInterface* Body,UMaterialInterface* Lens)
{
#if WITH_EDITOR && PLATFORM_WINDOWS
	using namespace Replica09;
	const double Start=FPlatformTime::Seconds();
	if (!Body || !Lens || !White || !Backlight || !Reflector || !HighEmitter || !TailEmitter || !LeftEmitter || !RightEmitter) return false;
	if (CountyGraphics::RequestMirrors() && (!RearView || !RearGlass || !RearView->TextureTarget ||
		RearGlass->K2_GetTextureParameterValue(TEXT("RearCamera"))!=RearView->TextureTarget.Get())) return false;
	TArray<uint8> Spec,Raw,Access;
	const FString Hash=TEXT("3a3d2c9437fef6acecfea32c89d13475b45ee86ab308f7aa14e20c0f37831a0f");
	if (!LoadChecked(TEXT("Rig.json"),8274,TEXT("d4b00103101b490f9d66188622d3703416a887ccc9d8aa3ab26b1ed79d375c52"),Spec) ||
		!LoadChecked(TEXT("Geometry.bin"),88235188,Hash,Raw) ||
		!LoadChecked(TEXT("Access.bin"),2303273,TEXT("b1fd3b02ef4d6a05284e02200d2ff10618482348ce0e8f7b92a3e752fb27ff4c"),Access)) return false;
	FString Text;
	FFileHelper::BufferToString(Text,Spec.GetData(),Spec.Num());
	TSharedPtr<FJsonObject> Rig;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Rig) ||
		Rig->GetIntegerField(TEXT("schema"))!=1 || Rig->GetStringField(TEXT("geometrySha256"))!=Hash) return false;
	auto* Fixed=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/MT07/M_R09Steel.M_R09Steel"));
	auto* Enamel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/MT07/M_R09Enamel.M_R09Enamel"));
	if (!Fixed || !Enamel) return false;
	auto* Lookup=UMaterialInstanceDynamic::Create(Fixed,this);
	auto Ink=[this](FLinearColor Color)
	{
		auto* M=UMaterialInstanceDynamic::Create(Backlight,this);
		M->SetTextureParameterValue(TEXT("Texture"),White);
		M->SetVectorParameterValue(TEXT("Color"),Color);
		return M;
	};
	auto* Low=Ink({2.55f,2.42f,2.25f});
	TMap<FString,UMaterialInterface*> Slots;
	Slots.Add(TEXT("MT_Fixed"),Lookup);
	Slots.Add(TEXT("MT_Polycarbonate"),Lens);
	Slots.Add(TEXT("MT_Live_display_dark_indigo"),Ink({.025f,.015f,.126f}));
	Slots.Add(TEXT("MT_Guide_DRL"),Low);
	Slots.Add(TEXT("MT_Projector"),HighEmitter.Get());
	Slots.Add(TEXT("MT_Stop_lens"),TailEmitter.Get());
	Slots.Add(TEXT("MT_Flasher_lens_L"),LeftEmitter.Get());
	Slots.Add(TEXT("MT_Flasher_lens_R"),RightEmitter.Get());
	Slots.Add(TEXT("MT_Mirror_coating"),RearGlass ? RearGlass.Get() : Ink({.13f,.19f,.23f}));
	TArray<UMaterialInstanceDynamic*> Coats;
	for (const auto& P : Paints)
	{
		auto* M=UMaterialInstanceDynamic::Create(Enamel,this);
		M->SetVectorParameterValue(TEXT("Color"),P.Graphite);
		M->SetScalarParameterValue(TEXT("Metallic"),P.Metal);
		M->SetScalarParameterValue(TEXT("Roughness"),P.Matte);
		constexpr float Clear[]={.77f,.66f,.69f,.77f};
		M->SetScalarParameterValue(TEXT("Coating"),Clear[Coats.Num()]);
		Coats.Add(M);
		Slots.Add(FString::Printf(TEXT("MT_A%02d"),Coats.Num()),M);
	}
	// These existing pivots already carry the relative translation and rotation.
	TMap<FString,USceneComponent*> Drivers;
	Drivers.Add(TEXT("Chassis"),this);
	Drivers.Add(TEXT("Steering"),Steering.Get());
	Drivers.Add(TEXT("Slider"),ForkSlider.Get());
	Drivers.Add(TEXT("FrontWheel"),FrontWheel.Get());
	Drivers.Add(TEXT("RearWheel"),RearWheel.Get());
	TArray<UProceduralMeshComponent*> Pending;
	int32 Cursor=0, Triangles=0, First=0;
	for (const auto& Entry : Rig->GetObjectField(TEXT("parts"))->Values)
	{
		const FString Key(*Entry.Key);
		auto Part=Entry.Value->AsObject();
		const bool bPark=Key==TEXT("Stand");
		auto* Driver=Drivers.FindRef(Key);
		FVector Offset=FVector::ZeroVector;
		if (!Driver)
		{
			Driver=Key==TEXT("Swingarm") ? Swingarm.Get() : Drivers.FindRef(Part->GetStringField(TEXT("parent")));
			const auto& R=Part->GetArrayField(TEXT("relative"));
			Offset=FVector(R[0]->AsNumber(),R[1]->AsNumber(),R[2]->AsNumber());
		}
		if (!Driver) return false;
		// Recenter only the roots still in kit space. Hubs, sliders and the
		// steering tree already inherit their corrected pivots from BikeArt.
		if (Driver==this || Driver==Swingarm.Get()) Offset.X+=100.*WheelDynamics::RigShiftM;
		// Keep the upper deck visible at rider height. Give the heavy block and
		// tail their own bounds so the renderer can cull them independently.
		auto NewMesh=[&]()
		{
			auto* Piece=NewObject<UProceduralMeshComponent>(GetOwner());
			Piece->SetupAttachment(Driver);
			Piece->SetRelativeLocation(Offset);
			Piece->SetMobility(EComponentMobility::Movable);
			Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Piece->SetGenerateOverlapEvents(false);
			Piece->SetCanEverAffectNavigation(false);
			Piece->SetCastShadow(!Key.StartsWith(TEXT("Glass")) && Key!=TEXT("Cluster"));
			return Piece;
		};
		auto* Mesh=NewMesh();
		if (Key==TEXT("Brake")) BrakeLever=Mesh;
		if (Key==TEXT("Clutch")) ClutchLever=Mesh;
		if (Key==TEXT("Throttle")) GripPivot=Mesh;
		if (Key==TEXT("RearBrake")) FootBrake=Mesh;
		if (Key==TEXT("Shift")) ShiftPedal=Mesh;
		for (const auto& Value : Part->GetArrayField(TEXT("sections")))
		{
			auto S=Value->AsObject();
			const FString Slot=S->GetStringField(TEXT("surface"));
			const int32 Count=S->GetIntegerField(TEXT("vertices")), Faces=S->GetIntegerField(TEXT("triangles"));
			// The pinned kit puts the original 312 webbing vertices in a separate section.
			const bool bRibs=Garage05::On() && Key==TEXT("Steering") && Slot==TEXT("MT_Fixed") &&
				Count==295813 && Faces==147547 && Cursor==73214152;
			const bool bTag=Key==TEXT("Steering") && Slot==TEXT("MT_Fixed") && Count==312;
			auto* Piece=(bTag || (Key==TEXT("Chassis") && Slot==TEXT("MT_Fixed"))) ? NewMesh() : Mesh;
			if (bTag) KeyTag=Piece;
			if (Piece!=Mesh) Pending.Add(Piece);
			if (Count<3 || Count>Access.Num()-First || S->GetIntegerField(TEXT("offset"))!=Cursor ||
				!Section(Piece,Slots.FindRef(Slot),Raw,Cursor,Count,Faces,
				Slot==TEXT("MT_Projector") ? Low : nullptr,Access.GetData()+First,bRibs ? Low : nullptr)) return false;
			First+=Count;
			Cursor+=32*Count+12*Faces;
			if (!bPark) Triangles+=Faces;
		}
		if (!bPark) Pending.Add(Mesh);
	}
	if (Pending.Num()!=19 || !KeyTag || First!=Access.Num() || Cursor!=Raw.Num() || !BrakeLever || !ClutchLever || !GripPivot || !FootBrake || !ShiftPedal) return false;
	// No registration until the entire rig is valid. Do not draw the parked stand.
	for (auto* M : Coats) { ReplicaPaint.Add(M); BodyFinishes.Add(M); }
	BodyFinishes.Add(Lookup);
	for (auto* Mesh : Pending) Mesh->RegisterComponent();
	if (auto* Soft=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/MT07/M_R09Ground.M_R09Ground")))
	{
		auto MakeShade=[&](double Length,double Width,double U)
		{
			auto* Piece=NewObject<UProceduralMeshComponent>(GetOwner());
			Piece->SetupAttachment(this);
			Piece->SetMobility(EComponentMobility::Movable);
			Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Piece->SetCanEverAffectNavigation(false);
			Piece->SetGenerateOverlapEvents(false);
			Piece->SetCastShadow(false);
			Piece->SetVisibility(false);
			const TArray<FVector> Points={{-Length,-Width,0.},{Length,-Width,0.},{Length,Width,0.},{-Length,Width,0.}};
			const TArray<FVector2D> UV={{U,0.},{U+1.,0.},{U+1.,1.},{U,1.}};
			Piece->CreateMeshSection(0,Points,{0,2,1,0,3,2},{},UV,{},{},false);
			Piece->SetMaterial(0,Soft);
			Piece->RegisterComponent();
			return Piece;
		};
		// UVs in the second band select the softer under-engine falloff.
		FrontShade=MakeShade(35.,23.,0.);
		RearShade=MakeShade(37.,27.,0.);
		EngineShade=MakeShade(82.,32.,2.);
	}
	UE_LOG(LogTemp,Display,TEXT("MT07 r09 components=%d triangles=%d stance=%d mm live=%d load=%.1f ms"),
		Pending.Num(),Triangles,FMath::RoundToInt32(1000.*WheelDynamics::WheelbaseM),RearGlass!=nullptr,1000.*(FPlatformTime::Seconds()-Start));
	return true;
#else
	return false;
#endif
}

// Read-only presentation of normalized commands. Mechanical state stays with the solver.
// Provisional visual stops in degrees, unrelated to rider calibration.
void UBikeVisuals::PoseControls(int32 Gear)
{
	const auto* Rider=Cast<AMotorcyclePawn>(GetOwner());
	if (!Rider) return;
	const auto& C=Rider->GetRide().GetCommands();
	auto Pull=[&](float A){ return C.bValid ? FMath::Clamp(A,0.f,1.f) : 0.f; };
	BrakeLever->SetRelativeRotation(FRotator(0,10.*Pull(C.FrontBrake),0));
	ClutchLever->SetRelativeRotation(FRotator(0,-11.*Pull(C.Clutch),0));
	FootBrake->SetRelativeRotation(FRotator(-7.*Pull(C.RearBrake),0,0));
	GripPivot->SetRelativeRotation(FQuat(FVector(-4.49,13.,-1.851).GetSafeNormal(),FMath::DegreesToRadians(-58.*Pull(C.Throttle))));
	const double Now=GetWorld()->GetTimeSeconds();
	if (DisplayedGear>=0 && Gear>=0 && Gear!=DisplayedGear && C.bValid)
	{
		ShiftStart=Now;
		ShiftDirection=Gear>DisplayedGear ? 1:-1;
	}
	const double Phase=(Now-ShiftStart)/.14;
	const double Travel=Phase>=0. && Phase<1. && C.bValid ? FMath::Sin(UE_DOUBLE_PI*Phase) : 0.;
	ShiftPedal->SetRelativeRotation(FRotator(6.*ShiftDirection*Travel,0,0));
}

// A short, folded strap hangs from the left side of the ring. Use local airspeed
// as a pressure proxy. Low-pass the load, then swing the existing webbing
// around the sewn edge. No cloth solver, per-frame buffer uploads or physics impulse.
void UBikeVisuals::PoseTag(int32 Mph, double Now)
{
	if (!KeyTag || Now==TagTime) return;
	const double Dt=FMath::Clamp(Now-TagTime,0.,.12);
	TagTime=Now;
	const double Speed=FMath::Clamp((Mph-7.)/70.,0.,1.2);
	const double Load=FMath::Min(1.,1.5*Speed*Speed/(.5+Speed*Speed));
	if (Load==0. && TagLift==0.) return;
	TagLift+=(Load-TagLift)*(1.-FMath::Exp(-Dt*(Load>TagLift ? 5.:7.)));
	if (TagLift<.0001) TagLift=0.;
	TagPhase=FMath::Fmod(TagPhase+Dt*(10.+12.*TagLift),200.*UE_DOUBLE_PI);
	const double Flutter=FMath::Sin(TagPhase)+.48*FMath::Sin(1.71*TagPhase+.6)+.3*FMath::Sin(.39*TagPhase);
	const double Lift=TagLift*(39.+6.3*Flutter);
	const double Drag=TagLift*(9.+3.*FMath::Sin(TagPhase*.77));
	const FVector Pin(-4.54,-2.,15.06);
	const FQuat Turn=FQuat(FVector::UpVector,FMath::DegreesToRadians(-Drag))*
		FQuat(FVector::ForwardVector,FMath::DegreesToRadians(-Lift));
	KeyTag->SetRelativeLocationAndRotation(Pin-Turn.RotateVector(Pin),Turn);
}
