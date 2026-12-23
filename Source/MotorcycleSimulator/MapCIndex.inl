// Included in namespace Saddle. MapC01 keeps one source surface for rendering
// and an independently rebuildable contact index for each kilometre cell.
static TArray<FRoad> Segments;
static TMap<uint32,int32> RoadIndex;
static TArray<FSurfaceInfo> Surfaces;
static TMap<int32,int32> PatchNodes;
static bool Network=false;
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
	return AtStation(Entry)!=nullptr;
}

static bool TagNetworkFace(FireTowerData::Mesh& Data,FireTowerData::Face& F)
{
	using namespace FireTowerData;
	const auto& Info=FaceInfo(uint32(Data.Tags.size()));
	if (Info.Role>6 || Info.Material>5 || Info.Road>255 ||
		F.Kind!=(Info.Role==5 ? 1u : Info.Role==6 ? 2u : Info.Role)) return false;
	const bool Travel=Info.Role==1;
	if (Travel && !ByRoad(Info.Road)) return false;
	if (Info.Role==5 && !Info.Junction) return false;
	// Preserve the shared travel role in the wheel model, but only a true
	// segment can become a reset site. Material never grants road identity.
	const uint8 Role=Info.Role==4 ? uint8(Bank) : Info.Role==5 ? uint8(Lane) :
		Info.Role==6 ? uint8(Cap) : uint8(Info.Role);
	Data.Tags.push_back({uint8(Info.Road),Role,uint8(Travel),0});
	// Kind drives geometric tie-breaking and the existing wheel tyre model.
	// Asphalt/chip seal and paved curb share firm contact. Dirt and gravel
	// use loose contact until the simulation supports finer distinctions.
	F.Kind=Info.Material==1 || Info.Material==4 || Info.Material==5 ? 1 :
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
		E.Id=FString::Printf(TEXT("FC-%04u"),R.Road);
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
	bool bLive=false, bPinned=false;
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

static bool Restore(const FireTowerData::Mesh& Root,int32 Id,FContactPage& Slot)
{
	if (Slot.bLive) return true;
	FireTowerData::Mesh Next;
	TArray<int32> Remap;
	Remap.Init(INDEX_NONE,int32(Root.Vertices.size()));
	const auto Vertex=[&](uint32 Master)
	{
		int32& Local=Remap[Master];
		if (Local==INDEX_NONE)
		{
			Local=int32(Next.Vertices.size());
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
	for (auto& Pair:ContactPages)
		if (!Restore(Data,Pair.Key,Pair.Value)) return false;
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

bool PinCells(FVector CurrentM,FVector SafeM,const FVector* PendingM)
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
		if (Slot.bPinned && !Slot.bLive && !Restore(FireTower::Data(),Pair.Key,Slot)) return false;
	}
	return true;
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
