// Private to FlintScene. Render and cook the same indexed faces read by wheel contact.
namespace SaddleWoods
{
	void Build(FFlintScene& S,TArray<FVector3f>* Roots);
	void Advance(FVector PositionM);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	void Stamp06(FFlintScene& S,FVector P,double Spread)
	{
		if (!S.Impl.Cover.IsEmpty()) S.Impl.StampCanopy(P,8.3*Spread,.91);
	}
#endif
	UInstancedStaticMeshComponent* SaddlePlant(FFlintScene& S,FName Name)
	{
		return S.Impl.Plants.FindRef(Name);
	}
}

#include "ValleyLand.inl"
#include "MapCPlaces.inl"
#include "Farm3ESurface.inl"
#include "ExpansionBridgeScene.inl"
#include "ExpansionParish.inl"
#include "LivingCounty.inl"
#include "GapClay.inl"
#include "RoadsLot.inl"
#include "RoadsPaint.inl"
#include "RoadsSigns.inl"

namespace SaddleScene
{
	struct FPatch
	{
		FProcMeshSection Section;
		TMap<uint32,uint32> Indices;
		TMap<uint64,uint32> Wear;
		TArray<int32> Replaced;
		TMap<ECountyLayer,FProcMeshSection> Cuts;
		bool Channel=false;
	};

	// Tools/MapC/road_skin.py. An optional, sorted set of render-only splits
	// bound to this exact mesh and face table. B,C are parent barycentrics.
	struct FSkinPoint { float B,C,Distance; };
	struct FSkinTriangle { uint32 Face,Finish; FSkinPoint Point[3]; };
	static bool LoadSkin(TArray<FSkinTriangle>& Skin,uint32 Faces)
	{
		FString Path;
		TArray<uint8> Bytes,Source;
		constexpr int32 Header=24;
		static_assert(sizeof(FSkinTriangle)==44);
		if (!FParse::Value(FCommandLine::Get(),TEXT("RoadSkin="),Path) ||
			!FFileHelper::LoadFileToArray(Bytes,*Path) || Bytes.Num()<=Header ||
			FMemory::Memcmp(Bytes.GetData(),"ROADCUT1",8)) return false;
		uint32 Info[4];
		FMemory::Memcpy(Info,Bytes.GetData()+8,sizeof(Info));
		auto Matches=[&](const TCHAR* File,uint32 Hash)
		{
			return FFileHelper::LoadFileToArray(Source,*(Saddle::Directory()/File)) &&
				FCrc::MemCrc32(Source.GetData(),Source.Num())==Hash;
		};
		if (uint64(Info[2])*sizeof(FSkinTriangle)!=uint64(Bytes.Num()-Header) ||
			FCrc::MemCrc32(Bytes.GetData()+Header,Bytes.Num()-Header)!=Info[3] ||
			!Matches(TEXT("Surface.bin"),Info[0]) || !Matches(TEXT("FaceInfo.bin"),Info[1])) return false;
		Skin.SetNumUninitialized(Info[2]);
		FMemory::Memcpy(Skin.GetData(),Bytes.GetData()+Header,Bytes.Num()-Header);
		uint32 Last=0;
		double Area=0.;
		for (const auto& Cut:Skin)
		{
			if (Cut.Face<Last || Cut.Face>=Faces || (Cut.Finish!=0 && Cut.Finish!=2 && Cut.Finish!=4)) return false;
			if (&Cut!=Skin.GetData() && Cut.Face!=Last)
			{
				if (FMath::Abs(Area-1.)>.00002) return false;
				Area=0.;
			}
			Last=Cut.Face;
			for (const auto& P:Cut.Point)
				if (!(P.B>=0 && P.C>=0 && P.B+P.C<=1.000001f && P.Distance>=0 && P.Distance<1000)) return false;
			const auto& [A,B,C]=Cut.Point;
			const double Fraction=(double(B.B)-A.B)*(double(C.C)-A.C)-(double(B.C)-A.C)*(double(C.B)-A.B);
			if (Fraction<=0.) return false;
			Area+=Fraction;
		}
		return FMath::Abs(Area-1.)<.00002;
	}

	static void SplitFace(FPatch& Patch,const FSkinTriangle& Cut,FVector Origin,bool bOriginalTurf,bool bLanding,bool bRoadside)
	{
		const ECountyLayer Finish=Cut.Finish==4 ? ECountyLayer::Asphalt :
			Cut.Finish==2 ? ECountyLayer::Gravel : ECountyLayer::Ground;
		auto& Out=Patch.Cuts.FindOrAdd(Finish);
		const auto& Base=Patch.Section;
		const auto& A=Base.ProcVertexBuffer[Base.ProcIndexBuffer.Last(2)];
		const auto& B=Base.ProcVertexBuffer[Base.ProcIndexBuffer.Last()];
		const auto& C=Base.ProcVertexBuffer[Base.ProcIndexBuffer.Last(1)];
		// Source triangles are emitted A,C,B in Unreal. No displacement or
		// extra layer, even where two roads and the verge share one vertex.
		for (const int32 Corner:{0,2,1})
		{
			const auto& K=Cut.Point[Corner];
			const double X=K.B,Y=K.C,W=1.-X-Y;
			Out.ProcIndexBuffer.Add(Out.ProcVertexBuffer.Num());
			auto& V=Out.ProcVertexBuffer.AddDefaulted_GetRef();
			V.Position=W*A.Position+X*B.Position+Y*C.Position;
			Out.SectionLocalBox+=V.Position;
			V.Normal=(W*A.Normal+X*B.Normal+Y*C.Normal).GetSafeNormal();
			V.Tangent=FProcMeshTangent(FVector::VectorPlaneProject(FVector::ForwardVector,V.Normal).GetSafeNormal(),false);
			V.UV0=W*A.UV0+X*B.UV0+Y*C.UV0;
			const FVector Q=Origin+V.Position*.01;
			const double Variation=.5+.26*FMath::Sin(Q.X*.73+Q.Y*.19)+.24*FMath::Cos(Q.Y*.59-Q.X*.39);
			if (bLanding && Cut.Finish==4)
			{
				// Carry the actual lane, wheelpaths and seam all the way into
				// the loose grit tracked across the surveyed end of the seal.
				V.UV1=W*A.UV1+X*B.UV1+Y*C.UV1;
				V.UV2=bRoadside ? FVector2D(FMath::Min(K.Distance,4.f),-.25) : FVector2D(K.Distance,0.);
				const float Dust=1.f-FMath::SmoothStep(0.f,.58f,K.Distance);
				V.Color=FMath::Lerp(FLinearColor(.092f,.086f,.083f),
					FLinearColor(.218f,.148f,.097f)*float(.89+.21*Variation),Dust).ToFColor(true);
			}
			else if (bLanding && Cut.Finish==2)
			{
				// Distance here encodes the surveyed sweep's compaction.
				const auto Clay=FMath::Lerp(FLinearColor(.151f,.126f,.064f),
					FLinearColor(.157f,.086f,.047f),FMath::SmoothStep(0.f,.41f,K.Distance));
				const auto Worn=FMath::Lerp(Clay,FLinearColor(.253f,.187f,.131f),
					FMath::SmoothStep(.36f,.96f,K.Distance));
				V.Color=(Worn*float(.86+.24*Variation)).ToFColor(true);
				V.UV1=FVector2D::ZeroVector;
				if (bRoadside)
				{
					// landing_skin.py stores compaction rather than metres on
					// loose faces. Keep the seal mask negative throughout.
					const double Wear=FMath::Clamp(double(K.Distance),0.,1.);
					V.UV2=FVector2D(-4.,-1.-Wear);
					// The perimeter is unworn. Rejoin the original surveyed
					// shoulder smoothly at the throat where the two meet.
					const auto Verge=W*A.UV3+X*B.UV3+Y*C.UV3;
					const double Inner=FMath::SmoothStep(.05,.33,Wear);
					V.UV3=Verge.Y<0. ? Verge : FVector2D(.45*Inner,Inner-1.);
				}
			}
			else if (Cut.Finish==4)
			{
				// Use only the edge portion of the existing asphalt shader.
				// Stay clear of its center seam and paired wheelpaths throughout
				// wide areas. The first few centimetres pick up broken dust.
				V.UV1=FVector2D(8.14-FMath::Min(double(K.Distance),1.),8.);
				V.Color=FLinearColor(.092f,.086f,.083f).ToFColor(true);
			}
			else if (Cut.Finish==2)
			{
				const double Outer=FMath::SmoothStep(.38,.69,double(K.Distance));
				const auto Tint=FMath::Lerp(FLinearColor(.146f,.078f,.042f),FLinearColor(.154f,.152f,.062f),float(Outer));
				V.Color=(Tint*float(.87+.18*Variation+.05*FMath::Cos(Q.X*.091+Q.Y*.16)+.05)).ToFColor(true);
				V.UV1=FVector2D::ZeroVector;
			}
			else
			{
				const double Width=(bLanding ? .76 : .34)+.08*FMath::Sin(Q.X*3.+Q.Y*2.)+.06*Variation;
				const float Turf=float(FMath::SmoothStep(.025,Width,double(K.Distance)));
				const float Value=float(.78+.39*Variation);
				const auto Field=bOriginalTurf ? FLinearColor::FromSRGBColor(A.Color)*float(W)+
					FLinearColor::FromSRGBColor(B.Color)*float(X)+FLinearColor::FromSRGBColor(C.Color)*float(Y) :
					FLinearColor(.126f,.175f,.058f)*Value;
				const auto Dirt=bLanding ? FLinearColor(.151f,.126f,.064f) : FLinearColor(.165f,.094f,.046f);
				V.Color=FMath::Lerp(Dirt*Value,Field,Turf).ToFColor(true);
				V.UV1=bOriginalTurf ? W*A.UV1+X*B.UV1+Y*C.UV1 :
					FVector2D(.066+.2*Variation,FMath::Clamp((1.-V.Normal.Z)*3.8,0.,1.));
				V.UV1.X=FMath::Lerp(.63,V.UV1.X,double(Turf));
				if (bRoadside)
				{
					if (bOriginalTurf) V.UV2=W*A.UV2+X*B.UV2+Y*C.UV2;
					const auto Verge=W*A.UV3+X*B.UV3+Y*C.UV3;
					const double D=double(K.Distance);
					V.UV3=Verge.Y<0. ? Verge : FVector2D(-D,FMath::SmoothStep(0.,.56,D)-1.);
				}
			}
		}
	}
	struct FRelief
	{
		TWeakObjectPtr<UProceduralMeshComponent> Mesh;
		TArray<FBox> Cells;

