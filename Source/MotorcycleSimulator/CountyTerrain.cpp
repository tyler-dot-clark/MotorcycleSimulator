#include "County.h"
#include "FireTower.h"
#include "MotorWorks.h"
#include "Algo/BinarySearch.h"
#include "ProceduralMeshComponent.h"

namespace CountyLand
{
	constexpr double Water=County::WaterZ, Bed=-10., Subgrade=-.14;
	constexpr int32 Tile=48;
	double Noise(double X,double Y)
	{
		return FMath::PerlinNoise2D(FVector2D(X+41.63,Y-23.74));
	}

	// Broad overlapping folds trend NE/SW. Warp the folds before cutting transverse hollows.
	// The same functions continue beyond the road network to the distant watershed.
	double Relief(double X,double Y)
	{
		const double U=X+.29*Y+315.*Noise(X/1360.,Y/1500.);
		const double V=Y-.18*X+190.*Noise(Y/980.,X/1060.);
		const double Outer=FMath::Max(FMath::Abs(X-820.)-3930.,FMath::Abs(Y-330.)-2340.);
		const double Rim=FMath::SmoothStep(0.,2300.,Outer);
		const double Hills=FMath::SmoothStep(170.,2050.,X)*(1.-.69*FMath::SmoothStep(4350.,5050.,X));
		const double Scale=FMath::Max(Hills,Rim);
		const double Fold=.5+.5*FMath::Cos(.0047*U+.89*Noise(U/450.,V/710.));
		const double Spur=Noise(U/585.,V/809.)+.41*Noise(U/267.,V/317.)+.14*Noise(U/108.,V/172.);
		const double Gorge=FMath::Abs(Noise(V/975.,U/1460.));
		const double Mass=76.+88.*Fold+108.*Spur+116.*Gorge;
		const double Lowland=FMath::SmoothStep(120.,640.,X)*(1.-Scale);
		return Subgrade+Scale*FMath::Max(18.,Mass)+Rim*(132.+174.*Noise(U/1550.,V/1940.))
			+Lowland*(18.+14.*Spur)+Scale*2.6*Noise(X/45.,Y/59.);
	}

	// Signed distance proxy. Intersect the reservoir with a gently shelving upstream face
	// of the dam. The main channel stays open underneath all four bridge spans.
	double Shore(double X,double Y)
	{
		// Use radial distance, not a width driven by Y. Steep changes in width
		// otherwise collapse the entire bank to a couple of metres at an inlet.
		const double Bay=FMath::Min(FVector2D(X+49.,Y-2280.).Size()-383.,
			FVector2D(X-185.,Y-2360.).Size()-271.);
		const double Inlet=FVector2D(X+71.,Y-2010.).Size()-183.;
		const double Lake=FMath::Min(Bay,Inlet)+16.*Noise(X/119.,Y/103.);
		// Keep straight reaches through the abutments, letting the river sweep
		// into alternating bends and gravel bars between successive crossings.
		double ToBridge=UE_DOUBLE_BIG_NUMBER;
		for (double Crossing : {0.,720.,1450.,2640.})
			ToBridge=FMath::Min(ToBridge,FMath::Abs(Y-Crossing));
		const double Drift=FMath::SmoothStep(41.,285.,ToBridge);
		const double Center=Drift*(21.*FMath::Sin(Y*.013)+8.*Noise(1.,Y/121.));
		const double Channel=FMath::Abs(X-Center)-39.-Drift*8.*Noise(X/91.,Y/113.);
		return FMath::Min(Channel,FMath::Max(Lake,Y-2619.));
	}

	// Separable spacing gives finer sampling on the climbs. Beyond the county, gradually
	// open the spacing to 80 m. Each row and column continues across the entire surface.
	TArray<double> Axis(int32 Lo,int32 Hi,bool bEast)
	{
		TArray<double> Values;
		auto Margin=[](int32 I) {return I<=12 ? 10*I : I<=24 ? 120+20*(I-12) :
			I<=40 ? 360+40*(I-24) : 1000+80*(I-40);};
		for (int32 I=146;I>0;--I) Values.Add(Lo-Margin(I));
		for (int32 I=Lo;I<=Hi;I+=(bEast && I<-160 ? 10 : 5)) Values.Add(I);
		for (int32 I=1;I<=146;++I) Values.Add(Hi+Margin(I));
		return Values;
	}

