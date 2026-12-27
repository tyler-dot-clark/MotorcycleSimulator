// Included by SaddleWoods. Render-only additions to the existing nursery.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
namespace Farm3ECover
{
	static uint32 SeedAt(uint32 Owner,double X,double Y)
	{
		uint32 H=Owner ^ (uint32(FMath::RoundToInt(X*100.))*0x85ebca6bu)
			^ (uint32(FMath::RoundToInt(Y*100.))*0xc2b2ae35u);
		H=(H^(H>>16))*0x7feb352du;
		H=(H^(H>>15))*0x846ca68bu;
		return H^(H>>16);
	}

	// Only the far, unsplit stand. Vary the original envelope inward so
	// protected reveals never lose space. Keep roots, species and density.
	static FVector Silhouette(const FSite& Row,double Width,double Height)
	{
		const uint32 Key=SeedAt(0x776f6f64u+Row.Code,Row.X,Row.Y);
		return {Width*(1.-(Key&15)*.009),Width*(1.-((Key>>4)&15)*.009),
			Height*(1.-((Key>>8)&15)*.007)};
	}

	// Grass uses the normal County two-sided shader and per-instance fade.
	// Broad curved leaves amongst thin stems break up highlights in low sun.
	static void Grow(FPlant& Tuft,FLinearColor Color,bool Cut)
	{
		for (int32 I=0;I<(Cut ? 21:16);++I)
		{
			const FVector D=Horizontal(I*2.39996);
			const FVector Wing(-D.Y,D.X,0.);
			const FVector Root=D*Tuft.Range(.01,.22)-Up*.025;
			const FVector W=Wing*Tuft.Range(.006,Cut ? .013:.019);
			const FVector Tip=Root+D*Tuft.Range(.01,Cut ? .045:.124)+
				Up*Tuft.Range(.063,Cut ? .122:.327);
			const auto Tint=Color*float(Tuft.Range(.72,1.16));
			if (Cut || I%2)
				Tuft.Triangle(Root-W,Root+W,Tip,Tint*.82f,1.21f);
			else
			{
				const FVector Bend=Root*.41+Tip*.59+Up*.036;
				Tuft.Triangle(Root-W,Root+W,Bend+W*.58,Tint*.69f);
				Tuft.Triangle(Root-W,Bend+W*.58,Bend-W*.58,Tint*.82f);
				Tuft.Triangle(Bend-W*.58,Bend+W*.58,Tip,Tint);
			}
		}
		CountyGroves::Classify(Tuft,true);
	}

	// Conservative planar keep-outs built once, before streaming. The same
	// exclusion participates in each bucket it overlaps, including its halo.
	struct FGuard
	{
		struct FRect {double X,Y,DX,DY;};
		TMap<FIntPoint,TArray<FRect>> Blocks;
		static int32 Key(double M) { return FMath::FloorToInt32(M/5.); }
		void Add(double X,double Y,double DX,double DY)
		{
			// .8 m includes the entire largest scaled tuft even on a bank.
			const FRect Box{X,Y,DX+.8,DY+.8};
			for (int32 I=Key(X-Box.DX);I<=Key(X+Box.DX);++I)
				for (int32 J=Key(Y-Box.DY);J<=Key(Y+Box.DY);++J)
					Blocks.FindOrAdd(FIntPoint(I,J)).Add(Box);
		}
		bool Clear(double X,double Y) const
		{
			if (const auto* Bucket=Blocks.Find(FIntPoint(Key(X),Key(Y))))
				for (const FRect& Box:*Bucket)
					if (FMath::Abs(X-Box.X)<=Box.DX && FMath::Abs(Y-Box.Y)<=Box.DY) return false;
			return true;
		}
	};

