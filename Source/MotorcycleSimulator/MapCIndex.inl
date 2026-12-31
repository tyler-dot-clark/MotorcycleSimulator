// Included in namespace Saddle. MapC01 keeps one source surface for rendering
// and an independently rebuildable contact index for each kilometre cell.
static TArray<FRoad> Segments;
static TMap<uint32,int32> RoadIndex;
static TArray<FSurfaceInfo> Surfaces;
static TMap<int32,int32> PatchNodes;
static bool Network=false, Pilot=false, HymnalRegion=false;
bool IsHymnal() { return HymnalRegion; }
static TArray<uint8> LandCover;
// Optional MapC03 visual attributes. Never read by contact, recovery or navigation.
static TArray<uint8> LivingCover;
static TSet<FVector2f> ShadeTrees;
bool HasLivingCover() { return (HymnalRegion || Pilot) && !LivingCover.IsEmpty(); }
bool IsShadeTree(float X,float Y) { return ShadeTrees.Contains(FVector2f(X,Y)); }
void ApplyLivingCover(uint32 Vertex,FLinearColor& Color,FVector2D& Ground)
{
	if (!HasLivingCover()) return;
	const uint8* V=LivingCover.GetData()+16+4*Vertex;
	if (!V[3]) return; // Outside the trial
	Color=FLinearColor(V[0]/255.f,V[1]/255.f,V[2]/255.f);
	Ground.X=V[3]/255.;
}
static TMap<FName,uint32> PlaceRoads;
bool IsPilot() { return Pilot; }
uint8 Cover(uint32 Vertex) { return (Pilot || HymnalRegion) ? LandCover[Vertex] : 0; }
uint32 PlaceRoad(FName Place) { return PlaceRoads.FindRef(Place); }
static FVector HomeCm,SafeCm;
bool IsNetwork() { return Network; }
const TArray<FRoad>& Roads() { return Segments; }
const FSurfaceInfo& FaceInfo(uint32 Face) { return Surfaces[Face]; }
const FRoad* ByRoad(uint32 Road)
{
	const auto* I=RoadIndex.Find(Road);
	return I ? &Segments[*I] : nullptr;
}
const FRoad* AtStation(double S)
{
	return Segments.FindByPredicate([S](const FRoad& R){return S>=R.Begin && S<=R.End;});
}
int32 JunctionNode(int32 Junction)
{
	const auto* Id=PatchNodes.Find(Junction);
	return Id ? *Id : INDEX_NONE;
}

