// Fine, unshadowed tapered leaves. ValleyGrass supplies upward normals,
// UV2 role and a per-instance fade. No alpha atlas or broad intersecting cards.
static void PlantCutGrass(FFlintScene& S,const FGuard& Reservations)
{
	const auto& M=FireTower::Data();
    const bool bParishClip=FParse::Param(FCommandLine::Get(),TEXT("GapCombined"));
    int32 ParishCount=0;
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

    // Replanted ground uses the same streaming and blade meshes as the verge.
    if (FParse::Param(FCommandLine::Get(),TEXT("Town02")))
    {
        TArray<uint8> Bytes;
        if (FFileHelper::LoadFileToArray(Bytes,*(Saddle::Directory()/(FParse::Param(FCommandLine::Get(),TEXT("Town03")) ? TEXT("Town03/Grass.bin") : TEXT("Town02/Grass.bin")))) && Bytes.Num()%12==0)
        {
            for (int32 I=0;I<Bytes.Num();I+=12)
            {
                FVector3f Root;
                FMemory::Memcpy(&Root,Bytes.GetData()+I,12);
                FRandomStream R(int32(SeedAt(701,Root.X,Root.Y)));
                const FQuat Turn(FVector::UpVector,R.FRand()*6.283);
                const double W=R.FRandRange(.77f,1.28f);
                Queue(S,Forms[R.RandRange(0,1)],FTransform(Turn,FVector(Root),FVector(W,W,W*.85)),ETier::Blades);
            }
            UE_LOG(LogTemp,Display,TEXT("Town02 replanted clumps=%d"),Bytes.Num()/12);
        }
    }
	// Fence openings and buildings are already reserved. Use exact edge
	// distances for traffic surfaces, not the broad tuft AABB guard.
	TMap<FIntPoint,TArray<int32>> Blocked;
	auto Cell=[](double V){return FMath::FloorToInt32(V/2.);};
	int32 FaceIndex=-1;
	const bool SignedCrops=FParse::Param(FCommandLine::Get(),TEXT("ValleyLife"));
    auto Free=[SignedCrops](uint8 Use){return Use<=1 || (!SignedCrops && Use==5);};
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
				if (ValleyLand::Use(X,Y) || !Reservations.Clear(X,Y) || (Saddle::LivingCounty() &&
                    (Saddle::LivingUse(X,Y)>=(SignedCrops ? 1 : 7) || Saddle::OnPrivateDrive(X,Y)))) continue;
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
				// Keep the first 15 m of the far leg and the entire shared
                // junction unchanged. The west verge runs down to the parish green.
                double Trim=0.;
                if (bParishClip && D<4.7 && (Road.Road==67 || Road.Road==25 || Road.Road==24))
                {
                    const double Station=FMath::Lerp(A.S,B.S,T)-Road.Begin;
                    if (Road.Road==67)
                        Trim=FMath::SmoothStep(315.,323.,Station)*(1.-FMath::SmoothStep(398.,405.,Station));
                    else if (Road.Road==25)
                        Trim=FMath::SmoothStep(15.,21.,Station)*(1.-FMath::SmoothStep(65.,95.,Station));
                    else if (-A.TY*Side<0.)
                        Trim=FMath::SmoothStep(15.,30.,Station)*(1.-FMath::SmoothStep(223.,238.,Station));
                    Trim*=1.-FMath::SmoothStep(1.85,4.7,D);
                    if (Trim>0.) ++ParishCount;
                }
                Queue(S,Forms[Kind+(Run ? 3:0)],FTransform(Turn,FVector(X,Y,H.Z),FVector(Width,Width,Height*(1.-.55*Trim))),ETier::Blades);
				LongRange+=Run;
				++Total; Low+=Moist>.5; Cut+=Hay;
			}
		}
	}
	// The fine roadside strip runs out across the field even when looking
	// sideways. Carry a much cheaper clumped silhouette onto open, gentle
	// land using the existing 205 m detail pages and blade material.
	if (FParse::Param(FCommandLine::Get(),TEXT("Graphics01")))
	{
		FPlant Tufts[]={FPlant(TEXT("ValleyGrassClipFieldGreen"),911),FPlant(TEXT("ValleyGrassClipFieldDry"),912)};
		for (int32 K=0;K<2;++K)
		{
			auto& Shape=Tufts[K];
			for (int32 I=0;I<8;++I)
			{
				const FVector Root=Horizontal(2.4*I+Shape.Range(-.38,.38))*(.32*FMath::Sqrt((I+.5)/8.));
				const double Twist=Shape.Range(0.,6.283);
				for (int32 J=0;J<2;++J)
				{
					const FVector D=Horizontal(Twist+1.57*J);
					const FVector W=FVector::CrossProduct(Up,D)*Shape.Range(.031,.067);
					const FVector Base=Root-Up*.024;
					const FVector Tip=Root+D*Shape.Range(.034,.081)+Up*Shape.Range(.075,.182);
					FLinearColor Tint=K ? FLinearColor(.269f,.24f,.091f) : FLinearColor(.133f,.194f,.055f);
					Tint*=float(Shape.Range(.78,1.33));
					auto Dark=Tint*.36f;
					Dark.A=Tint.A=.32f;
					Shape.Points.Append({Base-W,Base+W,Tip});
					Shape.Colors.Append({Dark,Dark,Tint});
				}
			}
		}
		// Visit a coarse grid once for all road segments. The minimum distance
		// avoids doubled patches or grass intruding at crossings and curves.
		constexpr int32 Span=5;
		constexpr double Stride=1.68,Block=Span*Stride;
		TMap<FIntPoint,float> Blocks;
		for (const auto& Road:Saddle::Roads())
		{
			double Next=-1.;
			for (uint32 I=0;I<Road.Count;++I)
			{
				const auto& A=M.Samples[Road.First+I];
				if (A.S<Next && I+1<Road.Count) continue;
				Next=A.S+5.;
				const int32 U=FMath::FloorToInt32(A.X/Block),V=FMath::FloorToInt32(A.Y/Block);
				for (int32 X=U-23;X<=U+23;++X)
				for (int32 Y=V-23;Y<=V+23;++Y)
				{
					const double Distance=FMath::Sqrt(FMath::Square((X+.5)*Block-A.X)+FMath::Square((Y+.5)*Block-A.Y))-Road.HalfWidth;
					if (Distance>182.) continue;
					float& Closest=Blocks.FindOrAdd(FIntPoint(X,Y),200.f);
					Closest=FMath::Min(Closest,float(Distance));
				}
			}
		}
		int32 Clumps=0;
		for (const auto& Pair:Blocks)
		{
			const double D=Pair.Value;
			const double Cover=FMath::SmoothStep(12.,30.,D)*(1.-FMath::SmoothStep(154.,182.,D));
			if (Cover<=0.) continue;
			for (int32 I=0;I<Span*Span;++I)
			{
				const int32 U=Span*Pair.Key.X+I%Span,V=Span*Pair.Key.Y+I/Span;
				FRandomStream R{int32(SeedAt(0x67726173,U,V))};
				const double X=(U+R.FRandRange(.03f,.97f))*Stride,Y=(V+R.FRandRange(.03f,.97f))*Stride;
				const double Swath=.5+.26*FMath::Sin(.42*X+.19*Y)+.24*FMath::Cos(.15*Y-.09*X);
				const uint8 Holding=ValleyLand::Use(X,Y);
                if (R.FRand()>=Cover*(.42+.56*Swath) || Holding>=(SignedCrops ? 2 : 4) || !Reservations.Clear(X,Y) || (Saddle::LivingCounty() &&
                    (Saddle::LivingUse(X,Y)>=(SignedCrops ? 1 : 7) || Saddle::OnPrivateDrive(X,Y)))) continue;
				FireTowerData::Hit H;
				if (!M.Query(X,Y,H) || H.Kind || H.NZ<.97 || Radius(X,Y)<.46) continue;
				const auto& F=M.Faces[H.FaceIndex];
				if (Holding!=3 && (!Free(Saddle::Cover(F.A)) || !Free(Saddle::Cover(F.B)) || !Free(Saddle::Cover(F.C)))) continue;
				const bool Straw=Holding==2;
                const int32 Kind=R.FRand()<(Straw ? .38+.26*Swath : Holding ? .06+.11*Swath : .09+.28*Swath) ? 1 : 0;
				const FQuat Turn=FRotationMatrix::MakeFromZX(FVector(H.NX,H.NY,H.NZ),Horizontal(R.FRand()*6.283)).ToQuat();
				const double Height=(.61+.65*Swath)*R.FRandRange(.72f,1.24f)*(Straw ? .40 : Holding==1 ? .48 : Holding==3 ? .98 : 1.);
				Queue(S,Tufts[Kind],FTransform(Turn,FVector(X,Y,H.Z),FVector(1.,1.,Height)),ETier::Litter);
				++Clumps;
			}
		}
		if (bParishClip) UE_LOG(LogTemp,Display,TEXT("GapWoods parish existing grass clipped=%d"),ParishCount);
    UE_LOG(LogTemp,Display,TEXT("G01 field clumps=%d detail blocks=%d"),Clumps,Blocks.Num());
	}
	UE_LOG(LogTemp,Display,TEXT("Roadside clipped patches=%d drainage=%d stubble=%d extended=%d"),Total,Low,Cut,LongRange);
}
