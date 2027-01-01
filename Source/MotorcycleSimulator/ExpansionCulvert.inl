// ESU metres, downstream. Only Surface.bin supplies the invert for contact.
struct FDrainSite
{
	const TCHAR* Key;
	uint32 Road;
	double Station,Start,Stop,Roof;
};

static bool ReadCulvert(FireTowerData::Mesh& Data,TArray<FSpan>& Parsed,const FDrainSite& Site,
	const TArray<FString>& Rows,int32& Cursor,int32& Tail)
{
	TArray<FString> Fields;
	const auto* R=Saddle::ByRoad(Site.Road);
	if (!R || !Rows.IsValidIndex(Cursor) || Rows[Cursor++].ParseIntoArrayWS(Fields)!=13 || Fields[0]!=Site.Key) return false;
	FSpan& S=Parsed.AddDefaulted_GetRef();
	S.Key=Fields[0];
	S.DrainRoof=Site.Roof;
	S.bArch=S.Key==TEXT("W19") || S.Key==TEXT("W06");
	int32 Count=0,Inlet=0,Outlet=0,First=0,Beds=0;
	double Station=0.,Wet=0.,Depth=0.,Cover=0.;
	if (!LexTryParseString(S.Road,*Fields[1]) || S.Road!=R->Road ||
		!LexTryParseString(Station,*Fields[2]) || !LexTryParseString(S.Start,*Fields[3]) ||
		!LexTryParseString(S.Stop,*Fields[4]) || !LexTryParseString(Count,*Fields[5]) ||
		!LexTryParseString(Wet,*Fields[6]) || !LexTryParseString(Depth,*Fields[7]) ||
		!LexTryParseString(Cover,*Fields[8]) || !LexTryParseString(Inlet,*Fields[9]) ||
		!LexTryParseString(Outlet,*Fields[10]) || !LexTryParseString(First,*Fields[11]) ||
		!LexTryParseString(Beds,*Fields[12]) || !(S.Start<Station && Station<S.Stop && S.Stop<R->Length) ||
		Station!=Site.Station || S.Start!=Site.Start || S.Stop!=Site.Stop ||
		Wet!=1.632 || Depth!=.27 || Cover!=.56 || Count<3 || Count>1024 ||
		Count>Rows.Num()-Cursor || Inlet<1 || Outlet>=Count-1 || Outlet<=Inlet ||
		First<=0 || (Tail && First!=Tail) || Beds!=2*(Outlet-Inlet) ||
		int64(First)+Beds>int64(Data.Faces.size())) return false;
	Tail=First+Beds;
	TArray<FVector> Water;
	TArray<FSection> Banks;
	const bool Widened=R->bFourLane && Site.Road!=75;
	for (int32 I=0;I<Count;++I)
	{
		auto& A=Water.AddDefaulted_GetRef();
		if (Rows[Cursor++].ParseIntoArrayWS(Fields)!=(Widened ? 7:3) || !LexTryParseString(A.X,*Fields[0]) ||
			!LexTryParseString(A.Y,*Fields[1]) || !LexTryParseString(A.Z,*Fields[2]) ||
			A.ContainsNaN() || A.GetAbsMax()>20000. || (I && Water[I-1].Z<A.Z)) return false;
		if (Widened)
		{
			// W03 shares the road's non-rigid widening transform. Its two
			// surveyed edges move independently, even inside the barrel.
			auto& Pair=Banks.AddDefaulted_GetRef();
			Pair.Right.Z=Pair.Left.Z=A.Z;
			if (!LexTryParseString(Pair.Right.X,*Fields[3]) || !LexTryParseString(Pair.Right.Y,*Fields[4]) ||
				!LexTryParseString(Pair.Left.X,*Fields[5]) || !LexTryParseString(Pair.Left.Y,*Fields[6]) ||
				Pair.Left.ContainsNaN() || Pair.Right.ContainsNaN() ||
				FVector::Dist2D(A,Pair.Right)>4. || FVector::Dist2D(A,Pair.Left)>4.) return false;
		}
	}
	constexpr double Wall=.18,Slab=.15;
	const double Roof=S.DrainRoof,Air=S.Air(0.);
	const int32 Panels=S.bArch ? FSpan::ArchPanels : 1;
	const FVector Up(0.,0.,1.);
	if (!Widened)
	{
		for (int32 I=0;I<Count;++I)
		{
			const FVector T=(Water[FMath::Min(I+1,Count-1)]-Water[FMath::Max(I-1,0)]).GetSafeNormal2D();
			const FVector N(-T.Y,T.X,0.);
			Banks.Add(FSection{Water[I]+N*Wet,Water[I]-N*Wet});
		}
	}
	auto Quad=[](TArray<FTriangle>& Batch,FVector A,FVector B,FVector C,FVector D,bool Reverse=false)
	{
		if (Reverse) Swap(B,D);
		Batch.Add(FTriangle{A,B,C});
		Batch.Add(FTriangle{A,C,D});
	};
	FBox Box(ForceInit);
	for (int32 I=0;I<Count;++I)
	{
		const auto& A=Banks[I];
		const FVector N=(A.Right-A.Left).GetSafeNormal2D();
		const FVector L=A.Left-N*Wall,H=A.Right+N*Wall;
		S.WetBounds+=A.Left;
		S.WetBounds+=A.Right;
		if (I>=Inlet && I<=Outlet)
		{
			Box+=L;
			Box+=H;
			S.Sections.Add(A);
			if (I==Inlet || I==Outlet)
			{
				for (int32 J=0;J<Panels;++J)
				{
					const double T0=double(J)/Panels,T1=double(J+1)/Panels;
					const FVector P=FMath::Lerp(A.Left,A.Right,T0),Q=FMath::Lerp(A.Left,A.Right,T1);
					Quad(S.Seats,P+Up*S.Air(T0),Q+Up*S.Air(T1),Q+Up*Roof,P+Up*Roof,I==Inlet);
				}
				for (double Sign:{-1.,1.})
				{
					const FVector Inner=Sign<0. ? A.Left:A.Right,Outer=Inner+N*(Sign*Wall);
					Quad(S.Seats,Inner-Up*(Depth+Slab),Outer-Up*(Depth+Slab),
						Outer+Up*Roof,Inner+Up*Roof,(I==Inlet)==(Sign>0.));
				}
			}
		}
		if (I+1==Count) break;
		const auto& B=Banks[I+1];
		const FVector O=(B.Right-B.Left).GetSafeNormal2D();
		// Preserve the original ENU floor diagonal after the flip into
		// ESU. The opposite diagonal can change depth at a descending bend.
		Quad(S.Water,A.Right,A.Left,B.Left,B.Right);
		for (int32 J=S.Water.Num()-2;J<S.Water.Num();++J)
		{
			const auto& T=S.Water[J];
			if (FVector::CrossProduct(T.B-T.A,T.C-T.A).Z<=0.) return false;
		}
		if (I<Inlet || I>=Outlet) continue;
		for (int32 J=0;J<Panels;++J)
		{
			const double T0=double(J)/Panels,T1=double(J+1)/Panels;
			Quad(S.Soffit,FMath::Lerp(A.Right,A.Left,T0)+Up*S.Air(T0),FMath::Lerp(A.Right,A.Left,T1)+Up*S.Air(T1),
				FMath::Lerp(B.Right,B.Left,T1)+Up*S.Air(T1),FMath::Lerp(B.Right,B.Left,T0)+Up*S.Air(T0));
		}
		Quad(S.Seats,H+Up*Roof,L+Up*Roof,B.Left-O*Wall+Up*Roof,B.Right+O*Wall+Up*Roof);
		for (double Sign:{-1.,1.})
		{
			const FVector P=Sign<0. ? A.Left:A.Right,Q=Sign<0. ? B.Left:B.Right;
			const FVector J=P+N*(Sign*Wall),K=Q+O*(Sign*Wall);
			Quad(S.Protection,P-Up*(Depth+Slab),Q-Up*(Depth+Slab),Q+Up*Air,P+Up*Air,Sign<0.);
			Quad(S.Protection,J-Up*(Depth+Slab),K-Up*(Depth+Slab),K+Up*Roof,J+Up*Roof,Sign>0.);
		}
	}
	for (int32 I=0;I<First;++I)
	{
		const auto& F=Data.Faces[I];
		FBox Bounds(ForceInit);
		for (uint32 V:{F.A,F.B,F.C})
		{
			const auto& A=Data.Vertices[V];
			Bounds+=FVector(A.X,A.Y,A.Z);
		}
		if (!Box.IntersectXY(Bounds)) continue;
		Data.Tags[I].Reserved|=FireTowerData::ElevatedDeck;
	}
	for (int32 I=First;I<First+Beds;++I)
	{
		if (Data.Tags[I].Role!=FireTowerData::Ground) return false;
		const auto& Face=Data.Faces[I];
		const int32 Step=(I-First)%(Outlet-Inlet);
		const auto& A=Banks[Inlet+Step];
		const auto& B=Banks[Inlet+Step+1];
		auto Matches=[&](uint32 Index,FVector Expected)
		{
			const auto& V=Data.Vertices[Index];
			return FVector(V.X,V.Y,V.Z).Equals(Expected-Up*Depth,.001);
		};
		if (!Matches(Face.A,A.Right) || (I<First+Outlet-Inlet ?
			(!Matches(Face.B,B.Left) || !Matches(Face.C,B.Right)) :
			(!Matches(Face.B,A.Left) || !Matches(Face.C,B.Left)))) return false;
		Data.Tags[I].Reserved|=FireTowerData::ChannelBed;
		S.BedFaces.Add(I);
	}
	UE_LOG(LogTemp,Display,TEXT("ExpansionCulvert %s FC-%04u flowRows=%d head=%.3f tail=%.3f underside=%.2f bed=%d"),
		*S.Key,S.Road,Count,Water[Inlet].Z,Water[Outlet].Z,S.Air(.5),Beds);
	return true;
}

