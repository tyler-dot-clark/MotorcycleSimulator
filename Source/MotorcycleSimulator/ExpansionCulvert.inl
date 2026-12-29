// Optional FC-0072 trial only. Coordinates in ESU metres, in the direction
// of flow. The bed in Surface.bin remains contact authority. The box is
// a hollow extrusion around it, without a second floor at tyre height.
static bool ReadCulvert(FireTowerData::Mesh& Data,TArray<FSpan>& Parsed)
{
	const FString Path=Saddle::Directory()/TEXT("Culverts.txt");
	TArray<FString> Rows,Fields;
	const auto* R=Saddle::ByRoad(72);
	if (!FFileHelper::LoadFileToStringArray(Rows,*Path))
		return !R || R->Length<3845.;
	if (!R || Rows.IsEmpty() || Rows[0].ParseIntoArrayWS(Fields)!=13 || Fields[0]!=TEXT("W15")) return false;
	FSpan& S=Parsed.AddDefaulted_GetRef();
	S.Key=Fields[0];
	int32 Count=0,Inlet=0,Outlet=0,First=0,Beds=0;
	double Station=0.,Wet=0.,Depth=0.,Cover=0.;
	if (!LexTryParseString(S.Road,*Fields[1]) || S.Road!=R->Road ||
		!LexTryParseString(Station,*Fields[2]) || !LexTryParseString(S.Start,*Fields[3]) ||
		!LexTryParseString(S.Stop,*Fields[4]) || !LexTryParseString(Count,*Fields[5]) ||
		!LexTryParseString(Wet,*Fields[6]) || !LexTryParseString(Depth,*Fields[7]) ||
		!LexTryParseString(Cover,*Fields[8]) || !LexTryParseString(Inlet,*Fields[9]) ||
		!LexTryParseString(Outlet,*Fields[10]) || !LexTryParseString(First,*Fields[11]) ||
		!LexTryParseString(Beds,*Fields[12]) || !(S.Start<Station && Station<S.Stop && S.Stop<R->Length) ||
		!(Wet>1. && Wet<2. && Depth>.1 && Depth<.6 && Cover>=.56) ||
		Count!=Rows.Num()-1 || Inlet<1 || Outlet>=Count-1 || Outlet<=Inlet ||
		First<=0 || Beds<=0 || int64(First)+Beds!=int64(Data.Faces.size())) return false;
	TArray<FVector> Water;
	for (int32 I=0;I<Count;++I)
	{
		auto& A=Water.AddDefaulted_GetRef();
		if (Rows[I+1].ParseIntoArrayWS(Fields)!=3 || !LexTryParseString(A.X,*Fields[0]) ||
			!LexTryParseString(A.Y,*Fields[1]) || !LexTryParseString(A.Z,*Fields[2]) ||
			A.ContainsNaN() || A.GetAbsMax()>20000. || (I && Water[I-1].Z<A.Z)) return false;
	}
	constexpr double Wall=.18,Roof=1.,Air=.8,Slab=.15;
	const FVector Up(0.,0.,1.);
	auto Axis=[&](int32 I)
	{
		const FVector T=(Water[FMath::Min(I+1,Count-1)]-Water[FMath::Max(I-1,0)]).GetSafeNormal2D();
		return FVector(-T.Y,T.X,0.);
	};
	auto Quad=[](TArray<FTriangle>& Batch,FVector A,FVector B,FVector C,FVector D,bool Reverse=false)
	{
		if (Reverse) Swap(B,D);
		Batch.Add(FTriangle{A,B,C});
		Batch.Add(FTriangle{A,C,D});
	};
	FBox Box(ForceInit);
	for (int32 I=0;I<Count;++I)
	{
		const FVector A=Water[I],N=Axis(I);
		S.WetBounds+=A-N*Wet;
		S.WetBounds+=A+N*Wet;
		if (I>=Inlet && I<=Outlet)
		{
			Box+=A-N*(Wet+Wall);
			Box+=A+N*(Wet+Wall);
			S.Sections.Add(FSection{A+N*Wet,A-N*Wet});
			if (I==Inlet || I==Outlet)
			{
				const FVector L=A-N*(Wet+Wall),H=A+N*(Wet+Wall);
				Quad(S.Seats,L+Up*Air,H+Up*Air,H+Up*Roof,L+Up*Roof,I==Inlet);
				for (double Sign:{-1.,1.})
				{
					const FVector Inner=A+N*(Sign*Wet),Outer=Inner+N*(Sign*Wall);
					Quad(S.Seats,Inner-Up*(Depth+Slab),Outer-Up*(Depth+Slab),
						Outer+Up*Air,Inner+Up*Air,(I==Inlet)==(Sign>0.));
				}
			}
		}
		if (I+1==Count) break;
		const FVector B=Water[I+1],O=Axis(I+1);
		// Preserve the original ENU floor diagonal after the flip into
		// ESU. The opposite diagonal can change depth at a descending bend.
		Quad(S.Water,A+N*Wet,A-N*Wet,B-O*Wet,B+O*Wet);
		if (I<Inlet || I>=Outlet) continue;
		Quad(S.Soffit,A+N*Wet+Up*Air,A-N*Wet+Up*Air,B-O*Wet+Up*Air,B+O*Wet+Up*Air);
		const double Outer=Wet+Wall;
		Quad(S.Seats,A+N*Outer+Up*Roof,A-N*Outer+Up*Roof,B-O*Outer+Up*Roof,B+O*Outer+Up*Roof);
		for (double Sign:{-1.,1.})
		{
			const FVector L=A+N*(Sign*Wet),H=B+O*(Sign*Wet);
			const FVector J=A+N*(Sign*Outer),K=B+O*(Sign*Outer);
			Quad(S.Protection,L-Up*(Depth+Slab),H-Up*(Depth+Slab),H+Up*Air,L+Up*Air,Sign<0.);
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
		Data.Tags[I].Reserved|=FireTowerData::ChannelBed;
		S.BedFaces.Add(I);
	}
	UE_LOG(LogTemp,Display,TEXT("ExpansionCulvert W15 FC-0072 flowRows=%d head=%.3f tail=%.3f underside=%.2f bed=%d"),
		Count,Water[Inlet].Z,Water[Outlet].Z,Air,Beds);
	return true;
}