// MapC02 separates stable segment and place identity from the local contact byte.
static bool ReadKeys(const FireTowerData::Mesh& Data)
{
	LivingCover.Reset();
	ShadeTrees.Reset();
	if (!Pilot && !HymnalRegion)
	{
		for (auto& R:Segments) R.SourceId=R.Road;
		PlaceRoads.Add(TEXT("place:motor_works"),19);
		PlaceRoads.Add(TEXT("place:canoe_landing"),63);
		return true;
	}
	TArray<FString> Keys,Sites;
	if (!FFileHelper::LoadFileToStringArray(Keys,*(Directory()/TEXT("SegmentKeys.txt"))) ||
		(Pilot && !FFileHelper::LoadFileToStringArray(Sites,*(Directory()/TEXT("PlaceKeys.txt")))) ||
		!FFileHelper::LoadFileToArray(LandCover,*(Directory()/TEXT("Cover.bin"))) ||
		size_t(LandCover.Num())!=Data.Vertices.size() || Keys.Num()!=Segments.Num() || (Pilot && Sites.Num()!=2)) return false;
	for (uint8 Use:LandCover) if (Use>7) return false;
	const FString File=Directory()/TEXT("Living.bin");
	const bool bRiver=Pilot && IFileManager::Get().FileExists(*(Directory()/TEXT("RiverDetails.txt")));
	if (bRiver || (HymnalRegion && IFileManager::Get().FileExists(*File)))
	{
		TArray<uint8> Buffer;
		if (!FFileHelper::LoadFileToArray(Buffer,*File) || Buffer.Num()<16 ||
			FMemory::Memcmp(Buffer.GetData(),"LLCOVER2",8)!=0) return false;
		uint32 Count=0, Trees=0;
		FMemory::Memcpy(&Count,Buffer.GetData()+8,4);
		FMemory::Memcpy(&Trees,Buffer.GetData()+12,4);
		if (Count!=Data.Vertices.size() || 16ull+4ull*Count+8ull*Trees!=uint64(Buffer.Num())) return false;
		for (uint32 I=0;I<Trees;++I)
		{
			float XY[2];
			FMemory::Memcpy(XY,Buffer.GetData()+16+4*Count+8*I,8);
			if (!FMath::IsFinite(XY[0]) || !FMath::IsFinite(XY[1])) return false;
			ShadeTrees.Add(FVector2f(XY[0],XY[1]));
		}
		if (uint32(ShadeTrees.Num())!=Trees) return false;
		LivingCover=MoveTemp(Buffer);
		UE_LOG(LogTemp,Display,TEXT("Living Landscape cover loaded vertices=%u"),Count);
	}
	TSet<uint32> Sources;
	TSet<FString> Labels;
	for (const auto& Line:Keys)
	{
		TArray<FString> Parts;
		if (Line.ParseIntoArrayWS(Parts)!=3 || !Parts[2].StartsWith(TEXT("segment:"))) return false;
		const int32* Index=RoadIndex.Find(FCString::Atoi(*Parts[0]));
		const int64 Number=FCString::Atoi64(*Parts[1]);
		if (!Index || Segments[*Index].SourceId || Number<=0 || Number>=MAX_uint32 ||
			FString::FromInt(int32(Segments[*Index].Road))!=Parts[0] || LexToString(Number)!=Parts[1] ||
			Sources.Contains(uint32(Number)) || Labels.Contains(Parts[2])) return false;
		auto& R=Segments[*Index];
		R.SourceId=uint32(Number);
		R.SegmentKey=Parts[2];
		Sources.Add(R.SourceId);
		Labels.Add(R.SegmentKey);
	}
	// MapC03 is a finite Bellflower window. Neither private access nor
	// turnaround space confers place or reset rights. Check both partitions.
	if (HymnalRegion)
	{
		const auto* W=ByRoad(1);
		const auto* E=ByRoad(2);
		const auto* L=ByRoad(3);
		if (!W || W!=AtStation(Entry) || W->SourceId!=172 || W->A!=9101 || W->JA) return false;
		if (Segments.Num()==1)
			return W->SegmentKey==TEXT("segment:FC-0172") && W->B==9103 && W->JB==0;
		return Segments.Num()==3 && E && L && W->SegmentKey==TEXT("segment:FC-0172.west") &&
			E->SourceId==1000172 && E->SegmentKey==TEXT("segment:FC-0172.east") &&
			L->SourceId==1000007 && L->SegmentKey==TEXT("segment:TR-07") &&
			W->B==9102 && E->A==9102 && L->A==9102 && E->B==9103 && L->B==9104 &&
			W->JB==7007 && E->JA==7007 && L->JA==7007 && !E->JB && !L->JB;
	}
	for (const auto& Line:Sites)
	{
		TArray<FString> Parts;
		if (Line.ParseIntoArrayWS(Parts)!=3) return false;
		const FName Key(*Parts[0]);
		const auto* Road=ByRoad(FCString::Atoi(*Parts[1]));
		const int32 Node=FCString::Atoi(*Parts[2]);
		if (!Road || LexToString(Road->Road)!=Parts[1] || LexToString(Node)!=Parts[2] ||
			(Road->A!=Node && Road->B!=Node) || PlaceRoads.Contains(Key)) return false;
		for (const auto& Other:Segments)
			if (Other.Road!=Road->Road && (Other.A==Node || Other.B==Node)) return false;
		PlaceRoads.Add(Key,Road->Road);
	}
	return PlaceRoad(TEXT("place:motor_works"))==AtStation(Entry)->Road &&
		PlaceRoad(TEXT("place:canoe_landing")) && PlaceRoad(TEXT("place:canoe_landing"))!=AtStation(Entry)->Road;
}