	// Skip unknown revisions rather than inferring uses from colour. The
	// owner switch validates the accepted input manifest before entry.
	static void Populate(FFlintScene& S,const TArray<uint8>& Bytes,uint32 Count)
	{
		const auto& Land=FireTower::Data();
		FGuard Guard;
		TArray<TArray<double>> Rails;
		auto Read=[](const TCHAR* File,int32 Fields,TArray<TArray<double>>& Rows)
		{
			TArray<FString> Lines;
			Rows.Reset();
			if (!FFileHelper::LoadFileToStringArray(Lines,*(Saddle::Directory()/File))) return false;
			for (const auto& Line:Lines)
			{
				TArray<FString> Parts;
				if (Line.ParseIntoArrayWS(Parts)!=Fields) return false;
				auto& Row=Rows.AddDefaulted_GetRef();
				for (const auto& Part:Parts) Row.Add(FCString::Atod(*Part));
			}
			return !Rows.IsEmpty();
		};
		TArray<TArray<double>> Sites,Water,Buildings,Fixtures;
		if (!Read(TEXT("RiverDetails.txt"),5,Fixtures) || !Read(TEXT("FarmSites.txt"),6,Sites)
			|| !Read(TEXT("Water.txt"),7,Water) || !Read(TEXT("Paddles.txt"),7,Buildings))
		{
			UE_LOG(LogTemp,Warning,TEXT("Farm3E cover fallback: missing reservation data"));
			return;
		}
		for (const auto& Row:Water)
			Guard.Add(Row[2],Row[3],Row[5]*.5+1.5,Row[5]*.5+1.5);
		for (const auto& Row:Buildings)
		{
			const double Radius=FMath::Sqrt(Row[5]*Row[5]+Row[6]*Row[6])*.5;
			Guard.Add(Row[1],Row[2],Radius,Radius);
		}
		for (const auto& Row:Fixtures)
		{
			if (Row[0]==2. || Row[0]==3.) Rails.Add(Row);
			const double Radius=Row[0]==4. ? Row[4]*.74:.12;
			Guard.Add(Row[1],Row[2],Radius,Radius);
		}
		for (const auto& Row:Sites)
		{
			const int32 Type=int32(Row[0]);
			if (Type==8 || Type==9)
			{
				const double Side=Type==8 ? 1.:-1.;
				if (Type==8)
				{
					// Midpoint of the 7.6 m opening, plus the open 2.96 m
					// gate leaf on the positive wing along the private track.
					Guard.Add(Row[1]+Row[5]*3.8,Row[2]-Row[4]*3.8,3.2,3.2);
					Guard.Add(Row[1]+Row[4]*1.48,Row[2]+Row[5]*1.48,
						FMath::Abs(Row[4])*1.48+.24,FMath::Abs(Row[5])*1.48+.24);
				}
				// Only the fixed outward wing. Preserve the gate opening.
				Rails.Add(TArray<double>{3.,Row[1]-Side*Row[5]*1.54,Row[2]+Side*Row[4]*1.54,
					FMath::RadiansToDegrees(FMath::Atan2(Side*Row[4],-Side*Row[5])),1.});
			}
			const double Radius=Type<=3 ? 13.:Type>=10 ? 5.:.38;
			Guard.Add(Row[1],Row[2],Radius,Radius);
		}
		int32 Distant=0;
		for (uint32 I=0;I<Count;++I)
		{
			FSite Row;
			FMemory::Memcpy(&Row,Bytes.GetData()+12+I*sizeof(FSite),sizeof(Row));
			if (Row.Code>=32) continue;
			const double R=FMath::Max(.32,double(Row.Radius)*.08);
			Guard.Add(Row.X,Row.Y,R,R);
			if (Row.Distance>45. && !Saddle::IsShadeTree(Row.X,Row.Y)) ++Distant;
		}

		// Test the complete swept face, not just the tyre contact at a candidate
		// pivot. Protect shoulder, apron paving, carry, pads and private tracks.
		// Includes every Yard07 lane, patch and yard face covering the trailer
		// envelope verified by test_paddles.trailer.
		for (const auto& Face:Land.Faces)
		{
			if (!Face.Kind) continue;
			const auto& A=Land.Vertices[Face.A];
			const auto& B=Land.Vertices[Face.B];
			const auto& C=Land.Vertices[Face.C];
			const double X=FMath::Min3(A.X,B.X,C.X), Y=FMath::Min3(A.Y,B.Y,C.Y);
			const double DX=(FMath::Max3(A.X,B.X,C.X)-X)*.5, DY=(FMath::Max3(A.Y,B.Y,C.Y)-Y)*.5;
			const double Tail=!Land.Tags.empty() && Face.Kind==2 ? .62:.05;
			Guard.Add(X+DX,Y+DY,DX+Tail,DY+Tail);
		}

		FPlant Leaf(TEXT("ValleyGrassFarmLeaf"),40750),Dry(TEXT("ValleyGrassFarmDry"),40751),
			Cut(TEXT("ValleyGrassFarmCut"),40752);
		Grow(Leaf,{.091f,.173f,.029f},false);
		Grow(Dry,{.268f,.206f,.061f},false);
		Grow(Cut,{.351f,.296f,.104f},true);
		uint32 Digest=0;
		int32 GreenCount=0,DryCount=0,CutCount=0;
		TSet<FIntPoint> Occupied,Pages;
		auto Scatter=[&](double X,double Y,uint32 Salt,bool Hay,bool Verge)
		{
			if (!Guard.Clear(X,Y)) return;
			FireTowerData::Hit H;
			if (!Land.Query(X,Y,H) || H.Kind!=0 || H.NZ<.9) return;
			const auto& F=Land.Faces[H.FaceIndex];
			for (uint32 Id:{F.A,F.B,F.C})
			{
				const uint8 Use=Saddle::Cover(Id);
				if (Hay ? Use!=5 : Use>2) return;
			}
			const FIntPoint Cell(FMath::FloorToInt32(X*4.),FMath::FloorToInt32(Y*4.));
			if (Occupied.Contains(Cell)) return;
			Occupied.Add(Cell);
			const uint32 Seed=SeedAt(Salt,X,Y);
			FRandomStream Dice{int32(Seed ^ 0x50617374u)};
			const double Phase=.5+.24*FMath::Cos(.29*X+.09*Y)+.26*FMath::Sin(.043*X-.19*Y);
			const bool Ripe=Dice.FRand()<.09+Phase*.56;
			const double Size=.61+.58*Dice.FRand();
			const double Height=Size*(Verge ? .46+.47*Phase : .86+.42*Phase);
			const auto Rot=FRotationMatrix::MakeFromZX(FVector(H.NX,H.NY,H.NZ),Horizontal(Dice.FRand()*UE_TWO_PI));
			const FVector At(X,Y,H.Z);
			Queue(S,Hay ? Cut:Ripe ? Dry:Leaf,FTransform(Rot.Rotator(),At,FVector(Size,Size,Height)));
			if (Hay) ++CutCount;
			else if (Ripe) ++DryCount;
			else ++GreenCount;
			Pages.Add(FIntPoint(FMath::FloorToInt32(X/DetailM),FMath::FloorToInt32(Y/DetailM)));
			Digest^=SeedAt(Seed+uint32(Ripe),H.Z,Height);
		};
		for (const auto& Road:Saddle::Roads())
		{
			const int32 Before=GreenCount+DryCount;
			for (uint32 I=0;I<Road.Count;++I)
			{
				const auto& A=Land.Samples[Road.First+I];
				const double End=FMath::Min(A.S-Road.Begin,Road.End-A.S);
				for (double Side:{1.,-1.})
				{
					const uint32 Owner=Road.SourceId*7507u+(Side>0. ? 1u:2u);
					FRandomStream Dice{int32(SeedAt(Owner,A.X,A.Y))};
					const double Band=.51+.24*FMath::Sin(A.X*.27+A.Y*.18+Side)
						+.22*FMath::Sin(A.Y*.73-A.X*.47+Side*2.);
					if (Dice.FRand()>Band*FMath::SmoothStep(4.,20.,End)) continue;
					const double Gap=Road.HalfWidth+Dice.FRandRange(1.47f,4.8f);
					const int32 N=7+Dice.RandRange(0,11);
					for (int32 J=0;J<N;++J)
					{
						const double Along=Dice.FRandRange(-1.56f,1.56f);
						const double Out=Side*(Gap+Dice.FRandRange(-.65f,.65f));
						Scatter(A.X+A.TX*Along-A.TY*Out,A.Y+A.TY*Along+A.TX*Out,Owner,false,true);
					}
				}
			}
			UE_LOG(LogTemp,Display,TEXT("Farm3E verge road=%u owner=%s tufts=%d"),
				Road.Road,*Road.SegmentKey,GreenCount+DryCount-Before);
		}

		const int32 EdgeStart=GreenCount+DryCount;
		for (const auto& Row:Rails)
		{
			const FVector T=Horizontal(FMath::DegreesToRadians(Row[3]));
			FRandomStream Dice{int32(SeedAt(731,Row[1],Row[2]))};
			for (int32 J=0;J<74;++J)
			{
				const double Along=Dice.FRandRange(-1.25f,1.25f), Out=Dice.FRandRange(-.78f,.78f);
				Scatter(Row[1]+T.X*Along-T.Y*Out,Row[2]+T.Y*Along+T.X*Out,731,false,false);
			}
		}
		// One jittered proposal per half-metre in verified harvested ground.
		// Rasterize only cells touching this cover, independent of triangle size.
		TSet<FIntPoint> HayCells;
		for (const auto& F:Land.Faces)
		{
			if (F.Kind || Saddle::Cover(F.A)!=5 || Saddle::Cover(F.B)!=5 || Saddle::Cover(F.C)!=5) continue;
			const auto& A=Land.Vertices[F.A];
			const auto& B=Land.Vertices[F.B];
			const auto& C=Land.Vertices[F.C];
			for (int32 I=FMath::FloorToInt32(FMath::Min3(A.X,B.X,C.X)*2.);I<=FMath::Max3(A.X,B.X,C.X)*2.;++I)
				for (int32 J=FMath::FloorToInt32(FMath::Min3(A.Y,B.Y,C.Y)*2.);J<=FMath::Max3(A.Y,B.Y,C.Y)*2.;++J)
					HayCells.Add(FIntPoint(I,J));
		}
		for (FIntPoint Cell:HayCells)
		{
			FRandomStream Dice{int32(SeedAt(40750,Cell.X,Cell.Y))};
			const double X=(Cell.X+Dice.FRand())*.5,Y=(Cell.Y+Dice.FRand())*.5;
			if (Dice.FRand()<.69+.13*FMath::Sin(X*.36+FMath::Sin(Y*.23))+.12*FMath::Sin(X*.53-Y*.46))
				Scatter(X,Y,40750,true,false);
		}
		UE_LOG(LogTemp,Display,TEXT("Farm3E cover green=%d dry=%d fence=%d hay=%d pages=%d farCandidates=%d digest=%08x"),
			GreenCount,DryCount,GreenCount+DryCount-EdgeStart,CutCount,Pages.Num(),Distant,Digest);
	}
}
#endif