	struct FAnchor
	{
		float Z=0.f;
		float DistSq=MAX_flt;
		bool Fixed() const {return DistSq<MAX_flt;}
		void Place(double Height,double Distance=0.)
		{
			if (Distance<DistSq) {Z=float(Height); DistSq=float(Distance);}
		}
	};

	struct FField
	{
		const TArray<double> X=Axis(-3200,4870,true), Y=Axis(-2120,2810,false);
		const int32 W=X.Num(), H=Y.Num();
		TArray<float> Z;
		int32 At(int32 I,int32 J) const {return J*W+I;}
		FVector Vertex(int32 I,int32 J) const {return {X[I],Y[J],Z[At(I,J)]};}

		void Constrain(TArray<FAnchor>& Locks) const
		{
			auto Visit=[&](FVector P,double R,auto Fn)
			{
				const int32 Left=Algo::LowerBound(X,P.X-R);
				for (int32 J=Algo::LowerBound(Y,P.Y-R);J<H && Y[J]<=P.Y+R;++J)
				for (int32 I=Left;I<W && X[I]<=P.X+R;++I)
					Fn(FVector(X[I],Y[J],0.),Locks[At(I,J)]);
			};
			for (const auto& E : FCounty::Get().Edges)
			{
				// Lock at least one cell diagonal beyond the paved footprint. Project
				// onto complete segments so long entrance knots and grades stay smooth.
				for (int32 K=1;K<E.Samples.Num();++K)
				{
					const FVector A=E.Samples[K-1].P, L=E.Samples[K].P-A;
					const double Inv=1./L.SizeSquared2D();
					Visit(A+L*.5,13.+L.Size2D()*.5,[&](FVector P,FAnchor& Lock)
					{
						const double T=FMath::Clamp(((P.X-A.X)*L.X+(P.Y-A.Y)*L.Y)*Inv,0.,1.);
						const FVector Q=A+L*T;
						const double Sq=FVector::DistSquared2D(P,Q);
						if (Sq<=169.) Lock.Place(Q.Z+Subgrade,Sq);
					});
				}
				if (E.bLot)
				{
					const auto Frame=E.At(64.);
					Visit(Frame.P+Frame.R*27.,67.,[&](FVector P,FAnchor& Lock)
					{
						const FVector Delta=P-Frame.P;
						if (FMath::Abs(Delta.Dot(Frame.T))<=42. && FMath::Abs(Delta.Dot(Frame.R)-27.)<=33.)
							Lock.Place(Frame.P.Z+Subgrade);
					});
				}
			}
			for (const auto& N : FCounty::Get().Nodes)
				Visit(N.P,27.,[&](FVector P,FAnchor& Lock)
				{
					if (FVector::DistSquared2D(P,N.P)<=27.*27.) Lock.Place(N.P.Z+Subgrade);
				});
			// Use the existing country-wide cut/fill and erosion passes to join
			// the private deck to the valley. Public and shoreline locks win.
			Visit(Works::P(193.,396.),310.,[](FVector Point,FAnchor& Lock)
			{
				double Height=0.;
				if (!Lock.Fixed() && Works::GradeLand(Point,Height)) Lock.Place(Height);
			});
			for (int32 J=0;J<H;++J)
			for (int32 I=0;I<W;++I)
			{
				if (FMath::Abs(X[I])>620.) continue;
				const double D=Shore(X[I],Y[J]);
				if (D<16.) Locks[At(I,J)].Place(FMath::Lerp(Bed,Subgrade,FMath::SmoothStep(-11.,15.,D)),-1.);
			}
		}

