#include "Valley.h"

FVector Valley::Ground(const FFlintPoint& A, double SignedOffset)
{
	FVector V=A.P+SignedOffset*A.R;
	const double Y=FMath::Max(0.,FMath::Abs(SignedOffset)-5.5);
	const double Ridge=FMath::SmoothStep(420.,1150.,A.P.X);
	const double Lip=FMath::Max(0.,Y-1.4);
	const double Bank=SignedOffset>0. ? .59+.21*FMath::Sin(A.D*.048) : -.39;
	V.Z+=-.04 + Ridge*(Bank*Lip + FMath::Min(1.,Lip*.1)*(.9*FMath::Sin(A.D*.13)+.7*FMath::Cos(Y*.47)));
	return V;
}

void Valley::BuildLand(FFlintScene& S)
{
	const FVector Up=FVector::UpVector;
	FRandomStream Stream(711);
	// Keep the verge stitched to precisely the same cross-sections as the painted surface.
	constexpr double Bands[]={5.5,7.,10.,15.,24.,40.,67.};
	for (int32 I=0;I<S.Road.Num();++I)
	{
		const auto& A=S.Road[I];
		const auto& B=S.Road[(I+1)%S.Road.Num()];
		if (FMath::Abs((A.P.X+B.P.X)*.5)<54.) continue;
		for (double Side : {-1.,1.})
		{
			for (int32 J=1;J<int32(UE_ARRAY_COUNT(Bands));++J)
			{
				const double Inner=Side*Bands[J-1], Outer=Side*Bands[J];
				const FVector P=Ground(A,Inner), Q=Ground(B,Inner), R=Ground(B,Outer), T=Ground(A,Outer);
				const float Tone=1.f+.05f*Stream.FRand()+.09f*float(FMath::Sin(A.D*.032));
				const FLinearColor Color=(J==1 ? FLinearColor(.128f,.202f,.036f) :
					A.P.X>680. ? FLinearColor(.081f,.139f,.036f) :
					J>4 && Side>0. ? FLinearColor(.228f,.27f,.079f) : FLinearColor(.087f,.173f,.034f))*Tone;
				if (Side>0.) S.Quad(P,Q,R,T,Color);
				else S.Quad(P,T,R,Q,Color);
				if (J==UE_ARRAY_COUNT(Bands)-1) S.Quad(T,R,R-Up*160.,T-Up*160.,Color);
			}
		}
		// Bedded limestone ledges on the inside of the cut.
		if (A.P.X>1000. && FMath::Sin(A.D*.021)>.23)
		{
			for (int32 Tier=0;Tier<4;++Tier)
			{
				const FVector Foot=Ground(A,9.8+Tier*.8);
				const FVector C=Foot+Up*(.35*Tier);
				const double H=Stream.FRandRange(.52f,.96f);
				const FLinearColor Stone=FLinearColor(.255f,.214f,.151f)*Stream.FRandRange(.58f,1.12f);
				const FVector L=C-A.T*1.6, R=C+A.T*1.48;
				const FVector P=L-A.R*Stream.FRandRange(.25f,.76f), Q=R-A.R*.37;
				const FVector W=Up*H+A.R*.21;
				S.Quad(P,Q,Q+W,P+W,Stone);
				S.Quad(P+W,Q+W,R+W+A.R*2.,L+W+A.R*2.,Stone*1.15f);
				S.Quad(P,P+W,L+W+A.R*2.,L+A.R*2.,Stone*.8f);
				S.Quad(Q,R+A.R*2.,R+W+A.R*2.,Q+W,Stone*.82f);
			}
		}
	}
	for (double Side : {-1.,1.})
	{
		// Floodplain, banks, and a broad forested skyline behind the working farms.
		for (double Y=-3400.;Y<5000.;Y+=20.)
		{
			const double X=Side*39., Bank=Side*54., End=Side*4500.;
			S.Quad({X,Y,-6.4},{Bank,Y,-.09},{Bank,Y+20.,-.09},{X,Y+20.,-6.4},{.176f,.166f,.083f});
			S.Quad({Bank,Y,-.12},{End,Y,-.12},{End,Y+20.,-.12},{Bank,Y+20.,-.12},{.102f,.176f,.044f});
		}
	}
	for (double Y=-1600.;Y<3100.;Y+=2.)
	{
		for (double X=-40.;X<40.;X+=8.)
		{
			const double J=Stream.FRandRange(-.06f,.06f);
			const FLinearColor Water=FLinearColor(.046f,.136f,.136f)*Stream.FRandRange(.81f,1.08f);
			S.Quad({X,Y,-6.},{X+8.,Y,-6.},{X+8.,Y+2.,-6.+J},{X,Y+2.,-6.},Water);
		}
	}
	for (int32 Layer=0;Layer<3;++Layer)
	{
		auto Crest=[&](int32 I)
		{
			const double A=2.*UE_DOUBLE_PI*I/640.;
			const double Radius=2320.+Layer*560.+180.*FMath::Sin(9.*A);
			const double Z=149.+Layer*108.+49.*FMath::Sin(7.*A+Layer)+30.*FMath::Cos(17.*A)+11.*FMath::Sin(45.*A+2.*Layer)+4.*FMath::Cos(238.*A);
			return FVector(Radius*FMath::Cos(A),725.+Radius*.73*FMath::Sin(A),Z);
		};
		for (int32 I=0;I<640;++I)
		{
			const FVector A=Crest(I), B=Crest(I+1);
			const FVector In=-FVector(A.X,A.Y-725.,0).GetSafeNormal()*260.;
			S.Quad(A,B,B+In-Up*(B.Z+5.),A+In-Up*(A.Z+5.),FLinearColor(.048f,.109f,.064f)*Stream.FRandRange(.8f,1.05f));
		}
	}
}
