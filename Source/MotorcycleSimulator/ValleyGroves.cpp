#include "Valley.h"
#include "County.h"

namespace ValleyGroves
{
	// Meshes are built once per species. Each instance gets a separate yaw, spread and height.
	const FVector Up(0.,0.,1.);
	const FLinearColor Bark(.088f,.062f,.045f);
	const FLinearColor Leaves[] = {
		{.085f,.170f,.035f}, {.047f,.117f,.044f}, {.143f,.220f,.039f}
	};

	FVector Horizontal(double Angle)
	{
		return {FMath::Cos(Angle), FMath::Sin(Angle), 0.};
	}

	struct FPlant
	{
		FName Name;
		TArray<FVector> Points;
		TArray<FLinearColor> Colors;
		FRandomStream Random;

		explicit FPlant(const TCHAR* Label, int32 Seed) : Name(Label), Random(Seed) {}
		double Range(double A, double B) { return A + (B-A)*Random.FRand(); }

		void Triangle(FVector A, FVector B, FVector C, FLinearColor Color, float Tip = 1.f)
		{
			Points.Append({A,B,C});
			Colors.Append({Color,Color,Color*Tip});
		}

		void Wood(FVector A, FVector B, double Width, double EndWidth, int32 Facets)
		{
			FVector X,Y;
			const FVector Axis=(B-A).GetSafeNormal();
			Axis.FindBestAxisVectors(X,Y);
			Y=FVector::CrossProduct(Axis,X);
			FVector Previous=X;
			for (int32 I=1; I<=Facets; ++I)
			{
				const FVector D=Horizontal(I*2.*UE_DOUBLE_PI/Facets);
				const FVector Next=X*D.X+Y*D.Y;
				const FLinearColor Color=Bark*float(Range(.66,1.35));
				Triangle(A+Previous*Width,A+Next*Width,B+Next*EndWidth,Color);
				Triangle(A+Previous*Width,B+Next*EndWidth,B+Previous*EndWidth,Color);
				Previous=Next;
			}
		}

		// A shaded irregular core carries the mass of each bough. Open sprays around
		// its perimeter break up both the skyline and the shadow falling across the road.
		void Crown(FVector P, double Radius, double Height, FLinearColor Color, int32 Sprays)
		{
			const double Phase=Range(0.,2.*UE_DOUBLE_PI);
			const FVector Peak=P+Up*Height*.84;
			const FVector Bottom=P-Up*Height*.88;
			constexpr int32 Sides=6;
			FVector Upper[Sides], Lower[Sides];
			for (int32 I=0; I<Sides; ++I)
			{
				const double Angle=Phase+I*2.*UE_DOUBLE_PI/Sides;
				Upper[I]=P+Horizontal(Angle)*Radius*Range(.42,1.)+Up*Height*Range(.08,.66);
				Lower[I]=P+Horizontal(Angle+.45)*Radius*Range(.54,1.)-Up*Height*Range(.1,.7);
			}
			for (int32 I=0; I<Sides; ++I)
			{
				const int32 J=(I+1)%Sides;
				Triangle(Upper[I],Upper[J],Peak,Color*.97f,1.2f);
				Triangle(Upper[I],Lower[I],Upper[J],Color*.72f,1.2f);
				Triangle(Lower[I],Lower[J],Upper[J],Color*.56f,1.4f);
				Triangle(Lower[J],Lower[I],Bottom,Color*.5f,.68f);
			}
			for (int32 I=0; I<Sprays; ++I)
			{
				const FVector D=Horizontal(Phase+I*2.39996);
				const FVector Across(-D.Y,D.X,0.);
				const double Z=Range(-.84,.95);
				const FVector Root=P+D*Radius*(.66-.45*Z*Z)+Up*Height*Z*.72;
				const FLinearColor Tint=Color*float((1.+.39*Z)*Range(.74,1.32));
				for (int32 Leaf=0; Leaf<4; ++Leaf)
				{
					const double Spread=Range(.66,1.2)*(.54*Leaf-.81);
					const FVector Tip=Root+(D*(1.-.55*Spread*Spread)+Across*Spread)*Radius*Range(.41,.75)
						+ Up*Height*(Z*.48+Range(-.28,.43));
					const FVector Side=(Across-D*Spread+Up*Range(-1.2,1.2))*Radius*Range(.062,.16);
					Triangle(Root-Side,Root+Side,Tip,Tint,1.33f);
				}
			}
		}