		FField()
		{
			TArray<FAnchor> Locks;
			Locks.SetNum(W*H);
			Constrain(Locks);
			Z.SetNumUninitialized(W*H);
			TArray<float> Grade;
			Grade.SetNumUninitialized(W*H);
			for (int32 J=0;J<H;++J)
			for (int32 I=0;I<W;++I)
			{
				const int32 K=At(I,J);
				Z[K]=Locks[K].Fixed() ? Locks[K].Z : float(Relief(X[I],Y[J]));
				Grade[K]=float(.415+.165*Noise(X[I]/138.,Y[J]/165.));
				if (X[I]>180. && X[I]<345. && Y[J]>310. && Y[J]<740.)
					Grade[K]=float(Works::GradeLimit({X[I],Y[J],0.},Grade[K]));
			}

			// Propagate cuts and fills across the *whole* field. Two directional sweeps
			// spread lower envelopes first, then upper ones. No nearest-road ownership
			// boundary survives between roads at different heights.
			for (float Sign : {1.f,-1.f})
			for (int32 Step : {1,-1})
			{
				for (int32 J=Step>0 ? 0 : H-1;J>=0 && J<H;J+=Step)
				for (int32 I=Step>0 ? 0 : W-1;I>=0 && I<W;I+=Step)
				{
					const int32 K=At(I,J);
					if (Locks[K].Fixed()) continue;
					float Limit=Sign*Z[K];
					const bool bX=X.IsValidIndex(I-Step), bY=Y.IsValidIndex(J-Step);
					const float DX=bX ? float(FMath::Abs(X[I]-X[I-Step])) : 0.f;
					const float DY=bY ? float(FMath::Abs(Y[J]-Y[J-Step])) : 0.f;
					auto Bound=[&](int32 L,float D)
					{
						Limit=FMath::Min(Limit,Sign*Z[L]+.5f*D*(Grade[K]+Grade[L]));
					};
					if (bX) Bound(K-Step,DX);
					if (bY)
					{
						Bound(K-W*Step,DY);
						const float Diag=FMath::Sqrt(DX*DX+DY*DY);
						if (bX) Bound(K-(W+1)*Step,Diag);
						if (X.IsValidIndex(I+Step)) Bound(K-(W-1)*Step,FMath::Sqrt(
							FMath::Square(float(X[I+Step]-X[I]))+DY*DY));
					}
					Z[K]=Limit*Sign;
				}
			}
			// Diffuse in metres, not in sample counts. At the far river, e.g., a
			// 5 m east-west interval can meet an 80 m north-south interval.
			auto Weights=[](const TArray<double>& Values)
			{
				TArray<FVector2f> Result;
				Result.SetNum(Values.Num());
				for (int32 I=1;I<Values.Num()-1;++I)
				{
					const double A=Values[I]-Values[I-1], B=Values[I+1]-Values[I];
					Result[I]=FVector2f(float(7.25/(A*(A+B))),float(7.25/(B*(A+B))));
				}
				return Result;
			};
			const auto WX=Weights(X), WY=Weights(Y);
			TArray<float> Temp=Z;
			for (int32 Pass=0;Pass<10;++Pass)
			{
				for (int32 J=1;J<H-1;++J)
				for (int32 I=1;I<W-1;++I)
				{
					const int32 K=At(I,J);
					if (Locks[K].Fixed()) continue;
					const float C=Z[K];
					Temp[K]=C+WX[I].X*(Z[K-1]-C)+WX[I].Y*(Z[K+1]-C)
						+WY[J].X*(Z[K-W]-C)+WY[J].Y*(Z[K+W]-C);
				}
				Swap(Temp,Z);
			}
		}

