#include "County.h"
#include "FireTower.h"
#include "Saddle.h"
#include "MotorWorks.h"
#include "Algo/BinarySearch.h"

bool County::Enhanced()
{
	static const bool bActive=Enabled() && !FParse::Param(FCommandLine::Get(),TEXT("CountyPerformance"));
	return bActive;
}

bool County::Showcase()
{
	static const bool bActive=Enhanced() && FParse::Param(FCommandLine::Get(),TEXT("CountyShowcase"));
	return bActive;
}

bool County::Enabled()
{
	static const bool bUse=FParse::Param(FCommandLine::Get(),TEXT("County")) || FireTower::Enabled();
	return bUse;
}

const FCounty& FCounty::Get()
{
	static const FCounty Graph;
	return Graph;
}

int32 FCounty::FindNode(const TCHAR* Id) const
{
	return Nodes.IndexOfByPredicate([Id](const FCountyNode& N){return N.Id==Id;});
}

int32 FCounty::FindEdge(const TCHAR* Id) const
{
	return Edges.IndexOfByPredicate([Id](const FCountyEdge& E){return E.Id==Id;});
}

FFlintPoint FCountyEdge::At(double D) const
{
	D=FMath::Clamp(D,0.,Length);
	const int32 I=FMath::Clamp(Algo::UpperBoundBy(Samples,D,&FFlintPoint::D)-1,0,Samples.Num()-2);
	const auto& U=Samples[I];
	const auto& V=Samples[I+1];
	const double T=(D-U.D)/(V.D-U.D);
	const FVector Dir=FMath::Lerp(U.T,V.T,T).GetSafeNormal();
	return {FMath::Lerp(U.P,V.P,T),Dir,{-Dir.Y,Dir.X,0},D};
}

FFlintPoint FCountyEdge::Out(int32 Node,double Distance) const
{
	auto P=At(Node==A ? Distance : Length-Distance);
	if (Node==B) { P.T=-P.T; P.R=-P.R; }
	return P;
}

double FCountyEdge::Grade(double D) const
{
	if ((Saddle::IsNetwork() && Id.StartsWith(TEXT("FC-"))) ||
		(FireTower::Enabled() && (Saddle::Enabled() ? Id==*Saddle::Id() : Id==TEXT("QT"))) ||
		(FireTower::M5() && Id==TEXT("WO-01")))
	{
		const FFlintPoint Point=At(D);
		return FireTower::Locate(Point.P,Point.T,{},true).Grade;
	}
	return .25*(At(D+2.).P.Z-At(D-2.).P.Z);
}

namespace County
{
	constexpr double Cell=48.;
	FIntPoint Key(FVector P)
	{
		return {int32(FMath::FloorToInt(P.X/Cell)),int32(FMath::FloorToInt(P.Y/Cell))};
	}

	// Constant grade in the middle with continuous transitions to level approaches.
	double Elevation(double D,double Begin,double End)
	{
		const double Len=End-Begin;
		const double Run=FMath::Min(145.,Len*.20);
		const double X=FMath::Clamp(D-Begin,0.,Len);
		if (X<Run) return .5*X*X/(Run*(Len-Run));
		if (X>Len-Run) return 1.-.5*(Len-X)*(Len-X)/(Run*(Len-Run));
		return (X-.5*Run)/(Len-Run);
	}

