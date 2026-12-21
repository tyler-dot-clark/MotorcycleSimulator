#include "Valley.h"
#include "County.h"

namespace ValleyRoad
{
	const FLinearColor Paint(.72f,.712f,.655f);
	const FLinearColor Yellow(.89f,.475f,.044f);
	const FLinearColor Coal(.014f,.015f,.017f);
	const FLinearColor Zinc(.324f,.354f,.364f);
	const FLinearColor Lip(.53f,.557f,.565f);
	const FLinearColor Cement(.352f,.328f,.287f);
	const FLinearColor Rust(.197f,.043f,.023f);
	const FLinearColor Oxide(.351f,.073f,.035f);
	const FVector Up(0.,0.,1.);

	FVector Offset(const FFlintPoint& P, double Across, double Height=0.)
	{
		return P.P+Across*P.R+Height*Up;
	}

	// Widen the painted median over open farmland, then pinch back to a double
	// yellow on the river approach. Keep the same surface under the bike.
	double Median(const FFlintPoint& P)
	{
		if (P.P.Y>300.) return .055;
		return .055+.624*FMath::SmoothStep(0.,85.,175.-FMath::Abs(P.P.X+420.));
	}

	void Pave(FFlintScene& S)
	{
		FRandomStream R(32941);
		for (int32 I=0; I<S.Road.Num(); ++I)
		{
			const FFlintPoint& A=S.Road[I];
			const FFlintPoint& B=S.Road[(I+1)%S.Road.Num()];
			const bool bSpan=FMath::Abs(A.P.X+B.P.X)<108.;
			const double M=Median(A), N=Median(B);
			const float Fade=R.FRandRange(.824f,.985f);
			const FLinearColor Base=bSpan ? FLinearColor(.253f,.227f,.186f) :
				(A.P.X>950. ? FLinearColor(.093f,.098f,.104f) : FLinearColor(.134f,.132f,.126f));
			const FLinearColor Tar=Base*float(.972+.054*FMath::Sin(A.D*.078)+.03*R.FRand());

			// Inlay the stripes into the actual ribbon to prevent depth flicker.
			S.Quad(Offset(A,-M),Offset(B,-N),Offset(B,N),Offset(A,M),Tar*.85f);
			if (M>.61 && N>.61 && I%4==0)
				S.Quad(Offset(A,-M,.006), FMath::Lerp(Offset(A,-M,.006),Offset(B,-N,.006),.19),
					Offset(B,N,.006), FMath::Lerp(Offset(A,M,.006),Offset(B,N,.006),.81),Yellow*.82f);
			if (I%5==0)
			{
				S.Box(A.P+Up*.009,{.108,.091,.019},Coal,A.T.Rotation().Yaw);
				S.Box(A.P+Up*.02,{.113,.058,.014},Yellow,A.T.Rotation().Yaw);
			}
			for (double Sign : {-1.,1.})
			{
				auto Band=[&](double L, double K, double Z, double H, FLinearColor Color)
				{
					const FVector P=Offset(A,L*Sign,Z), Q=Offset(B,L*Sign,Z);
					const FVector U=Offset(B,K*Sign,H), V=Offset(A,K*Sign,H);
					if (Sign>0.) S.Quad(P,Q,U,V,Color);
					else S.Quad(V,U,Q,P,Color);
				};
				auto Stripe=[&](double L, double K, double U, double V, FLinearColor Color)
				{
					const FVector P=Offset(A,L*Sign), Q=Offset(B,K*Sign);
					const FVector X=Offset(B,V*Sign), Y=Offset(A,U*Sign);
					if (Sign>0.) S.Quad(P,Q,X,Y,Color);
					else S.Quad(Y,X,Q,P,Color);
				};
				Stripe(M,N,M+.113,N+.113,Yellow*Fade);
				Stripe(M+.113,N+.113,1.02+M*.5,1.02+N*.5,Tar);
				Stripe(1.02+M*.5,1.02+N*.5,1.46+M*.5,1.46+N*.5,Tar*.895f);
				Stripe(1.46+M*.5,1.46+N*.5,2.53+M*.5,2.53+N*.5,Tar*.988f);
				Stripe(2.53+M*.5,2.53+N*.5,2.94+M*.5,2.94+N*.5,Tar*.882f);
				Stripe(2.94+M*.5,2.94+N*.5,3.78,3.78,Tar);
				Band(3.78,3.9,0.,0.,Paint*Fade);
				Band(3.9,4.35,0.,0.,Tar*1.1f);
				if (bSpan) continue;
				Band(4.35,4.5,0.,-.017,{.112f,.093f,.074f});
				Band(4.5,5.5,-.017,-.04,FLinearColor(.304f,.248f,.188f)*R.FRandRange(.82f,1.03f));

				// Seat gravel and crack sealer on the local grade.
				for (int32 J=0; J<3; ++J)
				{
					const double Y=R.FRandRange(4.29f,4.76f);
					const FVector Chip=FMath::Lerp(Offset(A,Y*Sign),Offset(B,Y*Sign),double(R.FRand()))+
						Up*(.014-FMath::Clamp((Y-4.35)*.113,0.,.018));
					const FVector W=A.T*R.FRandRange(.025f,.12f);
					S.Tri(Chip-W,Chip+W,Chip+A.R*.052,J ? Cement : Tar);
				}
				if (R.FRand()>.041f) continue;
				const double Reach=R.FRandRange(.6f,2.9f);
				FVector P=Offset(A,3.77*Sign,.009);
				for (int32 J=1; J<=11; ++J)
				{
					const FVector Q=Offset(S.At(A.D+J*.092+R.FRandRange(-.14f,.14f)),
						Sign*(3.77-Reach*J/11.),.009);
					const FVector W=A.T*R.FRandRange(.011f,.026f);
					if (Sign>0.) S.Quad(P+W,P-W,Q-W,Q+W,Tar*.43f);
					else S.Quad(P-W,P+W,Q+W,Q-W,Tar*.43f);
					P=Q;
				}
			}
		}
	}