		void Hardwood(int32 Kind, bool bClose)
		{
			const double Width[]={5.6,4.2,4.7};
			const FVector Fork(.14,-.12,Kind==0 ? 3.15 : 4.55);
			const FVector Top(Range(-1.,1.),Range(-1.,1.),12.3);
			const int32 Sides=bClose ? 9 : 4;
			Wood(-Up*.78,Fork,.39,.236,Sides);
			Wood(Fork,Top,.25,.078,Sides);
			const int32 Boughs=bClose ? 12 : 8;
			for (int32 I=0; I<Boughs; ++I)
			{
				const double U=double(I)/Boughs;
				const FVector D=Horizontal(I*2.39996);
				const FVector A=FMath::Lerp(Fork,Top,U*.91);
				const double Length=Width[Kind]*Range(.77,1.04)*(1.-.57*U*U);
				const FVector B=A+D*Length*.42+Up*Range(1.45,2.3);
				const FVector End=B+D*Length*.58+Up*Range(.34,1.98);
				const FLinearColor Tint=Leaves[Kind]*float(.74+U*.48);
				if (bClose)
				{
					Wood(A,B,.155-.08*U,.085-.043*U,5);
					Wood(B,End,.098-.04*U,.023,4);
					for (double Side : {-1.,1.})
					{
						const FVector Twig=B+D*Length*Range(.09,.5)+FVector(-D.Y,D.X,0.)*Side*Range(1.1,2.1)
							+Up*Range(.25,2.8);
						Wood(B,Twig,.062,.019,3);
						Crown(Twig,Range(1.55,2.2),Range(1.38,2.09),Tint,24);
					}
				}
				else Wood(A,End,.135-.06*U,.027,3);
				const double Radius=bClose ? Range(1.94,2.47) : Range(3.2,3.94);
				Crown(End,Radius,Range(1.98,2.86),Tint,bClose ? 36 : 11);
			}
			Crown(Top,Width[Kind]*.69,3.4,Leaves[Kind]*1.15f,bClose ? 50 : 13);
		}

		void Pine()
		{
			Wood(-Up,Up*17.9,.26,.044,6);
			for (int32 I=0; I<13; ++I)
			{
				const FVector Root=Up*(6.+.94*I);
				for (int32 J=0; J<9; ++J)
				{
					const FVector D=Horizontal(I*1.7+J*2.*UE_DOUBLE_PI/9.);
					const FVector Across(-D.Y,D.X,0.);
					const double Length=(3.7-.225*I)*Range(.76,1.16);
					const FVector End=Root+D*Length+Up*Range(-.33,.71);
					const FLinearColor Needles=FLinearColor(.031f,.099f,.054f)*float(Range(.72,1.38));
					for (int32 K=0; K<6; ++K)
					{
						const FVector Stem=FMath::Lerp(Root,End,K*.145);
						Triangle(Stem-Across*Length*.185,Stem+Across*Length*.185,
							Stem+D*Length*.52+Across*Length*Range(-.29,.29)+Up*Range(.53,1.28),Needles,1.37f);
					}
				}
			}
		}

		void Shrub(int32 Kind, bool bStems)
		{
			for (int32 I=0; I<5; ++I)
			{
				const FVector P=Horizontal(I*2.4)*Range(.24,1.)+Up*Range(.33,1.);
				if (bStems) Wood(-Up*.32,P,.036,.012,3);
				Crown(P,Range(.53,1.02),Range(.58,.95),Leaves[Kind],15);
			}
		}

		void Meadow(bool bBloom, bool bDry)
		{
			const FLinearColor Grass=bDry ? FLinearColor(.34f,.265f,.062f) : FLinearColor(.119f,.189f,.024f);
			for (int32 I=0; I<57; ++I)
			{
				const FVector D=Horizontal(2.4*I);
				const FVector Root=D*Range(.03,.59)-Up*.117;
				const FVector Side=FVector(-D.Y,D.X,0.)*Range(.019,.046);
				const FVector Tip=Root+D*Range(.06,.27)+Up*Range(.25,.64);
				Triangle(Root+Side,Root-Side,Tip,Grass*float(Range(.46,.9)),2.14f);
				if (bBloom && I%4==0)
				{
					const FLinearColor Petal=bDry ? FLinearColor(.96f,.641f,.057f) : FLinearColor(.901f,.89f,.718f);
					for (int32 J=0; J<5; ++J)
					{
						Triangle(Tip,Tip+Horizontal(J*1.257)*.049+Up*.034,
							Tip+Horizontal(J*1.257+.96)*.045+Up*.029,Petal);
					}
				}
			}
		}
	};

