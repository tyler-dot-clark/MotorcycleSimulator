#include "FlintScene.h"
#include "Algo/BinarySearch.h"

const FFlintRoute& FFlintRoute::Get()
{
	static const FFlintRoute Route;
	return Route;
}

FFlintRoute::FFlintRoute()
{
	// Hermite spans with prescribed tangent at each end of both river approaches.
	static const FVector Bend[] = {
		{-260,0,0}, {620,0,0}, {810,-80,0}, {1000,-180,0}, {1160,-148,0},
		{1280,10,0}, {1350,220,0}, {1310,400,0}, {1080,550,0}, {970,700,0},
		{762,740,0}, {0,740,0}, {-130,610,0}, {-305,540,0}, {-530,575,0},
		{-740,420,0}, {-720,190,0}, {-580,40,0}};
	static const FVector ValleyLoop[] = {
		{-1180,0,0},{-750,0,0},{-375,-60,0},{-160,0,0},{160,0,0},
		{435,-75,0},{680,45,0},{970,65,0},{1190,-74,0},{1430,-90,0},
		{1620,45,0},{1660,248,0},{1530,445,0},{1550,614,0},
		{1740,815,0},{1755,1040,0},{1540,1200,0},{1270,1150,0},
		{1080,1210,0},{905,1420,0},{682,1530,0},{390,1460,0},
		{160,1450,0},{-160,1450,0},{-650,1450,0},{-930,1330,0},
		{-1250,1350,0},{-1500,1210,0},{-1720,825,0},{-1630,555,0},{-1560,215,0},{-1390,45,0}};
	bValley = FParse::Param(FCommandLine::Get(),TEXT("Valley"));
	const TConstArrayView<FVector> Knots = bValley ? MakeArrayView(ValleyLoop) : MakeArrayView(Bend);
	const int32 N=Knots.Num();
	auto Tangent = [&](int32 I)
	{
		if (I==0 || I==1 || (bValley && (I==3 || I==4))) return FVector::ForwardVector;
		if (bValley ? I>=22 && I<=24 : I==10 || I==11) return -FVector::ForwardVector;
		return (Knots[(I+1)%N]-Knots[(I+N-1)%N]).GetSafeNormal();
	};
	for (int32 I=0; I<N; ++I)
	{
		const int32 Next=(I+1)%N;
		const double Size=FVector::Dist(Knots[I],Knots[Next]);
		const int32 Count=FMath::CeilToInt(Size / (bValley ? 2. : 3.));
		for (int32 J=0; J<Count; ++J)
		{
			const double U=double(J)/Count;
			const FVector P=FMath::CubicInterp(Knots[I],Tangent(I)*Size,Knots[Next],Tangent(Next)*Size,U);
			const FVector T=FMath::CubicInterpDerivative(Knots[I],Tangent(I)*Size,Knots[Next],Tangent(Next)*Size,U).GetSafeNormal();
			if (Road.Num()) Length+=FVector::Distance(P,Road.Last().P);
			Road.Add({P,T,FVector(-T.Y,T.X,0),Length});
		}
	}
	Length+=FVector::Distance(Road[0].P,Road.Last().P);
	if (bValley)
	{
		const double East = Nearest(Knots[4]).D;
		const double West = Nearest(Knots[22]).D;
		// Smooth, horizontal approaches at both ends of the ridge.
		for (auto& Point : Road)
		{
			const double U=FMath::Clamp((Point.D-East)/(West-East),0.,1.);
			const double Wave=FMath::Sin(UE_DOUBLE_PI*U);
			Point.P.Z=Wave*Wave*(86. + 8.*FMath::Sin(6.*UE_DOUBLE_PI*U));
		}
		Stations={0.,275.,East-276.,Nearest(Knots[6]).D,Nearest(Knots[9]).D,
			Nearest(Knots[12]).D,Nearest(Knots[16]).D,Nearest(Knots[19]).D,West+57.,
			Nearest(Knots[25]).D,Nearest(Knots[28]).D};
		return;
	}
	Stations={0.,480.,880.,Nearest({1300,60,0}).D,Nearest({786,740,0}).D,
		Nearest({407,740,0}).D,Nearest({-14,740,0}).D,Nearest({-704,480,0}).D};
}