	// Polygonal top chords and paired braces make moving shadow bands across
	// the deck. The cross frames sit above the open center of the roadway.
	void Truss(FFlintScene& S,const FVector& Center)
	{
		auto Rib=[&](int32 J)
		{
			return Center+FVector(J*8.,0.,9.46-J*J*.112);
		};
		for (int32 J=-5; J<=5; ++J)
		{
			const FVector Crown=Rib(J);
			const double H=Crown.Z-Center.Z;
			S.Box(Crown,{.244,10.62,.33},Rust);
			S.Box(Crown-Up*.163,{.308,10.58,.048},Oxide);
			for (double Side : {-1.,1.})
			{
				const FVector Out(0.,5.02*Side,0.);
				const FVector Joint=Crown+Out;
				const FVector Heel=Joint-Up*H;
				S.Box(Joint-Up*(.5*H),{.243,.31,H},Rust);
				S.Box(Joint-Up*(.5*H)-Out*.034,{.363,.041,H},Oxide);
				S.Box(Joint,{.891,.48,.629},Rust);
				S.Box(Heel+Up*.425,{.936,.50,.85},Rust);
				S.Beam(Joint-Up*1.54,Crown+Out*.68,.142,.173,Oxide);
				if (J==-5 || J==5)
				{
					S.Beam(Joint,Heel+FVector(J*2.25,0.,0.),.462,.388,Rust);
					S.Box(Joint+Up*.31,{.56,.62,.089},Oxide);
					for (double X : {-.32,0.,.32})
						for (double Z : {-.171,.171})
							S.Box(Joint-Out*.05+FVector(X,0.,Z),{.066,.05,.066},Coal);
				}
				if (J==5) continue;
				const FVector Next=Rib(J+1)+Out;
				S.Beam(Joint,Next,.397,.352,Rust);
				S.Beam(Joint+Up*.185,Next+Up*.185,.49,.048,Oxide);
				S.Beam(Joint,Next-2.*Out,.081,.099,Rust);
				const FVector A=J<0 ? Joint : Heel;
				const FVector B=J<0 ? Heel+FVector(8.,0.,0.) : Next;
				S.Beam(A,B,.215,.196,Rust);
				S.Beam(A-Out*.023,B-Out*.023,.036,.215,Oxide);
			}
		}
	}

