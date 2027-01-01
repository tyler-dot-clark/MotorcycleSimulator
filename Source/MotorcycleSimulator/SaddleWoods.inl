// Included at the end of ValleyGroves.cpp to share the County foliage atlas,
// branch builders, vertex material classes, wind and distance fades.
#include "Saddle.h"
#include "Vegetation04.h"
#include "CrashBrush.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Async/Async.h"
#include "Misc/Compression.h"
#include "Async/ParallelFor.h"
#include "StaticMeshAttributes.h"
#include "MeshDescription.h"
#include "StaticMeshResources.h"
#endif
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "CountyGraphics.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/FileHelper.h"

namespace SaddleWoods
{
	using namespace ValleyGroves;
	UInstancedStaticMeshComponent* SaddlePlant(FFlintScene& S,FName Name);

	struct FSite
	{
		float X,Y,Height,Radius,Yaw,Distance;
		uint8 Code,Stand,Variant,Patch;
	};
	static_assert(sizeof(FSite)==28);
	#include "ValleyWoods.inl"
	#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	#include "AccentMeshes.inl"
	#include "ExpansionVerge.inl"
#endif

	// Stream the dense crown sprays, brush and forest floor. Their simpler
	// skyline cores, collision stems and soft brush envelopes stay resident.
	struct FBatch
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Mesh;
		TArray<FTransform> Poses;
		TArray<FPrimitiveInstanceId> Active;
	};
	struct FPatch
	{
		TMap<FName,FBatch> Plants;
		bool bResident=false;
	};
	struct FFloor
	{
		TMap<FIntVector,FPatch> Patches;
		FVector Last=FVector::ZeroVector;
		int32 Live=0;
		bool bStarted=false;
		bool bSplit=true;
	};
	static FFloor Floor;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	static const FName ShadeOak(TEXT("Farm3EOakShade")),StandOak(TEXT("Farm3EOakStand"));
	static int32 ResidentOaks=0;
	#include "Vegetation05.inl"
#endif
	// Keep short grass and brush pages fine. Distribute tall shadows over
	// a wider block so a GPU workgroup doesn't see an entire nearby grove
	// in every shadow clip level. This does not change draw distances.
	constexpr int32 BladeM=24, DetailM=125, CrownM=1000;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	#include "WoodsBudget06.inl"
	#include "ExpansionFloor.inl"