	void Sample(FCountyEdge& E,const TArray<FVector>& Path)
	{
		// Round each change of direction with a tangent quadratic. Sample by
		// plan distance so render, grade, collision and map use identical knots.
		TArray<FVector> Points;
		Points.Add(Path[0]);
		for (int32 I=1;I<Path.Num()-1;++I)
		{
			const FVector Mid=Path[I];
			FVector L=Path[I-1]-Mid, R=Path[I+1]-Mid;
			L.Z=R.Z=0.;
			const double Trim=.47*FMath::Min(L.Size(),R.Size());
			const FVector A=Mid+L.GetSafeNormal()*Trim, B=Mid+R.GetSafeNormal()*Trim;
			const int32 Steps=FMath::CeilToInt(Trim);
			for (int32 J=0;J<=Steps;++J)
			{
				const double T=double(J)/Steps;
				Points.Add(FMath::Lerp(FMath::Lerp(A,Mid,T),FMath::Lerp(Mid,B,T),T));
			}
		}
		Points.Add(Path.Last());
		TArray<double> Arc;
		Arc.Add(0.);
		for (int32 I=1;I<Points.Num();++I)
			Arc.Add(Arc.Last()+FVector::Dist2D(Points[I],Points[I-1]));
		E.Length=Arc.Last();
		const double Begin=E.bLot ? 132. : 52.;
		const double End=E.Id==TEXT("EF") ? 625. : E.Length-52.;
		auto Position=[&](double D)
		{
			const int32 I=FMath::Clamp(Algo::UpperBound(Arc,D),1,Points.Num()-1);
			FVector P=FMath::Lerp(Points[I-1],Points[I],(D-Arc[I-1])/(Arc[I]-Arc[I-1]));
			P.Z=FMath::Lerp(Path[0].Z,Path.Last().Z,Elevation(D,Begin,End));
			// The two long slopes break over a shoulder before their final ascent.
			if (E.Id==TEXT("SJ") || E.Id==TEXT("CJ") || E.Id==TEXT("CD") || E.Id==TEXT("NJ"))
			{
				const double T=FMath::Clamp((D-Begin)/(End-Begin),0.,1.);
				const double Rise=FMath::Square(FMath::Sin(UE_DOUBLE_PI*T));
				P.Z+=Rise*(E.Id==TEXT("CD") ? 34. : 20.*FMath::Sin(4.*UE_DOUBLE_PI*T));
			}
			return P;
		};
		auto Add=[&](double D)
		{
			const FVector T=(Position(FMath::Min(E.Length,D+.5))-Position(FMath::Max(0.,D-.5))).GetSafeNormal2D();
			E.Samples.Add({Position(D),T,{-T.Y,T.X,0.},D});
		};
		Add(0.);
		const int32 Count=FMath::CeilToInt((E.Length-2.*Cut)/3.);
		for (int32 I=0;I<=Count;++I)
			Add(I==Count ? E.Length-Cut : Cut+(E.Length-2.*Cut)*I/Count);
		Add(E.Length);
	}

	void Patch(FCountyNode& N,int32 Index,const TArray<FCountyEdge>& Edges)
	{
		N.Edges.Sort([&](int32 A,int32 B)
		{
			return Edges[A].Out(Index,0).T.Rotation().Yaw<Edges[B].Out(Index,0).T.Rotation().Yaw;
		});
		for (int32 I=0;I<N.Edges.Num();++I)
		{
			const auto A=Edges[N.Edges[I]].Out(Index,Cut);
			const auto B=Edges[N.Edges[(I+1)%N.Edges.Num()]].Out(Index,Cut);
			const FVector Start=A.P+A.R*HalfWidth, End=B.P-B.R*HalfWidth;
			N.Polygon.Add(A.P-A.R*HalfWidth);
			N.Polygon.Add(Start);
			const double Dot=A.T.Dot(B.T);
			if (Dot<-.999 || FVector::CrossProduct(A.T,B.T).Z<=0.) continue;
			const FVector Corner=N.P+(A.T+B.T).GetSafeNormal()*HalfWidth/FMath::Sqrt((1.-Dot)*.5);
			for (int32 J=1;J<8;++J)
			{
				const double T=J/8.;
				N.Polygon.Add(FMath::Lerp(FMath::Lerp(Start,Corner,T),FMath::Lerp(Corner,End,T),T));
			}
		}
	}
}