	void BridgeDeck(FFlintScene& S,FVector Center,bool bTruss,const TCHAR* Name)
	{
		S.Box(Center-Up*.385,{111.,10.95,.711},Cement);
		for (double X : {-49.,-28.,0.,28.,49.})
		{
			const FVector Base=Center+FVector(X,0.,-1.);
			S.Box(Base,{1.45,10.58,.92},Cement);
			for (double Side : {-1.,1.}) S.Cylinder(Base+FVector(0.,Side*3.,-3.),.723,5.87,Cement);
		}
		for (double X : {-52.,-26.,0.,26.,52.})
		{
			const FVector Joint=Center+FVector(X,0.,.004);
			S.Box(Joint,{.077,9.11,.005},Coal);
			S.Box(Joint+Up*.004,{.031,9.11,.005},Zinc);
		}
		for (double Side : {-1.,1.})
		{
			const double H=bTruss ? .309 : .583;
			const FVector Rail=Center+FVector(0.,Side*4.62,0.);
			S.Box(Rail+Up*(H*.5-.061),{108.,.41,H+.122},Cement,0.,true,ECountyLayer::Concrete);
			S.Box(Rail+Up*H,{108.,.438,.064},Lip);
			S.Box(Rail+Up*.923,{108.,.16,.126},Zinc,0.,County::Enabled(),ECountyLayer::Metal);
			S.Box(Rail+Up*.996,{108.,.186,.04},Lip);
			if (bTruss) S.Box(Rail+Up*.609,{108.,.137,.121},Zinc,0.,County::Enabled(),ECountyLayer::Metal);
			for (int32 J=-21; J<=21; ++J)
			{
				const FVector Foot=Rail+FVector(J*2.5,0.,H);
				S.Box(Foot+Up*(.5*(.91-H)),{.13,.138,.91-H},Zinc);
				S.Box(Foot+Up*.048,{.226,.217,.049},Zinc);
			}
			for (double End : {-1.,1.})
			{
				S.Box(Rail+FVector(53.*End,0.,.475),{2.,.552,1.03},Cement);
				const FVector Board=Rail+FVector(End*54.,0.,1.042);
				S.Box(Board,{.096,.365,1.16},Coal);
				for (int32 J=0; J<4; ++J)
				{
					const FVector A=Board+FVector(End*.056,-Side*.179,-.568+.239*J);
					const FVector B=A+FVector(0.,Side*.358,.256);
					S.Quad(A,B,B+Up*.162,A+Up*.162,Yellow);
				}
				const FVector Along(End,Side*.033,0.);
				const FVector Start=Rail+FVector(End*54.,0.,.568);
				S.Beam(Start,Start+Along*21.,.185,.295,Zinc,true);
				S.Beam(Start+Up*.134,Start+Along*21.+Up*.134,.198,.048,Lip);
				for (int32 J=1; J<=7; ++J)
					S.Box(Start+Along*(3.*J)-Up*.342,{.134,.138,.762},Zinc);
			}
			const FVector Label=Center+FVector(-Side*89.,Side*7.42,2.18);
			for (double V : {-1.1,1.1}) S.Box(Label+FVector(0.,V,-1.42),{.086,.086,2.67},Zinc);
			S.Box(Label,{.084,3.13,.847},Paint);
			S.Box(Label+FVector(-Side*.048,0.,0.),{.028,3.054,.773},{.013f,.139f,.075f});
			S.Text(Label+FVector(-Side*.077,0.,.015),Side>0. ? 180. : 0.,.438,Name,Paint);
			S.Reserve(Label,1.8);
		}
		if (bTruss) Truss(S,Center);
	}

