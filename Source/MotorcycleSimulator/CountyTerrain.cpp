#include "County.h"

namespace CountyLand
{
	// River banks widen south of the low bridge, then narrow at the spillway.
	double Bank(double Y)
	{
		const double T=FMath::SmoothStep(1830.,2320.,Y)*FMath::SmoothStep(0.,25.,2634.-Y);
		return 39.+T*(413.+39.*FMath::Sin(Y*.024)+23.*FMath::Cos(Y*.052));
	}

	void Basin(FFlintScene& S)
	{
		const FLinearColor Turf(.084f,.151f,.042f), Water(.042f,.145f,.164f);
		for (double Y=-4240.;Y<4400.;Y+=8.)
		{
			const double A=Bank(Y), B=Bank(Y+8.);
			const float Wave=float(.97+.057*FMath::Sin(Y*.413));
			S.Quad({-A,Y,-6.},{A,Y,-6.},{B,Y+8.,-6.},{-B,Y+8.,-6.},Water*Wave);
			for (double Side : {-1.,1.})
			{
				const FVector U(A*Side,Y,-6.02), V(B*Side,Y+8.,-6.02);
				const FVector L((A+14.)*Side,Y,-.21), R((B+14.)*Side,Y+8.,-.21);
				S.Quad(U,L,R,V,{.178f,.152f,.089f});
				S.Quad(L,{Side*7600.,Y,-.21},{Side*7600.,Y+8.,-.21},R,Turf);
			}
		}
	}

	// A shared terrain grid under the eastern cuts. Scatter each high road over a
	// loose envelope and cap it against *every* nearby road, including lower decks.
	void Uplands(FFlintScene& S)
	{
		constexpr int32 NX=207, NY=222;
		constexpr double Step=25.;
		struct FCell { double Z=-2., Ceiling=500.; };
		TArray<FCell> Grid;
		Grid.SetNum(NX*NY);
		for (const auto& E : FCounty::Get().Edges)
		for (int32 I=0;I<E.Samples.Num();I+=3)
		{
			const FVector P=E.Samples[I].P;
			if (P.X<0.) continue;
			const int32 X0=FMath::RoundToInt(P.X/Step),Y0=FMath::RoundToInt(P.Y/Step)+104;
			for (int32 Y=FMath::Max(0,Y0-24);Y<=FMath::Min(NY-1,Y0+24);++Y)
			for (int32 X=FMath::Max(0,X0-24);X<=FMath::Min(NX-1,X0+24);++X)
			{
				FCell& C=Grid[Y*NX+X];
				const double D=FMath::Sqrt(FMath::Square(X*Step-P.X)+FMath::Square((Y-104)*Step-P.Y));
				C.Z=FMath::Max(C.Z,P.Z-.32*D);
				C.Ceiling=FMath::Min(C.Ceiling,P.Z-6.+.43*FMath::Max(0.,D-42.));
			}
		}
		auto Point=[&](int32 X,int32 Y)
		{
			const FCell& C=Grid[Y*NX+X];
			const double Height=FMath::Min(C.Ceiling,C.Z*(.93+.066*FMath::Cos(.47*X+.19*Y)));
			return FVector(X*Step,(Y-104)*Step,Height);
		};
		for (int32 Y=1;Y<NY;++Y)
		for (int32 X=1;X<NX;++X)
		{
			const FVector A=Point(X-1,Y-1), B=Point(X,Y-1), C=Point(X,Y), D=Point(X-1,Y);
			if (FMath::Max(FMath::Max(A.Z,B.Z),FMath::Max(C.Z,D.Z))<-.3) continue;
			S.Quad(A,B,C,D,{.063f,.127f,.041f});
		}
	}

	void Horizon(FFlintScene& S)
	{
		for (int32 Layer=0;Layer<3;++Layer)
		{
			auto Rim=[&](int32 I)
			{
				const double A=I*2.*UE_DOUBLE_PI/900.;
				const double Radius=5640.+Layer*650.+170.*FMath::Sin(21.*A+Layer);
				const double H=296.+126.*Layer+100.*FMath::Sin(13.*A+Layer)+43.*FMath::Sin(37.*A)+15.*FMath::Sin(153.*A);
				return FVector(850.+Radius*FMath::Cos(A),310.+Radius*.81*FMath::Sin(A),H);
			};
			for (int32 I=0;I<900;++I)
			{
				const FVector A=Rim(I), B=Rim(I+1);
				const FVector V=(FVector(850.,310.,0.)-A).GetSafeNormal2D()*620.;
				S.Quad(A,B,B+V-FVector(0,0,B.Z+10.),A+V-FVector(0,0,A.Z+10.),{.046f,.102f,.068f});
			}
		}
	}
}