FCounty::FCounty()
{
	auto Node=[&](const TCHAR* Id,const TCHAR* Name,FVector P)
	{
		auto& N=Nodes.AddDefaulted_GetRef();
		N.Id=Id; N.Name=Name; N.P=P;
	};
	auto Road=[&](const TCHAR* Id,const TCHAR* Name,TArray<FVector> Path)
	{
		const int32 Index=Edges.AddDefaulted();
		auto& E=Edges[Index];
		E.Id=Id; E.Name=Name;
		E.A=FindNode(*E.Id.Left(1)); E.B=FindNode(*E.Id.Right(1));
		E.bLot=E.Id==TEXT("AB") || E.Id==TEXT("JD") || E.Id==TEXT("KL") ||
			E.Id==TEXT("WH") || E.Id==TEXT("LA") || E.Id==TEXT("SJ");
		E.bBridge=Nodes[E.A].P.X*Nodes[E.B].P.X<0.;
		Nodes[E.A].Edges.Add(Index); Nodes[E.B].Edges.Add(Index);
		Path.Insert(Nodes[E.A].P,0);
		Path.Add(Nodes[E.B].P);
		County::Sample(E,Path);
		Length+=E.Length;
		for (int32 I=1;I<E.Samples.Num();++I)
		{
			const auto Cell=County::Key((E.Samples[I].P+E.Samples[I-1].P)*.5);
			Grid.FindOrAdd(Cell).Add({Index,I});
		}
	};
	Node(TEXT("A"),TEXT("Valley Store"),{-1180,0,0});
	Node(TEXT("B"),TEXT("East Fork"),{435,-75,0});
	Node(TEXT("C"),TEXT("Hickory Rise"),{1430,-90,50});
	Node(TEXT("D"),TEXT("High Bluff"),{1540,1200,62});
	Node(TEXT("E"),TEXT("Mill Descent"),{905,1420,20});
	Node(TEXT("F"),TEXT("Lower Bridge"),{-650,1450,0});
	Node(TEXT("G"),TEXT("Cotton Bottom"),{-1250,1350,0});
	Node(TEXT("H"),TEXT("Old County"),{-1720,825,0});
	Node(TEXT("N"),TEXT("Copper Gap"),{1280,-1640,117});
	Node(TEXT("J"),TEXT("Fire Tower"),{4180,240,199});
	Node(TEXT("K"),TEXT("Canoe Landing"),{320,720,0});
	Node(TEXT("L"),TEXT("Old Mill"),{-620,720,0});
	Node(TEXT("W"),TEXT("Milltown"),{-2700,-580,0});
	Node(TEXT("S"),TEXT("Lookout Dam"),{960,2640,0});

	Road(TEXT("AB"),TEXT("Winchester Pike"),{{-750,0,0},{-430,-70,0},{-205,0,0},{152,0,0},{324,-75,0}});
	Road(TEXT("BC"),TEXT("Hurricane Creek"),{{682,-75,0},{885,105,0},{1100,55,0},{1235,-90,0}});
	Road(TEXT("CD"),TEXT("Cedar Hollow"),{{1430,117,0},{1670,271,0},{1490,537,0},{1790,824,0},{1750,1000,0},{1540,1080,0}});
	Road(TEXT("DE"),TEXT("Bluff Road"),{{1250,1200,0},{1140,1420,0}});
	Road(TEXT("EF"),TEXT("Lower Bridge Rd"),{{642,1420,0},{278,1450,0},{-230,1450,0}});
	Road(TEXT("FG"),TEXT("Cotton Bottom Rd"),{{-850,1450,0},{-1050,1350,0}});
	Road(TEXT("GH"),TEXT("Orchard Lane"),{{-1540,1350,0},{-1720,1110,0}});
	Road(TEXT("HA"),TEXT("Old County Rd"),{{-1720,528,0},{-1530,344,0},{-1560,0,0}});
	Road(TEXT("BN"),TEXT("Copper Gap Rd"),{{514,-305,0},{190,-545,0},{731,-728,0},{832,-947,0},{310,-1070,0},{336,-1380,0},{768,-1640,0}});
	Road(TEXT("NC"),TEXT("Chestnut Pass"),{{1280,-1330,0},{1660,-1140,0},{1030,-830,0},{1010,-590,0},{1430,-417,0}});
	Road(TEXT("NJ"),TEXT("Skyline Drive"),{{1740,-1640,0},{2000,-1920,0},{2340,-1480,0},{2690,-1740,0},{2910,-1240,0},{3310,-1480,0},{3750,-1180,0},{4180,-1380,0},{4600,-940,0},{4390,30,0}});
	Road(TEXT("CJ"),TEXT("Rattlesnake Cut"),{{1730,-90,0},{1950,-458,0},{2200,-304,0},{2440,-828,0},{2830,-616,0},{2740,-210,0},{3290,-402,0},{3520,-178,0},{3880,-275,0}});
	Road(TEXT("JD"),TEXT("Overlook Road"),{{3820,240,0},{3420,610,0},{3000,311,0},{2675,782,0},{2290,519,0},{2080,938,0},{1890,1200,0}});
	Road(TEXT("BK"),TEXT("Sycamore Bank"),{{435,156,0},{173,305,0},{320,524,0}});
	Road(TEXT("KE"),TEXT("Riverton Rd"),{{320,978,0},{625,1105,0},{905,994,0}});
	Road(TEXT("KL"),TEXT("Mill Bridge Rd"),{{157,720,0},{-180,720,0},{-398,610,0},{-520,720,0}});
	Road(TEXT("LA"),TEXT("Gristmill Lane"),{{-868,720,0},{-1060,453,0},{-1180,247,0}});
	Road(TEXT("LG"),TEXT("Tanyard Rd"),{{-620,1005,0},{-926,1120,0},{-1250,1012,0}});
	Road(TEXT("AW"),TEXT("Market Street"),{{-1180,-360,0},{-1540,-590,0},{-1750,-1050,0},{-2210,-915,0},{-2700,-1040,0}});
	Road(TEXT("WH"),TEXT("Depot Street"),{{-2250,-580,0},{-1910,-240,0},{-2120,234,0},{-1950,825,0}});
	Road(TEXT("WG"),TEXT("Pasture Road"),{{-2700,0,0},{-3030,585,0},{-2650,1080,0},{-2720,1610,0},{-2290,1880,0},{-1880,1640,0},{-1250,1870,0}});
	Road(TEXT("ES"),TEXT("Lake Approach"),{{905,1660,0},{694,1970,0},{980,2240,0},{960,2460,0}});
	Road(TEXT("SF"),TEXT("Spillway Drive"),{{590,2640,0},{-604,2640,0},{-942,2340,0},{-650,1990,0}});
	Road(TEXT("SJ"),TEXT("South Mountain"),{{1540,2640,0},{1870,2180,0},{2340,2340,0},{2670,1790,0},{3040,2040,0},{3470,1490,0},{3980,1490,0},{3800,865,0},{4180,640,0}});
	for (int32 I=0;I<Nodes.Num();++I) County::Patch(Nodes[I],I,Edges);
	if (FireTower::Enabled()) FireTower::Attach(*this);
	UE_LOG(LogTemp,Display,TEXT("County network edges=%d nodes=%d miles=%.3f"),Edges.Num(),Nodes.Num(),Length/1609.344);
}