FFlintPoint FFlintRoute::At(double D) const
{
	D = FMath::Fmod(D,Length);
	if (D<0.) D+=Length;
	const int32 I=FMath::Max(0,Algo::UpperBoundBy(Road,D,&FFlintPoint::D)-1);
	const int32 J=(I+1)%Road.Num();
	const double U=(D-Road[I].D)/((J ? Road[J].D : Length)-Road[I].D);
	const FVector T=FMath::Lerp(Road[I].T,Road[J].T,U).GetSafeNormal();
	return {FMath::Lerp(Road[I].P,Road[J].P,U),T,{-T.Y,T.X,0},D};
}

FFlintPoint FFlintRoute::Nearest(FVector P) const
{
	P.Z=0.;
	double Best=UE_DOUBLE_BIG_NUMBER;
	int32 Index=0;
	for (int32 I=0;I<Road.Num();++I)
	{
		const double Dist=FVector::DistSquared2D(P,Road[I].P);
		if (Dist<Best) { Best=Dist; Index=I; }
	}
	const auto& Node=Road[Index];
	const int32 Direction=FVector::DotProduct(P-Node.P,Node.T)<0. ? -1 : 1;
	const auto& Other=Road[(Index+Direction+Road.Num())%Road.Num()];
	const FVector Delta=(Other.P-Node.P)*FVector(1.,1.,0.);
	// Invert the same interpolated normal used for lane spawns. A chord projection
	// alone puts a stopped bike just behind its station on some curved spans.
	double U=FVector::DotProduct(P-Node.P,Delta)/Delta.SizeSquared();
	for (int32 Pass=0;Pass<3;++Pass)
	{
		const FVector T=FMath::Lerp(Node.T,Other.T,U);
		U=FVector::DotProduct(P-Node.P,T)/FVector::DotProduct(Delta,T);
	}
	return At(Node.D + Direction * FMath::Clamp(U,0.,1.) * Delta.Size());
}

int32 FFlintRoute::Sector(double D) const
{
	return FMath::Max(0,Algo::UpperBound(Stations,D+.001)-1);
}

const TCHAR* FFlintRoute::Name(int32 Index) const
{
	if (bValley)
	{
		static const TCHAR* ValleyNames[]={TEXT("Valley Store"),TEXT("Powerline Flats"),TEXT("Flint Crossing"),
			TEXT("Hurricane Creek"),TEXT("Hickory Rise"),TEXT("Cedar Hollow"),TEXT("High Bluff"),
			TEXT("Mill Descent"),TEXT("Lower Bridge"),TEXT("Cotton Bottom"),TEXT("Old County Rd")};
		return ValleyNames[Index];
	}
	static const TCHAR* Names[]={TEXT("Winchester Rd"),TEXT("Flint River"),TEXT("Orchard bends"),
		TEXT("River Walk"),TEXT("Meadow straight"),TEXT("Iron bridge"),TEXT("Riverton hills"),TEXT("West bend")};
	return Names[Index];
}

double FFlintRoute::Grade(double D) const
{
	return bValley ? (At(D+2.).P.Z-At(D-2.).P.Z)*.25 : 0.;
}

FTransform FFlintRoute::Spawn(double D) const
{
	const FFlintPoint P=At(D);
	return FTransform((P.T+FVector(0,0,Grade(D))).Rotation(),100.*(P.P+1.95*P.R)+FVector(0,0,96));
}

FFlintPoint FFlintScene::At(double D) const { return FFlintRoute::Get().At(D); }

double FFlintScene::RoadDistance(FVector P) const
{
	double Best=UE_DOUBLE_BIG_NUMBER;
	for (const auto& Node : Road) Best=FMath::Min(Best,FVector::DistSquared2D(P,Node.P));
	return FMath::Sqrt(Best);
}

double FFlintScene::RiverX(double Y)
{
	if (Y < -65.) return 320. + 96.*(1.-FMath::Cos((Y+65.)*.006));
	if (Y>805.) return 320. - 80.*(1.-FMath::Cos((Y-805.)*.007));
	if (Y<=65. || Y>=675.) return 320.;
	const double Phase=(Y-65.)/610.*UE_DOUBLE_PI;
	return 320.+155.*FMath::Sin(2.*Phase)*FMath::Sin(Phase);
}