static bool ReadNetwork(const FireTowerData::Mesh& Data)
{
	static_assert(sizeof(FSurfaceInfo)==16);
	TArray<FString> Lines,Ends;
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToStringArray(Lines,*(Directory()/TEXT("Roads.txt"))) ||
		!FFileHelper::LoadFileToStringArray(Ends,*(Directory()/TEXT("Ends.txt"))) ||
		!FFileHelper::LoadFileToArray(Bytes,*(Directory()/TEXT("FaceInfo.bin"))) ||
		Lines.IsEmpty() || Ends.Num()!=Lines.Num() || size_t(Bytes.Num())!=sizeof(FSurfaceInfo)*Data.Faces.size()) return false;
	Surfaces.SetNumUninitialized(int32(Data.Faces.size()));
	FMemory::Memcpy(Surfaces.GetData(),Bytes.GetData(),Bytes.Num());

	uint32 Next=0;
	for (const auto& Line:Lines)
	{
		TArray<FString> F;
		if (Line.ParseIntoArrayWS(F)<8) return false;
		FRoad R;
		R.Road=FCString::Atoi(*F[0]);
		if (LexToString(R.Road)!=F[0]) return false;
		R.First=FCString::Atoi(*F[1]); R.Count=FCString::Atoi(*F[2]);
		R.Begin=FCString::Atod(*F[3]); R.End=FCString::Atod(*F[4]);
		R.Length=FCString::Atod(*F[5]); R.HalfWidth=FCString::Atod(*F[6]);
		R.Name=F[7];
		for (int32 I=8;I<F.Num();++I) R.Name.Append(TEXT(" ")).Append(F[I]);
		if (!R.Road || R.Road>255 || RoadIndex.Contains(R.Road) || R.First!=Next || R.Count<2 ||
			uint64(R.First)+R.Count>Data.Samples.size() || !(R.HalfWidth>0. && R.HalfWidth<50.) ||
			!(R.End>R.Begin && FMath::Abs(R.Length-(R.End-R.Begin))<.01) ||
			!(FMath::Abs(Data.Samples[R.First].S-R.Begin)<.001 &&
			  FMath::Abs(Data.Samples[R.First+R.Count-1].S-R.End)<.001)) return false;
		Next+=R.Count;
		RoadIndex.Add(R.Road,Segments.Add(R));
	}
	if (Next!=Data.Samples.size()) return false;
	for (uint32 I=0;I<Next;++I)
	{
		const auto& K=Data.Samples[I];
		if (!(FMath::Abs(K.X)<20000. && FMath::Abs(K.Y)<20000. && FMath::Abs(K.Z)<5000. &&
			FMath::IsFinite(K.S) && FMath::Abs(K.TX*K.TX+K.TY*K.TY-1.)<.001) ||
			(I && K.S<=Data.Samples[I-1].S)) return false;
	}
	for (const auto& Line:Ends)
	{
		TArray<FString> F;
		if (Line.ParseIntoArrayWS(F)!=5) return false;
		const auto* I=RoadIndex.Find(FCString::Atoi(*F[0]));
		if (!I) return false;
		auto& R=Segments[*I];
		if (R.A) return false;
		R.A=FCString::Atoi(*F[1]); R.B=FCString::Atoi(*F[2]);
		R.JA=FCString::Atoi(*F[3]); R.JB=FCString::Atoi(*F[4]);
		if (R.A<=0 || R.B<=0 || R.JA<0 || R.JB<0) return false;
	}
	if (!AtStation(Entry) || !ReadKeys(Data)) return false;
	const bool Circuit=FParse::Param(FCommandLine::Get(),TEXT("Expansion03"));
	if (Circuit)
	{
		// Both interval ends matter. Ridge3 already contains clipped 4 and
		// 79 with the same names, but their missing patches close the route.
		if (!Pilot || !Roads01() || !FParse::Param(FCommandLine::Get(),TEXT("LivingCounty011"))) return false;
		struct FLink { uint32 Id; int32 A,B,JA,JB; double Length; };
		static constexpr FLink Links[]={
			{79,75,77,59,61,10148.6577}, {163,37,77,34,61,1417.4336},
			{28,36,37,33,34,2867.298}, {27,35,36,32,33,895.2887},
			{78,34,35,31,32,8747.6361}, {26,7,34,6,31,387.9821},
			{4,7,8,6,7,3373.219}
		};
		for (const auto& Link:Links)
		{
			const auto* Part=ByRoad(Link.Id);
			if (!Part || Part->SourceId!=Link.Id || Part->A!=Link.A || Part->B!=Link.B ||
				Part->JA!=Link.JA || Part->JB!=Link.JB || FMath::Abs(Part->Length-Link.Length)>.01)
			{
				UE_LOG(LogTemp,Error,TEXT("Expansion03 missing or partial link FC-%04u"),Link.Id);
				return false;
			}
		}
		if (!FMath::IsNearlyEqual(ByRoad(79)->HalfWidth,2.10,.001)) return false;
	}
	if (Pilot && Expansion02())
	{
		const bool Candidate=FParse::Param(FCommandLine::Get(),TEXT("LivingCounty011"));
		int32 Highways=0;
		for (auto& R:Segments)
		{
			// Runtime indices can change across bakes. Match the stable GIS
			// catalogue and reject a candidate layered over two-lane data.
			const bool Known=R.SourceId==4 || R.SourceId==5 || R.SourceId==6 || R.SourceId==164 ||
				(Circuit && R.SourceId==75);
			if (Candidate && Known && R.Name!=TEXT("Highway 155")) return false;
			if (R.SourceId==3 && Circuit && R.Name==TEXT("Highway 155"))
			{
				// The Miltown approach is two lanes north of the FC-0075 taper.
				if (!FMath::IsNearlyEqual(R.HalfWidth,3.55,.001)) return false;
			}
			else if (R.Name==TEXT("Highway 155"))
			{
				if (!FMath::IsNearlyEqual(R.HalfWidth,Candidate ? 7.10 : 3.55,.001)) return false;
				R.bFourLane=Candidate;
				Highways+=int32(Known);
			}
			R.bSharedExit=Candidate && R.SourceId==19 && R.A==24;
		}
		if (Candidate)
		{
			if (Highways!=(Circuit ? 5 : 4) || !Roads01()) return false;
			for (auto& Arm:Segments)
				Arm.bHighwayArm=!Arm.bFourLane && Segments.ContainsByPredicate([&](const auto& Main)
				{
					return Main.bFourLane && (Arm.A==Main.A || Arm.A==Main.B || Arm.B==Main.A || Arm.B==Main.B);
				});
			UE_LOG(LogTemp,Display,TEXT("LivingCounty011 four-lane highway verified, default offset 5.325 m"));
		}
	}
	return true;
}