	// Leave a run of open fields to the west, close the canopy in the hills,
	// then break the tree line on the downhill side for views across the valley.
	double Cover(const FFlintPoint& Road, double Side)
	{
		const double X=Road.P.X;
		if (Side<0. && X>1120. && Road.P.Y>1110.) return -1.;
		const double Patch=.64*FMath::Sin(.012*Road.D+Side)+.36*FMath::Sin(.051*Road.D-2.*Side);
		if (X<-150. && Road.P.Y<200. && Road.D>200. && Road.D<735.) return -1.;
		if (FMath::Abs(X)<168.) return .96;
		if (X < -150.) return Patch>.74 ? .68 : .022;
		if (X < 700.) return FMath::Clamp(.37+Patch,.04,.95);
		if (Side<0. && X>950. && Patch<-.38) return .018;
		return FMath::Clamp(.88+.36*Patch,.53,1.);
	}

	struct FNursery
	{
		FPlant NearTrees[3]={FPlant(TEXT("ValleyTreeOak"),141), FPlant(TEXT("ValleyTreeGum"),142),
			FPlant(TEXT("ValleyTreeHickory"),143)};
		FPlant FarTrees[3]={FPlant(TEXT("ValleyTreeFarOak"),181), FPlant(TEXT("ValleyTreeFarGum"),182),
			FPlant(TEXT("ValleyTreeFarHickory"),183)};
		FPlant Pine{TEXT("ValleyTreePine"),214};
		FPlant Shrubs[2]={FPlant(TEXT("ValleyShrubBrier"),239),FPlant(TEXT("ValleyShrubLaurel"),240)};
		FPlant Grass[3]={FPlant(TEXT("ValleyGrassTuft"),301), FPlant(TEXT("ValleyGrassDaisy"),302),
			FPlant(TEXT("ValleyGrassButtercup"),303)};

		explicit FNursery(bool bStems=false)
		{
			for (int32 I=0; I<3; ++I)
			{
				NearTrees[I].Hardwood(I,true);
				FarTrees[I].Hardwood(I,false);
				Grass[I].Meadow(I!=0,I==2);
			}
			Pine.Pine();
			Shrubs[0].Shrub(2,bStems);
			Shrubs[1].Shrub(1,bStems);
		}
	};
}

