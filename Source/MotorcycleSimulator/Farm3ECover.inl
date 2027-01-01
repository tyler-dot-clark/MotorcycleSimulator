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

	#include "Farm3EPlants.inl"

	// Only the far, unsplit stand. Vary the original envelope inward so
	// protected reveals never lose space. Keep roots, species and density.
	static FVector Silhouette(const FSite& Row,double Width,double Height)
	{
		const uint32 Key=SeedAt(0x776f6f64u+Row.Code,Row.X,Row.Y);
		return {Width*(1.-(Key&15)*.009),Width*(1.-((Key>>4)&15)*.009),
			Height*(1.-((Key>>8)&15)*.007)};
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

	#include "RoadsideGrass.inl"
	#include "VegetationVerge.inl"

	// Skip unknown revisions rather than inferring uses from colour. The
	// owner switch validates the accepted input manifest before entry.
	static void Populate(FFlintScene& S,const TArray<uint8>& Bytes,uint32 Count)
	{
		const auto& Land=FireTower::Data();
		FGuard Guard,Canopy;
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
		if (FParse::Param(FCommandLine::Get(),TEXT("Hemingway01")))
        {
            TArray<TArray<double>> Paths;
            if (!Read(FParse::Param(FCommandLine::Get(),TEXT("Access17")) ? (FParse::Param(FCommandLine::Get(),TEXT("Town02")) ? (FParse::Param(FCommandLine::Get(),TEXT("Town03")) ? TEXT("Town03/Reserve.txt") : TEXT("Town02/Reserve.txt")) : TEXT("HR/AccessReserve.txt")) : TEXT("HR/Reserve.txt"),4,Paths) || Paths.Num()>55000)
            {
                UE_LOG(LogTemp,Error,TEXT("Hemingway invalid walk reservations"));
                return;
            }
            // Clip at creation for all detail bands. FGuard already accounts for the scaled tuft radius.
            for (const auto& Row:Paths)
                Guard.Add(Row[0],Row[1],Row[2],Row[3]);
            UE_LOG(LogTemp,Display,TEXT("Hemingway walk reservations=%d"),Paths.Num());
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
			if (Row[0]==2. || Row[0]==3.)
			{
				// Missed mower strips can grow along closed rails. The
				// hinge, gate opening and travel surfaces stay reserved.
				Rails.Add(Row);
				continue;
			}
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
			if (Type==3)
			{
				Guard.Add(Row[1],Row[2],5.5*FMath::Abs(Row[4])+10.7*FMath::Abs(Row[5]),
					5.5*FMath::Abs(Row[5])+10.7*FMath::Abs(Row[4]));
				continue;
			}
			const double Radius=Type<=2 ? 13.:Type>=10 ? 5.:.38;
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
			if (Row.Distance<100.)
				Canopy.Add(Row.X,Row.Y,2.7,2.7);
			if (Row.Distance>45. && !Saddle::IsShadeTree(Row.X,Row.Y)) ++Distant;
		}

		if (Farm3EActive() && Farm3E::Roadside()) PlantCutGrass(S,Guard);

		// Test the complete swept face, not just the tyre contact at a candidate
		// pivot. Protect shoulder, apron paving, carry, pads and private tracks.
		// Includes every Yard07 lane, patch and yard face covering the trailer
		// envelope verified by test_paddles.trailer.
		for (const auto& Face:Land.Faces)
		{
			if (!Face.Kind)
			{
				// Keep the complete footprint out of standing crops and
				// the carry even when a swath straddles a cover boundary.
				auto Protected=[](uint8 Use){return Use==3 || Use==4 || Use==7;};
				if (!Protected(Saddle::Cover(Face.A)) && !Protected(Saddle::Cover(Face.B)) &&
					!Protected(Saddle::Cover(Face.C))) continue;
			}
			const auto& A=Land.Vertices[Face.A];
			const auto& B=Land.Vertices[Face.B];
			const auto& C=Land.Vertices[Face.C];
			const double X=FMath::Min3(A.X,B.X,C.X), Y=FMath::Min3(A.Y,B.Y,C.Y);
			const double DX=(FMath::Max3(A.X,B.X,C.X)-X)*.5, DY=(FMath::Max3(A.Y,B.Y,C.Y)-Y)*.5;
			const double Tail=!Land.Tags.empty() && Face.Kind==2 ? .62:.05;
			Guard.Add(X+DX,Y+DY,DX+Tail,DY+Tail);
		}

		ShadePockets(S,Guard,Bytes,Count);
		FStudyPlants Study;
		// The original county nursery was already queued independently.
		if (!Study.Start(S))
		{
			UE_LOG(LogTemp,Warning,TEXT("Farm3E plant fallback=native"));
			return;
		}
		uint32 Digest=0;
		int32 GreenCount=0,DryCount=0,CutCount=0,Regrowth=0,Borders=0;
		TSet<FIntPoint> Occupied,Pages;
		auto Scatter=[&](double X,double Y,uint32 Salt,bool Hay,bool Verge,bool Fringe=false,bool Border=false)
		{
			// The circle interior is closely mown. Limit this exemption to
            // scatter inside the island. Leave verge plants on the outer bank.
            if (X < -10037. && FMath::Square(X+10060.)+FMath::Square(Y-3690.)<(FParse::Param(FCommandLine::Get(),TEXT("Circle02")) ? 22.9*22.9 : 19.*19.) &&
                FParse::Param(FCommandLine::Get(),TEXT("WestBank01"))) return;
            if (!Guard.Clear(X,Y) || ValleyLand::Use(X,Y)) return;
			FireTowerData::Hit H;
			if (Saddle::LivingCounty() && Saddle::LivingUse(X,Y)>=7) return;
			if (!Land.Query(X,Y,H) || H.Kind!=0 || H.NZ<.9) return;
			const auto& F=Land.Faces[H.FaceIndex];
			bool Yard=false;
			for (uint32 Id:{F.A,F.B,F.C})
			{
				const uint8 Use=Saddle::Cover(Id);
				if (Use==5 && FParse::Param(FCommandLine::Get(),TEXT("ValleyLife"))) return;
                if (Hay ? Use!=5 : (Use>2 && Use!=5 && Use!=6)) return;
				Yard|=Use==6;
			}
			const FIntPoint Cell(FMath::FloorToInt32(X*6.),FMath::FloorToInt32(Y*6.));
			if (Occupied.Contains(Cell)) return;
			const uint32 Seed=SeedAt(Salt,X,Y);
			// AGY is the whole holding, including unpaved ground around
			// the barn. Keep regrowth sparse here. The surveyed equipment
			// circle and every drive already have full-footprint exclusion.
			if (!Border && Yard && (Fringe || Verge) && Seed%100>=43) return;
			FRandomStream Dice{int32(Seed ^ 0x50617374u)};
			const double Phase=.5+.24*FMath::Cos(.29*X+.09*Y)+.26*FMath::Sin(.043*X-.19*Y);
			const bool Shade=!Canopy.Clear(X,Y);
			const bool Ripe=Dice.FRand()<(Border ? .06 : Shade ? .11 : Fringe ? .42:.09+Phase*.33);
			const double Size=.61+.58*Dice.FRand();
			const double Height=Size*(Verge ? .46+.47*Phase : .86+.42*Phase);
			const FVector At(X,Y,H.Z),Normal(H.NX,H.NY,H.NZ);
			if (!Study.Place(At,Normal,Seed,Hay,Verge,Ripe,Shade,Fringe,Phase,Border)) return;
			Occupied.Add(Cell);
			if (Hay) ++CutCount;
			else if (Border) ++Borders;
			else if (Fringe) ++Regrowth;
			else if (Ripe) ++DryCount;
			else ++GreenCount;
			Pages.Add(FIntPoint(FMath::FloorToInt32(X/DetailM),FMath::FloorToInt32(Y/DetailM)));
			Digest^=SeedAt(Seed+uint32(Ripe),H.Z,Height);
		};
		auto Bell=[](FRandomStream& Dice)
		{
			// Bounded bell-shaped offset for the 56 x 22 cm swath groups.
			double B=-3.;
			for (int32 I=0;I<6;++I) B+=Dice.FRand();
			return B*1.41421356237;
		};
		for (const auto& Road:Saddle::Roads())
		{
			Study.Grit(Road);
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
					const int32 N=Dice.RandRange(12,27);
					for (int32 J=0;J<N;++J)
					{
						const double Along=.56*Bell(Dice);
						const double Out=Side*(Gap+.29*Bell(Dice));
						Scatter(A.X+A.TX*Along-A.TY*Out,A.Y+A.TY*Along+A.TX*Out,Owner,false,true);
					}
					// Broken regrowth beyond the shoulder. Independent seeds
					// keep the verge unchanged if the field density is tuned.
					FRandomStream Strip{int32(SeedAt(Owner^32861422u,A.X,A.Y))};
					for (int32 K=0;K<2;++K)
					{
						const double GapM=Road.HalfWidth+Strip.FRandRange(4.f,13.f);
						const int32 Clump=Strip.RandRange(3,9);
						for (int32 J=0;J<Clump;++J)
						{
							const double Along=.56*Bell(Strip);
							const double Out=Side*(GapM+.22*Bell(Strip));
							Scatter(A.X+A.TX*Along-A.TY*Out,A.Y+A.TY*Along+A.TX*Out,Owner^32861422u,false,true,true);
						}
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
			for (int32 J=0;J<98;++J)
			{
				const double Along=Dice.FRandRange(-1.25f,1.25f), Out=.44*Bell(Dice);
				Scatter(Row[1]+T.X*Along-T.Y*Out,Row[2]+T.Y*Along+T.X*Out,731,false,false);
			}
		}
		// Cover missed between the two fence runs, along private gravel
		// entries and around bales. Keep the equipment and yard masks.
		for (const auto& Row:Sites)
		{
			if (Row[0]>3. && Row[0]!=8.) continue;
			const uint32 Owner=SeedAt(32861422u,Row[1],Row[2]);
			FRandomStream Dice{int32(Owner)};
			const double Reach=Row[0]==3. ? 44.:Row[0]==8. ? 15.:28.;
			const int32 Groups=FMath::RoundToInt(Reach*Reach*1.32);
			for (int32 I=0;I<Groups;++I)
			{
				const double DX=Dice.FRandRange(-float(Reach),float(Reach));
				const double DY=Dice.FRandRange(-float(Reach),float(Reach));
				const double Weight=1.-FMath::SmoothStep(Reach*.72,Reach,FMath::Sqrt(DX*DX+DY*DY));
				const double X=Row[1]+DX,Y=Row[2]+DY;
				const double Band=.52+.22*FMath::Sin(Y*2.3+.31*FMath::Sin(X*.7)+X*.16)+.13*FMath::Cos(.3*Y-.4*X);
				if (Dice.FRand()>Weight*(Band+.17)) continue;
				const int32 N=Dice.RandRange(3,9);
				for (int32 J=0;J<N;++J)
				{
					const double East=X+.56*Bell(Dice);
					const double South=Y+.22*Bell(Dice);
					Scatter(East,South,Owner,false,false,true);
				}
			}
		}
		// One jittered proposal per half-metre in verified harvested ground.
		// Rasterize only cells touching this cover, independent of triangle size.
		TSet<FIntPoint> HayCells;
		if (!FParse::Param(FCommandLine::Get(),TEXT("ValleyLife")))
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
		// A mower leaves ragged patches along the occupied side of a gate,
		// barn, drive or equipment pad. Follow the same generated keep-outs
		// as the regular plant pass, without consuming any of its candidates.
		// Proposal radius is in metres. Neither gate nor barn placement
		// depends on a hardcoded location or the order of the site records.
		auto Unmown=[&](double X,double Y,double Reach)
		{
			const uint32 Salt=SeedAt(32861426u,X,Y);
			FRandomStream Dice{int32(Salt)};
			const int32 N=FMath::RoundToInt(Reach*Reach*5.);
			for (int32 I=0;I<N;++I)
			{
				const double DX=Dice.FRandRange(-float(Reach),float(Reach));
				const double DY=Dice.FRandRange(-float(Reach),float(Reach));
				const double PX=X+DX,PY=Y+DY;
				const double Band=.61+.27*FMath::Sin(.65*PX+.09*PY)+.16*FMath::Cos(.85*PY-.14*PX);
				const double Fade=1.-FMath::SmoothStep(.60,1.,FMath::Sqrt(DX*DX+DY*DY)/Reach);
				if (Dice.FRand()>Band*Fade || !Guard.Clear(PX,PY)) continue;
				const double W=1.30+.75*Band;
				if (Guard.Clear(PX-W,PY) && Guard.Clear(PX+W,PY) &&
					Guard.Clear(PX,PY-W) && Guard.Clear(PX,PY+W)) continue;
				for (int32 J=0;J<24;++J)
				{
					const double East=PX+.56*Bell(Dice);
					const double South=PY+.22*Bell(Dice);
					Scatter(East,South,Salt,false,false,true,true);
				}
			}
		};
		for (const auto& Row:Sites)
		{
			if (Row[0]==3.) Unmown(Row[1],Row[2],35.);
			if (Row[0]==8. || Row[0]==9.) Unmown(Row[1],Row[2],9.);
		}
		for (const auto& Row:Rails)
		{
			const FVector T=Horizontal(FMath::DegreesToRadians(Row[3]));
			const uint32 Salt=SeedAt(57203u,Row[1],Row[2]);
			FRandomStream Dice{int32(Salt)};
			for (int32 I=0;I<82;++I)
			{
				const double U=Dice.FRandRange(-1.53f,1.53f),V=.65*Bell(Dice);
				Scatter(Row[1]+T.X*U-T.Y*V,Row[2]+T.Y*U+T.X*V,Salt,false,false,true,true);
			}
		}
		Study.Report();
		UE_LOG(LogTemp,Display,TEXT("Farm3E cover green=%d dry=%d fence=%d hay=%d pages=%d farCandidates=%d digest=%08x regrowth=%d borders=%d"),
			GreenCount,DryCount,GreenCount+DryCount-EdgeStart,CutCount,Pages.Num(),Distant,Digest^Study.Signature,Regrowth,Borders);
	}
}
#endif