FCountyPosition FCounty::Nearest(FVector P,bool bSurface,int32 Prefer) const
{
	FCountyPosition Best;
	const FIntPoint Cell=County::Key(P);
	double Score=UE_DOUBLE_BIG_NUMBER;
	for (int32 X=-1;X<=1;++X)
	for (int32 Y=-1;Y<=1;++Y)
	{
		const auto* Candidates=Grid.Find(Cell+FIntPoint(X,Y));
		if (!Candidates) continue;
		for (auto Pair : *Candidates)
		{
			const auto& E=Edges[Pair.X];
			const auto& A=E.Samples[Pair.Y-1];
			const auto& B=E.Samples[Pair.Y];
			const FVector Line=B.P-A.P;
			const double T=FMath::Clamp(((P.X-A.P.X)*Line.X+(P.Y-A.P.Y)*Line.Y)/Line.SizeSquared2D(),0.,1.);
			const FVector Q=A.P+Line*T;
			const double Error=FVector::DistSquared2D(P,Q)+(Pair.X==Prefer ? -.0001 : 0.);
			if (Error>=Score || (bSurface && FMath::Abs(P.Z-Q.Z)>1.5)) continue;
			Best.Edge=Pair.X;
			Best.D=FMath::Lerp(A.D,B.D,T);
			Best.Offset=(P-Q).Dot(A.R);
			Best.Z=Q.Z;
			Best.bValid=true;
			Score=Error;
		}
	}
	return Best;
}

double FCounty::Clearance(FVector P) const
{
	if (FireTower::Enabled())
	{
		const auto Road=FireTower::Locate(P,FVector::ZeroVector,{},true);
		return Road.bValid ? FMath::Abs(Road.Offset) : 999.;
	}
	const auto Hit=Nearest(P,false,-1);
	return Hit.bValid ? FVector::Dist2D(P,Edges[Hit.Edge].At(Hit.D).P) : 999.;
}