		// Same NW-SE diagonal as the index buffer. Return the local triangle plane
		// rather than a bilinear approximation that would float roots on steep banks.
		double Sample(FVector P,double* Slope=nullptr,FVector* Face=nullptr) const
		{
			const int32 I=FMath::Clamp(Algo::UpperBound(X,P.X)-1,0,W-2);
			const int32 J=FMath::Clamp(Algo::UpperBound(Y,P.Y)-1,0,H-2);
			const double DX=X[I+1]-X[I], DY=Y[J+1]-Y[J];
			const double U=FMath::Clamp((P.X-X[I])/DX,0.,1.), V=FMath::Clamp((P.Y-Y[J])/DY,0.,1.);
			const int32 K=At(I,J);
			const double A=Z[K], B=Z[K+1], C=Z[K+W+1], D=Z[K+W];
			const double RiseX=U>V ? B-A : C-D, RiseY=U>V ? C-B : D-A;
			if (Slope) *Slope=FMath::Sqrt(FMath::Square(RiseX/DX)+FMath::Square(RiseY/DY));
			if (Face) *Face=FVector(-RiseX/DX,-RiseY/DY,1.).GetSafeNormal();
			return A+U*RiseX+V*RiseY;
		}

		FVector Normal(int32 I,int32 J) const
		{
			const int32 L=FMath::Max(0,I-1), R=FMath::Min(W-1,I+1);
			const int32 T=FMath::Max(0,J-1), B=FMath::Min(H-1,J+1);
			return FVector((Z[At(L,J)]-Z[At(R,J)])/(X[R]-X[L]),
				(Z[At(I,T)]-Z[At(I,B)])/(Y[B]-Y[T]),1.).GetSafeNormal();
		}
	};

	const FField& Field()
	{
		static const FField Data;
		return Data;
	}

	FColor Tint(FVector P,FVector N,FVector2D& Layers)
	{
		const float Trees=float(County::ForestCover(P));
		const float Var=float(Noise(P.X/54.,P.Y/44.));
		const FLinearColor Meadow=FMath::Lerp(FLinearColor(.089f,.152f,.029f),
			FLinearColor(.192f,.213f,.048f),.44f+Var*.53f);
		const FLinearColor Woods=FMath::Lerp(FLinearColor(.022f,.063f,.029f),
			FLinearColor(.066f,.102f,.026f),.55f+.55f*Var);
		FLinearColor Base=FMath::Lerp(Meadow,Woods,Trees);
		const float Rock=float(FMath::SmoothStep(.054,.128,1.-N.Z+.036*Var));
		Layers=FVector2D(Trees,Rock);
		Base=FMath::Lerp(Base,FLinearColor(.126f,.102f,.068f),Rock*.69f);
		if (P.Z<-1.) Base=FMath::Lerp(Base,FLinearColor(.167f,.128f,.068f),
			float(FMath::SmoothStep(1.,4.,-P.Z)));
		return (Base*float(1.+.32*Noise(P.X/15.,P.Y/19.))).ToFColor(true);
	}

	void Render(const FField& F,FFlintScene& S)
	{
		// Duplicate only perimeter samples. Both copies use global neighbours for
		// shading and identical world UVs so future surface layers can cross tiles.
		for (int32 Y=0;Y<F.H-1;Y+=Tile)
		for (int32 X=0;X<F.W-1;X+=Tile)
		{
			const int32 W=FMath::Min(Tile+1,F.W-X), H=FMath::Min(Tile+1,F.H-Y);
			FProcMeshSection Mesh;
			Mesh.ProcVertexBuffer.Reserve(W*H);
			Mesh.ProcIndexBuffer.Reserve(6*(W-1)*(H-1));
			for (int32 J=0;J<H;++J)
			for (int32 I=0;I<W;++I)
			{
				const FVector P=F.Vertex(X+I,Y+J);
				auto& V=Mesh.ProcVertexBuffer.AddDefaulted_GetRef();
				V.Position=P*100.;
				V.Normal=F.Normal(X+I,Y+J);
				V.Tangent=FProcMeshTangent(FVector(V.Normal.Z,0.,-V.Normal.X).GetSafeNormal(),false);
				V.Color=Tint(P,V.Normal,V.UV1);
				V.UV0=FVector2D(P.X,P.Y);
				Mesh.SectionLocalBox+=V.Position;
				if (!I || !J) continue;
				const uint32 C=J*W+I, D=C-1, A=D-W, B=C-W;
				Mesh.ProcIndexBuffer.Append({A,C,B,A,D,C});
			}
			S.GroundTile({X/Tile,Y/Tile},W,H,MoveTemp(Mesh));
		}
	}
}