void Valley::BuildGroves(FFlintScene& S)
{
	using namespace ValleyGroves;
	const FNursery Plants;
	const auto& NearTrees=Plants.NearTrees;
	const auto& FarTrees=Plants.FarTrees;
	const auto& Pine=Plants.Pine;
	const auto& Shrubs=Plants.Shrubs;
	const auto& Grass=Plants.Grass;

	FRandomStream Stream(821694);
	auto Range=[&](double A, double B) { return A+(B-A)*Stream.FRand(); };
	auto Free=[&](FVector P) { return FMath::Abs(P.X)>55. && !S.Settlement(P); };
	int32 Close=0, Distant=0, Brush=0, Tufts=0;
	auto Place=[&](const FPlant& Model, FVector P, double Size)
	{
		const FRotator Rotation(0.,Range(0.,360.),0.);
		const FVector Scale(Size*Range(.86,1.12),Size,Size*Range(.83,1.19));
		S.Plant(Model.Name,FTransform(Rotation,P,Scale),Model.Points,Model.Colors);
	};

	for (double Side : {-1.,1.})
	{
		// Detail falls off in bands across the hillside rather than changing meshes
		// as the rider approaches. All plants are visual and cleared from the deck.
		for (int32 Band=0; Band<5; ++Band)
		{
			constexpr double Edges[]={7.8,14.,23.,35.,48.,65.};
			for (double D=0.; D<S.Length; D+=Range(4.6,10.3))
			{
				const FFlintPoint A=S.At(D);
				const double Density=Cover(A,Side);
				if (Stream.FRand()>Density+(Band>2 ? .16 : 0.)) continue;
				const double Offset=Range(Edges[Band],Edges[Band+1]);
				const FVector P=Ground(A,Side*Offset);
				if (!Free(P) || (Band>=3 && S.RoadDistance(P)<16.)) continue;
				const int32 Kind=Stream.RandRange(0,2);
				const bool bPine=P.X>400. && Stream.FRand()<.18+.16*FMath::Sin(.018*D);
				const FPlant& Tree=bPine ? Pine : (Band==0 ? NearTrees[Kind] : FarTrees[Kind]);
				// Keep crowns above the riding envelope even on the low side of
				// the cut. Restrict the spread of trees whose roots sit below it.
				double Size=Range(.79,1.38);
				if (P.Z<A.P.Z-.8) Size=FMath::Min(Size,(Offset-4.5)/10.5);
				if (Size<.65) continue;
				Place(Tree,P,Size);
				if (Band==0) ++Close;
				else ++Distant;
			}
		}
		for (double D=0.; D<S.Length; D+=Range(1.1,3.2))
		{
			const FFlintPoint A=S.At(D);
			if (Stream.FRand()>.78*Cover(A,Side)) continue;
			const FVector P=Ground(A,Side*Range(7.45,12.));
			if (!Free(P)) continue;
			Place(Shrubs[Stream.RandRange(0,1)],P,Range(.58,1.68));
			++Brush;
		}
		for (double D=0.; D<S.Length; D+=Range(.48,1.38))
		{
			const FFlintPoint A=S.At(D);
			const FVector P=Ground(A,Side*Range(5.93,7.47));
			if (!Free(P)) continue;
			const bool bFlowers=FMath::Sin(.244*D+Side)>.67 && Stream.FRand()<.44;
			Place(Grass[bFlowers ? (FMath::Sin(.051*D)>0. ? 1 : 2) : 0],P,Range(.49,1.15));
			++Tufts;
		}
	}
	// Back the river, transmission corridor and farm fields with shelter belts.
	// Keep the horizon visible through a break in the trees near High Bluff.
	auto WoodLine=[&](FVector A, FVector B)
	{
		const double Length=(B-A).Size();
		for (double D=0.;D<Length;D+=Range(3.,6.5))
		{
			const FVector P=FMath::Lerp(A,B,D/Length)+FVector(Range(-6.,6.),Range(-6.,6.),-.4);
			if (!Free(P) || S.RoadDistance(P)<64.) continue;
			Place(FarTrees[Stream.RandRange(0,2)],P,Range(.68,1.5));
			++Distant;
		}
	};
	for (double Side : {-1.,1.})
	{
		WoodLine({Side*69.,-650.,0.},{Side*69.,2070.,0.});
		WoodLine({-1470.,Side*165.,0.},{-160.,Side*165.,0.});
		WoodLine({-1470.,1450.+Side*215.,0.},{-160.,1450.+Side*215.,0.});
		WoodLine({-1740.+Side*200.,50.,0.},{-1740.+Side*200.,1400.,0.});
		WoodLine({970.,1730.+Side*60.,0.},{1760.,1730.+Side*60.,0.});
	}
	UE_LOG(LogTemp,Display,TEXT("Valley groves close=%d distant=%d brush=%d tufts=%d"),Close,Distant,Brush,Tufts);
}

namespace CountyGroves
{
	using namespace ValleyGroves;

	// Add basal flares, forks and low lateral growth to the open-grown hardwoods.
	// Keep the bottom of each branch connected even on the downhill side of a cut.
	void Woodland(FNursery& Plants)
	{
		for (int32 Kind=0; Kind<3; ++Kind)
		{
			auto& Tree=Plants.NearTrees[Kind];
			const FLinearColor Shade=Leaves[Kind]*.68f;
			for (int32 I=0; I<5; ++I)
			{
				const FVector D=Horizontal(I*2.39996);
				Tree.Wood(D*.58-Up*.67,Up*Tree.Range(.66,1.54),.23,.12,5);
				const FVector Fork=Up*(1.65+.57*I)+D*.06;
				const FVector Elbow=Fork+D*Tree.Range(.61,1.09)+Up*Tree.Range(.73,1.26);
				const FVector Tip=Elbow+D*Tree.Range(.86,1.89)+Up*Tree.Range(.45,1.79);
				Tree.Wood(Fork,Elbow,.135,.081,5);
				Tree.Wood(Elbow,Tip,.085,.025,4);
				Tree.Crown(Tip,Tree.Range(1.21,1.86),Tree.Range(1.19,1.52),Shade,18);
			}
			Plants.FarTrees[Kind].Crown(Up*(Kind==0 ? 5.6 : 6.9),4.1,3.6,Shade,7);
		}
	}

