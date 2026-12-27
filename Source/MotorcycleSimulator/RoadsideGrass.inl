// Fine, unshadowed tapered leaves. ValleyGrass supplies upward normals,
// UV2 role and a per-instance fade. No alpha atlas or broad intersecting cards.
static void PlantCutGrass(FFlintScene& S,const FGuard& Reservations)
{
	const auto& M=FireTower::Data();
	FPlant Forms[]={FPlant(TEXT("ValleyGrassClipSpring"),802),FPlant(TEXT("ValleyGrassClipMeadow"),803),
		FPlant(TEXT("ValleyGrassClipStraw"),804),FPlant(TEXT("ValleyGrassClipRunSpring"),805),
		FPlant(TEXT("ValleyGrassClipRunMeadow"),806),FPlant(TEXT("ValleyGrassClipRunStraw"),807)};
	for (int32 K=0;K<6;++K)
	{
		auto& Shape=Forms[K];
		const int32 Roots=K>=3 ? 23 : 46;
		for (int32 I=0;I<Roots;++I)
		{
			const FVector Root=Horizontal(2.4*I+Shape.Range(-.32,.32))*(.305*FMath::Sqrt((I+.5)/Roots));
			const double Twist=Shape.Range(0.,6.283);
			for (int32 J=0;J<3;++J)
			{
				const FVector D=Horizontal(Twist+2.1*J);
				const FVector W=FVector::CrossProduct(Up,D)*Shape.Range(.005,.011)*(K>=3 ? 1.38 : 1.);
				const FVector Base=Root+D*.009-Up*.012;
				const FVector Tip=Root+D*Shape.Range(.021,.058)+Up*Shape.Range(.049,.095);
				FLinearColor Tint=K%3==2 ? FLinearColor(.41f,.33f,.128f) : K%3==1 ?
					FLinearColor(.20f,.245f,.081f) : FLinearColor(.103f,.177f,.047f);
				Tint*=float(Shape.Range(.65,1.3));
				auto Dark=Tint*.30f;
				Dark.A=Tint.A=.32f;
				Shape.Points.Append({Base-W,Base+W,Tip});
				Shape.Colors.Append({Dark,Dark,Tint});
			}
		}
	}

	// Fence openings and buildings are already reserved. Use exact edge
	// distances for traffic surfaces, not the broad tuft AABB guard.
	TMap<FIntPoint,TArray<int32>> Blocked;
	auto Cell=[](double V){return FMath::FloorToInt32(V/2.);};
	int32 FaceIndex=-1;
	auto Free=[](uint8 Use){return Use<=1 || Use==5;};
	for (const auto& F:M.Faces)
	{
		++FaceIndex;
		if (!F.Kind && Free(Saddle::Cover(F.A)) && Free(Saddle::Cover(F.B)) && Free(Saddle::Cover(F.C))) continue;
		const auto& A=M.Vertices[F.A]; const auto& B=M.Vertices[F.B]; const auto& C=M.Vertices[F.C];
		for (int32 X=Cell(FMath::Min3(A.X,B.X,C.X)-.48);X<=Cell(FMath::Max3(A.X,B.X,C.X)+.48);++X)
			for (int32 Y=Cell(FMath::Min3(A.Y,B.Y,C.Y)-.48);Y<=Cell(FMath::Max3(A.Y,B.Y,C.Y)+.48);++Y)
				Blocked.FindOrAdd(FIntPoint(X,Y)).Add(FaceIndex);
	}
	auto Radius=[&](double X,double Y)
	{
		double Best=.48*.48;
		if (auto* Faces=Blocked.Find(FIntPoint(Cell(X),Cell(Y))))
			for (int32 Index:*Faces)
			{
				const auto& F=M.Faces[Index];
				uint32 Last=F.C;
				for (uint32 Id:{F.A,F.B,F.C})
				{
					const auto& A=M.Vertices[Last]; const auto& B=M.Vertices[Id];
					const FVector2D P(X-A.X,Y-A.Y),D(B.X-A.X,B.Y-A.Y);
					const double T=FMath::Clamp((P|D)/FMath::Max(1.e-10,D.SizeSquared()),0.,1.);
					Best=FMath::Min(Best,(P-D*T).SizeSquared());
					Last=Id;
				}
			}
		return FMath::Sqrt(Best);
	};
	int32 Total=0,Low=0,Cut=0,LongRange=0;
	TSet<FIntPoint> Cells;
	// Build a bounded strip along the authored axes. Ownership and offsets
	// are stable in world metres even at a bend or shared junction.
	for (const auto& Road:Saddle::Roads())
	{
		for (uint32 I=1;I<Road.Count;++I)
		{
			const auto& A=M.Samples[Road.First+I-1]; const auto& B=M.Samples[Road.First+I];
			const double Step=.38;
			const int32 Div=FMath::Max(1,FMath::CeilToInt((B.S-A.S)/Step));
			for (int32 J=0;J<Div;++J)
			for (double Side:{-1.,1.})
			for (int32 K=0;K<98;++K)
			{
				const double T=double(J)/Div;
				const double D=K*Step;
				const double Offset=Side*(Road.HalfWidth+D);
				const int32 U=FMath::FloorToInt32((FMath::Lerp(A.X,B.X,T)-A.TY*Offset)/Step);
				const int32 V=FMath::FloorToInt32((FMath::Lerp(A.Y,B.Y,T)+A.TX*Offset)/Step);
				bool Seen=false;
				Cells.Add(FIntPoint(U,V),&Seen);
				if (Seen) continue;
				FRandomStream R{int32(SeedAt(0x726f6164,U,V))};
				// Two nested density bands, both stationary in the world.
				// Carry a lighter subset through the second 18 m of the cut.
				const double Density=1.-.53*FMath::SmoothStep(5.,18.,D)-.47*FMath::SmoothStep(14.,37.,D);
				if (R.FRand()>=Density) continue;
				const double X=(U+R.FRandRange(.08f,.92f))*Step,Y=(V+R.FRandRange(.08f,.92f))*Step;
				if (!Reservations.Clear(X,Y)) continue;
				FireTowerData::Hit H;
				if (!M.Query(X,Y,H) || H.Kind || H.NZ<.94) continue;
				const auto& F=M.Faces[H.FaceIndex];
				if (!Free(Saddle::Cover(F.A)) || !Free(Saddle::Cover(F.B)) || !Free(Saddle::Cover(F.C))) continue;
				const double Reach=Radius(X,Y);
				if (Reach<.048) continue;
				const double Moist=FMath::SmoothStep(.045,.225,FMath::Lerp(A.Z,B.Z,T)-H.Z)
					*(1.-FMath::SmoothStep(3.5,6.,D));
				const double Swath=.5+.24*FMath::Sin(X*.79+Y*.24)+.26*FMath::Cos(Y*.48-X*.14);
				const bool Hay=Saddle::Cover(F.A)==5 && Saddle::Cover(F.B)==5 && Saddle::Cover(F.C)==5;
				const double Width=FMath::Min(Reach/.38,R.FRandRange(.94f,1.26f));
				const double Height=(Hay ? .74 : .77+.31*Swath+Moist*(.31+.76*Swath))*R.FRandRange(.82f,1.18f);
				const int32 Kind=Hay || R.FRand()<.045*Swath+Moist*.084 ? 2 : R.FRand()<Swath*.77 ? 1:0;
				const FQuat Turn=FRotationMatrix::MakeFromZX(FVector(H.NX,H.NY,H.NZ),Horizontal(R.FRand()*6.283)).ToQuat();
				const bool Run=R.FRand()<.41+.59*FMath::SmoothStep(6.,16.,D);
				Queue(S,Forms[Kind+(Run ? 3:0)],FTransform(Turn,FVector(X,Y,H.Z),FVector(Width,Width,Height)),ETier::Blades);
				LongRange+=Run;
				++Total; Low+=Moist>.5; Cut+=Hay;
			}
		}
	}
	UE_LOG(LogTemp,Display,TEXT("Roadside clipped patches=%d drainage=%d stubble=%d extended=%d"),Total,Low,Cut,LongRange);
}