static bool TagNetworkFace(FireTowerData::Mesh& Data,FireTowerData::Face& F)
{
	using namespace FireTowerData;
	const auto& Info=FaceInfo(uint32(Data.Tags.size()));
	const bool Timber=Pilot && Info.Material==6 && Info.Role==3 && !Info.Road && !Info.Junction;
	if (Info.Role>6 || (Info.Material>5 && !Timber) || Info.Road>255 ||
		F.Kind!=(Info.Role==5 ? 1u : Info.Role==6 ? 2u : Info.Role)) return false;
	const bool Travel=Info.Role==1;
	if ((Travel || ((Pilot || HymnalRegion) && Info.Road)) && !ByRoad(Info.Road)) return false;
	if (HymnalRegion && Info.Junction && (Info.Role!=5 || Info.Junction!=7007 || !ByRoad(3))) return false;
	if (Info.Role==5 && !Info.Junction) return false;
	// Preserve the shared travel role in the wheel model, but only a true
	// segment can become a reset site. Material never grants road identity.
	const uint8 Role=Timber ? uint8(TimberCarry) : Info.Role==4 ? uint8(Bank) : Info.Role==5 ? uint8(Lane) :
		Info.Role==6 ? uint8(Cap) : uint8(Info.Role);
	Data.Tags.push_back({uint8(Info.Road),Role,uint8(Travel),0});
	// Kind drives geometric tie-breaking and the existing wheel tyre model.
	// Asphalt/chip seal and paved curb share firm contact. Dirt and gravel
	// use loose contact until the simulation supports finer distinctions.
	F.Kind=Timber || Info.Material==1 || Info.Material==4 || Info.Material==5 ? 1 :
		Info.Material==2 || Info.Material==3 ? 2 : Info.Role==4 ? 3 : 0;
	return !Travel || F.Kind==1 || F.Kind==2;
}

int32 AttachNetwork(FCounty& Map,const FireTowerData::Mesh& Data)
{
	if (Data.Samples.empty()) return INDEX_NONE;
	TMap<int32,int32> Nodes;
	auto Link=[&](int32 Number,int32 Junction,FVector Position,int32 Edge)
	{
		if (!Nodes.Contains(Number))
		{
			const int32 Index=Map.Nodes.AddDefaulted();
			auto& N=Map.Nodes[Index];
			N.Id=FString::Printf(TEXT("N%03d"),Number);
			N.Name=N.Id;
			N.P=Position;
			Nodes.Add(Number,Index);
		}
		const int32 Node=Nodes.FindChecked(Number);
		Map.Nodes[Node].Edges.Add(Edge);
		if (Junction) PatchNodes.Add(Junction,Node);
		return Node;
	};
	for (auto& R:Segments)
	{
		R.Edge=Map.Edges.AddDefaulted();
		auto& E=Map.Edges[R.Edge];
		E.Id=HymnalRegion ? R.SegmentKey : FString::Printf(TEXT("FC-%04u"),R.SourceId);
		E.Name=R.Name;
		E.Length=R.Length;
		E.Samples.Reserve(int32(R.Count));
		for (uint32 I=0;I<R.Count;++I)
		{
			const auto& K=Data.Samples[R.First+I];
			E.Samples.Add(FFlintPoint{{K.X,K.Y,K.Z},{K.TX,K.TY,0.},{-K.TY,K.TX,0.},K.S-R.Begin});
		}
		E.A=R.StartNode=Link(R.A,R.JA,E.Samples[0].P,R.Edge);
		E.B=R.EndNode=Link(R.B,R.JB,E.Samples.Last().P,R.Edge);
		Map.Length+=E.Length;
	}
	const double Station=StartStation(FireTower::Direction());
	const auto* R=AtStation(Station);
	if (R)
	{
		const auto K=Data.At(Station);
		HomeCm=SafeCm=FVector(K.X,K.Y,K.Z)*100.;
	}
	return R ? R->Edge : INDEX_NONE;
}