void County::BuildTerrain(FFlintScene& S)
{
	const auto& Graph=FCounty::Get();
	CountyLand::Basin(S);
	CountyLand::Uplands(S);
	CountyLand::Horizon(S);
	for (const auto& N : Graph.Nodes)
	{
		if (N.P.Z<=0.) continue;
		for (int32 I=0;I<32;++I)
		{
			auto Radial=[](int32 J) {return FRotator(0,J*11.25,0).Vector();};
			const FVector P=N.P-FVector(0,0,.17), A=P+Radial(I)*45., B=P+Radial(I+1)*45.;
			S.Tri(P,A,B,{.114f,.194f,.049f});
			S.Quad(A,B,B-FVector(0,0,80),A-FVector(0,0,80),{.078f,.118f,.036f});
		}
	}
	FRandomStream R(749);
	for (const auto& E : Graph.Edges)
	for (double Side : {-1.,1.})
	{
		constexpr double Offsets[]={5.5,7.5,14.,26.,43.,57.};
		FVector Previous[6];
		for (int32 I=0;I<E.Samples.Num();++I)
		{
			const auto& A=E.Samples[I];
			FVector Points[6];
			for (int32 J=0;J<6;++J)
			{
				FVector P=A.P+A.R*(Side*Offsets[J]);
				P.Z=J==0 ? A.P.Z-.04 : Graph.Ground(P);
				// Dip under intersecting verges to avoid fighting at grade level.
				if (J>0) P.Z-=.035*FMath::Clamp(Offsets[J]/15.,0.,1.)+.002*double(&E-Graph.Edges.GetData());
				if (J>0 && P.Z>A.P.Z+Offsets[J]*.58) P.Z=A.P.Z;
				Points[J]=P;
			}
			if (I>0 && (!E.bBridge || FMath::Abs(A.P.X+E.Samples[I-1].P.X)>=108.))
			{
				for (int32 J=1;J<6;++J)
				{
					const float Light=float(1.+.065*FMath::Sin(A.D*.017)+.035*R.FRand());
					const FLinearColor C=(J==1 ? FLinearColor(.181f,.249f,.052f) :
						A.P.Z>28. ? FLinearColor(.075f,.138f,.038f) : FLinearColor(.112f,.192f,.047f))*Light;
					if (Side>0.) S.Quad(Previous[J-1],Points[J-1],Points[J],Previous[J],C);
					else S.Quad(Previous[J],Points[J],Points[J-1],Previous[J-1],C);
				}
				const FVector Drop(0,0,85.);
				if (A.P.Z>0.) S.Quad(Previous[5],Points[5],Points[5]-Drop,Previous[5]-Drop,{.078f,.137f,.044f});
				if (Side>0. && A.P.Z>36. && FMath::Sin(A.D*.026)>.57 && FMath::Min(A.D,E.Length-A.D)>190.)
				{
					for (int32 J=0;J<3;++J)
					{
						// Each bed extends below grade with closed end faces. Vary
						// the strike gently, keeping every layer embedded in the bank.
						const double Height=1.61+J*.89+.21*FMath::Sin(A.D*.27+J);
						const FVector P=A.P+A.R*(8.6+J*1.1+.29*FMath::Cos(A.D*.6+J))+FVector(0,0,Height);
						const FVector Ridge=A.R*4.5-FVector(0,0,1.);
						const FVector Foot=-A.R*.34-FVector(0,0,Height+.65);
						const FVector U=P-A.T*1.94, V=P+A.T*1.94;
						const FLinearColor Rock=FLinearColor(.209f,.176f,.155f)*R.FRandRange(.75f,1.15f);
						S.Quad(U+Foot,V+Foot,V,U,Rock);
						S.Quad(U,V,V+Ridge,U+Ridge,Rock*1.23f);
						S.Quad(U,U+Ridge,U+Ridge+Foot,U+Foot,Rock*.78f);
						S.Quad(V+Foot,V+Ridge+Foot,V+Ridge,V,Rock*.86f);
					}
				}
			}
			for (int32 J=0;J<6;++J) Previous[J]=Points[J];
		}
	}
}