		// Narrow-phase bounds in world metres. Include all three corners of
		// straddling triangles so a cut face cannot fall between bins.
		FRelief(UProceduralMeshComponent* Part,const FProcMeshSection& Section,FVector Origin):Mesh(Part)
		{
			TMap<FIntPoint,FBox> Bins;
			const auto& Indices=Section.ProcIndexBuffer;
			for (int32 I=0;I<Indices.Num();I+=3)
			{
				auto Point=[&](int32 J){return Origin+Section.ProcVertexBuffer[Indices[I+J]].Position*.01;};
				const FVector A=Point(0);
				const FIntPoint Key(FMath::FloorToInt(A.X/24.),FMath::FloorToInt(A.Y/24.));
				FBox& Bin=Bins.FindOrAdd(Key,FBox(ForceInit));
				Bin+=A; Bin+=Point(1); Bin+=Point(2);
			}
			Bins.GenerateValueArray(Cells);
		}
	};
	struct FWindow
	{
		TArray<TWeakObjectPtr<UProceduralMeshComponent>> Chunks;
		TArray<FRelief> CasterPatches;
		FVector Previous=FVector(1.e9);
		int32 Current=INDEX_NONE, LiveChunks=0, LiveRelief=0;
		// Sample the road, not the heading. A bend on another leg can be in
		// sight even when the player looks back or stops below it.
		TWeakObjectPtr<UDirectionalLightComponent> Light;
		TArray<FVector> Corridor;
		TArray<FVector> Receivers;
		FVector LastSun=FVector::ZeroVector;
		static constexpr double ReachM=380.;
#if WITH_DEV_AUTOMATION_TESTS
		const bool Legacy=FParse::Param(FCommandLine::Get(),TEXT("SaddleContinuity")) &&
			FParse::Param(FCommandLine::Get(),TEXT("SaddleLegacy"));
		const bool Simple=FParse::Param(FCommandLine::Get(),TEXT("SaddleContinuity")) &&
			FParse::Param(FCommandLine::Get(),TEXT("SaddleSimple"));
		double FixedStation=-1.;
#endif
		void Prepare(AActor& Actor)
		{
			Light=Actor.FindComponentByClass<UDirectionalLightComponent>();
			const auto& Road=FireTower::Data();
			for (double S=Saddle::MinStation();S<=Saddle::MaxStation();S+=16.)
			{
				const auto A=Road.At(S);
				Corridor.Add(FVector(A.X,A.Y,A.Z));
			}
#if WITH_DEV_AUTOMATION_TESTS
			if (FParse::Param(FCommandLine::Get(),TEXT("SaddleContinuity")))
				FParse::Value(FCommandLine::Get(),TEXT("SaddlePin="),FixedStation);
#endif
		}
		bool Casts(const FBox& Box,FVector P,bool Active,const FRelief& Relief) const
		{
			const double Dist2=Box.ComputeSquaredDistanceToPoint(P);
#if WITH_DEV_AUTOMATION_TESTS
			if (FixedStation>=0.)
			{
				const auto A=FireTower::Data().At(FixedStation);
				return Box.ComputeSquaredDistanceToPoint(FVector(A.X,A.Y,A.Z))<FMath::Square(212.);
			}
			if (Simple) return Dist2<FMath::Square(Active ? 202. : 172.);
			if (Legacy) return Dist2<FMath::Square(Active ? 114. : 84.);
#endif
			if (Dist2<FMath::Square(Active ? 114. : 84.)) return true;
			if (Receivers.IsEmpty() || Dist2>FMath::Square(ReachM+300.)) return false;
			// Overlap the samples and cover adjacent banks, tree bases and
			// rails. Keep a wider corridor on retirement for turns/reversals.
			const FVector Margin=Active ? FVector(27.,27.,8.) : FVector(18.,18.,5.);
			const FBox Hillside=Box.ExpandBy(Margin);
			const FVector Ray=LastSun*ReachM;
			for (const FVector& R:Receivers)
			{
				if (FVector::DistSquared2D(R,P)>FMath::Square(Active ? 176. : 144.)) continue;
				if (!FMath::LineBoxIntersection(Hillside,R,R+Ray,Ray)) continue;
				for (const FBox& Cell:Relief.Cells)
					if (FMath::LineBoxIntersection(Cell.ExpandBy(Margin),R,R+Ray,Ray)) return true;
			}
			return false;
		}
		void Update(FVector P)
		{
#if WITH_DEV_AUTOMATION_TESTS
			if (Saddle::HoldWindow) return;
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            Crops25::Cover.Tick(P);
#endif
            if (Saddle::Layer()>=2) SaddleWoods::Advance(P);
			const int32 Owner=Saddle::Cell(P);
			const bool Moved=Owner!=Current || FVector::DistSquared2D(P,Previous)>=64.;
			const auto* Sun=Light.Get();
			const FVector Axis=Sun && Sun->Intensity>0.f ? -Sun->GetForwardVector() : FVector::ZeroVector;
			if (!Moved && (Axis-LastSun).SizeSquared()<1.e-5) return;
			LastSun=Axis;
			Receivers.Reset();
			if (Axis.Z>0.)
			{
				for (const FVector& R:Corridor)
					if (FVector::DistSquared2D(P,R)<=FMath::Square(176.)) Receivers.Add(R);
			}
#if WITH_DEV_AUTOMATION_TESTS
			if (Saddle::TraceChanges)
				UE_LOG(LogTemp,Display,TEXT("SG sun frame=%llu axis=%s receivers=%d"),GFrameCounter,*Axis.ToString(),Receivers.Num());
#endif
			for (const auto& Relief:CasterPatches)
			{
				if (auto* Patch=Relief.Mesh.Get())
				{
					const FBox Bounds=Patch->Bounds.GetBox();
					const bool Cast=Casts(FBox(Bounds.Min*.01,Bounds.Max*.01),P,Patch->CastShadow,Relief);
					if (Cast!=bool(Patch->CastShadow))
					{
#if WITH_DEV_AUTOMATION_TESTS
						if (Saddle::TraceChanges)
							UE_LOG(LogTemp,Display,TEXT("SG patch frame=%llu cast=%d dist=%.2f center=%s"),GFrameCounter,
								Cast,FMath::Sqrt(Patch->Bounds.GetBox().ComputeSquaredDistanceToPoint(P*100.))*.01,
								*(Patch->Bounds.Origin*.01).ToString());
#endif
						Patch->SetCastShadow(Cast);
						LiveRelief+=Cast ? 1 : -1;
					}
				}
			}
			if (!Moved) return;
			Previous=P;
			int32 Active=0;
			// CPU tires always have the immutable welded surface. Only nearby
			// Chaos visibility queries need to participate in the broad phase.
			for (auto& Item:Chunks)
			{
				if (auto* C=Item.Get())
				{
					const bool Live=C->GetCollisionEnabled()!=ECollisionEnabled::NoCollision;
					const double Reach=Live ? 240. : 180.;
					const bool Needed=Saddle::SurveyActive() || (Saddle::IsNetwork() && Saddle::PinnedQuery(C->Bounds.GetBox())) ||
						C->Bounds.GetBox().ComputeSquaredDistanceToPoint(P*100.)<FMath::Square(Reach*100.);
					if (Live!=Needed) C->SetCollisionEnabled(Needed ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
					Active+=Needed;
				}
			}
			if (Owner!=Current)
				UE_LOG(LogTemp,Display,TEXT("Saddle window %d -> %d, visibility chunks %d/%d"),Current,Owner,Active,Chunks.Num());
			Current=Owner;
			LiveChunks=Active;
		}
	};

#if WITH_DEV_AUTOMATION_TESTS
}
#include "SaddleTrace.inl"
namespace SaddleScene
{
#endif
#include "MillFinish.inl"
	static void Surface(FFlintScene& S,FWindow& Window,UMaterialInstanceDynamic*& Field)
	{
		const auto& M=FireTower::Data();
		auto Point=[&](uint32 I){ const auto& V=M.Vertices[I]; return FVector(V.X,V.Y,V.Z); };
		TArray<FVector> Normals;
		Normals.SetNumZeroed(int32(M.Vertices.size()));
		for (const auto& F:M.Faces)
		{
			const FVector N=FVector::CrossProduct(Point(F.B)-Point(F.A),Point(F.C)-Point(F.A)).GetSafeNormal();
			Normals[F.A]+=N; Normals[F.B]+=N; Normals[F.C]+=N;
		}
		for (auto& N:Normals) N.Normalize();
		// Interpolate the surveyed cutting treatment across the physical apron.
		// Do not place another blocking strip over the authored fill or cut.
		TArray<FString> Lines;
		FFileHelper::LoadFileToStringArray(Lines,*(Saddle::Directory()/TEXT("Banks.txt")));
		TMap<int32,int32> Banks;
		for (const FString& Line:Lines)
		{
			TArray<FString> Fields;
			if (Line.ParseIntoArrayWS(Fields)!=6) continue;
			const int32 Sign=Fields[0]==TEXT("L") ? -1 : 1;
			const int32 End=FMath::RoundToInt(FCString::Atod(*Fields[2]));
			for (int32 J=FMath::RoundToInt(FCString::Atod(*Fields[1]));J<=End;++J)
				Banks.Add(Sign*J,FCString::Atoi(*Fields[5]));
		}
		TMap<FIntVector,FPatch> Patches;
        TMap<uint32,GapClay::FMask> Clay;
        GapClay::Read(Clay,M.Vertices.size());
        ValleyLand::Read();
        ValleyVerge::FSet Courts;
        ValleyVerge::Read(Courts,M.Vertices.size());
        MillFinish::FTable Forecourts;
        if (!MillFinish::Read(Forecourts,M.Vertices.size()))
        {
            Forecourts.Reset();
            UE_LOG(LogTemp,Error,TEXT("Miltown forecourt field failed validation"));
        }
		MapCPlaces::FPaddlesParking Parking;
		constexpr int32 ParkingLayer=int32(ECountyLayer::Count);
		constexpr int32 OvalLayer=ParkingLayer+1;
		int32 OvalFaces=0;
		TArray<FSkinTriangle> Skin;
		int32 Cursor=0;
		const bool Landing=Saddle::IsPilot() && FParse::Param(FCommandLine::Get(),TEXT("PaddlesMargins"));
		if (Saddle::Layer() && (Landing || (Saddle::IsHymnal() && FParse::Param(FCommandLine::Get(),TEXT("HymnalMargins")))))
		{
			if (!LoadSkin(Skin,uint32(M.Faces.size())))
			{
				UE_LOG(LogTemp,Error,TEXT("Missing or invalid RoadSkin, retaining original materials"));
				Skin.Reset();
			}
			else
			{
				UE_LOG(LogTemp,Display,TEXT("%s margins triangles=%d"),Landing ? TEXT("Landing") : TEXT("Hymnal"),Skin.Num());
			}
		}
		Farm3E::FSurface Art;
		Art.Prepare(Landing && !Skin.IsEmpty());
		// Bind one instance to the field, including clipped ground sections.
		if (ValleyLand::Enabled() && Art.Pasture && FApp::CanEverRender() &&
			!FParse::Param(FCommandLine::Get(),TEXT("nullrhi")))
		{
			Field=UMaterialInstanceDynamic::Create(Art.Pasture,&S.Owner());
			if (Field)
			{
				UE_LOG(LogTemp,Display,TEXT("ValleyLife field initial shade=%s"),
					*GetPathNameSafe(Field->K2_GetTextureParameterValue(TEXT("RootShade"))));
				Art.Pasture=Field;
			}
		}
		if (Parking.Material && Art.StandFinish) Parking.Material=Art.StandFinish;
		const bool bRoadside=Art.Travel && Farm3E::Roadside();
		const bool bRoads01=Art.Travel && Saddle::Roads01();
		const bool bLiving011=bRoads01 && FParse::Param(FCommandLine::Get(),TEXT("LivingCounty011"));
		// A flared lane can extend beyond its nominal width. The outside of
		// a paved shoulder can also become the middle of a turning path.
		// Tag the welded sheet once, before the first triangle in each tile
		// chooses the cached vertex UVs. Only the actual verge gets the lip.
		constexpr uint8 VergeBit=1, HighwayLipBit=2, TurnBit=4;
        const bool WestTurns=FParse::Param(FCommandLine::Get(),TEXT("WestBank01"));
        const bool bRepairWB=WestTurns && FParse::Param(FCommandLine::Get(),TEXT("Hemingway01"));
        const bool ScaleHouse=bRepairWB && FParse::Param(FCommandLine::Get(),TEXT("ScaleHouse01"));
        constexpr uint8 JoinedBit=8,WestSealBit=16,LawnBit=32;
		TArray<uint8> Pavement;
		if (bLiving011 && Saddle::IsNetwork())
		{
			Pavement.SetNumZeroed(int32(M.Vertices.size()));
			for (int32 I=0;I<int32(M.Faces.size());++I)
			{
				const auto& Info=Saddle::FaceInfo(I);
				const auto& F=M.Faces[I];
				// The sealed turn and the through road share vertices. A lane UV
                // interpolated into an unowned apron used to put triangular
                // patches of shoulder on the road beside the stop line.
                if (bRepairWB && Info.Material==1 &&
                    ((I>=8605477 && I<=10248552) || Info.Junction==278))
                {
                    // A shared vertex inherits one result regardless of face order.
                    // Pads have no valid lane width. Passing (0,0) exposes the dust mask.
                    const uint8 Bit=((Info.Role==6 || Info.Role==5) ? JoinedBit : WestSealBit) |
                        (Info.Role==6 ? LawnBit : 0);
                    Pavement[F.A]|=Bit; Pavement[F.B]|=Bit; Pavement[F.C]|=Bit;
                }
                if (WestTurns && Info.Material==1 && Info.Junction>=400 && Info.Role==5)
                {
                    Pavement[F.A]|=TurnBit;
                    Pavement[F.B]|=TurnBit;
                    Pavement[F.C]|=TurnBit;
                }
                if (Info.Material!=1 && Info.Material!=4 && Info.Material!=5)
				{
					Pavement[F.A]|=VergeBit;
					Pavement[F.B]|=VergeBit;
					Pavement[F.C]|=VergeBit;
				}
				else if (Info.Role==2 && Info.Road)
				{
					const auto* OwnerRoad=Saddle::ByRoad(Info.Road);
					if (OwnerRoad && OwnerRoad->bFourLane)
						for (uint32 Id:{F.A,F.B,F.C})
							if (FMath::Abs(M.Deck[Id].Offset)>7.85) Pavement[Id]|=HighwayLipBit;
				}
			}
		}
		constexpr double Side=160.;
		int32 WeldedSlivers=0;
        // Private additions use the same material batches as county roads.
        // Only the local school regrade replaces whole parent faces.
        const bool Town02=FParse::Param(FCommandLine::Get(),TEXT("Town02"));
        constexpr int32 WalkLayer=OvalLayer+1;
        auto* WalkMaterial=Town02 ? LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/HemingwayTown02/Art/M_TownWalk.M_TownWalk")) : nullptr;
        // Sparse UV frame table. Angles and origins are shared by every triangle in a run.
        TArray<uint8> WalkData;
        const bool Town03=Town02 && FParse::Param(FCommandLine::Get(),TEXT("Town03"));
        const bool HasWalk=WalkMaterial && FFileHelper::LoadFileToArray(WalkData,*(Saddle::Directory()/(FParse::Param(FCommandLine::Get(),TEXT("Town03")) ? TEXT("Town03/UV.bin") : TEXT("Town02/UV.bin")))) &&
            WalkData.Num()==Saddle::AccessFaces().Num()*16;
        if (Town02 && !HasWalk) UE_LOG(LogTemp,Error,TEXT("Town02 walk material or UV frames missing"));
        TBitArray<> Regraded;
        if (!Saddle::AccessFaces().IsEmpty())
        {
            Regraded.Init(false,int32(M.Faces.size()));
            for (const auto& Face:Saddle::AccessFaces())
            {
                const bool Graded=(Face.Code&8)!=0;
                if (Graded) Regraded[Face.Parent]=true;
                const int32 Code=Town03 && Face.Code==12 ? 1 : Face.Code&7;
                const auto Finish=Code==5 ? ECountyLayer::Concrete : Code==1 ? ECountyLayer::Asphalt :
                    Code==2 ? ECountyLayer::Gravel : ECountyLayer::Ground;
                FVector2D U(1.,0.),Anchor(0.,0.);
                // A bar shares its underlying asphalt triangle and grip. Its
                // nonzero UV axis selects the sidewalk finish without a second sheet.
                bool Walk=HasWalk && Code==5;
                if (Walk || (HasWalk && Town03 && Code==1))
                {
                    float W[4];
                    FMemory::Memcpy(W,WalkData.GetData()+16*(&Face-Saddle::AccessFaces().GetData()),16);
                    U=FVector2D(W[0],W[1]);
                    Anchor=FVector2D(W[2],W[3]);
                    Walk=Walk || U.SizeSquared()>.0001;
                }
                const FVector Mid=(Face.V[0]+Face.V[1]+Face.V[2])/3.;
                const FIntVector Key(FMath::FloorToInt(Mid.X/Side),FMath::FloorToInt(Mid.Y/Side),
                    2*(Walk ? WalkLayer : int32(Finish))+(Code!=0 ? 1:0));
                auto& Section=Patches.FindOrAdd(Key).Section;
                const FVector Origin(Key.X*Side,Key.Y*Side,0.);
                const FVector N=FVector::CrossProduct(Face.V[1]-Face.V[0],Face.V[2]-Face.V[0]).GetSafeNormal(1.e-20);
                if (N.Z<.5) continue;
                const FVector2D Phase(3.4*FMath::RoundToDouble((Origin.X+Side*.5)/3.4),3.4*FMath::RoundToDouble((Origin.Y+Side*.5)/3.4));
                for (int32 J:{0,2,1})
                {
                    Section.ProcIndexBuffer.Add(Section.ProcVertexBuffer.Num());
                    auto& V=Section.ProcVertexBuffer.AddDefaulted_GetRef();
                    const FVector& Q=Face.V[J];
                    V.Position=(Q-Origin)*100.;
                    if (!Graded) V.Position.Z+=.68;
                    Section.SectionLocalBox+=V.Position;
                    V.Normal=N;
                    V.Tangent=FProcMeshTangent(FVector::VectorPlaneProject(FVector::ForwardVector,N).GetSafeNormal(),false);
                    V.UV0=FVector2D(Q.X,Q.Y)-Phase;
                    if (Walk)
                    {
                        const FVector2D Delta=FVector2D(Q)-Anchor;
                        V.UV0=FVector2D(Delta|U,(U.GetSafeNormal()^Delta)/6.);
                        V.Tangent=FProcMeshTangent(FVector::VectorPlaneProject(FVector(U.X,U.Y,0.),N).GetSafeNormal(),false);
                    }
                    V.UV1=Code==2 ? FVector2D(1.1,-1.) : Code==0 ? FVector2D(.09,.025) : FVector2D::ZeroVector;
                    V.UV2=Code==2 ? FVector2D(-4.,0.) : Code==1 ? FVector2D(4.,0.) : FVector2D::ZeroVector;
                    // The Parr pump spur is sealed, the tank spur loose stone.
                    // Use the same wear front on both sides of the surveyed seam.
                    if (Town02 && (Code==1 || Code==2) && Q.X<-10518. && Q.X>-10535. &&
                        Q.Y>4693. && Q.Y<4706.)
                    {
                        const double X=Q.X+10523.,Y=Q.Y-4699.;
                        const double Along=-.9942*X-.1076*Y;
                        const double Cross=.1076*X-.9942*Y;
                        const double T=(1.-FMath::SmoothStep(2.1,4.2,FMath::Abs(Cross)))*
                            FMath::SmoothStep(-2.,.8,Along)*(1.-FMath::SmoothStep(7.,10.,Along));
                        const double Track=1.-FMath::SmoothStep(.14,.68,FMath::Abs(FMath::Abs(Cross)-.78));
                        const double Seal=.53*(3.4+.56*Track-.55*Cross+.13*FMath::Sin(Cross*6.)-Along);
                        V.UV1=FMath::Lerp(V.UV1,FVector2D(Cross,2.6),T);
                        V.UV2=FMath::Lerp(V.UV2,FVector2D(Seal,0.),T);
                    }
                    V.Color=(Code==5 ? FLinearColor(.37f,.342f,.295f) : Code==0 ? FLinearColor(.088f,.151f,.041f)
                        : Code==2 ? FLinearColor(.27f,.22f,.155f) : FLinearColor(.092f,.086f,.083f)).ToFColor(true);
                }
            }
        }
		for (int32 I=0;I<int32(M.Faces.size());++I)
		{
			const auto& F=M.Faces[I];
            if (Regraded.Num() && Regraded[I])
            {
                while (Skin.IsValidIndex(Cursor) && Skin[Cursor].Face==uint32(I)) ++Cursor;
                continue;
            }
            const uint8 Role=M.Tags[I].Role;
			const bool Lane=Role==FireTowerData::Lane, Shoulder=Role==FireTowerData::Shoulder;
			const bool Apron=Role==FireTowerData::Apron, Rock=Role==FireTowerData::Bank;
			const bool Network=Saddle::IsNetwork();
			const bool Pad=Network && Role==FireTowerData::Cap;
			const bool Carry=Role==FireTowerData::TimberCarry;
			const bool Corridor=Lane || Shoulder || Apron || Pad || Carry;
			const uint32 MaterialId=Network ? Saddle::FaceInfo(I).Material : 0;
			const bool Sealed=Network && (MaterialId==1 || MaterialId==4);
			const bool Curb=Network && MaterialId==5;
			const auto* Road011=bLiving011 && Sealed ? Saddle::ByRoad(Saddle::FaceInfo(I).Road) : nullptr;
			const bool FourLane=Road011 && Road011->bFourLane && (Lane || Shoulder);
			// These constrained ribbons already carry cross-section samples at
			// each lane and divider. Only the old strip mesh needs subdivision.
			const bool Sampled155=FourLane && (Road011->SourceId==3 ||
				(Road011->SourceId==75 && Road011->Length>2800.));
			if (!Saddle::Layer() && Corridor) continue;
			const auto Finish=Carry ? ECountyLayer::Wood : Sealed ? ECountyLayer::Asphalt : Curb ? ECountyLayer::Concrete :
				Lane || Shoulder || Pad ? ECountyLayer::Gravel : Rock ? ECountyLayer::Rock : ECountyLayer::Ground;
			const FVector P=Point(F.A);
			const bool Stand=Curb && Parking.Contains(P,Point(F.B),Point(F.C));
			// LaneAggregate takes wear from its UVs, not vertex pigments. Only H1
			// carries complete three-corner clay data on a class 3 private pad.
			const bool Oval=Pad && MaterialId==3 && ValleyLand::Enabled() &&
				Clay.Contains(F.A) && Clay.Contains(F.B) && Clay.Contains(F.C);
			OvalFaces+=int32(Oval);
            // The general travel material replaces gravel below and ignores
            // vertex pigments. Keep the pigment-capable batch for clay.
            const bool Cattle=Network && Saddle::FaceInfo(I).Road==109 &&
                ((Lane && MaterialId==3) || (Shoulder && MaterialId==2 && M.Stations[F.A]<88207.));
            const bool DryDeck=Carry && FMath::Abs(P.X+3575.6)<4. && FMath::Abs(P.Y-1293.5)<5.;
			if (Art.Travel)
			{
				const auto& Info=Saddle::FaceInfo(I);
				if (Info.Role==1) ++Art.Counts.FindOrAdd(Info.Road);
				if (Info.Role==5) ++Art.Nodes;
				if (!Info.Road && !Info.Junction && Info.Material==2) ++Art.Drives;
				if (Art.Pasture && Finish==ECountyLayer::Ground) ++Art.Fields;
			}
			const FIntVector Key(FMath::FloorToInt(P.X/Side),FMath::FloorToInt(P.Y/Side),
				2*(Stand ? ParkingLayer : (Oval || Cattle || DryDeck) ? OvalLayer : int32(Finish))+int32(Corridor));
			if (bLiving011 && Shoulder && !Sealed && !(Skin.IsValidIndex(Cursor) && Skin[Cursor].Face==uint32(I)))
			{
				// A clipped arc can graze a verge vertex by a few microns.
				// Submit only distinct vertices at the exact local precision
				// used by the GPU and Chaos. No epsilon or area cutoff.
				const FVector Origin(Key.X*Side,Key.Y*Side,0.);
				const FVector3f A((P-Origin)*100.);
				const FVector3f B((Point(F.B)-Origin)*100.);
				const FVector3f C((Point(F.C)-Origin)*100.);
				if (A==B || B==C || C==A)
				{
					++WeldedSlivers;
					continue;
				}
			}
			auto& Patch=Patches.FindOrAdd(Key);
			// Cook the actual channel sheet in its ordinary terrain patch.
			// A separate coplanar collision mesh can drift from the bank.
			if (M.Tags[I].Reserved&FireTowerData::ChannelBed) Patch.Channel=true;
			auto& Section=Patch.Section;
			auto Add=[&](uint32 Id)
			{
				if (auto* V=Patch.Indices.Find(Id)) { Section.ProcIndexBuffer.Add(*V); return; }
				const uint32 Index=Section.ProcVertexBuffer.Num();
				Patch.Indices.Add(Id,Index);
				Section.ProcIndexBuffer.Add(Index);
				auto& V=Section.ProcVertexBuffer.AddDefaulted_GetRef();
				const FVector A=Point(Id);
				V.Position=(A-FVector(Key.X*Side,Key.Y*Side,0))*100.;
				Section.SectionLocalBox+=V.Position;
				V.Normal=Normals[Id];
				V.Tangent=FProcMeshTangent(FVector::VectorPlaneProject(FVector::ForwardVector,V.Normal).GetSafeNormal(),false);
				const double Variation=.5+.26*FMath::Sin(A.X*.73+A.Y*.19)+.24*FMath::Cos(A.Y*.59-A.X*.39);
				const double Slope=FMath::Clamp((1.-V.Normal.Z)*3.8,0.,1.);
				FLinearColor Color=FLinearColor(.113f,.097f,.055f)*float(.67+.51*Variation);
				// Half-precision UVs cannot resolve metre intervals at county coordinates.
				// Split only at integral texture periods to preserve the phase across chunks.
				auto Local=[](double U,double Origin,double Period)
				{
					return U-Period*FMath::RoundToDouble(Origin/Period);
				};
				const double X=(Key.X+.5)*Side,Y=(Key.Y+.5)*Side;
				V.UV0=FVector2D(Local(A.X,X,3.4),Local(A.Y,Y,3.4));
				V.UV1=FVector2D(.79+.18*Variation,Slope);
				if (Sealed)
				{
					const auto* Road=Saddle::ByRoad(Saddle::FaceInfo(I).Road);
					V.UV1=Road ? FVector2D(M.Deck[Id].Offset,Road->HalfWidth) : FVector2D::ZeroVector;
					Color=FLinearColor(.092f,.086f,.083f);
				}
				else if (Curb)
				{
					V.UV1=FVector2D::ZeroVector;
					Color=FLinearColor(.32f,.31f,.285f);
					if (Stand) Parking.Coordinates(V,A);
				}
				else if (Lane || Shoulder || Pad)
				{
					const double D=FMath::Abs(M.Deck[Id].Offset);
					const double Edge=FMath::SmoothStep(1.78,2.50,D);
					const double Ridge=.5+.5*FMath::Cos(A.X*.091+A.Y*.16);
					Color=FMath::Lerp(FLinearColor(.255f,.193f,.137f),FLinearColor(.146f,.078f,.042f),float(Edge))
						*float(.87+.18*Variation+.10*Ridge);
					// Boathouse pad and private gravel share a wear field at
					// their joins. Keep gravel UVs, face ownership and grip.
					if (Saddle::IsPilot() && Saddle::HasLivingCover() && MaterialId==2 &&
						(Saddle::FaceInfo(I).Road==0 || Saddle::FaceInfo(I).Road==202))
					{
						FVector2D Soil=FVector2D::ZeroVector;
						Saddle::ApplyLivingCover(Id,Color,Soil);
					}
					V.UV1=FVector2D::ZeroVector;
				}
				if (Network && (Apron || Role==FireTowerData::Ground))
				{
					// Expose the pasture and stubble inputs of the existing field
					// shader on flats. Keep leaf litter on the steeper banks.
					const double Hay=.5+.27*FMath::Sin(A.X*.045+A.Y*.009)+.23*FMath::Cos(A.Y*.059);
					const double Bank=FMath::SmoothStep(.028,.24,Slope);
					Color=FMath::Lerp(FLinearColor(.126f,.202f,.067f),FLinearColor(.224f,.24f,.096f),float(Hay))
						*float(.78+.39*Variation);
					Color=FMath::Lerp(Color,FLinearColor(.125f,.098f,.057f),float(Bank));
					V.UV1=FVector2D(.066+.2*Variation+.58*Bank,Slope);
					const uint8 Use=Saddle::Cover(Id);
					static const FLinearColor Palette[]={
						FLinearColor::Black,{.104f,.202f,.052f},{.069f,.112f,.038f},{.155f,.19f,.056f},
						{.106f,.172f,.035f},{.285f,.267f,.084f},{.232f,.161f,.098f},{.266f,.202f,.116f}};
					const bool CropTint=ValleyLand::Enabled() && Use>=3 && Use<=5;
                    if (!CropTint && Use && Use<UE_ARRAY_COUNT(Palette))
					{
						Color=Palette[Use]*float(.72+.38*Variation+.15*Hay);
						V.UV1.X=Use>=6 ? .85:.042;
					}
					if (!CropTint) Saddle::ApplyLivingCover(Id,Color,V.UV1);
                    if (WestTurns && A.X<-10036. && A.X>-10084. && FMath::Abs(A.Y-3690.)<24.)
                    {
                        const double D=FVector::Dist2D(A,FVector(-10060.,3690.,0.));
                        const float Cut=float(1.-(FParse::Param(FCommandLine::Get(),TEXT("Circle02")) ? FMath::SmoothStep(21.8,23.,D) : FMath::SmoothStep(17.,21.,D)));
                        const float Roll=.88f+.18f*float(Variation)+.034f*float(FMath::Sin(1.80*D));
                        Color=FMath::Lerp(Color,FLinearColor(.078f,.161f,.034f)*Roll,Cut);
                        V.UV1.X=FMath::Lerp(V.UV1.X,.042,double(Cut));
                    }
				}
				else if (Apron)
				{
					const double D=M.Deck[Id].Offset;
					const int32 Type=Banks.FindRef((D<0. ? -1 : 1)*int32(FMath::RoundToInt(M.Stations[Id])));
					const double Blend=FMath::SmoothStep(2.5,4.8,FMath::Abs(D));
					const double Stone=(Type==3 ? .90 : Type==1 ? .48 : .06)*Blend;
					V.UV1=FVector2D(.22+.47*Blend+.21*Variation,FMath::Max(Slope,Stone));
					Color=FMath::Lerp(FLinearColor(.18f,.084f,.039f),FLinearColor(.19f,.168f,.12f),float(Stone))
						*float(.75+.38*Variation);
				}
				if (Rock)
				{
					const double Band=FMath::Sin(A.Z*3.4+A.X*.089);
					Color=FLinearColor(.193f,.158f,.121f)*float(.65+.49*Variation+.11*Band);
					V.UV0=FVector2D(Local(A.X*.63+A.Y*.77,X*.63+Y*.77,4.2),Local(-A.Z,-P.Z,4.2));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
                    GapWoods::Cut(A,V,Color);
#endif
				}
				if (Network && !MaterialId && Saddle::LivingCounty()) LivingCountyArt::Tint(A,Color,Variation);
                if (Network && !MaterialId) ValleyLand::Tint(A,Color,Variation);
                V.Color=Color.ToFColor(true);
                if (Art.Travel) Art.Dress(V,A,Saddle::FaceInfo(I),Id,Sealed);
                if (!Courts.IsEmpty() && !Curb && (!Sealed || !FourLane))
                    if (const auto* Blend=Courts.Find(Id))
                        ValleyVerge::Apply(V,*Blend,MaterialId==2 || MaterialId==3,Sealed);
                if (Pad && !Clay.IsEmpty())
                    if (const auto* Wear=Clay.Find(Id)) GapClay::Apply(*Wear,V,Variation);
				// Paired wheel polish on packed clay. Keep the shared contact mesh,
                // its graded breaks and the existing Half Moon material.
                if (Cattle)
                {
                    const double D=FMath::Abs(M.Deck[Id].Offset);
                    const float Dull=float(FMath::SmoothStep(1.2,2.06,D));
                    GapClay::Apply({.15f*float(Variation),0.f,0.f,Dull,0.f},V,Variation);
                    if (D>1.6)
                    {
                        const float Edge=float(FMath::SmoothStep(1.6,2.18,D));
                        V.Color=FMath::Lerp(FLinearColor::FromSRGBColor(V.Color),FLinearColor(.155f,.12f,.053f),Edge).ToFColor(true);
                    }
                }
                if (DryDeck)
                {
                    // Ribbed weathered boards on the contact sheet. The transverse
                    // joints follow the grade. No second wheel or crash surface.
                    V.UV0=FVector2D((A.X+3576.)*.33,(A.Y-1293.)*3.7);
                    V.Color=(FLinearColor(.185f,.127f,.08f)*float(.89+.27*Variation)).ToFColor(true);
                    V.UV1=FVector2D::ZeroVector;
                }
                // Retain the turf blend but do not project a lane edge across paved parking.
				if (bRoads01 && MaterialId==1 && (Pad || Shoulder)) V.UV1=FVector2D::ZeroVector;
				// Apply after the parking reset, irrespective of which triangle
				// first added this vertex. Preserve wheel wear on the public lane.
				if (bLiving011 && MaterialId==1 && !FourLane && (Lane || Shoulder || Pad))
				{
					if (const auto* Opening=Art.PavedOpening.Find(Id)) V.UV1=*Opening;
				}
				const uint8 Boundary=Sealed && !Pavement.IsEmpty() ? Pavement[Id] : 0;
				if (FourLane || (Boundary&HighwayLipBit))
				{
					// M_LaneAggregate expects one wear pair about .52*width.
					// Fold the coordinate at each divider. Keep the joint shared
					// with the paved margin sealed until the verge itself.
					// Bring the narrow weathered lip up to the grass. A small
					// irregularity in the mask leaves the support edge fixed.
					const double Edge=6.96+.10*FMath::Sin(.82*A.X+.54*A.Y)+.04*FMath::Cos(1.35*A.Y-.91*A.X);
					const double Across=FMath::Abs(M.Deck[Id].Offset);
					const double Track=Sampled155 ? 1.761+2.*FMath::Abs(FMath::Min(Across,7.1)-1.775-3.55*double(Across>3.55)) : 5.311;
					V.UV1=FVector2D(Across>7.85 && (Boundary&VergeBit) ? Edge : Track,6.8);
					V.UV2=FVector2D(4.,0.);
				}
				else if (Road011 && Road011->bSharedExit && Lane)
				{
					const double Along=M.Stations[Id]-Road011->Begin;
					// Ease both sides of the flare to the unmarked intersection
					// instead of interpolating the narrow-lane lip across its mouth.
					const double Approach=FMath::SmoothStep(7.,10.,Along);
					const double Width=2.+1.1*(1.-FMath::SmoothStep(10.,34.,Along));
					V.UV1=FVector2D(M.Deck[Id].Offset*Approach,Width);
				}
				else if (Road011 && Lane && MaterialId==1 && V.UV1.Y>.66)
				{
					// M_LaneCourt forms the seal from abs(U)-V plus chip noise.
					// Preserve the normal lane wear and the actual boundary, but
					// keep wide interior samples clear of the 38 cm dust mask.
					const double Limit=V.UV1.Y+((Boundary&VergeBit) ? .16 : -.66);
					V.UV1.X=FMath::Clamp(V.UV1.X,-Limit,Limit);
				}
                if ((Boundary&TurnBit) && !FourLane)
                {
                    // Use one continuous sealed mask through the whole radius.
                    // The separate gravel and curb sheets define the true edges.
                    V.UV1=FVector2D((Boundary&VergeBit) ? 7.65 : 6.9,8.);
                    V.UV2=FVector2D(4.,0.);
                }
                if (bRepairWB && MaterialId==1 && !FourLane && (Boundary&(JoinedBit|WestSealBit)))
                {
                    // Same mask across both owners of a flare. Keep the travel
                    // wear on ordinary lanes, including intentionally paved shoulders.
                    if ((Boundary&JoinedBit) || V.UV1.Y<.8)
                    {
                        V.UV1=FVector2D(6.9,8.);
                        V.UV2=FVector2D(4.,0.);
                    }
                    else
                    {
                        const double Interior=V.UV1.Y-.72;
                        V.UV1.X=FMath::Clamp(V.UV1.X,-Interior,Interior);
                    }
                }
                if (!FourLane && !Forecourts.IsEmpty())
                    if (const auto* Sample=Forecourts.Find(Id))
                        MillFinish::Apply(V,*Sample,MaterialId);

                // Apply after the legacy verge passes. Only the turf side of
                // a shared sealed yard edge inherits the adjacent lawn finish.
                if (Town02 && !MaterialId && Finish==ECountyLayer::Ground && (Boundary&LawnBit))
                {
                    V.UV1=FVector2D(.055,.025);
                    V.UV2=FVector2D::ZeroVector;
                    V.UV3=FVector2D::ZeroVector;
                    V.Color=(FLinearColor(.088f,.151f,.041f)*float(.88+.23*Variation)).ToFColor(true);
                }

                // N152, Second Shift Lane. Both material batches use the same
                // signed distance to the worn seal. Keep the surveyed grade and
                // tyre support, including the 13 m apron and the stop bar.
                if (ScaleHouse && (MaterialId==1 || MaterialId==2) &&
                    A.X>-10032. && A.X<-10018. && A.Y>5356. && A.Y<5377.)
                {
                    const FVector2D Delta(A.X+10028.,A.Y-5352.);
                    const double S=Delta.X*.22590+Delta.Y*.97415;
                    const double Across=Delta.X*.97415-Delta.Y*.22590;
                    const double SideM=FMath::Abs(Across);
                    const double Blend=FMath::SmoothStep(5.2,8.2,S)*(1.-FMath::SmoothStep(17.,23.,S));
                    if (Blend>0. && SideM<3.85)
                    {
                        // Loose stone collects along the sides and between
                        // tyre paths. The aggregate shader supplies chip-scale breakup.
                        const double Feet=FMath::Abs(FMath::Abs(SideM-1.52)-.80);
                        const double Tracks=1.-FMath::SmoothStep(.12,.69,Feet);
                        const double End=12.74+.52*Tracks-.14*Across
                            -1.28*FMath::SmoothStep(1.52,3.04,SideM)
                            +.17*FMath::Sin(3.34*Across+.63*S);
                        const double Edge=2.98-SideM-.39*FMath::SmoothStep(7.7,12.7,S)
                            +.075*FMath::Sin(S*2.1+Across);
                        const double Seal=FMath::Min(.185*(End-S),.47*Edge);
                        // Blend the outside edge using the same distance on the
                        // narrow loose shoulders. Avoid inheriting a signed
                        // road offset from the neighbouring route at the tee.
                        V.UV1=FMath::Lerp(V.UV1,FVector2D(-Across,3.0),Blend);
                        V.UV2=FMath::Lerp(V.UV2,FVector2D(Seal,0.),Blend);
                    }
                }
			};
			Add(F.A); Add(F.C); Add(F.B);
            if (Cattle && Lane && !(Skin.IsValidIndex(Cursor) && Skin[Cursor].Face==uint32(I)))
            {
                // Four interpolated bands per wheel track. The cut points are
                // on the existing triangle plane, preserving collision height.
                auto& Index=Section.ProcIndexBuffer;
                auto& Buffer=Section.ProcVertexBuffer;
                struct FBandVertex { uint32 Index; double Offset; };
                using FBand=TArray<FBandVertex,TInlineAllocator<12>>;
                FBand Ring;
                for (uint32 Id:{F.A,F.C,F.B})
                {
                    const auto Pt=Point(Id);
                    Ring.Add({Patch.Indices.FindChecked(Id),M.Deck[Id].Offset+.045*FMath::Sin(.14*Pt.X+.073*Pt.Y)});
                }
                const auto WriteBand=[&Index](const FBand& Band)
                {
                    for (int32 J=2;J<Band.Num();++J)
                        Index.Append({Band[0].Index,Band[J-1].Index,Band[J].Index});
                };
                Index.SetNum(Index.Num()-3,EAllowShrinking::No);
                for (double D:{-1.02,-.79,-.64,-.44,.44,.64,.79,1.02})
                {
                    FBand Low,High;
                    for (int32 J=0;J<Ring.Num();++J)
                    {
                        const auto U=Ring[J],W=Ring[(J+1)%Ring.Num()];
                        if (U.Offset<=D) Low.Add(U);
                        if (U.Offset>=D) High.Add(U);
                        if ((U.Offset-D)*(W.Offset-D)>=0.) continue;
                        const double T=(D-U.Offset)/(W.Offset-U.Offset);
                        const auto& A=Buffer[U.Index];
                        const auto& B=Buffer[W.Index];
                        FProcMeshVertex V=A;
                        V.Position=FMath::Lerp(A.Position,B.Position,T);
                        V.Normal=FMath::Lerp(A.Normal,B.Normal,T).GetSafeNormal();
                        V.UV0=FMath::Lerp(A.UV0,B.UV0,T);
                        const float Noise=.5f+.36f*float(FMath::Sin(V.Position.Y*.017+V.Position.X*.004));
                        const float Worn=FMath::Abs(FMath::Abs(D)-.71)<.12 ? 1.f : 0.f;
                        GapClay::Apply({.13f*Noise,Worn*.64f,Worn*(.38f+.23f*Noise),0.f,0.f},V,Noise);
                        const FBandVertex Cut{uint32(Buffer.Add(V)),D};
                        Low.Add(Cut); High.Add(Cut);
                    }
                    WriteBand(Low);
                    Ring=MoveTemp(High);
                    if (Ring.IsEmpty()) break;
                }
                WriteBand(Ring);
            }
			if (Skin.IsValidIndex(Cursor) && Skin[Cursor].Face==uint32(I))
			{
				Patch.Replaced.Add(Section.ProcIndexBuffer.Num()-3);
				do
				{
					SplitFace(Patch,Skin[Cursor++],FVector(Key.X*Side,Key.Y*Side,0.),Finish==ECountyLayer::Ground,Landing,bRoadside);
				} while (Skin.IsValidIndex(Cursor) && Skin[Cursor].Face==uint32(I));
			}
			if ((!Network && Lane && Saddle::Layer()>=4) || (FourLane && !Sampled155 && Lane && Saddle::FaceInfo(I).Role==1))
			{
				// The source half-lane is one triangle across. Add colour samples
				// *on* its plane, without moving a road vertex or fitting a spline.
				// Each triangle has two vertices at the edge or two at the crown.
				const uint32 Ids[]={F.A,F.C,F.B};
				auto Outside=[&](int32 K){ return FMath::Abs(M.Deck[Ids[K]].Offset)>1.; };
				const int32 Tip=Outside(0)==Outside(1) ? 2 : Outside(1)==Outside(2) ? 0 : 1;
				const uint32 Single=Ids[Tip],Left=Ids[(Tip+1)%3],Right=Ids[(Tip+2)%3];
				auto& Index=Section.ProcIndexBuffer;
				Index.SetNum(Index.Num()-3,EAllowShrinking::No);
				auto Sample=[&](uint32 Other,int32 Step)->uint32
				{
					if (Step==4) return Patch.Indices.FindChecked(Other);
					const uint32 Center=Outside(Tip) ? Other : Single;
					const uint32 Edge=Outside(Tip) ? Single : Other;
					const int32 Band=Outside(Tip) ? 4-Step : Step;
					const uint64 Code=(uint64(Center)<<32)|(uint64(Edge)<<2)|Band;
					if (const auto* Found=Patch.Wear.Find(Code)) return *Found;
					const double T=Band*.25;
					auto& Buffer=Section.ProcVertexBuffer;
					const uint32 Mid=Buffer.AddDefaulted();
					auto& V=Buffer[Mid];
					const auto& A=Buffer[Patch.Indices.FindChecked(Center)];
					const auto& B=Buffer[Patch.Indices.FindChecked(Edge)];
					V.Position=FMath::Lerp(A.Position,B.Position,T);
					V.Normal=FMath::Lerp(A.Normal,B.Normal,T).GetSafeNormal();
					V.Tangent=A.Tangent;
					V.UV0=FMath::Lerp(A.UV0,B.UV0,T);
					const double S0=FMath::Lerp(M.Stations[Center],M.Stations[Edge],T);
					const double Seed=S0+M.Deck[Edge].Offset;
					const double Worn=.5+.22*FMath::Sin(Seed*.56)+.28*FMath::Sin(Seed*.204);
					const double Tint=Band==2 ? .76+.19*Worn : Band==3 ? .98+.09*Worn : .97-.15*Worn;
					V.Color=(FMath::Lerp(FLinearColor::FromSRGBColor(A.Color),FLinearColor::FromSRGBColor(B.Color),float(T))*float(Tint)).ToFColor(true);
					if (FourLane)
					{
						V.UV1=FVector2D(1.761+3.55*FMath::Abs(2.*T-1.),6.8);
						V.UV2=FVector2D(4.,0.);
						V.UV3=FMath::Lerp(A.UV3,B.UV3,T);
						V.Color=A.Color;
					}
					Patch.Wear.Add(Code,Mid);
					return Mid;
				};
				uint32 A=Patch.Indices.FindChecked(Single),B=A;
				for (int32 Step=1;Step<=4;++Step)
				{
					const uint32 C=Sample(Left,Step),D=Sample(Right,Step);
					Index.Append({A,C,D});
					if (Step>1) Index.Append({A,D,B});
					A=C; B=D;
				}
			}
		}
		Parking.Report();
		if (WeldedSlivers)
			UE_LOG(LogTemp,Display,TEXT("Living011 zero-span shoulder triangles at cook precision=%d"),WeldedSlivers);
		Art.Report();
		auto* Terminal=bRoadside ? Art.Travel : Landing && !Skin.IsEmpty() && County::Showcase() ?
			LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/County/M_LandingSeal.M_LandingSeal")) : nullptr;
		if (Landing)
		{
			UE_LOG(LogTemp,Display,TEXT("Landing rendered cuts=%d terminal=%s"),Cursor,*GetNameSafe(Terminal));
		}
		auto* Gravel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/County/M_Gravel.M_Gravel"));
		auto* RedClay=Gravel;
		if (OvalFaces)
		{
			UE_LOG(LogTemp,Display,TEXT("ValleyLife H1 faces=%d finish=%s"),OvalFaces,*GetPathNameSafe(RedClay));
			if (!RedClay) UE_LOG(LogTemp,Error,TEXT("ValleyLife missing clay finish"));
		}
		if (Art.Travel) Gravel=Art.Travel;
		// The extended skyline otherwise submits thousands of small dynamic
		// terrain meshes. Batch plain hinterland AFTER the 160 m UV phase,
		// normals and material splits are final. Leave the travel corridor,
		// its neighbours and every collision or channel patch untouched.
		TMap<FIntVector,FPatch> Hills;
		if (Saddle::Expansion02() && FParse::Param(FCommandLine::Get(),TEXT("Expansion03")))
		{
			TSet<FIntPoint> NearRoad;
			for (const auto& Pair:Patches)
			{
				if (!(Pair.Key.Z&1) && !Pair.Value.Channel) continue;
				for (int32 Y=-1;Y<=1;++Y)
					for (int32 X=-1;X<=1;++X)
						NearRoad.Add(FIntPoint(Pair.Key.X+X,Pair.Key.Y+Y));
			}
			int32 Merged=0;
			int64 Triangles=0;
			for (auto It=Patches.CreateIterator();It;++It)
			{
				const auto K=It.Key();
				auto& Patch=It.Value();
				if (K.Z!=2*int32(ECountyLayer::Ground) || Patch.Channel || !Patch.Cuts.IsEmpty() ||
					!Patch.Replaced.IsEmpty() || NearRoad.Contains(FIntPoint(K.X,K.Y))) continue;
				const FIntVector Group(4*FMath::FloorToInt(K.X/4.)+2,4*FMath::FloorToInt(K.Y/4.)+2,K.Z);
				auto& Dst=Hills.FindOrAdd(Group).Section;
				const FVector Delta=FVector(K.X-Group.X,K.Y-Group.Y,0.)*(100.*Side);
				const uint32 First=Dst.ProcVertexBuffer.Num();
				for (auto& V:Patch.Section.ProcVertexBuffer)
				{
					V.Position+=Delta;
					Dst.SectionLocalBox+=V.Position;
				}
				Dst.ProcVertexBuffer.Append(MoveTemp(Patch.Section.ProcVertexBuffer));
				for (uint32 Id:Patch.Section.ProcIndexBuffer) Dst.ProcIndexBuffer.Add(First+Id);
				Triangles+=Patch.Section.ProcIndexBuffer.Num()/3;
				++Merged;
				It.RemoveCurrent();
			}
			UE_LOG(LogTemp,Display,TEXT("Expansion03 relief patches=%d groups=%d triangles=%lld"),Merged,Hills.Num(),Triangles);
		}
		auto Submit=[&](auto& Pair)
		{
			auto& Section=Pair.Value.Section;
			const auto& Key=Pair.Key;
			auto* C=S.Impl.Part<UProceduralMeshComponent>();
			C->SetRelativeLocation(FVector(Key.X*Side,Key.Y*Side,0.)*100.);
			auto* Finish=Key.Z/2==WalkLayer ? WalkMaterial : Key.Z/2==OvalLayer ? RedClay : Key.Z/2==ParkingLayer ? Parking.Material :
				Key.Z/2==int32(ECountyLayer::Gravel) ? Gravel : S.Impl.Layers[Key.Z/2];
			if (Art.Travel && Key.Z/2==int32(ECountyLayer::Asphalt)) Finish=Art.Travel;
			if (Art.Pasture && Key.Z/2==int32(ECountyLayer::Ground)) Finish=Art.Pasture;
			C->SetMaterial(0,Finish ? Finish : S.Impl.Surface);
			// Lane, flush shoulders and the feathered transition share the
			// ground plane. Keep them as receivers. Cuts and banks cast.
			const bool Cast=Saddle::Layer()>=3 && (!(Key.Z&1) || Saddle::OmitCaster(TEXT("Window"))) &&
				!Saddle::OmitCaster((Key.Z&1) ? TEXT("Road") : TEXT("Terrain"));
			const bool LocalCaster=Cast && !Saddle::OmitCaster(TEXT("Window"));
			C->SetCastShadow(Cast && !LocalCaster);
			if (LocalCaster) Window.CasterPatches.Emplace(C,Section,FVector(Key.X*Side,Key.Y*Side,0.));
			C->SetVisibleInRayTracing(false);
			if (Cast && !(Key.Z&1) && !Pair.Value.Replaced.IsEmpty())
			{
				// Each material section would submit the full relief bounds
				// to VSM marking. Keep one original caster under the same
				// window. The coplanar material cuts only receive shadows.
				C->SetCastHiddenShadow(true);
				C->SetHiddenInGame(true);
				C->SetProcMeshSection(0,Section);
				C->RegisterComponent();
				C=S.Impl.Part<UProceduralMeshComponent>();
				C->SetRelativeLocation(FVector(Key.X*Side,Key.Y*Side,0.)*100.);
				C->SetCastShadow(false);
				C->SetVisibleInRayTracing(false);
			}
			if ((Key.Z&1) || Pair.Value.Channel)
			{
				// The planks supply the visible top and shadows. Cook their
				// continuous support once, without a second coplanar finish.
				if (Key.Z/2==int32(ECountyLayer::Wood)) Section.bSectionVisible=false;
				Section.bEnableCollision=true;
				C->bUseComplexAsSimpleCollision=true;
				C->SetCollisionObjectType(ECC_WorldStatic);
				C->SetCollisionResponseToAllChannels(ECR_Ignore);
				C->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
				if (Saddle::SurveyActive()) C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
				Window.Chunks.Add(C);
			}
			// Keep the exact original query vertices, indices and chunk window.
			// Only the replacement sections are visible at a cut. None cook.
			if (Pair.Value.Replaced.IsEmpty()) C->SetProcMeshSection(0,Section);
			else
			{
				int32 Slot=0;
				if (Section.bEnableCollision)
				{
					Section.bSectionVisible=false;
					C->SetProcMeshSection(Slot++,Section);
					Section.bEnableCollision=false;
					Section.bSectionVisible=true;
				}
				auto& Ids=Section.ProcIndexBuffer;
				int32 Read=0,Write=0;
				for (const int32 Index:Pair.Value.Replaced)
				{
					while (Read<Index) Ids[Write++]=Ids[Read++];
					Read+=3;
				}
				while (Read<Ids.Num()) Ids[Write++]=Ids[Read++];
				Ids.SetNum(Write);
				if (Write)
				{
					C->SetMaterial(Slot,Finish ? Finish : S.Impl.Surface);
					C->SetProcMeshSection(Slot++,Section);
				}
				for (auto& Part:Pair.Value.Cuts)
				{
					auto* Layer=Part.Key==ECountyLayer::Gravel ? Gravel : S.Impl.Layers[int32(Part.Key)];
					if (Terminal && Part.Key==ECountyLayer::Asphalt) Layer=Terminal;
					if (Art.Pasture && Part.Key==ECountyLayer::Ground) Layer=Art.Pasture;
					if (Art.Travel && !bRoadside && Part.Key==ECountyLayer::Gravel)
						for (auto& V:Part.Value.ProcVertexBuffer) V.UV2=FVector2D(-4.,0.);
					C->SetMaterial(Slot,Layer ? Layer : S.Impl.Surface);
					C->SetProcMeshSection(Slot++,Part.Value);
				}
			}
			C->RegisterComponent();
		};
		for (auto& Pair:Patches) Submit(Pair);
		for (auto& Pair:Hills) Submit(Pair);
#include "MillRelief.inl"
		UE_LOG(LogTemp,Display,TEXT("Saddle surface chunks=%d corridor=%d"),Patches.Num()+Hills.Num(),Window.Chunks.Num());
	}

