#include "Valley.h"

namespace FlintHomes { void WesternLots(FFlintScene& S); }

namespace ValleyFarms
{
	const FLinearColor Cream = FLinearColor::FromSRGBColor({244,227,188});
	const FLinearColor Aqua = FLinearColor::FromSRGBColor({12,111,113});
	const FLinearColor Flame = FLinearColor::FromSRGBColor({208,54,25});
	const FLinearColor RoadGold = FLinearColor::FromSRGBColor({255,184,48});
	const FLinearColor Charcoal = FLinearColor::FromSRGBColor({38,38,42});
	const FLinearColor Steel = FLinearColor::FromSRGBColor({90,95,94});
	const FLinearColor Zinc = FLinearColor::FromSRGBColor({155,163,165});
	const FLinearColor Window = FLinearColor::FromSRGBColor({46,73,84});

	// A freestanding, two-sided enamel sign. Trim and starburst break the
	// skyline at riding height even beyond the range of the lettering.
	void Marquee(FFlintScene& S, FVector Base)
	{
		auto Panel = [&](double Z, double Depth, double Width, double Height, FLinearColor Color)
		{
			S.Box(Base+FVector(0,0,Z),{Depth,Width,Height},Color);
		};
		for (double Y : {-1.24,1.24})
		{
			S.Cylinder(Base+FVector(0,Y,3.53),.097,7.22,Aqua);
			S.Cylinder(Base+FVector(0,Y,.33),.25,.89,Steel);
		}
		Panel(3.62,.22,3.7,1.77,Flame);
		Panel(3.62,.26,3.53,1.59,Aqua);
		Panel(5.68,.33,4.67,2.65,Aqua);
		Panel(5.68,.38,4.52,2.49,Cream);
		Panel(5.68,.42,4.39,2.35,Flame);
		const FVector Center=Base+FVector(0,1.48,7.25);
		for (int32 I=0; I<8; ++I)
		{
			const double Angle=I*UE_DOUBLE_PI/4.;
			const FVector Tip=Center+FVector(0,FMath::Cos(Angle),FMath::Sin(Angle))*(I%2 ? .89 : 1.3);
			S.Beam(Center,Tip,.095,.093,RoadGold);
		}
		S.Rod(Center-FVector(.27,0,0),Center+FVector(.27,0,0),.5,RoadGold);
		for (double Side : {-1.,1.})
		{
			const double Yaw=Side<0. ? 180. : 0.;
			S.Text(Base+FVector(Side*.225,0,6.14),Yaw,1.27,TEXT("FLINT"),Cream);
			S.Text(Base+FVector(Side*.225,0,5.06),Yaw,.58,TEXT("GAS  +  DELI"),Cream);
			S.Text(Base+FVector(Side*.15,0,3.92),Yaw,.49,TEXT("FRESH PIE"),Cream);
			S.Text(Base+FVector(Side*.15,0,3.28),Yaw,.49,TEXT("COLD POP"),Cream);
		}
	}

	void Pump(FFlintScene& S, FVector Base)
	{
		S.Box(Base+FVector(0,0,.55),{.75,.6,1.1},Flame);
		S.Box(Base+FVector(0,0,1.32),{.82,.66,.68},Cream);
		S.Box(Base+FVector(0,0,1.69),{.86,.69,.11},Flame);
		S.Box(Base+FVector(0,0,1.4),{.62,.68,.28},Charcoal);
		for (double Side : {-1.,1.})
		{
			const FVector A=Base+FVector(.36*Side,0,1.57);
			const FVector B=Base+FVector(.68*Side,0,.29);
			const FVector C=Base+FVector(.39*Side,0,.95);
			S.Rod(A,B,.032,Charcoal);
			S.Rod(B,C,.032,Charcoal);
			S.Rod(C,C+FVector(.11*Side,0,.24),.061,Steel);
			S.Box(Base+FVector(0,.31*Side,.71),{.48,.03,.14},RoadGold);
		}
	}

