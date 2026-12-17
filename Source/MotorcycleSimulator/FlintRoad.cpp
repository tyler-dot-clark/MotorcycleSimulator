#include "FlintScene.h"

namespace FlintRoad
{
	const FLinearColor White(.79f,.775f,.705f);
	const FLinearColor Gold(.98f,.493f,.021f);
	const FLinearColor Galvanized(.245f,.282f,.292f);
	const FLinearColor Black(.012f,.016f,.022f);
	const FLinearColor Green(.01f,.183f,.096f);

	FVector AtEdge(const FFlintPoint& P, double Y, double Z=0.)
	{
		return P.P + P.R*Y + FVector(0.,0.,Z);
	}

	// The paint and wear bands are inlaid in a single continuous surface.
	// Adjacent samples share the same lateral offsets, including at the lap seam.
	void Pavement(FFlintScene& S)
	{
		FRandomStream Rand(7358);
		for (int32 I=0; I<S.Road.Num(); ++I)
		{
			const FFlintPoint& A=S.Road[I];
			const FFlintPoint& B=S.Road[(I+1)%S.Road.Num()];
			const double X=(A.P.X+B.P.X)*.5;
			const bool bBridge=FMath::Abs(X-320.)<39.;
			const float Value=.059f + .003f*float(FMath::Sin(A.D*.18)) + Rand.FRandRange(-.0012f,.0012f);
			auto Tar=[&](float Shade)
			{
				return FLinearColor(Value*Shade,Value*Shade*1.035f,Value*Shade*1.092f);
			};
			auto Strip=[&](double Lo, double Hi, FLinearColor Tint, double Z0=0., double Z1=0.)
			{
				if (Hi<Lo)
				{
					Swap(Lo,Hi);
					Swap(Z0,Z1);
				}
				S.Quad(AtEdge(A,Lo,Z0),AtEdge(B,Lo,Z0),AtEdge(B,Hi,Z1),AtEdge(A,Hi,Z1),Tint);
			};
			Strip(-.063,.063,Tar(.86f));
			for (double Side : {-1.,1.})
			{
				const float Worn=Rand.FRandRange(.865f,.98f);
				Strip(.063*Side,.185*Side,{Worn,Worn*.57f,.032f});
				Strip(.185*Side,.97*Side,Tar(1.f));
				Strip(.97*Side,1.43*Side,Tar(.907f));
				Strip(1.43*Side,2.47*Side,Tar(.974f));
				Strip(2.47*Side,2.93*Side,Tar(.907f));
				Strip(2.93*Side,3.78*Side,Tar(1.f));
				Strip(3.78*Side,3.92*Side,White);
				Strip(3.92*Side,4.6*Side,Tar(1.13f));

				if (!bBridge)
				{
					const float Gravel=Rand.FRandRange(.258f,.319f);
					Strip(4.6*Side,4.8*Side,{.149f,.133f,.115f},0.,-.014);
					Strip(4.8*Side,5.8*Side,{Gravel,Gravel*.847f,Gravel*.644f},-.014,-.08);
					for (int32 J=0; J<7; ++J)
					{
						const double U=Rand.FRand();
						const double L=Rand.FRandRange(4.48f,5.06f);
						const FVector Spot=FMath::Lerp(AtEdge(A,L*Side),AtEdge(B,L*Side),U) +
							FVector(0.,0.,.012 - FMath::Max(0., L-4.6)*.067);
						const FVector Along=A.T*Rand.FRandRange(.026f,.138f);
						S.Tri(Spot-Along,Spot+Along,Spot+A.R*.066, J%2 ? Tar(1.37f) : FLinearColor(.30f,.255f,.209f));
					}
				}
			}
			if (I%4==0)
			{
				const double Yaw=A.T.Rotation().Yaw;
				S.Box(A.P+FVector(0,0,.012),{.115,.10,.024},Black,Yaw);
				S.Box(A.P+FVector(0,0,.023),{.124,.079,.017},Gold,Yaw);
			}

			// Thin tar repairs across part of a lane.
			if (!bBridge && Rand.FRand()<.086f)
			{
				const double Side=Rand.FRand()>.5f ? 1. : -1.;
				const double Reach=Rand.FRandRange(1.3f,3.36f);
				FVector P=AtEdge(A,Side*3.72,.008)+A.T*.85;
				for (int32 J=0; J<8; ++J)
				{
					const FVector Q=P-A.R*(Side*Reach/8.)+A.T*Rand.FRandRange(-.145f,.272f);
					const FVector W=A.T*Rand.FRandRange(.011f,.026f);
					S.Quad(P-W,P+W,Q+W,Q-W,Tar(.44f));
					P=Q;
				}
			}
		}
	}