double FCounty::Ground(FVector P) const
{
	if (FireTower::Enabled())
	{
		double Z;
		FVector Face;
		// Below the loader's strict coordinate range. Contact uses TerrainPoint's
		// validity flag directly, so this scenery-only sentinel is never a floor.
		return County::TerrainPoint(P,Z,Face) ? Z : -1.e6;
	}
	return CountyLand::Field().Sample(P);
}

bool County::TerrainPoint(FVector P,double& Z,FVector& Face)
{
	if (FireTower::Enabled())
	{
		FireTowerData::Hit Hit;
		if (P.ContainsNaN() || !FireTower::Data().Query(P.X,P.Y,Hit) || !(Hit.NZ>1.e-8)) return false;
		Z=Hit.Z;
		Face=FVector(Hit.NX,Hit.NY,Hit.NZ).GetSafeNormal();
		return true;
	}
	const auto& Land=CountyLand::Field();
	if (P.ContainsNaN() || P.X<Land.X[0] || P.X>Land.X.Last() || P.Y<Land.Y[0] || P.Y>Land.Y.Last())
		return false;
	Z=Land.Sample(P,nullptr,&Face);
	return true;
}

double County::Slope(FVector P)
{
	if (FireTower::Enabled())
	{
		double Z;
		FVector Face;
		return TerrainPoint(P,Z,Face) ? Face.Size2D()/Face.Z : MAX_dbl;
	}
	double Result=0.;
	CountyLand::Field().Sample(P,&Result);
	return Result;
}

double County::ForestCover(FVector P)
{
	using namespace CountyLand;
	const double Woods=FMath::SmoothStep(5.,67.,P.Z);
	const double Riparian=1.-FMath::SmoothStep(50.,172.,FMath::Abs(P.X));
	const double Cluster=.77*Noise(P.X/322.,P.Y/260.)+.36*Noise(P.X/86.,P.Y/117.);
	return FMath::SmoothStep(-.39,.48,Cluster+.49*Woods+.4*Riparian+(P.X<0. ? -.32 : -.11));
}

void County::BuildTerrain(FFlintScene& S)
{
	using namespace CountyLand;
	const auto& Land=Field();
	Render(Land,S);
	const bool bArt=County::Enhanced();
	TGuardValue<ECountyLayer> Surface(S.Layer,ECountyLayer::Water);
	FRandomStream Riparian(85193);
	// The excavated bed defines the waterline, including the reservoir. Keep the
	// water planar, with hidden edges well inside the banks.
	for (int32 J=1;J<Land.H;++J)
	{
		const double A=Land.Y[J-1], B=Land.Y[J];
		const double Extent=B>=1750. && A<=2660. ? 600. : 108.;
		if (bArt)
		{
			// Resolve depth through the shoals and the wakes under the bridges.
			for (double X=-Extent;X<Extent;X+=6.)
			{
				const FVector P(X,A,Water), Q(X+6.,A,Water), R(X+6.,B,Water), T(X,B,Water);
				if (FMath::Min(FMath::Min(Land.Sample(P),Land.Sample(Q)),FMath::Min(Land.Sample(R),Land.Sample(T)))>Water+5.) continue;
				S.Quad(P,Q,R,T,FLinearColor::White);
				if (FMath::Abs(A)>3600. || Riparian.FRand()>.54f || FMath::Abs(Land.Sample(P)-Water)>.67) continue;
				TGuardValue<ECountyLayer> Shoreline(S.Layer,ECountyLayer::Base);
				const int32 Count=Riparian.RandRange(9,24);
				for (int32 K=0;K<Count;++K)
				{
					FVector Root=P+FVector(Riparian.FRandRange(-1.f,1.f),Riparian.FRandRange(-1.8f,1.8f),0.);
					Root.Z=Land.Sample(Root)-.07;
					const FVector Tip=Root+FVector(.21,Riparian.FRandRange(-.27f,.27f),Riparian.FRandRange(.73f,1.55f));
					const FVector W(.052,.025,0.);
					S.Tri(Root-W,Root+W,Tip,{.139f,.194f,.034f});
					S.Tri(Root-W,Tip,Root+W,{.111f,.159f,.021f});
				}
			}
			continue;
		}
		const float Light=float(1.+.065*Noise(A*.08,27.));
		S.Quad({-Extent,A,Water},{Extent,A,Water},{Extent,B,Water},{-Extent,B,Water},
			FLinearColor(.024f,.104f,.113f)*Light);
	}
	UE_LOG(LogTemp,Display,TEXT("County landscape grid=%dx%d triangles=%d"),Land.W,Land.H,2*(Land.W-1)*(Land.H-1));
}