#endif

	void Advance(FVector PositionM)
	{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		if (Saddle::Expansion()) DistrictVerge.Tick();
		Detail05.Tick(PositionM);
		if (WoodsBudget06.bEnabled)
		{
			if (!Floor.bStarted) WoodsBudget06.Audit();
			if (Saddle::Expansion02()) ExpansionFloor.Tick(PositionM);
			WoodsBudget06.Tick(PositionM);
			return;
		}
#endif
		if (Floor.Patches.IsEmpty() || (Floor.bStarted && FVector::DistSquared2D(Floor.Last,PositionM)<64.)) return;
		Floor.Last=PositionM;
		Floor.bStarted=true;
		int32 Added=0,Removed=0;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		int32 OakAdded=0,OakRemoved=0;
		const bool Inventory=Farm3EActive() && FParse::Param(FCommandLine::Get(),TEXT("FarmInventory"));
#endif
		for (auto& Pair:Floor.Patches)
		{
			auto& Patch=Pair.Value;
			const double PatchM=Pair.Key.Z;
			const double X=FMath::Max(0.,FMath::Abs(PositionM.X-(Pair.Key.X+.5)*PatchM)-PatchM*.5);
			const double Y=FMath::Max(0.,FMath::Abs(PositionM.Y-(Pair.Key.Y+.5)*PatchM)-PatchM*.5);
			// Allow for the largest preset, mesh bounds and the 8 m update
			// stride. Leave the forest floor and shrubs on the original window.
			const double LoadM=Pair.Key.Z==BladeM ? CountyGraphics::BladeResidencyM() : Floor.bSplit && Pair.Key.Z==CrownM ? 450. : 205.;
			const bool bNeeded=X*X+Y*Y<FMath::Square(LoadM+(Patch.bResident ? 49. : 0.));
			if (bNeeded==Patch.bResident) continue;
#if WITH_DEV_AUTOMATION_TESTS
			if (Saddle::TraceChanges)
				UE_LOG(LogTemp,Display,TEXT("SG forest frame=%llu add=%d block=%s dist=%.2f"),GFrameCounter,bNeeded,*Pair.Key.ToString(),FMath::Sqrt(X*X+Y*Y));
#endif
			for (auto& Entry:Patch.Plants)
			{
				FBatch& Batch=Entry.Value;
				if (auto* Mesh=Batch.Mesh.Get())
				{
					if (bNeeded)
					{
						Batch.Active=Mesh->AddInstancesById(Batch.Poses,false,false);
						Added+=Batch.Active.Num();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
						if (Entry.Key==ShadeOak || Entry.Key==StandOak) OakAdded+=Batch.Active.Num();
						if (Inventory && Entry.Key.ToString().StartsWith(TEXT("Farm3E")))
							UE_LOG(LogTemp,Display,TEXT("Farm3E submit page=%s group=%s prepared=%d active=%d"),
								*Pair.Key.ToString(),*Entry.Key.ToString(),Batch.Poses.Num(),Batch.Active.Num());
#endif
					}
					else
					{
						Mesh->RemoveInstancesById(Batch.Active,false);
						Removed+=Batch.Active.Num();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
						if (Entry.Key==ShadeOak || Entry.Key==StandOak) OakRemoved+=Batch.Active.Num();
#endif
						Batch.Active.Empty();
					}
				}
			}
			Patch.bResident=bNeeded;
#if WITH_DEV_AUTOMATION_TESTS
			Saddle::ResidentBlocks+=bNeeded ? 1 : -1;
#endif
		}
		Floor.Live+=Added-Removed;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		if (OakAdded || OakRemoved)
		{
			ResidentOaks+=OakAdded-OakRemoved;
			UE_LOG(LogTemp,Display,TEXT("FarmOak resident added=%d removed=%d active=%d"),OakAdded,OakRemoved,ResidentOaks);
		}
#endif
#if WITH_DEV_AUTOMATION_TESTS
		Saddle::ForestFrame=GFrameCounter;
		Saddle::ForestAdded=Added;
		Saddle::ForestRemoved=Removed;
		Saddle::ForestLive=Floor.Live;
#endif
		if (Added || Removed)
			UE_LOG(LogTemp,Display,TEXT("Saddle forest detail add=%d release=%d active=%d"),Added,Removed,Floor.Live);
	}

	enum class ETier { Crown, Thicket, LowBrush, Litter, BrushFrame, BrushFill, Blades };

	static void Queue(FFlintScene& S,const FPlant& Plant,FTransform Pose,ETier Tier=ETier::Litter)
	{
		const FVector P=Pose.GetLocation();
		const int32 PatchM=Tier==ETier::Blades ? BladeM : Tier==ETier::Crown || Tier==ETier::BrushFrame ? CrownM : DetailM;
		const FIntVector Key(FMath::FloorToInt32(P.X/PatchM),FMath::FloorToInt32(P.Y/PatchM),PatchM);
		auto* Group=SaddlePlant(S,Plant.Name);
		if (!Group)
		{
			// Use the same cooked-compatible transient mesh path as anchored
			// plants. Discard this template before enabling stable ID tracking.
			S.Plant(Plant.Name,Pose,Plant.Points,Plant.Colors);
			Group=SaddlePlant(S,Plant.Name);
			if (!ensure(Group)) return;
			Group->ClearInstances();
			Group->SetRemoveSwap();
			Group->SetMobility(EComponentMobility::Movable);
			const bool Outer=Plant.Name.ToString().Contains(TEXT("ValleyTreeFar"));
#if WITH_DEV_AUTOMATION_TESTS
			if (Tier==ETier::Crown && FParse::Param(FCommandLine::Get(),TEXT("SaddleContinuity")))
			{
				const TCHAR* Args=FCommandLine::Get();
				int32 Shift=0;
				if (!Floor.bSplit && FParse::Value(Args,TEXT("SaddleBandM="),Shift))
				{
					Shift=FMath::Clamp(Shift,-40,100)*100;
					Group->SetCullDistances(9200+Shift,14500+Shift);
				}
				if (FParse::Param(Args,TEXT("SaddleStill"))) Group->SetWorldPositionOffsetDisableDistance(1);
				UE_LOG(LogTemp,Display,TEXT("SG detail %s band=%d..%d"),*Plant.Name.ToString(),Group->InstanceStartCullDistance,Group->InstanceEndCullDistance);
			}
#endif
			const bool Crown=Tier==ETier::Crown && !Saddle::OmitCaster(TEXT("Trees")) &&
				!Saddle::OmitCaster(Outer ? TEXT("Outer") : TEXT("Inner")) &&
				!Saddle::OmitCaster(Plant.Name.ToString().StartsWith(TEXT("SaddleFrame")) ? TEXT("Frame") : TEXT("Fill"));
			Group->SetCastShadow(Saddle::Layer()>=3 && (Crown || (Tier==ETier::Thicket && !Saddle::OmitCaster(TEXT("Brush")))));
			// Ignore tiny vertex wind when caching sunlight. Rigid still
			// invalidates on actual instance changes and moving light.
			if (Group->CastShadow && !Saddle::OmitCaster(TEXT("Cache")))
				Group->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Rigid;
			// FFlintScene::Plant owns the distance band. It also reapplies
			// the rider's foliage range multiplier on graphics preset changes.
		}
		else if (Tier!=ETier::Blades && Tier!=ETier::Litter && Tier!=ETier::BrushFrame && Tier!=ETier::BrushFill && !(Tier==ETier::Crown && Floor.bSplit))
		{
			// FFlintScene::Plant registered the first member as part of template
			// creation. Retain the same crash envelopes on later patch visits.
			if (auto* Map=S.Owner().GetWorld()->GetSubsystem<UCrashScenery>())
				Map->Plant(Plant.Name,Pose,Plant.Points);
		}
		auto& Batch=Floor.Patches.FindOrAdd(Key).Plants.FindOrAdd(Plant.Name);
		Batch.Mesh=Group;
		Pose.ScaleTranslation(100.);
		Batch.Poses.Add(Pose);
	}

	// Compact clumps representing groups of plants within one author-supplied
	// radius. Colour the interior darker and feather the outer leaf sprays.
	static void Scrub(FPlant& Plant,int32 Type)
	{
		const FLinearColor Hues[]={{.53f,.66f,.31f},{.34f,.54f,.32f},{.64f,.70f,.41f}};
		for (int32 I=0;I<13;++I)
		{
			const FVector D=Horizontal(I*2.4);
			const FVector Side(-D.Y,D.X,0.);
			const double R=Plant.Range(.19,.88);
			const FVector A=D*(.49*R)-Up*.19;
			const FVector B=D*R+Up*(Plant.Range(.79,1.21)-.47*R*R);
			const FLinearColor Hue=Hues[Type]*float(Plant.Range(.74,1.15));
			CountyGroves::Bough(Plant,A,B,Side*.39,I%2,Hue);
			CountyGroves::Bough(Plant,(A+B)*.38,B+Side*.23,(Side+D)*.25,1,Hue*.88f);
		}
	}

	// Living 02. Reuse the folded branch atlas in three silhouettes: a
	// multi-stem understory tree, a spreading lower crown and thorny scrub.
	// Normalize once, so clearance, rendered extent and the soft crash
	// envelope use the same authored dimensions.
	static void Underwood(FPlant& Plant,int32 Habit,bool Detailed)
	{
		Plant.bFolded=true;
		const bool Fork=Habit==0, Thorn=Habit==2;
		const FLinearColor Leaf=Fork ? FLinearColor(.056f,.124f,.023f) :
			Thorn ? FLinearColor(.086f,.145f,.031f) : FLinearColor(.044f,.093f,.018f);
		const FVector Bend=Horizontal(Plant.Range(0.,6.28))*Plant.Range(.12,.4);
		const FVector Elbow=Bend*.28+Up*(Fork ? .41 : .21);
		if (!Thorn) Plant.Wood(-Up*.09,Elbow,.025,.017,4);
		const int32 Arms=Detailed ? (Thorn ? 6 : 8) : 5;
		for (int32 I=0;I<Arms;++I)
		{
			const double Level=double(I)/Arms;
			const FVector D=Horizontal(I*2.4+Plant.Range(-.42,.42)),Side(-D.Y,D.X,0.);
			const FVector Base=Thorn ? D*Plant.Range(.02,.36)-Up*.09 : Elbow;
			const FVector Tip=Bend*Level+D*(Plant.Range(.44,.83)*(1.-.56*Level))+
				Up*(Thorn ? Plant.Range(.21,.71) : Elbow.Z+Level*(1.-Elbow.Z)+Plant.Range(-.10,.12));
			const FVector Twig=FMath::Lerp(Base,Tip,.6)+Up*.09+Side*Plant.Range(-.11,.11);
			const FLinearColor Hue=Leaf*float((.72+.32*Level)*Plant.Range(.81,1.14));
			if (Detailed)
			{
				Plant.Wood(Base,Twig,.014,.009,3);
				Plant.Wood(Twig,Tip,.009,.004,3);
				CountyGroves::Cluster(Plant,Tip,Plant.Range(.31,.56),Plant.Range(.12,.23),Hue,7);
			}
			else
			{
				Plant.Wood(Base,Tip,.014,.006,3);
				const FLinearColor Tint(Hue.R*6.9f,Hue.G*4.36f,Hue.B*11.9f);
				CountyGroves::Bough(Plant,Tip-D*.51,Tip+D*.39+Up*.11,Side*.41+Up*.15,I%2,Tint);
				CountyGroves::Bough(Plant,Tip-Side*.45,Tip+Side*.5+Up*.16,D*.29-Up*.19,1,Tint*.86f);
				if (!Thorn) CountyGroves::Bough(Plant,Twig,Tip+Up*.21,(Side+D)*.26,0,Tint);
			}
		}
		CountyGroves::Classify(Plant);
		double Span=.01, Peak=.01;
		for (const FVector& V:Plant.Points)
		{
			Span=FMath::Max(Span,V.Size2D());
			Peak=FMath::Max(Peak,V.Z);
		}
		for (FVector& V:Plant.Points) V*=FVector(1./Span,1./Span,1./Peak);
	}

	// Summer flowering dogwood. One instanced mesh per existing habit.
	// Build opposed branches in shelves with short ascending tips. Keep
	// each folded spray attached to a woody fork rather than a radial fan.
	static bool Dogwood(FPlant& Tree,const FPlant& Control,bool bLow)
	{
		Tree.bFolded=true;
		Tree.WoodColor=FLinearColor(.074f,.061f,.048f);
		const FVector Collar=Up*.06;
		Tree.Wood(-Up*.095,Collar,.035,.031,6);
		for (int32 Stem=0;Stem<3;++Stem)
		{
			const double Angle=2.094*Stem+Tree.Range(-.35,.35);
			const FVector Out=Horizontal(Angle);
			const double Height=(1.-.14*Stem)*(bLow ? .91 : 1.);
			const FVector Knee=Out*(.09+.054*Stem)+Up*(Height*(bLow ? .24 : .35));
			Tree.Wood(Collar,Knee,.023,.016,5);
			FVector Node=Knee;
			for (int32 Tier=0;Tier<3;++Tier)
			{
				const double Level=(Tier+1)/3.;
				const FVector Next=Knee+Out*(Level*(.16+.083*Stem))+
					Up*((Height-Knee.Z)*Level)+Horizontal(Angle+Tier*2.)*.055;
				Tree.Wood(Node,Next,.016-.004*Tier,.012-.004*Tier,4);
				const double Azimuth=Angle+Tier*1.57+Tree.Range(-.34,.34);
				for (int32 Side:{-1,1})
				{
					const FVector D=Horizontal(Azimuth)*double(Side);
					const FVector Across(-D.Y,D.X,0.);
					const FVector Reach=(D+Out*.49)*Tree.Range(.32,.54)*(1.-.22*Tier);
					const FVector End=Node+Reach+Up*Tree.Range(.082,.184);
					const FVector Joint=Node+Reach*.48+Up*.042+Across*Tree.Range(-.055,.055);
					Tree.Wood(Node,Joint,.009,.006,3);
					Tree.Wood(Joint,End,.006,.003,3);
					for (int32 Twig:{-1,1})
					{
						const FVector Start=Twig<0 ? Joint : End;
						const FVector Axis=(D+Across*(Twig*.79)+Out*.36).GetSafeNormal();
						const FVector Tip=Start+Axis*Tree.Range(.108,.22)+Up*Tree.Range(.028,.11);
						Tree.Wood(Start,Tip,.004,.002,3);
						const FLinearColor Tint=FLinearColor(.35f,.57f,.284f)*float(
							Tree.Range(.78,1.08)*(.72+.37*Tip.Z));
						for (int32 Spray=0;Spray<4;++Spray)
						{
							const FVector Ray=Horizontal(FMath::Atan2(Axis.Y,Axis.X)+
								(Spray-1.5)*.89+Tree.Range(-.22,.22));
							const FVector Wing(-Ray.Y,Ray.X,Tree.Range(-.86,.86));
							const FVector Base=FMath::Lerp(Start,Tip,Spray==0 ? .05 : Spray==3 ? .45 : 1.);
							const FVector LeafTip=Base+Ray*Tree.Range(.19,.33)+Up*Tree.Range(-.096,.104);
							CountyGroves::Bough(Tree,Base,LeafTip,Wing*Tree.Range(.094,.16),
								Spray%2,Tint*float(Tree.Range(.87,1.13)));
						}
					}
				}
				Node=Next;
			}
			CountyGroves::Cluster(Tree,Node,.25,.105,{.067f,.146f,.028f},7);
		}

		// CrashBrush caches the six local extrema by model name. Fit each
		// half-axis separately to keep the root, top and box fixed. Trim
		// corners to the control's radial limit, retaining the longer axis.
		const FBox Target(Control.Points),Source(Tree.Points);
		double RadiusSq=0.;
		for (const FVector& V:Control.Points) RadiusSq=FMath::Max(RadiusSq,V.SizeSquared2D());
		for (FVector& V:Tree.Points)
		{
			for (int32 I=0;I<3;++I)
				V[I]*=(V[I]<0. ? Target.Min[I]/Source.Min[I] : Target.Max[I]/Source.Max[I]);
			if (V.SizeSquared2D()>RadiusSq)
			{
				const int32 I=FMath::Abs(V.X)>FMath::Abs(V.Y) ? 0 : 1;
				V[1-I]=FMath::Sign(V[1-I])*FMath::Sqrt(FMath::Max(0.,RadiusSq-V[I]*V[I]));
			}
			if (V.ContainsNaN()) return false;
		}
		const FBox Actual(Tree.Points);
		if (!Actual.Min.Equals(Target.Min,1.e-6) || !Actual.Max.Equals(Target.Max,1.e-6)) return false;
		CountyGroves::Classify(Tree);
		return true;
	}

	// A small rosette of arching ground leaves and a few angled grasses for
	// the margins of taller clumps. Offset tufts follow the actual bank.
	static void Fringe(FPlant& Plant,bool bDry)
	{
		const FLinearColor Tint=bDry ? FLinearColor(.69f,.62f,.28f) : FLinearColor(.43f,.68f,.28f);
		for (int32 I=0;I<10;++I)
		{
			const FVector D=Horizontal(I*2.4);
			const FVector Wing(-D.Y,D.X,Plant.Range(-.43,.43));
			const FVector Root=D*Plant.Range(.01,.18)-Up*.046;
			const FVector Tip=Root+D*Plant.Range(.13,.40)+Up*Plant.Range(.18,.54);
			CountyGroves::Bough(Plant,Root,Tip,Wing*Plant.Range(.12,.30),I%3==0 ? 1 : 3,Tint*float(Plant.Range(.68,1.1)));
		}
	}

	// A tapered field tuft, bent awns and an occasional head of ripe seed.
	// Radius and height are scaled by the local maintenance and soil rules.
	static void SeedGrass(FPlant& Plant,bool bRipe)
	{
		const FLinearColor Stem=bRipe ? FLinearColor(.49f,.41f,.17f) : FLinearColor(.24f,.35f,.081f);
		for (int32 I=0;I<53;++I)
		{
			const FVector D=Horizontal(I*2.4);
			const FVector Wing(-D.Y,D.X,0.);
			const FVector Foot=D*Plant.Range(.04,.77)-Up*.09;
			const FVector Tip=Foot+D*Plant.Range(.02,.21)+Up*Plant.Range(.34,.99);
			const FVector W=Wing*Plant.Range(.006,.019);
			const FVector Bend=Foot*.43+Tip*.57+Up*.064;
			const FLinearColor Hue=Stem*float(Plant.Range(.68,1.19));
			Plant.Triangle(Foot-W,Foot+W,Bend+W*.61,Hue*.75f);
			Plant.Triangle(Foot-W,Bend+W*.61,Bend-W*.61,Hue*.80f);
			Plant.Triangle(Bend-W*.61,Bend+W*.61,Tip,Hue);
			if (I%6==0)
			{
				const FVector Head=Tip+Up*.13+D*.048;
				Plant.Triangle(Tip-W*.73,Tip+W*.73,Head,{.58f,.467f,.201f});
			}
		}
		CountyGroves::Classify(Plant,true);
	}

	static void Talus(FPlant& Plant,bool bMoss)
	{
		// Broken limestone, including a dark toe that can bed into the cut.
		const FLinearColor Base(.23f,.206f,.161f,.32f);
		FVector Top[7],Foot[7];
		for (int32 I=0;I<7;++I)
		{
			const FVector D=Horizontal(I*UE_TWO_PI/7.);
			Foot[I]=FVector(D.X,D.Y*.69,-.44);
			Top[I]=Foot[I]*Plant.Range(.61,.94)+Up*Plant.Range(1.02,1.27);
		}
		for (int32 I=0;I<7;++I)
		{
			const int32 J=(I+1)%7;
			Plant.Triangle(Foot[I],Foot[J],Top[I],Base*.51f);
			Plant.Triangle(Top[I],Foot[J],Top[J],Base*.69f);
			Plant.Triangle(Top[I],Top[J],Up,bMoss && I<5 ? FLinearColor(.083f,.107f,.031f,.32f) : Base);
		}
		// Use the matte, rough relief channel under a mossy upper face.
		// Broad planes alone can look like featureless grey plastic in shade.
		for (int32 I=0;I<Plant.Colors.Num();++I)
			Plant.Colors[I].A=(I%9>=6 && bMoss) ? .32f : .02f;
	}

	static void Duff(FPlant& Plant)
	{
		for (int32 I=0;I<58;++I)
		{
			const FVector D=Horizontal(I*2.4);
			const FVector Width(-D.Y*.029,D.X*.029,0.);
			const FVector A=Horizontal(Plant.Range(0.,6.28))*Plant.Range(.01,.91)+Up*Plant.Range(.004,.027);
			const FVector Mid=A+D*.056;
			const FVector Tip=Mid+D*.063+Up*Plant.Range(.002,.025);
			const FLinearColor C=FLinearColor(.20f,.11f,.047f)*float(Plant.Range(.27,1.31));
			Plant.Triangle(A,Mid-Width,Tip,C);
			Plant.Triangle(A,Tip,Mid+Width,C*.78f);
		}
		for (auto& C:Plant.Colors) C.A=.32f;
	}

	// Carry a low-cost, porous crown beneath detail leaves. Use individual
	// cutouts instead of a solid shell here. Seen from the seat looking up,
	// a solid underside reads as a black cone in deep shade.
	static void Copse(FPlant& Tree,int32 Type)
	{
		Tree.Wood(-Up,Up*10.,.21,.088,3);
		for (auto& C:Tree.Colors) C.A=0.f;
		const FLinearColor Palette[]={{.46f,.60f,.29f},{.36f,.49f,.31f},{.28f,.42f,.24f}};
		const double R=Type==2 ? 4.54 : Type==1 ? 5.16 : 6.12;
		const double H=Type==2 ? 18.7 : Type==1 ? 16.4 : 14.4;
		for (int32 I=0;I<14;++I)
		{
			const FVector D=Horizontal(I*2.4);
			const double T=(I+Tree.Range(.08,.94))/14.;
			const double Spread=R*(Type==2 ? 1.-.74*T : .89-.5*T*T);
			const FVector Base=Up*(H*(.28+.36*T))-D*(Spread*.23);
			const FVector Tip=D*Spread+Up*(H*(.49+.53*T));
			const FVector Wing(-D.Y,D.X,Tree.Range(-.52,.52));
			CountyGroves::Bough(Tree,Base,Tip,Wing*(Spread*.72),Type==2 ? 2 : I%2,Palette[Type]*float(.73+.47*T));
		}
	}

	static void Ridge(FPlant& Crown,int32 Type)
	{
		// Beyond the individual-trunk reading distance preserve the skyline
		// with an asymmetrical closed crown, no overlapping masked cards.
		const FLinearColor Palette[]={{.046f,.087f,.026f},{.057f,.096f,.031f},{.031f,.064f,.031f}};
		const FVector Tip(.12,-.08,1.);
		const FVector Foot(0.,0.,.21);
		FVector Rim[6];
		for (int32 I=0;I<6;++I)
			Rim[I]=Horizontal(I*UE_TWO_PI/6.)*Crown.Range(.85,1.18)+
				Up*(Crown.Range(.50,.72)-(Type==2 ? .13 : 0.));
		for (int32 I=0;I<6;++I)
		{
			const int32 J=(I+1)%6;
			Crown.Triangle(Rim[I],Rim[J],Tip,Palette[Type],1.17f);
			Crown.Triangle(Rim[J],Rim[I],Foot,Palette[Type],.48f);
		}
		for (auto& C:Crown.Colors) C.A=.32f;
	}

	// Partition the existing triangles once per species. The first band holds
	// the trunk and a sparse set of complete, atlas-masked sprays distributed
	// over the whole crown. The closer band adds only the remaining triangles.
	// Never overlay two copies in either the main pass or the shadow atlas.
	struct FCrown
	{
		FPlant Frame{TEXT(""),0},Fill{TEXT(""),0};

		explicit FCrown(const FPlant& Tree,bool bBrush=false)
		{
			const FString Key=Tree.Name.ToString();
			Frame.Name=FName(*((bBrush ? TEXT("SaddleBrushFrame") : TEXT("SaddleFrame"))+Key));
			Fill.Name=FName(*((bBrush ? TEXT("SaddleBrushFill") : TEXT("SaddleFill"))+Key));

			// Sample by leaf position, not generator order (adjacent sprays
			// often share a fork). Start at the leader, then fill the largest
			// unsupported gap. One decision per folded or flat card.
			struct FSpray { int32 Index; FVector Center; double Gap; };
			TArray<FSpray> Sprays;
			const int32 Card=Tree.bFolded ? 12 : 6;
			int32 Next=0;
			for (int32 I=0;I<Tree.Points.Num();)
			{
				if (Tree.Colors[I].A>=0.f) { I+=3; continue; }
				check(I+Card<=Tree.Points.Num());
				const FVector Center=(Tree.Points[I]+Tree.Points[I+(Tree.bFolded ? 8 : 2)])*.5;
				if (!Sprays.IsEmpty() && Center.Z>Sprays[Next].Center.Z) Next=Sprays.Num();
				Sprays.Add({I,Center,MAX_dbl});
				I+=Card;
			}
			TBitArray<> Kept(false,Tree.Points.Num());
			// Keep a porous silhouette of the same plant beyond the short
			// detail window. No billboard, extra faces or additional roots.
			const int32 Count=bBrush ? FMath::Min(12,(Sprays.Num()+1)/2) :
				FMath::Min(Sprays.Num(),Tree.bFolded ? 114 : 52);
			for (int32 K=0;K<Count;++K)
			{
				const FVector Chosen=Sprays[Next].Center;
				Kept[Sprays[Next].Index]=true;
				double Best=-1.;
				for (int32 J=0;J<Sprays.Num();++J)
				{
					auto& Spray=Sprays[J];
					if (Kept[Spray.Index]) continue;
					Spray.Gap=FMath::Min(Spray.Gap,FVector::DistSquared(Spray.Center,Chosen));
					if (Spray.Gap>Best) { Next=J; Best=Spray.Gap; }
				}
			}
			for (int32 I=0;I<Tree.Points.Num();)
			{
				const bool Leaf=Tree.Colors[I].A<0.f;
				// Wood() emits a pair of triangles per facet. Use its two
				// bottom corners together, retaining the main stem while
				// letting the small upper twigs arrive with the interior.
				const int32 Size=Leaf ? Card : 6;
				check(I+Size<=Tree.Points.Num());
				const bool Main=Leaf ? bool(Kept[I]) :
					(!bBrush && Tree.Points[I].SizeSquared2D()<2.25 &&
					 FVector::DistSquared(Tree.Points[I],Tree.Points[I+1])>.01);
				auto& Part=Main ? Frame : Fill;
				Part.Points.Append(Tree.Points.GetData()+I,Size);
				Part.Colors.Append(Tree.Colors.GetData()+I,Size);
				I+=Size;
			}
			check(Frame.Points.Num()+Fill.Points.Num()==Tree.Points.Num());
			UE_LOG(LogTemp,Display,TEXT("Saddle crown %s sprays=%d/%d triangles=%d+%d"),
				*Key,Count,Sprays.Num(),Frame.Points.Num()/3,Fill.Points.Num()/3);
		}
	};

	#include "Farm3ECover.inl"
	#include "Farm3EOaks.inl"

	void Build(FFlintScene& S,TArray<FVector3f>* Roots)
	{
		Floor=FFloor{};
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		if (Saddle::Expansion()) DistrictVerge.Start(S);
		Detail05=FVergeDetail{};
		Detail05.Start();
		WoodsBudget06=FWoodsBudget06{};
		WoodsBudget06.bEnabled=Detail05.bEnabled && FParse::Param(FCommandLine::Get(),TEXT("Vegetation06"));
#endif
#if WITH_DEV_AUTOMATION_TESTS
		Saddle::ResidentBlocks=0;
		Floor.bSplit=!(FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
			FParse::Param(FCommandLine::Get(),TEXT("SaddleOldCrowns")));
#endif
		TMap<FName,FCrown> Crowns;
		auto* Crash=S.Owner().GetWorld()->GetSubsystem<UCrashScenery>();
		TArray<uint8> Bytes;
		const bool bSignClearance=Saddle::Roads01();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		const bool bHalfMoon=S.Owner().ActorHasTag(TEXT("HalfMoonH8"));
        const bool bLostGrove=FParse::Param(FCommandLine::Get(),TEXT("GapCombined"));
#endif
		const FString File=Saddle::Directory()/TEXT("Woods.bin");
		if (!FFileHelper::LoadFileToArray(Bytes,*File) || Bytes.Num()<12 ||
			FMemory::Memcmp(Bytes.GetData(),"SGWOODS1",8)!=0)
		{
			UE_LOG(LogTemp,Error,TEXT("Missing or invalid Saddle Gap Woods.bin"));
			return;
		}
		uint32 Count;
		FMemory::Memcpy(&Count,Bytes.GetData()+8,4);
		if (12+uint64(Count)*sizeof(FSite)!=uint64(Bytes.Num()))
		{
			UE_LOG(LogTemp,Error,TEXT("Saddle Gap Woods.bin size mismatch"));
			return;
		}
		FNursery CountyPlants(true,true);
		CountyGroves::FCountyNursery Woodland;
		FPlant Sapling(TEXT("ValleyShrubDogwood"),823);
		Woodland.Grow(CountyPlants,Sapling,County::Showcase());
		FPlant Mid[]={FPlant(TEXT("CountyCanopyStandMast"),701),FPlant(TEXT("CountyCanopyStandTulip"),702),
			FPlant(TEXT("CountyCanopyStandNeedle"),703)};
		const FName Inner[]={TEXT("CountyCanopyInnerOak"),TEXT("CountyCanopyInnerTulip"),TEXT("CountyCanopyInnerCedar")};
		FPlant Hills[]={FPlant(TEXT("CountyCanopyGapOak"),751),FPlant(TEXT("CountyCanopyGapTulip"),752),
			FPlant(TEXT("CountyCanopyGapCedar"),753)};
		FPlant Brush[]={FPlant(TEXT("ValleyShrubOak"),705),FPlant(TEXT("ValleyShrubCove"),706),
			FPlant(TEXT("ValleyShrubSumacGap"),707)};
		for (int32 I=0;I<3;++I)
		{
			Copse(Mid[I],I);
			Ridge(Hills[I],I);
			Scrub(Brush[I],I);
		}
		FPlant Stone(TEXT("ValleyGrassHeavyLimestone"),708),Moss(TEXT("ValleyGrassHeavyMoss"),709);
		FPlant Green(TEXT("ValleyGrassSorrel"),721),Straw(TEXT("ValleyGrassStraw"),722);
		Fringe(Green,false);
		Fringe(Straw,true);
		FPlant Meadow(TEXT("ValleyGrassLivingMeadow"),731),Seed(TEXT("ValleyGrassLivingSeed"),732);
		const bool bLiving=Saddle::HasLivingCover();
		const FString Marker=Saddle::Directory()/TEXT("Woodland.bin");
		const bool bWoodland=bLiving && IFileManager::Get().FileExists(*Marker);
		const bool bRiver=bWoodland && Saddle::IsPilot();
		bool bDogwood=bRiver || (bWoodland && Saddle::IsHymnal() && FParse::Param(FCommandLine::Get(),TEXT("HymnalDogwood")));
		int32 DogwoodCount[4]={};
		// Retain each group's original fade suffix and soft brush registration.
		FPlant Trial[]={FPlant(TEXT("ValleyShrubDogwoodWoodFork"),1709),FPlant(TEXT("ValleyShrubDogwoodWoodLimb"),1703),
			FPlant(TEXT("ValleyShrubDogwoodWoodYoung"),1711),FPlant(TEXT("ValleyShrubDogwoodWoodEdge"),1717)};
		FPlant Layer[]={FPlant(TEXT("ValleyShrubWoodFork"),981),FPlant(TEXT("ValleyShrubWoodLimb"),982),
			FPlant(TEXT("ValleyShrubWoodThorn"),983)};
		FPlant FringeLayer[]={FPlant(TEXT("ValleyShrubNearWoodFork"),991),FPlant(TEXT("ValleyShrubNearWoodLimb"),992),
			FPlant(TEXT("ValleyShrubNearWoodThorn"),993)};
		if (bWoodland)
		{
			TArray<uint8> Header;
			if (!FFileHelper::LoadFileToArray(Header,*Marker) || Header.Num()!=12 ||
				FMemory::Memcmp(Header.GetData(),"LLWOODS1",8) || FMemory::Memcmp(Header.GetData()+8,&Count,4))
			{
				UE_LOG(LogTemp,Error,TEXT("Invalid Living Landscape 02 population marker"));
				return;
			}
			for (int32 I=0;I<3;++I)
			{
				Underwood(Layer[I],I,false);
				Underwood(FringeLayer[I],I,true);
			}
			if (bDogwood)
			{
				const FPlant* Controls[]={&FringeLayer[0],&FringeLayer[1],&Sapling,&CountyPlants.Shrubs[0]};
				for (int32 I=0;I<4;++I)
				{
					if (!Dogwood(Trial[I],*Controls[I],I==1 || I==3))
					{
						UE_LOG(LogTemp,Error,TEXT("Dogwood envelope mismatch %d, keeping Woodland 02"),I);
						bDogwood=false;
						break;
					}
				}
			}
			// Distinct instancing keys opt into longer staggered fades. Keep
			// the ValleyShrub prefix for the material and crash brush path.
			for (FPlant& Shrub:CountyPlants.Shrubs) Shrub.Name=FName(*(Shrub.Name.ToString()+TEXT("WoodEdge")));
			for (FPlant& Shrub:Brush) Shrub.Name=FName(*(Shrub.Name.ToString()+TEXT("WoodCore")));
			Sapling.Name=TEXT("ValleyShrubWoodYoung");
			UE_LOG(LogTemp,Display,TEXT("Living Landscape 02 woodland active plants=%u"),Count);
		}
		if (bLiving)
		{
			SeedGrass(Meadow,false);
			SeedGrass(Seed,true);
		}
		FPlant LeavesFloor(TEXT("ValleyGrassDuff"),711),Snag(TEXT("ValleyGrassHeavySnag"),712);
		FPlant Log(TEXT("ValleyGrassHeavyWindfall"),713),Root(TEXT("ValleyGrassHeavyRoots"),714);
		Talus(Stone,false);
		Talus(Moss,true);
		Duff(LeavesFloor);
		Snag.Wood(-Up*.47,Up,.95,.71,8);
		Log.Wood({-1.,0.,.064},{1.,0.,.075},.14,.09,7);
		Log.Wood({-.27,0.,.064},{.16,-.41,.26},.06,.022,4);
		for (int32 I=0;I<8;++I)
			Snag.Triangle(Up,Up+Horizontal(I*UE_TWO_PI/8.)*.71,Up+Horizontal((I+1)*UE_TWO_PI/8.)*.71,{.179f,.121f,.086f});
		for (int32 I=0;I<5;++I)
		{
			const FVector D=Horizontal(I*1.23);
			Root.Wood(Up*.63,D*.46+Up*.14,.105,.066,5);
			Root.Wood(D*.46+Up*.14,D-Up*.22,.069,.015,4);
		}
		for (FPlant* P:{&Snag,&Log,&Root}) CountyGroves::Classify(*P);
		int32 Near=0,Intermediate=0,Far=0,Trunks=0,Under=0,Debris=0,Rejected=0,Fringes=0;
		const auto& Surface=FireTower::Data();
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		ResidentOaks=0;
		if (!ValleyWoods::Start(Bytes,Count)) { UE_LOG(LogTemp,Error,TEXT("Valley woods rejected")); return; }
		FOakStudy Oaks;
		if (bRiver && Floor.bSplit && Farm3EActive()) Oaks.Prepare(S,Bytes,Count);
		FRoadsideTrees RoadTrees;
		if (Oaks.Shade && Farm3EActive() && Farm3E::Roadside()) RoadTrees.Begin(S,Oaks);
		if (bRiver && Farm3EActive())
		{
			// Harmonise surviving county silhouettes and the cut-grass
			// seed heads with the cooler oak shade. Preserve opacity.
			auto Grade=[](FPlant& Model,float Bias)
			{
				for (auto& Tint:Model.Colors)
				{
					Tint.R*=Bias*.84f;
					Tint.G*=Bias;
					Tint.B*=Bias*.94f;
				}
			};
			for (FPlant& Stand:Mid) Grade(Stand,.58f);
			Grade(Meadow,.48f);
			Grade(Seed,.47f);
			for (auto& Blade:CountyPlants.Grass) Grade(Blade,.56f);
		}
#endif
		const bool bContinuity=bDogwood && Floor.bSplit && (bRiver || FParse::Param(FCommandLine::Get(),TEXT("HymnalMargins")));
		int32 Partitioned=0;
        const bool SignedFields=FParse::Param(FCommandLine::Get(),TEXT("Valley02"));
        const bool SurveyStems=FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
            FParse::Param(FCommandLine::Get(),TEXT("ValleySurvey"));
        TArray<uint8> Accepted;
        uint32 NurseryCount=Count;
        // Append only to this validated in-memory nursery. Existing rows keep
        // their indices, selection keys, authored heights and orientations.
        if (Saddle::LivingCounty())
        {
            for (const auto& P:Saddle::LivingParts())
            {
                if (P.Kind!=11) continue;
                const uint32 K=uint32(P.Seed);
                FSite Edge {P.X,P.Y,P.D,P.D*(.26f+.012f*(K%9)),float(K%360),P.W,
                    uint8(K%5==0 ? 3:1),1,uint8(K%3),0};
                ValleyWoods::Apply(Edge);
                Bytes.Append(reinterpret_cast<const uint8*>(&Edge),sizeof(FSite));
                ++NurseryCount;
            }
        }
		const bool bIsland=FParse::Param(FCommandLine::Get(),TEXT("WestBank01"));
        int32 IslandCount=0;
        FPlant IslandTree(TEXT("ValleyShrubC1Dogwood"),1771);
        if (bIsland && bDogwood)
        {
            // A clean single leader carries the existing dogwood crown above
            // riders. Keep the measured mature radius within the island plan.
            IslandTree.Points=Trial[0].Points;
            IslandTree.Colors=Trial[0].Colors;
            double Radius=0.,Top=0.;
            for (const FVector& V:IslandTree.Points)
            {
                Radius=FMath::Max(Radius,V.Size2D());
                Top=FMath::Max(Top,V.Z);
            }
            for (FVector& V:IslandTree.Points)
                V=FVector(V.X/Radius,V.Y/Radius,.305+.695*V.Z/Top);
            IslandTree.WoodColor=FLinearColor(.074f,.061f,.048f);
            IslandTree.Wood(-Up*.034,Up*.365,.054,.034,8);
        }
        for (uint32 I=0;I<NurseryCount;++I)
		{
			FSite Row;
			FMemory::Memcpy(&Row,Bytes.GetData()+12+I*sizeof(FSite),sizeof(Row));
            // Lookup the physical nursery slot. Windbreaks follow all new rows.

            if (Row.Code==255 || !Saddle::AdjustAccessTree(Row.X,Row.Y)) continue;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
			if (Ledger06.bRecord) Ledger06.Members.FindOrAdd(FVergeDetail::Cell(FVector(Row.X,Row.Y,0.)));
#endif
			if (bLiving && Row.Stand==65 && !bWoodland)
			{
				// An incomplete copy must not silently opt into a partial C.
				if (!Rejected) UE_LOG(LogTemp,Error,TEXT("Missing Living Landscape 02 population marker"));
				++Rejected;
				continue;
			}
			FireTowerData::Hit Hit;
			if (!Surface.Query(Row.X,Row.Y,Hit) || Hit.Kind==1 || Hit.Kind==2)
			{
				++Rejected;
				continue;
			}
			// Cull only sightline conflicts before either visuals or crash proxies register.
			if (Saddle::LivingCounty() && Saddle::LivingUse(Row.X,Row.Y)>=7 && Row.Stand<64) continue;
			if (bSignClearance && Row.Height>.8f && RoadsSigns::Obstructs(Row.X,Row.Y,Row.Radius)) continue;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT

            // SG009. Keep the two dark forest mouths. Clip only the brush on the
            // short cross-views or exclude understory inside the occupied walls.
            if (bLostGrove && Row.Code>=35 && Row.Code<=39 &&
                ((Row.X>4451.f && Row.X<4463.f && Row.Y>5214.f && Row.Y<5219.f) ||
                 (Row.X>4535.f && Row.X<4555.f && Row.Y>4912.f && Row.Y<4924.f)))
            {
                struct FWindowStem { float X,Y; uint8 Code; float Top; };
                static constexpr FWindowStem Windows[]={
                    {4451.8f,5218.6f,37,0.56f},
                    {4452.6f,5217.4f,35,0.75f},
                    {4452.6f,5216.5f,37,0.84f},
                    {4454.5f,5218.8f,35,0.69f},
                    {4459.5f,5214.2f,37,0.72f},
                    {4462.0f,5216.5f,37,0.57f},
                    {4553.2f,4914.7f,39,0.55f},
                    {4546.1f,4918.3f,36,0.72f},
                    {4547.4f,4917.3f,36,0.68f},
                    {4546.4f,4918.2f,39,0.54f},
                    {4554.2f,4912.1f,35,0.87f},
                    {4542.0f,4917.6f,35,1.07f},
                    {4548.1f,4914.8f,36,0.97f},
                    {4547.8f,4913.3f,36,1.14f},
                    {4542.9f,4923.2f,38,0.96f},
                    {4544.5f,4915.3f,38,0.96f},
                    {4538.1f,4923.1f,36,0.00f},
                    {4536.3f,4921.9f,38,0.00f},
                    {4537.2f,4921.7f,38,0.00f},
                    {4535.9f,4923.0f,39,0.00f},
                };
                bool InsideWalls=false;
                for (const FWindowStem& W:Windows)
                {
                    if (Row.Code!=W.Code || FMath::Abs(Row.X-W.X)>.018f || FMath::Abs(Row.Y-W.Y)>.018f) continue;
                    InsideWalls=W.Top==0.f;
                    if (!InsideWalls)
                    {
                        Row.Height=FMath::Min(Row.Height,W.Top);
                        Row.Radius=FMath::Min(Row.Radius,.84f);
                    }
                    UE_LOG(LogTemp,Display,TEXT("GapWoods SG009 x=%.1f y=%.1f top=%.2f"),Row.X,Row.Y,W.Top);
                    break;
                }
                if (InsideWalls) continue;
            }
            // Six close edge stems at the new shoulder returns. Keep the row
            // indices stable, with render and trunk queries in lockstep.
            if (bLostGrove && Row.Code<32 && Row.X>5713.f && Row.X<6125.f && Row.Y>3057.f && Row.Y<3679.f &&
                ((FMath::IsNearlyEqual(Row.X,5814.7f,.02f) && FMath::IsNearlyEqual(Row.Y,3432.9f,.02f))||
                 (FMath::IsNearlyEqual(Row.X,5967.6f,.02f) && FMath::IsNearlyEqual(Row.Y,3548.2f,.02f))||
                 (FMath::IsNearlyEqual(Row.X,5714.0f,.02f) && FMath::IsNearlyEqual(Row.Y,3678.3f,.02f))||
                 (FMath::IsNearlyEqual(Row.X,5870.5f,.02f) && FMath::IsNearlyEqual(Row.Y,3328.2f,.02f))||
                 (FMath::IsNearlyEqual(Row.X,6124.6f,.02f) && FMath::IsNearlyEqual(Row.Y,3057.9f,.02f))||
                 (FMath::IsNearlyEqual(Row.X,5754.0f,.02f) && FMath::IsNearlyEqual(Row.Y,3295.9f,.02f))))
            {
                UE_LOG(LogTemp,Display,TEXT("GapWoods edge hold %.1f %.1f"),Row.X,Row.Y);
                continue;
            }
            // Three existing stems cross the west face from Shelter stations
			// 530 to 480. Leave the verge, ground cover and return grove intact.
			if (bHalfMoon && Row.Code==7 && Row.Height>15.f && Row.X>5801.f && Row.X<5846.f &&
				((FMath::IsNearlyEqual(Row.X,5801.4f,.05f) && FMath::IsNearlyEqual(Row.Y,4156.2f,.05f)) ||
				 (FMath::IsNearlyEqual(Row.X,5823.3f,.05f) && FMath::IsNearlyEqual(Row.Y,4153.9f,.05f)) ||
				 (FMath::IsNearlyEqual(Row.X,5845.1f,.05f) && FMath::IsNearlyEqual(Row.Y,4161.7f,.05f))))
			{
				UE_LOG(LogTemp,Display,TEXT("HalfMoon H8 sightline stem=%.1f,%.1f"),Row.X,Row.Y);
				continue;
			}
#endif
			const FVector P(Row.X,Row.Y,Hit.Z);
            if (SurveyStems && (Row.Code<32 || Row.Height>=1.f || Row.Code>=58))
            {
                FSite Stamp=Row;
                Stamp.Distance=float(Hit.Z);
                Accepted.Append(reinterpret_cast<const uint8*>(&Stamp),sizeof(Stamp));
            }
			const FVector Normal(Hit.NX,Hit.NY,Hit.NZ);
			const FRotator Yaw(0.,Row.Yaw,0.);
			const double R=Row.Radius,H=Row.Height;
			const int32 Kind=int32(Row.Code)-32;
            if (bIsland && bDogwood && Row.Code==58 && Row.Stand==65 && Row.Patch==254)
            {
                Queue(S,IslandTree,FTransform(Yaw,P,FVector(R,R,H)),ETier::Crown);
                ++IslandCount;
                continue;
            }
            if (SignedFields && (Kind==11 || Kind==12 || Kind==18 || Kind==24 || Kind==25))
            {
                const uint8 Parcel=ValleyLand::Use(Row.X,Row.Y);
                const uint8 Farm=Saddle::LivingUse(Row.X,Row.Y);
                if ((Farm>=1 && Farm<=6) || Parcel==2 || Parcel==3 || Saddle::Cover(Surface.Faces[Hit.FaceIndex].A)==5) continue;
            }
			if (Roots && H>3. && Row.X>=-3914.f && Row.X<=5330.f && Row.Y>=-4114.f && Row.Y<=5130.f)
				Roots->Emplace(Row.X,Row.Y,float(FMath::Clamp(.90*R,2.65,9.25)));
			const bool bYoung=Kind==3 || Kind==4 || Kind==10 || Kind==20;
			const bool bAddition=bWoodland && Row.Stand==65;
			const bool bUnderwood=bAddition && Kind>=26 && Kind<=28;
			const bool bBrush=bYoung || Kind==2 || (Kind>=5 && Kind<=9) || Kind==19 || bUnderwood;
			if (Saddle::Layer()>=4 && Row.Distance<16. && Row.Stand!=19 && !(bLiving && Row.Stand==64) && !bAddition &&
				(Kind<0 || bBrush || Row.Distance<6.))
			{
				const bool bStem=Kind<0;
				const bool bDry=Row.Stand==5 || Row.Stand==6;
				FRandomStream Random(int32(Row.Yaw*256.)+Row.Variant*11);
				const int32 Tufts=bStem ? 5 : bBrush ? 3 : 2;
				for (int32 J=0;J<Tufts;++J)
				{
					const double Reach=bStem ? 1.48 : bBrush ? R*1.23 : .96;
					const FVector D=Horizontal(J*2.4+Row.Yaw*UE_DOUBLE_PI/180.);
					const double Offset=Reach*Random.FRandRange(.33f,1.f);
					const double Size=Random.FRandRange(.66f,1.48f);
					if (Row.Distance-Offset<2.72+.57*Size) continue;
					FVector Q=P+D*Offset;
					FireTowerData::Hit Soil;
					if (!Surface.Query(Q.X,Q.Y,Soil) || Soil.Role==FireTowerData::Lane ||
						Soil.Role==FireTowerData::Shoulder || Soil.NZ<.62) continue;
					Q.Z=Soil.Z;
					const FRotator Facing=FRotationMatrix::MakeFromZX(FVector(Soil.NX,Soil.NY,Soil.NZ),D).Rotator();
					const FPlant& Tuft=bStem && J==0 ? Woodland.Bracken :
						Random.FRand()<(bDry ? .29f : .07f) ? Straw : Green;
					Queue(S,Tuft,FTransform(Facing,Q,FVector(Size)));
					++Fringes;
				}
			}
			auto Plant=[&](const FPlant& Model,FVector Scale)
			{
				const FTransform Pose(Yaw,P,Scale);
				const ETier Tier=Kind<0 ? ETier::Crown : Row.Distance<15. ? ETier::Thicket : ETier::LowBrush;
				// Only the unshadowed interior of the living woodland. Keep
				// the entire near edge and all existing shadow casters intact.
				if (bContinuity && Tier==ETier::LowBrush && bBrush && (Row.Stand==64 || Row.Stand==65))
				{
					auto* Split=Crowns.Find(Model.Name);
					if (!Split) Split=&Crowns.Emplace(Model.Name,FCrown(Model,true));
					if (Crash) Crash->Plant(Model.Name,Pose,Model.Points);
					Queue(S,Split->Frame,Pose,ETier::BrushFrame);
					Queue(S,Split->Fill,Pose,ETier::BrushFill);
					++Partitioned;
					return;
				}
				Queue(S,Model,Pose,Tier);
			};
			if (Kind<0)
			{
				const bool bConifer=Row.Code==7 || Row.Code==8;
				const int32 Type=bConifer ? 2 : Row.Code==3 || Row.Code==4 || Row.Code==10 ? 1 : 0;
				if (!Saddle::IsNetwork() && Row.Distance>245.)
				{
					const FPlant& Proxy=Hills[Type];
					S.Plant(Proxy.Name,FTransform(Yaw,P,FVector(R,R,H)),Proxy.Points,Proxy.Colors);
					++Far;
					continue;
				}
				// Carry a narrower, shorter crown inside the near foliage,
				// where its mass deepens interior shade. Keep it present as
				// sprays fade so a view across the gap never loses tree cover.
				const bool bOpen=bLiving && !bConifer && Saddle::IsShadeTree(Row.X,Row.Y);
				const bool bDetailed=Row.Distance<=45. || bOpen;
				const double Span=R*(bDetailed ? .64 : 1.)/(bConifer ? 4.54 : Type==1 ? 5.16 : 6.12);
				const double Length=H*(bDetailed ? .87 : 1.)/(bConifer ? 18.7 : Type==1 ? 16.4 : 14.4);
				const FPlant& Core=Mid[Type];
				// On the flat valley floor individual trunks remain visible against
				// the sky. Keep the porous stand instead of the solid highland hull.
				static const FName Valley[]={TEXT("CountyCanopyValleyOak"),TEXT("CountyCanopyValleyTulip"),TEXT("CountyCanopyValleyCedar")};
				FVector CrownScale(Span,Span,Length);
				bool bOak=false;
				#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
				// Keep the native high branches on six existing stems around the dial.
                // Only the low roadside crown substitution is excluded here.
                const bool DialView=bLostGrove && Row.X>4543.f && Row.X<4556.f &&
                    ((Row.Code==1 && FMath::Abs(Row.X-4555.6f)<.018f && FMath::Abs(Row.Y-4911.6f)<.018f) ||
                     (Row.Code==5 && FMath::Abs(Row.X-4548.3f)<.018f && FMath::Abs(Row.Y-4918.7f)<.018f) ||
                     (Row.Code==2 && FMath::Abs(Row.X-4543.3f)<.018f && FMath::Abs(Row.Y-4914.5f)<.018f) ||
                     (Row.Code==4 && FMath::Abs(Row.X-4545.2f)<.018f && FMath::Abs(Row.Y-4923.3f)<.018f) ||
                     (Row.Code==4 && FMath::Abs(Row.X-4548.2f)<.018f && FMath::Abs(Row.Y-4912.8f)<.018f) ||
                     (Row.Code==10 && FMath::Abs(Row.X-4550.1f)<.018f && FMath::Abs(Row.Y-4922.4f)<.018f));
                if (DialView)
                {
                    UE_LOG(LogTemp,Display,TEXT("GapWoods native high stem %.1f %.1f"),Row.X,Row.Y);
                }
                else if (RoadTrees.Source)
				{
					RoadTrees.Place(S,I,Row,P,bOpen,Oaks);
					bOak=true;
				}
				else if (bDetailed && !bConifer && Oaks.Selected.Contains(I))
				{
					Oaks.Place(I,Row,P,bOpen,CrownScale);
					bOak=true;
				}
				if (bRiver && !bDetailed && Farm3EActive() && !RoadTrees.Source) CrownScale=Farm3ECover::Silhouette(Row,Span,Length);
				if (!RoadTrees.Source || DialView)
				#endif
					S.Plant(Saddle::IsNetwork() ? Valley[Type] : Core.Name,FTransform(Yaw,P,CrownScale),Core.Points,Core.Colors);
				// Geometry beyond the nearest road must depend on camera distance too.
				// Preserve a crown at each source location across every switchback.
				const FPlant& Silhouette=Hills[Type];
				const double Hull=R*(bDetailed ? .54 : .82);
				if (!Saddle::IsNetwork()) S.Plant(Inner[Type],FTransform(Yaw,P,FVector(Hull,Hull,H*(bDetailed ? .81 : .94))),
					Silhouette.Points,Silhouette.Colors);
				if (bDetailed)
				{
					const bool bNear=Row.Distance<=14. || bOpen;
					const int32 Species=Row.Code==11 || Row.Code==12 ? 2 : Type;
					const FPlant& Tree=bConifer ? (bNear ? Woodland.Pine : CountyPlants.Pine) :
						bOpen ? Woodland.OpenNear[Species] : (bNear ? CountyPlants.NearTrees[Species] : CountyPlants.FarTrees[Species]);
					double Width=R/(bConifer ? 5.2 : Species==1 ? 5.5 : 7.1);
					double Tall=H/(bConifer ? 20. : Species==1 ? 21. : 18.);
					if (bOpen)
					{
						// Retain the authored envelope even with a low, spreading fork.
						double Reach=.01, Peak=.01;
						for (const FVector& V:Tree.Points)
						{
							Reach=FMath::Max(Reach,V.Size2D());
							Peak=FMath::Max(Peak,V.Z);
						}
						Width=R/Reach;
						Tall=H/Peak;
					}
					const FVector Scale(Width,Width,Tall);
					if (Floor.bSplit)
					{
						auto* Split=Crowns.Find(Tree.Name);
						if (!Split) Split=&Crowns.Emplace(Tree.Name,FCrown(Tree));
						const FTransform Pose(Yaw,P,Scale);
						// Register the original species exactly once. Neither
						// render-only partition is a ValleyTree crash proxy.
						if (Crash) Crash->Plant(Tree.Name,Pose,Tree.Points);
						if (!bOak)
						{
							Queue(S,Split->Frame,Pose,ETier::Crown);
							Queue(S,Split->Fill,Pose,ETier::Crown);
						}
					}
					else Plant(Tree,Scale);
					if (Row.Distance<=40.)
					{
						const double Diameter=Width*(bConifer || Species==1 ? .49 : .70);
						S.Obstacle(P+Up*1.8,{Diameter,Diameter,4.2},Row.Yaw,ECountyLayer::Wood);
						++Trunks;
					}
					if (bNear) ++Near; else ++Intermediate;
				}
				else ++Far;
				continue;
			}
			if (bBrush)
			{
				const int32 Palette=Row.Stand==4 || Row.Stand==7 ? 1 : Kind==19 || Row.Variant<47 ? 2 : 0;
				// Root distance, never viewer distance. Include the smaller
				// volunteer saplings and upright scrub, leaving bramble intact.
				int32 Form=INDEX_NONE;
				if (bDogwood && Row.Distance<15.)
				{
					if (bUnderwood && Kind<28) Form=Kind-26;
					else if (Row.Stand==64 && Kind==3) Form=2;
					else if (Row.Stand==64 && Kind==19) Form=3;
				}
				if (Form!=INDEX_NONE) ++DogwoodCount[Form];
				if (bUnderwood) Plant(Form!=INDEX_NONE ? Trial[Form] : (Row.Distance<15. ? FringeLayer : Layer)[Kind-26],{R,R,H});
				else if (bYoung && Row.Distance<24.) Plant(Form==2 ? Trial[2] : Sapling,{R*.40,R*.40,H*.237});
				else if (Row.Distance<15.) Plant(Form==3 ? Trial[3] : CountyPlants.Shrubs[Palette%2],{R*.55,R*.55,H*.55});
				else Plant(Brush[Palette],{R,R,H});
				++Under;
				continue;
			}
			if (Saddle::Layer()<4) continue;
			const FRotator Ground=FRotationMatrix::MakeFromZX(Normal,Yaw.Vector()).Rotator();
			auto Place=[&](const FPlant& Model,FVector Scale)
			{
				Queue(S,Model,FTransform(Ground,P,Scale));
				++Debris;
			};
			switch (Kind)
			{
			case 1: case 23:
				Place(Woodland.Bracken,{R*1.23,R*1.23,H*1.71}); break;
			case 11: case 12: case 18:
				Place(CountyPlants.Grass[Kind==11 ? 2 : 0],{R*1.23,R*1.23,H*1.47}); break;
			case 13: case 14:
				Place(Log,{R,H*3.5,H*3.5}); break;
			case 15: case 16:
				#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
				// Decorative scatter only. Mapped waterfront stone, cuts
				// and collision are separate from these litter instances.
				if (bRiver && Farm3EActive() && Farm3E::Roadside() && Normal.Z>.90)
				{
					++RoadTrees.RemovedStones;
					break;
				}
				#endif
				Place(Kind==15 ? Stone : Moss,{R,R,H}); break;
			case 17: Place(Snag,{R,R,H}); break;
			case 21: Place(LeavesFloor,{R,R,H*12.}); break;
			case 22: Place(Root,{R,R,H}); break;
			case 24: case 25:
				if (bLiving && Row.Stand==64) Place(Kind==24 ? Meadow : Seed,{R,R,H});
				break;
			default: break;
			}
		}
		#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		RoadTrees.Finish();
		Oaks.Report();
		if (SurveyStems && !FFileHelper::SaveArrayToFile(Accepted,*(FPaths::ProjectSavedDir()/TEXT("Stems.bin"))))
            UE_LOG(LogTemp,Error,TEXT("ValleySurvey stems unavailable"));
        if (bRiver && Saddle::Layer()>=4 && Farm3E::Stage>=2) Farm3ECover::Populate(S,Bytes,Count);
		if (Detail05.bEnabled)
		{
			UE_LOG(LogTemp,Display,TEXT("V05 authored tips=%d accents=%d trunks=%d extraCopies=%d pages=%d cells=%d"),
				Detail05.Total[0],Detail05.Total[1],Detail05.Total[2],Detail05.Copies,Detail05.Pages.Num(),Detail05.Grid.Num());
			Detail05.Audit();
		}
		#endif
		if (bContinuity) UE_LOG(LogTemp,Display,TEXT("Hymnal brush partitions=%d"),Partitioned);
		if (bIsland)
        {
            if (IslandCount!=(FParse::Param(FCommandLine::Get(),TEXT("Circle02")) ? 18 : 6)) { UE_LOG(LogTemp,Error,TEXT("Circle planting count %d"),IslandCount); }
            else UE_LOG(LogTemp,Display,TEXT("C1 island dogwoods=%d"),IslandCount);
        }
        if (bDogwood)
			UE_LOG(LogTemp,Display,TEXT("Hymnal dogwood fork=%d limb=%d sapling=%d upright=%d triangles=%d"),
				DogwoodCount[0],DogwoodCount[1],DogwoodCount[2],DogwoodCount[3],Trial[0].Points.Num()/3);
		// Only change render ordering. All placements and crash registrations
		// above stay in input order. Do not consume the generation RNG.
		for (auto& Page:Floor.Patches)
		{
			if (Page.Key.Z!=CrownM) continue;
			for (auto& Plant:Page.Value.Plants)
			{
				FRandomStream Stream(9173+Page.Key.X*223+Page.Key.Y*37);
				auto& Poses=Plant.Value.Poses;
				for (int32 I=Poses.Num()-1;I>0;--I) Poses.Swap(I,Stream.RandRange(0,I));
			}
		}
		#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        if (Saddle::Expansion02() && WoodsBudget06.bEnabled) ExpansionFloor.Build();
#endif
        UE_LOG(LogTemp,Display,TEXT("Saddle forest near=%d middle=%d distant=%d solidTrunks=%d brush=%d detail=%d patches=%d rejected=%d fringes=%d"),
			Near,Intermediate,Far,Trunks,Under,Debris,Floor.Patches.Num(),Rejected,Fringes);
	}
}

bool Saddle::ExpansionSettled()
{
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    using namespace SaddleWoods;
    if (WoodsBudget06.bEnabled && (!Floor.bStarted || !WoodsBudget06.Jobs.IsEmpty())) return false;
    if (Detail05.bPending) return false;
    if (Expansion02())
    {
        if (ExpansionFloor.Pending || ExpansionFloor.bRescan) return false;
        for (const auto& Page:DistrictVerge.Pages)
            if (Page.Read.IsValid() || Page.Seeds.Num()) return false;
    }
#endif
    return true;
}