	void Label(FFlintScene& S,double D,const TCHAR* Name,double Width,double Height,FLinearColor Back)
	{
		const FFlintPoint Site=S.At(D);
		const FVector Foot=AtEdge(Site,6.21+Width*.5);
		const double Yaw=Site.T.Rotation().Yaw;
		const FVector Center=Foot+FVector(0.,0.,Height);
		const double H=Width>2. ? .74 : .56;
		S.Reserve(Foot,Width*.55);
		S.Box(Foot+FVector(0.,0.,Height*.5-.072),{.085,.088,Height+.18},Galvanized,Yaw);
		S.Box(Center,{.068,Width,H},White,Yaw);
		S.Box(Center-Site.T*.041,{.026,Width-.059,H-.059},Back,Yaw);
		S.Text(Center-Site.T*.07,Yaw+180.,Width>2. ? .415 : .289,Name,White);
	}

	void Chevrons(FFlintScene& S,double D,double Turn,int32 Count)
	{
		for (int32 J=0; J<Count; ++J)
		{
			const FFlintPoint Site=S.At(D+J*23.);
			const FVector Center=AtEdge(Site,-Turn*6.42,1.77);
			const FFlintPoint Facing=S.At(D+J*23.-19.);
			const double Angle=Facing.T.Rotation().Yaw;
			S.Reserve(Center,1.);
			S.Box(Center-FVector(0,0,.925),{.081,.081,1.95},Galvanized,Angle);
			S.Box(Center,{.068,.829,1.03},Black,Angle);
			const FVector Mid=Center-Facing.T*.045;
			S.Box(Mid,{.033,.78,.987},Gold,Angle);
			const FVector W=Facing.R*Turn*.312;
			const FVector Tip=Mid-Facing.T*.034+Facing.R*Turn*.329;
			for (double Side : {-1.,1.})
			{
				const FVector Tail=Tip-W+FVector(0.,0.,.463*Side);
				S.Quad(Tail,Tail-W,Tip-W,Tip,Black);
			}
		}
	}

	void Roadside(FFlintScene& S)
	{
		// Measured from the spawn datum at the start of the Winchester straight.
		// Narrow shoulder ticks remain visible in the peripheral view at speed.
		struct FMark { int32 Feet; const TCHAR* Legend; };
		const FMark Marks[]={{0,TEXT("0 - 60")},{60,TEXT("60 FT")},{330,TEXT("330 FT")},
			{660,TEXT("1/8 MI")},{1000,TEXT("1000 FT")},{1320,TEXT("1/4 MI")}};
		for (const auto& M : Marks)
		{
			const double D=M.Feet*.3048;
			const bool bLong=M.Feet==1320 || M.Feet==0;
			Label(S,D,M.Legend,1.62,1.31,bLong?Green:Black);
			const FFlintPoint Site=S.At(D);
			S.Box(AtEdge(Site,4.267,.009),{.129,.64,.015},White);
			if (bLong) S.Box(AtEdge(Site,4.267,.009)+Site.T*.35,{.129,.64,.015},White);
		}
		Label(S,49.,TEXT("Winchester Rd"),3.48,2.17,Green);

		// On the outside of the bends as seen in the forward direction.
		Chevrons(S,911.,-1.,3);
		Chevrons(S,1349.,1.,3);
		Chevrons(S,2366.,-1.,3);
		Chevrons(S,2521.,1.,3);
		Chevrons(S,3532.,1.,4);
		Chevrons(S,3690.,-1.,3);
		Chevrons(S,4103.,1.,3);
		Chevrons(S,4412.,1.,3);
		Chevrons(S,4662.,1.,3);

		for (double D=125.; D<S.Length-20.; D+=64.)
		{
			const FFlintPoint Site=S.At(D);
			if (FMath::Abs(Site.P.X-320.)<64.) continue;
			const double Yaw=Site.T.Rotation().Yaw;
			for (double Side : {-1.,1.})
			{
				const FVector Base=AtEdge(Site,5.98*Side);
				if (S.Settlement(Base)) continue;
				S.Box(Base+FVector(0,0,.38),{.048,.098,1.02},White,Yaw);
				S.Box(Base+FVector(0,0,.728),{.055,.104,.218},Black,Yaw);
				S.Box(Base+FVector(0,0,.733),{.064,.069,.112},Side>0. ? White : Gold,Yaw);
			}
		}
	}
}

void BuildFlintRoad(FFlintScene& S)
{
	FlintRoad::Pavement(S);
	FlintRoad::Roadside(S);
}