FCountyPosition FCounty::Locate(FVector P,FVector Heading,const FCountyPosition& Last,bool bFootprint) const
{
	if (FireTower::Enabled()) return FireTower::Locate(P,Heading,Last,bFootprint);
	FCountyPosition Site;
	if (Works::Locate(P,Heading,Last,bFootprint,Site)) return Site;
	// Footprint queries find the physical XY candidate even when arriving
	// from grass or above. CountySurface decides whether its elevation applies.
	// A lot's far corner can be closer to another arm than its own road.
	for (int32 Index=0;Index<Edges.Num();++Index)
	{
		const auto& Lot=Edges[Index];
		if (!Lot.bLot || (!bFootprint && Last.bValid && Last.Edge!=Index)) continue;
		const auto& First=Lot.Samples[0];
		const FVector Local=P-First.P;
		const double D=Local.Dot(First.T), Right=Local.Dot(First.R);
		// The public apron retains its navigation inset except at the shared
		// edge. Here it must meet the drive without a 25 cm invalid strip.
		const bool bThroat=Right>32.75 && Right<=33. && Lot.Id==TEXT("KL") &&
			Works::Paved(P+First.R*(33.-Right));
		if (D>=36. && D<=92. && Right>5. && Right<=((bFootprint || bThroat) ? 33. : 32.75) &&
			(bFootprint || FMath::Abs(Local.Z)<1.5))
		{
			FCountyPosition Bay;
			Bay.Edge=Index; Bay.bValid=Bay.bLot=true;
			Bay.Offset=Right; Bay.D=D; Bay.Z=First.P.Z;
			const double Along=First.T.Dot(Heading);
			Bay.Direction=FMath::Abs(Along)<.1 && Last.bValid ? Last.Direction : (Along<0. ? -1 : 1);
			return Bay;
		}
	}
	// P is the deck position. Only a connected exit can change a tracked road.
	FCountyPosition Hit=Nearest(P,!bFootprint,Last.bValid ? Last.Edge : -1);
	if (!Hit.bValid) return Hit;
	const auto& E=Edges[Hit.Edge];
	const auto A=E.At(Hit.D);
	double Along=A.T.Dot(Heading);
	Hit.Direction=FMath::Abs(Along)<.1 && Last.bValid ? Last.Direction : (Along<0. ? -1 : 1);
	Hit.Grade=E.Grade(Hit.D)*Along;
	const int32 Near=Hit.D<E.Length*.5 ? E.A : E.B;
	const auto& Junction=Nodes[Near];
	const double End=FMath::Min(Hit.D,E.Length-Hit.D);
	if (End<County::Cut && FVector::DistSquared2D(P,Junction.P)<400.)
	{
		bool Inside=false;
		const auto& Poly=Junction.Polygon;
		for (int32 I=0,J=Poly.Num()-1;I<Poly.Num();J=I++)
		{
			const auto& U=Poly[I]; const auto& V=Poly[J];
			if ((U.Y>P.Y)!=(V.Y>P.Y) && P.X<(V.X-U.X)*(P.Y-U.Y)/(V.Y-U.Y)+U.X)
				Inside=!Inside;
		}
		if (Inside)
		{
			if (Last.bValid && Junction.Edges.Contains(Last.Edge)) Hit=Last;
			Hit.Node=Near;
			Hit.Z=Junction.P.Z;
			Hit.Grade=0.;
			Hit.D=Edges[Hit.Edge].A==Near ? 0. : Edges[Hit.Edge].Length;
			return Hit;
		}
	}
	const bool bChange=Last.bValid && Last.Edge!=Hit.Edge;
	Hit.bValid=(bFootprint || !bChange || Last.Node==Near) && End>=County::Cut-.001 &&
		FVector::DistSquared2D(P,A.P)<=5.38*5.38;
	return Hit;
}

FTransform FCounty::Spawn(int32 Edge,double Distance,int32 Direction) const
{
	if (FireTower::Enabled())
	{
		FTransform Pose;
		if (FireTower::M5() || Saddle::IsNetwork())
			return FireTower::SpawnOn(Edge,Distance,Direction,Pose) ? Pose : FTransform::Identity;
		return Edge==FireTower::Edge() && FireTower::Spawn(Distance,Direction,Pose) ? Pose : FireTower::Start();
	}
	const auto& E=Edges[Edge];
	const auto A=E.At(FMath::Clamp(Distance,County::Cut+5.,E.Length-County::Cut-5.));
	const FVector Tangent=A.T+FVector(0.,0.,E.Grade(A.D));
	return FTransform((Tangent*Direction).Rotation(),(A.P+A.R*(1.95*Direction))*100.+FVector(0,0,96));
}