	// Dogwoods fill the space between the brambles and the overhead canopy.
	void Understory(FPlant& Tree)
	{
		Tree.Wood(-Up*.53,Up*2.32,.103,.041,5);
		for (int32 I=0; I<8; ++I)
		{
			const FVector D=Horizontal(I*2.39996);
			const FVector Fork=Up*(.46+.24*I);
			const FVector Tip=Fork+D*(1.59-.17*I)+Up*Tree.Range(.76,1.61);
			Tree.Wood(Fork,Tip,.056,.012,3);
			Tree.Crown(Tip,Tree.Range(1.,1.81),Tree.Range(.62,1.05),
				FLinearColor(.083f,.165f,.046f)*float(.61+.09*I),14);
		}
	}

	// The hillside layer is visible across ravines. Offset rounded, uneven crowns
	// so they interleave from the side as well as when looking down from a ridge.
	void Silhouette(FPlant& Tree,int32 Kind)
	{
		const bool bPine=Kind==2;
		const FLinearColor Hue=bPine ? FLinearColor(.041f,.109f,.053f) : Leaves[Kind];
		Tree.Wood(-Up,Up*12.,.38,.124,3);
		for (int32 I=0;I<5;++I)
		{
			const double R=bPine ? 5.3-I*.82 : Tree.Range(4.6,6.1);
			const double Offset=bPine ? .43 : I==4 ? .8 : Tree.Range(2.9,4.45);
			const FVector Center=Up*(6.5+I*(bPine ? 2.75 : 1.74))+Horizontal(I*2.4)*Offset;
			const double Height=bPine ? 3.9 : Tree.Range(3.6,5.3);
			Tree.Crown(Center,R,Height,Hue*float(.54+I*.14),6);
		}
	}
}