	static void Timber(FFlintScene& S)
	{
		const auto& M=FireTower::Data();
		TArray<FString> Lines;
		FFileHelper::LoadFileToStringArray(Lines,*(Saddle::Directory()/TEXT("Rails.txt")));
		S.Layer=ECountyLayer::Wood;
		for (const auto& Row:Lines)
		{
			TArray<FString> A;
			if (Row.ParseIntoArrayWS(A)!=4) continue;
			const double From=FCString::Atod(*A[1]),To=FCString::Atod(*A[2]);
			const double D=(A[0]==TEXT("L") ? -1. : 1.)*FCString::Atod(*A[3]);
			const int32 Count=FMath::CeilToInt((To-From)/2.25);
			FVector Prior=FVector::ZeroVector;
			for (int32 I=0;I<=Count;++I)
			{
				const auto K=M.At(FMath::Lerp(From,To,double(I)/Count));
				FVector Base(K.X-D*K.TY,K.Y+D*K.TX,K.Z);
				FireTowerData::Hit H{};
				if (!M.Query(Base.X,Base.Y,H)) break;
				Base.Z=H.Z;
				const FVector Top=Base+FVector(0,0,.625);
				const FLinearColor Wood=FLinearColor(.154f,.087f,.043f)*float(.93+.13*FMath::Cos(I*7.7));
				S.Box(Base+FVector(0,0,.33),{.164,.173,.92},Wood*.78f,FRotator::NormalizeAxis(FVector(K.TX,K.TY,0).Rotation().Yaw),true,ECountyLayer::Wood);
				if (I) S.Beam(Prior,Top,.185,.217,Wood,true,ECountyLayer::Wood);
				if (Saddle::Layer()>=4)
				{
					const FVector In=FVector(K.TY,-K.TX,0.)*FMath::Sign(D);
					S.Layer=ECountyLayer::Metal;
					S.Rod(Top+In*.091,Top+In*.108,.024,FLinearColor(.21f,.187f,.15f));
					S.Layer=ECountyLayer::Wood;
				}
				if (Saddle::Layer()>=4 && I%5==0)
					S.Box(Top+FVector(0,0,.149),{.053,.112,.048},FLinearColor(.79f,.63f,.31f),FVector(K.TX,K.TY,0).Rotation().Yaw);
				Prior=Top;
			}
		}
		S.Layer=ECountyLayer::Base;
	}