static bool ReadCulverts(FireTowerData::Mesh& Data,TArray<FSpan>& Parsed,bool Circuit)
{
	static constexpr FDrainSite Sites[]={
		{TEXT("W15"),72,3855.7055,3845.,3868.,1.}, {TEXT("W20"),79,396.1481,390.,402.,1.},
		{TEXT("W19"),79,8625.9992,8621.,8631.,1.}, {TEXT("W03"),4,2648.7868,2643.,2654.,.86},
		{TEXT("W16"),75,1443.5281,1435.,1452.,.92},
		{TEXT("W17"),76,2302.67,2297.,2308.,.92},
        {TEXT("W06"),12,1180.0436,1174.,1186.,.92},
        {TEXT("W21"),80,511.4807,506.,517.,.92}};
	TArray<FString> Rows;
	const auto* R=Saddle::ByRoad(72);
	if (!FFileHelper::LoadFileToStringArray(Rows,*(Saddle::Directory()/TEXT("Culverts.txt"))))
		return !Circuit && (!R || R->Length<3845.);
	int32 Cursor=0,Tail=0;
	for (const auto& Site:Sites)
	{
		if (Site.Road==12 && !FParse::Param(FCommandLine::Get(),TEXT("WestBank01"))) break;
        if (Site.Road==76 && !Saddle::ByRoad(76)) break;
		if (Site.Road==75 && !Saddle::ByRoad(7)) break;
		if (!ReadCulvert(Data,Parsed,Site,Rows,Cursor,Tail))
		{
			UE_LOG(LogTemp,Error,TEXT("Invalid culvert %s near line %d"),Site.Key,Cursor);
			return false;
		}
		if (!Circuit) break;
	}
	return Cursor==Rows.Num() && int64(Tail)==int64(Data.Faces.size());
}