struct FContactPage
{
	TArray<uint32> SourceFaces;
	FireTowerData::Mesh Leaf;
	int32 Epoch=0;
	bool bLive=false, bPinned=false, bExternal=false;
};
static TMap<int32,FContactPage> ContactPages;

static const FireTowerData::Mesh* FindContact(double X,double Y)
{
	const auto* Slot=ContactPages.Find(Cell(FVector(X,Y,0.)));
	return Slot && Slot->bLive ? &Slot->Leaf : nullptr;
}
int32 Generation(int32 Id)
{
	const auto* Slot=ContactPages.Find(Id);
	return Slot && Slot->bLive ? Slot->Epoch : 0;
}
uint64 CellBytes(int32 Id)
{
	const auto* Slot=ContactPages.Find(Id);
	return Slot ? Slot->Leaf.LeafBytes() : 0;
}

#include "ExpansionPage.inl"

static bool PlacementIndex=false;
void BeginContactRide()
{
    if (!PlacementIndex) return;
    // Load returns the mesh by value. Never keep a pointer into its temporary.
    auto& Root=FireTower::PlacementRoot();
    FireTowerData::SaddleImport::ClearIndex(Root);
    Root.ContactLeaf=&FindContact;
    PlacementIndex=false;
    for (const auto& Page:District::Pages)
        UE_LOG(LogTemp,Display,TEXT("Expansion cold id=%d leafBytes=%llu generation=%d"),Page.Id,CellBytes(Page.Id),Generation(Page.Id));
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    // Both Ranch review rides start outside the resident district. Load through
    // the ordinary pin path before the first two-wheel alignment, under cover.
    if (Expansion02() && FParse::Param(FCommandLine::Get(),TEXT("RanchStart")))
    {
        const FVector Home=HomeCm*.01;
        const double Start=FPlatformTime::Seconds();
        while (!PinCells(Home,Home))
        {
            if (FPlatformTime::Seconds()-Start>5.)
            {
                UE_LOG(LogTemp,Error,TEXT("RanchStart contact page timeout at %s"),*Home.ToString());
                return;
            }
            FPlatformProcess::Sleep(.002f);
        }
        UE_LOG(LogTemp,Display,TEXT("RanchStart contact ready cell=%d ms=%.2f"),Cell(Home),1000.*(FPlatformTime::Seconds()-Start));
    }
#endif
}

static bool Restore(const FireTowerData::Mesh& Root,int32 Id,FContactPage& Slot)
{
	if (Slot.bLive) return true;
	if (Slot.bExternal) return false;
	FireTowerData::Mesh Next;
	TMap<uint32,uint32> Remap;
	Remap.Reserve(Slot.SourceFaces.Num()/2+64);
	const auto Vertex=[&](uint32 Master)
	{
		if (const auto* Existing=Remap.Find(Master)) return *Existing;
		const uint32 Local=Remap.Add(Master,uint32(Next.Vertices.size()));
		{
			Next.Vertices.push_back(Root.Vertices[Master]);
			Next.Deck.push_back(Root.Deck[Master]);
			Next.Stations.push_back(Root.Stations[Master]);
		}
		return uint32(Local);
	};
	Next.Faces.reserve(Slot.SourceFaces.Num());
	Next.Parents.reserve(Slot.SourceFaces.Num());
	Next.Tags.reserve(Slot.SourceFaces.Num());
	for (uint32 I:Slot.SourceFaces)
	{
		const auto& F=Root.Faces[I];
		Next.Faces.push_back({Vertex(F.A),Vertex(F.B),Vertex(F.C),F.Kind});
		Next.Parents.push_back(I);
		Next.Tags.push_back(Root.Tags[I]);
	}
	if (Next.Faces.empty() || !FireTowerData::SaddleImport::Index(Next)) return false;
	Slot.Leaf=MoveTemp(Next);
	Slot.bLive=true;
	++Slot.Epoch;
	UE_LOG(LogTemp,Display,TEXT("MapC contact load id=%d generation=%d faces=%d bytes=%llu"),
		Id,Slot.Epoch,Slot.SourceFaces.Num(),CellBytes(Id));
	return true;
}