	void Bridge(FFlintScene& S,double Y,bool bTruss)
	{
		BridgeDeck(S,FFlintRoute::Get().Nearest({0.,Y,0.}).P,bTruss,TEXT("Flint River"));
	}

	void Chevron(FFlintScene& S, const FFlintPoint& Site, double Outside)
	{
		const FFlintPoint Face=S.At(Site.D-14.);
		const double Yaw=Face.T.Rotation().Yaw;
		const FVector C=Offset(Site,Outside*5.82,1.843);
		S.Box(C-Up*1.034,{.083,.083,2.164},Zinc,Yaw);
		S.Box(C,{.056,.834,1.027},Coal,Yaw);
		S.Box(C-Face.T*.036,{.025,.772,.966},Yellow,Yaw);
		const FVector W=Face.R*(Outside*.336);
		const FVector Tip=C-Face.T*.057-W;
		for (double V : {-.46,.46})
		{
			const FVector Tail=Tip+W+V*Up;
			S.Quad(Tip,Tail,Tail+W,Tip+W,Coal);
		}
		S.Reserve(C,.74);
	}

	void Roadside(FFlintScene& S)
	{
		// Fence only the outside of sustained bends in the high country.
		// Sample the turn across 60 m so the rail starts before the apex.
		double LastChevron=-50.;
		for (double D=0.; D<S.Length; D+=4.)
		{
			const FFlintPoint A=S.At(D);
			if (FMath::Abs(A.P.X)<99.) continue;
			const double Bend=FVector::DotProduct(S.At(D-30.).R,S.At(D+30.).T);
			const double Side=Bend>0. ? -1. : 1.;
			if (A.P.X>950. && FMath::Abs(Bend)>.185)
			{
				const FFlintPoint B=S.At(D+4.);
				const FVector P=Offset(A,Side*5.,.568);
				const FVector Q=Offset(B,Side*5.,.568);
				S.Beam(P,Q,.145,.306,Zinc,true);
				S.Beam(P+Up*.111,Q+Up*.111,.197,.054,Lip);
				S.Beam(P-Up*.104,Q-Up*.104,.197,.05,Lip);
				S.Box(P+A.R*(Side*.129)-Up*.247,{.139,.159,.846},Zinc,A.T.Rotation().Yaw);
				if (FMath::Abs(Bend)>.304 && D-LastChevron>=24.)
				{
					Chevron(S,A,Side);
					LastChevron=D;
				}
				continue;
			}
			if (FMath::Fmod(D,64.)!=0.) continue;
			for (double Sign : {-1.,1.})
			{
				const FVector P=Offset(A,Sign*5.26);
				if (S.Settlement(P)) continue;
				const double Yaw=A.T.Rotation().Yaw;
				S.Box(P+Up*.365,{.054,.104,.934},Paint,Yaw);
				S.Box(P+Up*.678,{.062,.109,.22},Coal,Yaw);
				S.Box(P+Up*.676,{.07,.074,.099},Sign>0. ? Paint : Yellow,Yaw);
			}
		}
	}
}

void Valley::BuildRoad(FFlintScene& S)
{
	const bool bShadows=S.bCastLandscapeShadows;
	S.bCastLandscapeShadows=false;
	ValleyRoad::Pave(S);
	S.bCastLandscapeShadows=true;
	ValleyRoad::Bridge(S,0.,true);
	ValleyRoad::Bridge(S,1450.,false);
	ValleyRoad::Roadside(S);
	S.bCastLandscapeShadows=bShadows;
}