	void TradingPost(FFlintScene& S, FVector Origin, bool bCounty)
	{
		// The opening straight runs due east. Ground and deck are level here.
		auto Box = [&](FVector Local, FVector Size, FLinearColor Color)
		{
			S.Box(Origin+Local,Size,Color);
		};
		S.Reserve(Origin+FVector(0,14,0),28.);
		const FLinearColor Concrete(.315f,.298f,.277f);
		if (!bCounty) Box({0,14,-.075},{44,28,.19},Concrete);
		Marquee(S,Origin+(bCounty ? FVector(-31,-8,0) : FVector(-15,3.4,0)));
		for (int32 I=-6; !bCounty && I<=6; ++I)
		{
			const double X=I*2.86;
			if (FMath::Abs(I)<2) continue;
			Box({X,13,.03},{.092,4.6,.018},Cream);
			if (I!=6 && I!=-2) Box({X+1.43,14.9,.107},{1.57,.22,.18},RoadGold);
		}

		// Ribbed tin porch, transoms, painted kick-plates and striped valance.
		Box({0,22,2.13},{25,10,4.32},Cream);
		Box({0,22,4.26},{25.6,10.6,.33},Aqua);
		Box({0,22,.55},{25.12,10.12,.64},Flame);
		Box({0,16,.12},{26,2.3,.23},Steel);
		Box({0,16.81,1.92},{23,.32,2.21},Window);
		Box({0,16.61,2.49},{23,.09,.08},Zinc);
		for (int32 I=-6; I<=6; ++I)
		{
			const double X=1.87*I;
			Box({X,16.6,1.91},{.11,.14,2.26},Cream);
			if (I%2==0 && I) Box({X,14.99,1.71},{.15,.15,3.09},Aqua);
		}
		Box({0,16.49,1.38},{2.12,.18,2.44},Aqua);
		Box({0,16.38,1.54},{1.82,.09,1.81},Charcoal);
		Box({0,16.32,1.51},{.1,.12,1.88},Cream);
		for (int32 I=-16; I<=16; ++I)
		{
			const FLinearColor Color=I%2 ? Cream : Flame;
			S.Beam(Origin+FVector(.79*I,14.62,3.09),Origin+FVector(.79*I,17.1,3.8),.791,.12,Color);
			Box({.79*I,14.62,2.98},{.79,.125,.27},Color);
		}
		Box({0,17.3,4.36},{15,.94,1.42},Cream);
		Box({0,16.79,4.36},{14.8,.15,1.23},Aqua);
		S.Text(Origin+FVector(0,16.68,4.36),-90.,1.,TEXT("FLINT RIVER TRADING POST"),Cream);
		Box({-12.57,22,2.37},{.16,8.,1.71},Flame);
		S.Text(Origin+FVector(-12.69,22,2.37),180.,.95,TEXT("BISCUITS"),Cream);
		for (double X : {-8.,8.})
		{
			Box({X,22,4.85},{2.65,1.83,1.1},Zinc);
			for (int32 J=0; J<5; ++J) Box({X,21.06,4.55+.15*J},{2.41,.07,.065},Steel);
		}

		// An upswept canopy over the two islands.
		const double Island=bCounty ? 9.91 : 5.91;
		for (double Side : {-1.,1.})
		{
			const FVector Root=Origin+FVector(5.25*Side,Island,0);
			S.Box(Root+FVector(0,0,.1),{4.5,1.4,.2},Cream,0.,bCounty);
			S.Cylinder(Root+FVector(0,0,2.67),.16,5.34,Aqua);
			for (double Sign : {-1.,1.})
			{
				Pump(S,Root+FVector(1.14*Sign,0,.2));
				S.Cylinder(Root+FVector(1.98*Sign,0,.47),.095,.92,RoadGold);
				S.Beam(Root+FVector(0,0,3.68),Root+FVector(Sign*2.5,0,5.31+Side*Sign*.27),.14,.19,Aqua);
			}
			const FVector A=Origin+FVector(0,Island,4.85);
			const FVector B=A+FVector(10.62*Side,0,1.05);
			S.Beam(A,B,8.,.49,Aqua);
			S.Beam(A,B,8.04,.2,Cream);
			S.Beam(A+FVector(0,0,.27),B+FVector(0,0,.27),8.08,.12,Flame);
		}
	}