static bool IndexNetwork(FireTowerData::Mesh& Data)
{
	// Clip the query domain, not the plane. Triangles touching either side
	// are carried in both pages with their original XYZ, order and face ID.
	for (uint32 I=0;I<Data.Faces.size();++I)
	{
		const auto& F=Data.Faces[I];
		const auto& A=Data.Vertices[F.A]; const auto& B=Data.Vertices[F.B]; const auto& C=Data.Vertices[F.C];
		const int32 Min=Cell(FVector(FMath::Min3(A.X,B.X,C.X)-1.e-6,FMath::Min3(A.Y,B.Y,C.Y)-1.e-6,0.));
		const int32 Max=Cell(FVector(FMath::Max3(A.X,B.X,C.X)+1.e-6,FMath::Max3(A.Y,B.Y,C.Y)+1.e-6,0.));
		for (int32 Row=Min/100;Row<=Max/100;++Row)
			for (int32 Col=Min%100;Col<=Max%100;++Col)
				ContactPages.FindOrAdd(Row*100+Col).SourceFaces.Add(I);
	}
	if (Expansion() && !District::Configure()) return false;
    for (auto& Pair:ContactPages)
        if (!Pair.Value.bExternal && !Restore(Data,Pair.Key,Pair.Value)) return false;
    if (Expansion())
    {
        // Placement samples all terrain, even far from the rider. Discard this
        // temporary world lookup before letting the motorcycle advance.
        PlacementIndex=true;
        return FireTowerData::SaddleImport::IndexPlacement(Data);
    }
	Data.ContactLeaf=&FindContact;
	return true;
}

bool PinnedQuery(const FBox& BoundsCm)
{
	// Home is the only long-distance relocation in this ride. Keep both
	// reset targets visible to Chaos even while the rider is stationary.
	return BoundsCm.ComputeSquaredDistanceToPoint(HomeCm)<=FMath::Square(3200.) ||
		BoundsCm.ComputeSquaredDistanceToPoint(SafeCm)<=FMath::Square(3200.);
}

bool PinCells(FVector CurrentM,FVector SafeM,const FVector* PendingM,FVector VelocityMps)
{
	SafeCm=SafeM*100.;
	// Two-cell pilot keeps its neighbours hot. Explicit residency exercises
	// may drop a remote page but never one near a rider or recovery site.
	for (auto& Pair:ContactPages)
	{
		auto& Slot=Pair.Value;
		const FVector Center(West+(Pair.Key%100+.5)*Size,-North+(Pair.Key/100+.5)*Size,0.);
		const auto Near=[&](FVector P)
		{
			const FVector D=P-Center;
			return FMath::Max(FMath::Abs(D.X),FMath::Abs(D.Y))<=.5*Size+32.;
		};
		Slot.bPinned=Near(CurrentM) || Near(SafeM) || (PendingM && Near(*PendingM));
		if (!Slot.bExternal && Slot.bPinned && !Slot.bLive && !Restore(FireTower::Data(),Pair.Key,Slot)) return false;
	}
	return !Expansion() || (!PlacementIndex && District::Tick(CurrentM,VelocityMps,PendingM));
}

#if WITH_DEV_AUTOMATION_TESTS
bool SetCellLive(int32 Id,bool bLive)
{
	check(IsInGameThread());
	auto* Slot=ContactPages.Find(Id);
	if (!Slot || !FParse::Param(FCommandLine::Get(),TEXT("CountyTest"))) return false;
	if (bLive) return Restore(FireTower::Data(),Id,*Slot);
	if (Slot->bPinned) return false;
	Slot->Leaf=FireTowerData::Mesh{};
	Slot->bLive=false;
	UE_LOG(LogTemp,Display,TEXT("MapC contact release id=%d generation=%d bytes=%llu"),Id,Slot->Epoch,CellBytes(Id));
	return CellBytes(Id)==0;
}
#endif
