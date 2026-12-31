// Included by RoadsideTrees. A centimetre key is independent of stream order,
// model, array index and spatial partition. Coordinates in east/south metres.
struct FTreeLedger06
{
	struct FEntry
	{
		FVector Root;
		FString Prefix;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Crown;
		int32 Instance;
		bool bLive=false,bPair=false;
	};
	TArray<FEntry> Rows;
	TMap<FIntPoint,TArray<int32>> Members;
	TArray<FIntPoint> Stops;
	int32 Faults=0;
	bool bRecord=false;
	static FIntPoint Key(const FVector& P)
	{
		return {FMath::RoundToInt32(P.X*100.),FMath::RoundToInt32(P.Y*100.)};
	}
	void Begin()
	{
		Rows.Reset();
		Members.Reset();
		Stops.Reset();
		Faults=0;
		bRecord=Detail05.bEnabled && Detail05.bAudit && FParse::Param(FCommandLine::Get(),TEXT("TreeLedger"));
	}
	static const TCHAR* Habitat(const FSite& Row,const FVector& P,bool Open)
	{
		return Open ? TEXT("shade") : P.Z<198. ? TEXT("bottomland") :
			Row.Stand==64 ? TEXT("field-edge") : Row.Distance<12. ? TEXT("verge") :
			Row.Code==7 || Row.Code==8 ? TEXT("conifer") : TEXT("mixed");
	}
	void Add(const FSite& Row,const FVector& P,int32 Form,bool PilotArea,bool Prior,
		int32 Choice,UInstancedStaticMeshComponent* Mesh,int32 Index)
	{
		if (!bRecord) return;
		static const TCHAR* Forms[]={TEXT("open"),TEXT("stand"),TEXT("broad"),TEXT("column"),TEXT("taper")};
		const FIntPoint Id=Key(P),Cell=FVergeDetail::Cell(P);
		const bool Target=!Prior && Form>=2;
		const int32 Source=Choice<0 ? 4 : Choice<4 ? 56:Choice<8 ? 72:73+Choice-8;
		const TCHAR* Why=Prior ? TEXT("accepted-pilot") : Form==0 ? TEXT("open-shade-oak") :
			Form==1 ? TEXT("selected-natural-oak") : Form==2 ? TEXT("repeated-core") :
			Form==3 ? TEXT("deformed-column"):TEXT("oak-as-pine");
		const FString Variant=Choice<0 ? Forms[Form]:FString::Chr(TCHAR('A'+Choice%4));
		FString Prefix=FString::Printf(TEXT("E%dS%d,%.4f,%.4f,%.4f,%d,%d,%d,%d,%s,%d,%s,%d,%s,%02d,%s"),
			Id.X,Id.Y,P.X,P.Y,P.Z,Cell.X,Cell.Y,Row.Code,Row.Stand,Forms[Form],PilotArea,
			Habitat(Row,P,Form==0),Target,Why,Source,*Variant);
		Members.FindOrAdd(Cell).Add(Rows.Add(FEntry{P,MoveTemp(Prefix),Mesh,Index}));
	}
	void Save()
	{
		if (!bRecord) return;
		FString Out=TEXT("id,x,y,z,cellX,cellY,code,stand,form,pilot,habitat,target,reason,source,variant,mesh,material,pair,live,mesh_e,mesh_n,mesh_z,mesh_qx,mesh_qy,mesh_qz,mesh_qw,mesh_sx,mesh_sy,mesh_sz\n");
		int32 Valid=0;
		TSet<FIntPoint> Seen;
		TMap<UInstancedStaticMeshComponent*,int32> Counts;
		for (auto& E:Rows)
		{
			auto* Group=E.Crown.Get();
			FTransform Actual;
			const bool Bound=Group && Group->IsVisible() &&
				Group->GetStaticMesh() && Group->GetMaterial(0) && Group->GetInstanceTransform(E.Instance,Actual) &&
				FVector::Dist2D(Actual.GetLocation(),E.Root*100.)<.2;
			Seen.Add(Key(E.Root));
			++Counts.FindOrAdd(Group);
			Valid+=Bound;
			// Record the actual local transform of the representation registered by Add.
			// Roots use east/south. Export mesh coordinates as local GIS east/north/up
			// in metres with the corresponding native, unmodified UE quaternion.
			const FVector Mets=Bound ? Actual.GetLocation()*.01 : FVector::ZeroVector;
			const FQuat Spin=Bound ? Actual.GetRotation() : FQuat::Identity;
			const FVector Axes=Bound ? Actual.GetScale3D() : FVector::ZeroVector;
			Out+=FString::Printf(TEXT("%s,%s,%s,%d,%d,%.5f,%.5f,%.5f,%.8f,%.8f,%.8f,%.8f,%.7f,%.7f,%.7f\n"),*E.Prefix,
				*GetPathNameSafe(Group ? Group->GetStaticMesh():nullptr),
				*GetPathNameSafe(Group ? Group->GetMaterial(0):nullptr),Bound && E.bPair,Bound && E.bLive,
				Mets.X,-Mets.Y,Mets.Z,Spin.X,Spin.Y,Spin.Z,Spin.W,Axes.X,Axes.Y,Axes.Z);
		}
		const bool Saved=FFileHelper::SaveStringToFile(Out,*(FPaths::ProjectSavedDir()/TEXT("Roots.csv")),
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		UE_LOG(LogTemp,Display,TEXT("TreeLedger roots=%d unique=%d bound=%d saved=%d"),Rows.Num(),Seen.Num(),Valid,Saved);
		for (auto& It:Counts) if (!It.Key || It.Key->GetInstanceCount()!=It.Value) ++Faults;
		if (!Saved || Seen.Num()!=Rows.Num() || Valid!=Rows.Num()) ++Faults;
	}

	// Read the current component IDs after the normal tick, including all
	// remove-swaps. Record instance presence, not a claim of per-pixel visibility.
	void CheckCell(FIntPoint Cell)
	{
		TMap<FIntPoint,FTransform> Near;
		for (int32 I:Detail05.Active)
		{
			const auto& Page=Detail05.Pages[I];
			if (Page.Layer==FVergeDetail::Accent || FVergeDetail::Cell(FVector(Page.Center,0.))!=Cell) continue;
			auto* Component=Page.Near.Get();
			if (!Component || !Component->IsRegistered() || !Component->IsVisible() ||
				!Component->GetStaticMesh() || !Component->GetMaterial(0) || Page.Ids.Num()!=Page.Poses.Num())
			{ ++Faults; continue; }
			for (int32 J=0;J<Page.Ids.Num();++J)
			{
				FTransform Pose;
				const auto Id=Page.Ids[J];
				if (!Component->IsValidId(Id) || !Component->GetInstanceTransform(Component->GetInstanceIndexForId(Id),Pose) ||
					!Pose.Equals(Page.Poses[J],.001)) { ++Faults; continue; }
				const auto K=Key(Pose.GetLocation()*.01);
				if (Near.Contains(K)) ++Faults;
				Near.Add(K,Pose);
			}
		}
		const auto& Indices=Members.FindChecked(Cell);
		if (Near.Num()!=Indices.Num()) ++Faults;
		for (int32 I:Indices)
		{
			auto& Entry=Rows[I];
			const auto* Mate=Near.Find(Key(Entry.Root));
			const auto* C=Entry.Crown.Get();
			FTransform Actual;
			Entry.bLive=C && C->IsRegistered() && C->IsVisible() && C->GetInstanceTransform(Entry.Instance,Actual);
			Entry.bPair=Entry.bLive && Mate && Actual.Equals(*Mate,.001);
			if (!Entry.bPair) ++Faults;
		}
		UE_LOG(LogTemp,Display,TEXT("TreeCell x=%d y=%d roots=%d pairs=%d faults=%d"),Cell.X,Cell.Y,Indices.Num(),Near.Num(),Faults);
	}
};
static FTreeLedger06 Ledger06;

// Owner cells plus one complete revisit after the release boundary.
bool TreeStop06(int32 Step,FVector& Eye,bool Inspect,int32& Errors)
{
	auto& L=Ledger06;
	if (L.Stops.IsEmpty())
	{
		if (L.Rows.IsEmpty()) { ++Errors; return false; }
		L.Members.GenerateKeyArray(L.Stops);
		L.Stops.Sort([](FIntPoint A,FIntPoint B){return A.X==B.X ? A.Y<B.Y:A.X<B.X;});
		L.Stops.Add(FIntPoint(L.Stops[0]));
	}
	if (!L.Stops.IsValidIndex(Step))
	{
		L.Save();
		Errors+=L.Faults;
		return false;
	}
	const auto Cell=L.Stops[Step];
	const auto& Entries=L.Members.FindChecked(Cell);
	Eye=FVector((Cell.X+.5)*64.,(Cell.Y+.5)*64.,Entries.IsEmpty()?210.:L.Rows[Entries[0]].Root.Z+1.);
	if (Inspect) L.CheckCell(Cell);
	return true;
}