	// Four tapered lattice faces, cantilevered crossarms and strings of discs.
	void Pylon(FFlintScene& S, FVector Base)
	{
		S.Reserve(Base,13.);
		constexpr double Radii[]={5.5,4.45,3.34,2.22,1.48,1.52,1.62,.65};
		constexpr double Heights[]={-.45,4.2,8.4,12.5,16.7,21.,25.,29.};
		auto Node = [&](int32 I,int32 Level)
		{
			const double Radius=Radii[Level];
			return Base+FVector((I+1)%4<2 ? Radius : -Radius,I%4<2 ? Radius : -Radius,Heights[Level]);
		};
		for (int32 I=0; I<4; ++I)
		{
			S.Cylinder(Node(I,0),.54,1.92,Zinc);
			for (int32 L=1; L<=7; ++L)
			{
				const FVector A=Node(I,L-1), B=Node(I+1,L-1);
				const FVector C=Node(I,L), D=Node(I+1,L);
				S.Beam(A,C,.168,.168,Steel);
				S.Beam(C,D,.108,.108,Steel);
				S.Beam(A,D,.072,.072,Steel);
				S.Beam(B,C,.072,.072,Steel);
			}
		}
		for (double Sign : {-1.,1.})
		{
			const FVector Tip=Base+FVector(Sign*9.7,0.,25.);
			for (double Side : {-1.,1.})
			{
				S.Beam(Base+FVector(Sign*1.62,Side*1.62,25.),Tip,.19,.16,Steel);
				S.Beam(Base+FVector(Sign*.65,Side*.65,29.),Tip,.154,.14,Steel);
				S.Beam(Base+FVector(Sign*1.52,Side*1.52,21.),Tip,.11,.11,Steel);
			}
			S.Rod(Tip,Tip-FVector(0,0,2.7),.09,Window);
			for (int32 I=1; I<=12; ++I) S.Cylinder(Tip-FVector(0,0,.21*I),.18,.09,Window);
		}
	}

	void Hayfield(FFlintScene& S)
	{
		FRandomStream Random(1949);
		for (double Side : {-1.,1.})
		{
			// Close-set crop rows and a ragged verge along the power cut.
			for (double Y=11.;Y<122.;Y+=1.05)
			{
				const double H=Random.FRandRange(.23f,.39f);
				const FLinearColor Crop=FLinearColor(.062f,.147f,.025f)*Random.FRandRange(.7f,1.12f);
				const double Start=-989.+.13*Y;
				const double End=-739.-.16*Y;
				const FVector A(Start,Side*Y,H), B(End,Side*Y,H);
				const FVector In(0.,-.5,-H-.18), Out(0.,.5,-H-.18);
				S.Quad(A+In,B+In,B,A,Crop*.77f);
				S.Quad(A,B,B+Out,A+Out,Crop);
			}
			for (int32 J=0;J<27;++J)
			{
				const FVector Center(Random.FRandRange(-1360.f,-1040.f),Side*Random.FRandRange(64.f,134.f),.78);
				const FVector Axis=FRotator(0,Random.FRandRange(-45.f,45.f),0).Vector();
				S.Rod(Center-Axis*.78,Center+Axis*.78,.9,{.47f,.315f,.108f});
				for (double Ring : {-.54,.54})
					S.Rod(Center+Axis*(Ring-.021),Center+Axis*(Ring+.021),.916,{.209f,.134f,.049f});
			}
		}
	}

	void PowerCut(FFlintScene& S)
	{
		const FVector A=Valley::Ground(S.At(350.),24.);
		const auto Return=FFlintRoute::Get().Nearest({A.X,1370.,0});
		const FVector B(A.X,Return.P.Y-30.,A.Z);
		FVector Prev=A;
		for (int32 I=-3; I<=8; ++I)
		{
			const FVector Base=A+(B-A)*(I/6.);
			Pylon(S,Base);
			if (I>-3)
			{
				for (double X : {-9.7,0.,9.7})
				{
					const FVector Socket(X,0.,X==0. ? 29. : 22.3);
					FVector Last=Prev+Socket;
					for (int32 J=1; J<=16; ++J)
					{
						const double U=double(J)/16.;
						const FVector P=FMath::Lerp(Prev,Base,U)+Socket-FVector(0,0,28.*U*(1.-U));
						S.Beam(Last,P,.055,.055,Charcoal);
						Last=P;
					}
				}
			}
			Prev=Base;
		}
	}
}

void Valley::BuildFarms(FFlintScene& S)
{
	const bool bBefore=S.bCastLandscapeShadows;
	S.bCastLandscapeShadows=true;
	FlintHomes::WesternLots(S);
	ValleyFarms::TradingPost(S,Valley::Ground(S.At(43.),5.5),false);
	ValleyFarms::PowerCut(S);
	ValleyFarms::Hayfield(S);
	S.bCastLandscapeShadows=bBefore;
}