#if WITH_DEV_AUTOMATION_TESTS
bool County::VerifyTerrain()
{
	using namespace CountyLand;
	const auto& F=Field();
	const auto& Map=FCounty::Get();
	double Peak=0., MinGap=MAX_dbl, MaxGap=0., MaxError=0.;
	int32 Samples=0, Spans=0, Invalid=0;
	FVector Steepest=FVector::ZeroVector;
	// Check both triangles of every cell, including the transition into the horizon.
	for (int32 J=1;J<F.H;++J)
	for (int32 I=1;I<F.W;++I)
	{
		const FVector A=F.Vertex(I-1,J-1), B=F.Vertex(I,J-1), C=F.Vertex(I,J), D=F.Vertex(I-1,J);
		for (FVector Corner : {B,D})
		{
			const FVector N=(Corner-A).Cross(C-A);
			if (N.ContainsNaN() || FMath::Abs(N.Z)<1.) {++Invalid; continue;}
			const double Gradient=N.Size2D()/FMath::Abs(N.Z);
			if (Gradient>Peak) {Peak=Gradient; Steepest=Corner;}
			if (I%Tile==0 || J%Tile==0)
			{
				const FVector Center=(A+C+Corner)/3.;
				MaxError=FMath::Max(MaxError,FMath::Abs(F.Sample(Center)-Center.Z));
			}
		}
	}
	auto Probe=[&](FVector P)
	{
		const double Gap=P.Z-F.Sample(P);
		MinGap=FMath::Min(MinGap,Gap);
		if (FMath::Abs(P.X)>58.) MaxGap=FMath::Max(MaxGap,Gap);
		++Samples;
	};
	for (const auto& E : Map.Edges)
	{
		for (int32 K=1;K<E.Samples.Num();++K)
		{
			const auto& A=E.Samples[K-1];
			const auto& B=E.Samples[K];
			for (double T : {0.,.5,1.})
			for (double R : {-5.5,-3.9,-2.,0.,2.,3.9,5.5})
				Probe(FMath::Lerp(A.P+A.R*R,B.P+B.R*R,T));
			if (E.bBridge && A.P.X*B.P.X<=0. && A.P.X!=0.)
			{
				if (F.Sample({0.,A.P.Y,0.})<Water-2.) ++Spans;
			}
		}
		if (E.bLot)
		{
			const auto A=E.At(36.);
			for (double D=0.;D<=56.;D+=1.)
			for (double R=5.;R<=33.;R+=1.) Probe(A.P+A.T*D+A.R*R);
		}
	}
	for (const auto& Node : Map.Nodes)
	{
		Probe(Node.P);
		for (FVector P : Node.Polygon)
			for (int32 I=1;I<=8;++I) Probe(FMath::Lerp(Node.P,P,I/8.));
	}
	UE_LOG(LogTemp,Display,TEXT("CountyTest terrain invalid=%d peakSlope=%.4f borderPlaneErrorM=%.8f samples=%d gapM=%.4f..%.4f channels=%d"),
		Invalid,Peak,MaxError,Samples,MinGap,MaxGap,Spans);
	UE_LOG(LogTemp,Display,TEXT("CountyTest steepest terrain at %s"),*Steepest.ToString());
	return Invalid==0 && Peak<.95 && MaxError<1.e-6 && MinGap>.045 && MaxGap<.32 && Spans==4;
}
#endif