void County::BuildForest(FFlintScene& S)
{
	using namespace ValleyGroves;
	const auto& Map=FCounty::Get();
	FNursery Plants(true);
	CountyGroves::Woodland(Plants);
	FPlant Sapling(TEXT("ValleyShrubDogwood"),823);
	CountyGroves::Understory(Sapling);
	FPlant Canopy[]={FPlant(TEXT("CountyCanopyOak"),826),FPlant(TEXT("CountyCanopyGum"),827),
		FPlant(TEXT("CountyCanopyPine"),828)};
	for (int32 I=0; I<3; ++I) CountyGroves::Silhouette(Canopy[I],I);
	FRandomStream Stream(705377);
	auto Range=[&](double A, double B) { return A+(B-A)*Stream.FRand(); };

	// Keep each density cap independent of road order. If a category fills
	// up, later sites can replace earlier ones with equal probability.
	struct FSite
	{
		const FPlant* Model;
		FVector Root;
		double Size;
	};
	struct FBand
	{
		int32 Limit;
		int32 Seen=0;
		TArray<FSite> Sites;
		explicit FBand(int32 Max) : Limit(Max) { Sites.Reserve(Max); }
	};
	FBand Close(2900),Far(17200),Brush(16700),Grass(52000),Hills(85000);
	auto Queue=[&](FBand& Band, const FPlant& Model, FVector P, double Size)
	{
		++Band.Seen;
		if (Band.Sites.Num()<Band.Limit) Band.Sites.Add(FSite{&Model,P,Size});
		else
		{
			const int32 I=Stream.RandRange(0,Band.Seen-1);
			if (I<Band.Limit) Band.Sites[I]={&Model,P,Size};
		}
	};
	auto Dry=[&](const FVector& P)
	{
		// Water stands at -6 m. Leave a bare margin above the high-water line
		// and preserve the transmission easement across the store fields.
		return P.Z>-4. && FMath::Abs(P.X)>48. &&
			!(FMath::Abs(P.X+830.)<24. && FMath::Abs(P.Y-38.)<380.) && !S.Settlement(P);
	};

	for (const auto& Edge : Map.Edges)
	{
		const bool bRidge=Edge.Id==TEXT("NJ") || Edge.Id==TEXT("JD") || Edge.Id==TEXT("SJ");
		const bool bDam=Edge.Id==TEXT("SF");
		const bool bLake=Edge.Id==TEXT("ES");
		const bool bTown=Edge.Id==TEXT("AW") || Edge.Id==TEXT("WH");
		for (double Side : {-1.,1.})
		{
			const double Seed=Range(-10.,10.);
			for (int32 Band=0; Band<8; ++Band)
			{
				constexpr double Spacing[]={11.,8.5,8.5,9.,3.9,1.75,8.9,6.1};
				constexpr double From[]={10.,16.,25.,34.,8.,6.22,11.,14.};
				constexpr double To[]={15.,24.,33.,43.,11.5,7.45,22.,38.};
				const double Margin=Band==0 ? 90. : Band==5 ? 24. : 60.;
				for (double D=Margin;D<Edge.Length-Margin;D+=Range(.6,1.4)*Spacing[Band])
				{
					const auto A=Edge.At(D);
					const FVector Across=A.R*Side;
					const double Distance=Range(From[Band],To[Band]);
					FVector Root=A.P+Across*Distance;
					Root.Z=Map.Ground(Root);
					if (Band!=5)
					{
						// Preserve wide outlooks toward the river from the ridge and
						// keep the tower visible on its final approaches.
						const bool bVista=bRidge && (D<155. || D>Edge.Length-185. ||
							((Across.X<-.32 || (Across.Y>0. && A.P.Y<0.)) && FMath::Sin(.009*D)>.03));
						const bool bShore=Root.Y>1870. && FMath::Abs(Root.X)<1050. &&
							((bDam && Across.Y<-.25) || (bLake && Across.X<-.25));
						if (bVista || bShore) continue;
						const double Patch=.68*FMath::Sin(D*.016+Seed)+.32*FMath::Cos(.052*D-Seed);
						double Density=FMath::Clamp(.21+.77*ForestCover(Root)+.32*Patch,.05,1.);
						if (FMath::Abs(A.P.X)<175.) Density=.94;
						else if (A.P.X<0.) Density*=Patch>.64 ? .92 : .18;
						if (bTown) Density*=.35;
						if (Stream.FRand()>Density) continue;
					}
					if (!Dry(Root)) continue;
					const double Gap=Map.Clearance(Root);
					if (Gap<From[Band]-.1 || Gap>44.) continue;
					const double Grade=Slope(Root);
					if (Grade>.72) continue;
					if (Band==5)
					{
						if (Grade>.32) continue;
						const bool bFlowers=FMath::Sin(.22*D+Seed)>.55 && Stream.FRand()<.45;
						const int32 Variety=bFlowers ? (Root.X<20. ? 2 : 1) : 0;
						Queue(Grass,Plants.Grass[Variety],Root-Up*(.45*Grade),Range(.55,1.25));
					}
					else if (Band==4 || Band==7)
						Queue(Brush,Plants.Shrubs[Stream.RandRange(0,1)],Root,Range(.63,1.53));
					else if (Band==6)
						Queue(Brush,Sapling,Root,Range(.67,1.44));
					else
					{
						const int32 Kind=Stream.RandRange(0,2);
						const bool bPine=A.P.Z>30. && Stream.FRand()<.18+.13*FMath::Sin(.025*D);
						const auto& Tree=bPine ? Plants.Pine : Band==0 ? Plants.NearTrees[Kind] : Plants.FarTrees[Kind];
						// Lower boughs can reach the rider from the downhill bank.
						const double Spread=Root.Z<A.P.Z-.6 ? 11. : 5.75;
						const double Size=FMath::Min(Range(.75,1.37),(Gap-4.)/Spread);
						if (Size>.61) Queue(Band==0 ? Close : Far,Tree,Root,Size);
					}
				}
			}
		}
	}
	// Distant hedgerows divide the farms into irregular fields in the west.
	auto Hedgerow=[&](FVector A,FVector B)
	{
		const double Length=FVector::Dist2D(A,B);
		for (double D=0.; D<Length; D+=Range(4.,8.))
		{
			FVector P=FMath::Lerp(A,B,D/Length)+FVector(Range(-5.,5.),Range(-5.,5.),0.);
			P.Z=Map.Ground(P);
			if (!Dry(P) || Map.Clearance(P)<45. || Slope(P)>.56) continue;
			Queue(Far,Plants.FarTrees[Stream.RandRange(0,2)],P,Range(.72,1.34));
		}
	};
	Hedgerow({-73.,-1950.,0.},{-75.,1880.,0.});
	Hedgerow({74.,-1850.,0.},{82.,1820.,0.});
	Hedgerow({-572.,1940.,0.},{-539.,2530.,0.});
	Hedgerow({571.,2020.,0.},{514.,2550.,0.});
	Hedgerow({-604.,2780.,0.},{-80.,2800.,0.});
	Hedgerow({80.,2800.,0.},{972.,2710.,0.});
	// Frame the high junctions without obscuring a guide board, the
	// inside of a turn or the tower forecourt. Sample every root separately.
	for (const auto& N : Map.Nodes)
	{
		if (N.P.Z<45.) continue;
		for (int32 I=0;I<39;++I)
		{
			const double Angle=I*(2.*UE_DOUBLE_PI/39.)+Range(-.05,.05);
			FVector Root=N.P+Horizontal(Angle)*Range(34.,43.);
			Root.Z=Map.Ground(Root);
			if (!Dry(Root) || Map.Clearance(Root)<17. || Slope(Root)>.61 || FMath::Sin(Angle*3.)<-.7) continue;
			Queue(Far,Plants.FarTrees[Stream.RandRange(0,2)],Root,Range(.8,1.28));
			Queue(Brush,Plants.Shrubs[0],Root,Range(.94,1.64));
		}
	}
	for (double X : {-3170.,-2450.,-1690.,-920.})
		Hedgerow({X,-1220.,0.},{X+235.,2180.,0.});
	for (double Y : {-825.,-198.,520.,1240.,1910.})
		Hedgerow({-3200.,Y,0.},{-115.,Y+76.,0.});

	// Beyond the detailed verges, use the same cover field as the terrain.
	// Jitter both coordinates so lines of trees don't follow the terrain grid.
	// A second scale of variation keeps pines in stands along the high ridges.
	constexpr double Step=16.;
	for (double Y=-2800.;Y<3400.;Y+=Step)
	for (double X=-3700.;X<5400.;X+=Step)
	{
		FVector P(X+Range(0.,Step),Y+Range(0.,Step),0.);
		P.Z=Map.Ground(P);
		const double Density=ForestCover(P);
		const bool bRiver=FMath::Abs(P.X)<185.;
		const double Chance=bRiver ? .8 : P.X<0. ? Density*Density*.55 : Density;
		if (Stream.FRand()>=Chance) continue;
		const double Gap=Map.Clearance(P);
		if (Gap<45. || !Dry(P)) continue;
		const double Grade=Slope(P);
		if (Grade>.77) continue;
		const double PinePatch=FMath::Sin(.012*P.X+.023*P.Y)+FMath::Sin(.025*P.X-.003*P.Y);
		const bool bPine=P.X>100. && P.Z>15. && Stream.FRand()<.24+.23*PinePatch;
		const int32 Kind=bPine ? 2 : Stream.RandRange(0,1);
		const double Size=Range(.86,1.54)*(Grade>.45 ? .83 : 1.);
		// Retain full twig silhouettes in gaps visible through the first tree line.
		if (Gap<72.) Queue(Far,bPine ? Plants.Pine : Plants.FarTrees[Kind],P,Size);
		else Queue(Hills,Canopy[Kind],P,Size);
	}

	for (const auto* Band : {&Close,&Far,&Brush,&Grass,&Hills})
	{
		for (const auto& Site : Band->Sites)
		{
			const FRotator Rotation(0.,Range(0.,360.),0.);
			const FVector Scale=FVector(Range(.86,1.12),1.,Range(.83,1.19))*Site.Size;
			S.Plant(Site.Model->Name,FTransform(Rotation,Site.Root,Scale),Site.Model->Points,Site.Model->Colors);
		}
	}
	UE_LOG(LogTemp,Display,TEXT("County groves close=%d distant=%d brush=%d tufts=%d canopy=%d"),
		Close.Sites.Num(),Far.Sites.Num(),Brush.Sites.Num(),Grass.Sites.Num(),Hills.Sites.Num());
}