	static void Build(FFlintScene& S,UMaterialInterface* Material)
	{
		// The dedicated R07 game process has one ride world. Avoid leaking
		// the DFAO experiment into editor viewports, a saved profile or travel.
		if (FApp::IsGame() && !GIsEditor)
		{
			if (auto* AO=IConsoleManager::Get().FindConsoleVariable(TEXT("r.AOHistoryWeight")))
			{
				const FName Tag(TEXT("SaddleGapCockpit"));
				// Graphics 01 needs the normal UE history across the four DFAO sample
				// positions. The legacy short cockpit history makes shaded foliage pulse
				// even at a fixed clock and camera. Keep that control unchanged.
				const float HistoryWeight=CountyGraphics::Graphics01() ? .85f : .18f;
				AO->Set(HistoryWeight,ECVF_SetByPreview,Tag);
				FWorldDelegates::OnWorldCleanup.AddWeakLambda(&S.Owner(),[AO,Tag,Scene=S.Owner().GetWorld()](UWorld* W,bool,bool)
				{
					if (W==Scene) AO->Unset(ECVF_SetByPreview,Tag);
				});
				UE_LOG(LogTemp,Display,TEXT("Saddle DFAO weight=%.3f"),AO->GetFloat());
			}
		}
		auto Window=MakeShared<FWindow>();
		Window->Prepare(S.Owner());
		UMaterialInstanceDynamic* Field=nullptr;
		Surface(S,*Window,Field);
		if (Saddle::Expansion02())
		{
			ExpansionBridge::Build(S);
			ExpansionParish::Build(S);
			if (Saddle::Roads01())
			{
				RoadsLot::Build(S);
				RoadsPaint::Build(S);
				RoadsSigns::Build(S);
                if (Saddle::LivingCounty()) LivingCountyArt::Build(S);
			}
		}
		if (Saddle::Layer()>=1) Timber(S);
		if (Saddle::IsNetwork() && Saddle::Layer()>=1) MapCPlaces::Build(S);
		TArray<FVector3f> Roots;
		if (Saddle::Layer()>=2) SaddleWoods::Build(S,Field ? &Roots : nullptr);
		if (Field)
		{
			// Stamp once from the accepted nursery. Paged meshes can contain
			// several representations of a single trunk.
			const int32 Pixels=S.Impl.CoverPixels;
			S.Impl.Cover.SetNumZeroed(Pixels*Pixels);
			for (const auto& Stem:Roots)
				S.Impl.StampCanopy(FVector(Stem.X,Stem.Y,0.),Stem.Z,.63);
			const uint32 Signature=FCrc::MemCrc32(S.Impl.Cover.GetData(),S.Impl.Cover.Num());
			S.Impl.FinishCanopy(Field);
			UE_LOG(LogTemp,Display,TEXT("ValleyLife field stems=%d crc=%u shade=%s"),
				Roots.Num(),Signature,*GetPathNameSafe(Field->K2_GetTextureParameterValue(TEXT("RootShade"))));
		}
		Saddle::BeginContactRide();
		if (Saddle::Layer()==2) for (auto& Plant:S.Impl.Plants) Plant.Value->SetCastShadow(false);
		for (auto& Pair:S.Impl.Batches)
		{
			const bool Solid=(Pair.Key & (uint64(1)<<33))!=0;
			if (Saddle::OmitCaster(TEXT("Timber")) || Saddle::OmitCaster(Solid ? TEXT("Rails") : TEXT("Hardware")))
				Pair.Value->SetCastShadow(false);
		}
		S.Impl.Register(Material);
		if (FParse::Param(FCommandLine::Get(),TEXT("SaddleBounds")))
		{
			for (const auto& Pair:S.Impl.Batches)
			{
				auto* Group=Pair.Value;
				UE_LOG(LogTemp,Display,TEXT("Saddle caster %s group=%s shadows=%d count=%d componentExtentCm=%s"),
					*Group->GetName(),(Pair.Key & (uint64(1)<<33)) ? TEXT("Rails") : TEXT("Hardware"),
					int32(Group->CastShadow),Group->GetInstanceCount(),*Group->Bounds.BoxExtent.ToString());
			}
			for (const auto& Pair:S.Impl.Plants)
			{
				auto* Group=Pair.Value;
				UE_LOG(LogTemp,Display,TEXT("Saddle caster %s group=%s shadows=%d local=%s"),*Group->GetName(),
					*Pair.Key.ToString(),int32(Group->CastShadow),*Group->GetStaticMesh()->GetBounds().BoxExtent.ToString());
			}
			TInlineComponentArray<UProceduralMeshComponent*> Chunks(&S.Owner());
			for (auto* Chunk:Chunks)
				UE_LOG(LogTemp,Display,TEXT("Saddle patch %s shadows=%d extent=%s"),*Chunk->GetName(),int32(Chunk->CastShadow),*Chunk->Bounds.BoxExtent.ToString());
		}
		AActor* Owner=&S.Owner();
#if WITH_DEV_AUTOMATION_TESTS
		Saddle::WatchShadows(Owner,Window);
#endif
		FWorldDelegates::OnWorldPreActorTick.AddWeakLambda(Owner,[Window,Owner](UWorld* World,ELevelTick,float)
		{
			if (World!=Owner->GetWorld() || !World->GetFirstPlayerController()) return;
			if (APawn* Pawn=World->GetFirstPlayerController()->GetPawn())
				Window->Update(Pawn->GetActorLocation()*.01);
		});
	}
}
