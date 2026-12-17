#include "FlintScene.h"

namespace FlintWater
{
	// The water and channel are visual geometry only. The deck stays at the ride's
	// flat reference height. Only the two continuous side rails block the rider.
	constexpr double WaterZ = -2.4;
	constexpr double RailY = 4.75;
	const FLinearColor Concrete(.37f, .345f, .29f);
	const FLinearColor Sandstone(.59f, .54f, .44f);
	const FLinearColor Shadow(.054f, .066f, .077f);
	const FLinearColor Steel(.064f, .156f, .187f);
	const FLinearColor Edges(.165f, .30f, .335f);
	const FLinearColor Zinc(.445f, .483f, .484f);
	const FLinearColor White(.885f, .89f, .815f);
	const FLinearColor Amber(.97f, .495f, .016f);
	const FLinearColor Timber(.20f, .108f, .051f);

	FLinearColor Shade(FLinearColor Color, double Factor)
	{
		return {float(Color.R * Factor), float(Color.G * Factor), float(Color.B * Factor)};
	}

	// The outermost two points must coincide with the terrain sample for this Y.
	// Keeping the water vertices below the sloping shingle edge hides the seam.
	struct FCrossSection
	{
		FVector P[15];
		FCrossSection(const FFlintScene& S, double Y)
		{
			const double X = S.RiverX(Y);
			P[7] = {X + 1.35 * FMath::Sin(.067 * Y), Y, WaterZ};
			for (int32 Sign : {-1, 1})
			{
				const double D = Sign;
				const double Bend = FMath::Sin(.13 * Y + D) + .45 * FMath::Sin(.37 * Y - 4. * D);
				const double Shelf = FMath::Sin(.23 * Y - 3. * D);
				P[7 + Sign] = {X + D * (10. + 1.9 * Bend), Y, WaterZ};
				P[7 + 2*Sign] = {X + D * (18. + Bend), Y, WaterZ};
				P[7 + 3*Sign] = {X + D * (21. + Bend), Y, WaterZ};
				P[7 + 4*Sign] = {X + D * (22.1 + Bend), Y, WaterZ + .17 + .07 * Shelf};
				P[7 + 5*Sign] = {X + D * (25.1 + .65 * Bend), Y, -1.57 + .27 * Shelf};
				P[7 + 6*Sign] = {X + D * (28.4 + .50 * Shelf), Y, -.54 + .21 * Bend};
				P[7 + 7*Sign] = {X + D * 32., Y, -.08};
			}
		}
	};

	void Boulder(FFlintScene& S, const FVector& Base, FRandomStream& R)
	{
		const double Width = R.FRandRange(.17f, .76f);
		const FVector Peak = Base + FVector(.16, .03, .56) * Width;
		const FLinearColor Stone = Shade({.22f, .218f, .192f}, R.FRandRange(.5f, 1.4f));
		FVector Rim[6];
		for (int32 J = 0; J < 6; ++J)
		{
			const double Angle = J * UE_DOUBLE_PI / 3.;
			Rim[J] = Base + FVector(.76 * FMath::Cos(Angle), FMath::Sin(Angle), R.FRandRange(.02f, .32f)) * Width;
		}
		for (int32 J = 0; J < 6; ++J)
		{
			const FVector& A = Rim[J];
			const FVector& B = Rim[(J+1)%6];
			S.Tri(A, B, Peak, Shade(Stone, R.FRandRange(.75f, 1.2f)));
			S.Tri(B, A, Base - FVector(0., 0., Width), Shade(Stone, .48));
		}
	}

	void Channel(FFlintScene& S)
	{
		FRandomStream R(18087);
		const FLinearColor Tints[] = {
			{.042f,.196f,.234f}, {.033f,.174f,.192f}, {.027f,.117f,.115f},
			{.123f,.109f,.073f}, {.342f,.241f,.134f}, {.194f,.212f,.069f}, {.163f,.235f,.073f}
		};
		FCrossSection A(S,-1800.);
		for (int32 Y = -1795; Y <= 2300; Y += 5)
		{
			const FCrossSection B(S,Y);
			for (int32 J = 0; J < 14; ++J)
			{
				const int32 Band = J < 7 ? 6-J : J-7;
				const double Variation = Band < 3 ? .084 : .169;
				const double L = 1. + Variation * (FMath::Sin(Y * .118 + J * 1.8) + .35 * R.FRandRange(-1.f,1.f));
				S.Tri(A.P[J], A.P[J+1], B.P[J], Shade(Tints[Band], L));
				S.Tri(B.P[J], A.P[J+1], B.P[J+1], Shade(Tints[Band], L + Variation * R.FRandRange(-1.f,1.f)));
			}

			// Concentrate detail near the two crossings. Linear interpolation along
			// an actual strip edge keeps the rocks and grasses seated on the bank.
			const int32 Distance = FMath::Min(FMath::Abs(Y), FMath::Abs(Y-740));
			if (Distance < 220 && Distance > 6)
			{
				for (int32 Sign : {-1, 1})
				{
					const int32 Edge = 7 + Sign*3;
					if (R.FRand() < .64f)
					{
						for (int32 J=0; J<9; ++J)
						{
							const FVector P = FMath::Lerp(A.P[Edge], B.P[Edge], double(R.FRand()));
							Boulder(S, P + FVector(Sign * R.FRandRange(-1.6f, .53f), 0, -.07), R);
						}
					}
					if (R.FRand() < .73f)
					{
						for (int32 J=0; J<34; ++J)
						{
							const FVector P = FMath::Lerp(A.P[Edge+Sign], B.P[Edge+Sign], double(R.FRand()));
							const FVector Bottom = P + FVector(R.FRandRange(-.48f,.48f), 0., -.27);
							const FVector Top = Bottom + FVector(-Sign*.16, R.FRandRange(-.17f,.17f), R.FRandRange(.56f,1.33f));
							const FVector W(.025, .041, 0.);
							S.Tri(Bottom-W, Bottom+W, Top, Shade({.206f,.297f,.048f}, R.FRandRange(.59f,1.37f)));
						}
					}
				}
				// Short, tapered reflected highlights. The water itself is still.
				for (int32 J=0; J<34; ++J)
				{
					const FVector Mid = FMath::Lerp(A.P[7], B.P[7], double(R.FRand())) +
						FVector(R.FRandRange(-18.4f,18.4f),0., .027);
					const FVector U(R.FRandRange(.31f,1.8f),R.FRandRange(-.07f,.07f),0.);
					const FVector W(0.,R.FRandRange(.025f,.095f),0.);
					const FLinearColor Tint = J % 13 == 0 ? FLinearColor(.48f,.66f,.68f) :
						(J % 3 == 0 ? FLinearColor(.019f,.11f,.13f) : FLinearColor(.083f,.285f,.32f));
					S.Quad(Mid-U, Mid-W, Mid+U, Mid+W, Tint);
				}
			}
			A = B;
		}
	}

	void PierAndCanoe(FFlintScene& S)
	{
		// A small timber landing downstream of the open bridge.
		const FVector P(339., 34., WaterZ);
		const FLinearColor Plank(.405f,.246f,.12f);
		for (double Side : {-1.,1.})
		{
			S.Box(P + FVector(2.,Side*.94,.35), {10.,.18,.24}, Timber);
			for (double X : {-2.95,.28,3.51,6.73})
				S.Cylinder(P + FVector(X,Side*.98,-.25),.11,2.75,Timber);
		}
		for (int32 I=0; I<40; ++I)
			S.Box(P + FVector(-2.9 + .25*I,0.,.5),{.235,2.3,.09}, Plank);
		for (int32 I=0; I<19; ++I)
			S.Box(P + FVector(7.1 + I*.36, 0., .49 + I*.097),{.36,1.8,.16},Timber);

		const FLinearColor Hull(.72f,.118f,.031f);
		const FVector Boat = P + FVector(-1.,-1.83,.012);
		auto HullPoint = [&](int32 I, double Sign)
		{
			const double X = .25 * I;
			return Boat + FVector(X*2.15, Sign*.453*(1. - X*X), .24 + .196 * X*X);
		};
		for (int32 I=-4; I<4; ++I)
		{
			for (double Side : {-1.,1.})
			{
				const FVector A = HullPoint(I, Side), B = HullPoint(I+1, Side);
				S.Quad(A,B,{B.X,Boat.Y,-2.59},{A.X,Boat.Y,-2.59}, Hull);
				S.Beam(A,B,.041,.031,White);
			}
		}
		for (int32 I : {-2,0,2}) S.Beam(HullPoint(I,-1.), HullPoint(I,1.), .18,.042, Plank);
	}

	void RiverSign(FFlintScene& S, const FVector& Origin, double Approach)
	{
		const FVector Center = Origin + FVector(Approach*47., -Approach*6.65, 2.05);
		for (double D : {-1.,1.}) S.Box(Center + FVector(0.,D,.0) - FVector(0.,0.,1.1),{.08,.08,2.2},Zinc);
		S.Box(Center,{.082,2.87,.89},White);
		S.Box(Center+FVector(.05*Approach,0,0),{.027,2.79,.81},{.014f,.165f,.096f});
		S.Text(Center+FVector(.085*Approach,0,.027),Approach<0. ? 180. : 0.,.43,TEXT("Flint River"),White);
	}

	void Crossing(FFlintScene& S, double Y, bool bTruss)
	{
		const FVector Center(320.,Y,0.);
		S.Box(Center + FVector(0.,0.,-.215), {78.,10.06,.39},Concrete);
		for (double X : {-31.,-13.,13.,31.})
		{
			S.Box(Center + FVector(X,0.,-.65), {1.04,9.84,.53},Concrete);
			for (double D : {-3.,3.}) S.Cylinder(Center+FVector(X,D,-1.87),.49,2.3,Concrete);
		}
		for (double Side : {-1.,1.})
		{
			RiverSign(S,Center,Side);
			const FVector Rail = Center + FVector(0.,Side*RailY,0.);
			S.Box(Rail+FVector(0.,0.,-.037),{78.,.4,.054},Sandstone);
			S.Box(Rail+FVector(0.,0.,.103),{78.,.395,.24},Concrete);
			S.Beam(Rail+FVector(-39.,0.,.72),Rail+FVector(39.,0.,.72),.20,.175,Zinc,true);
			S.Box(Rail+FVector(0.,0.,.60),{78.,.14,.072},Shadow);
			S.Box(Rail+FVector(0.,0.,.80),{78.,.23,.035},White);
			for (int32 J=-14; J<=14; ++J)
			{
				S.Box(Rail+FVector(J*2.75,0.,.44),{.136,.135,.52},Steel);
				if (J%2==0) S.Box(Rail+FVector(J*2.75,0.,.855),{.068,.174,.076},Amber);
			}
			for (double End : {-1.,1.})
			{
				S.Box(Rail+FVector(End*38.5,0.,.445), {1.0,.485,.91},Concrete);
				const FVector Board = Rail + FVector(End*39.,0.,1.228);
				S.Box(Board,{.08,.368,1.04},Shadow);
				for (int32 J=0; J<4; ++J)
				{
					const FVector A = Board + FVector(End*.053,-Side*.177,-.497+.222*J);
					const FVector B = A+FVector(0.,Side*.354,.2);
					S.Quad(A,B,B+FVector(0.,0.,.12),A+FVector(0.,0.,.12),Amber);
				}
			}
		}
		if (!bTruss) return;

		// Distinct silhouette for the return crossing. Keep the first crossing
		// open above the low rails for the river view from the helmet camera.
		for (int32 J=-5; J<=5; ++J)
		{
			const double X = J*6.5;
			const FVector Top = Center+FVector(X,0.,6.2);
			S.Box(Top,{.26,10.2,.29},Steel);
			for (double Side : {-1.,1.})
			{
				const FVector Foot = Center + FVector(X,Side*4.9,0.);
				const FVector Head = Foot+FVector(0.,0.,6.2);
				S.Box(Foot + FVector(0.,0.,3.11),{.28,.24,6.22},Steel);
				S.Box(Foot + FVector(0.,-Side*.131,3.11),{.37,.045,6.22},Edges);
				S.Box(Head,{.72,.354,.52},Steel);
				S.Beam(Head-FVector(0.,0.,1.3), Top+FVector(0.,Side*3.6,0.),.184,.205,Steel);
				if (J==-5 || J==5)
					S.Beam(Head,Foot+FVector(J*1.3,0.,0.),.32,.35,Steel);
				if (J==5) continue;
				S.Beam(Head,Head+FVector(6.5,0.,0.),.28,.35,Steel);
				S.Beam(Head,Top+FVector(6.5,-Side*4.9,0.),.116,.142,Edges);
				S.Beam(J<0 ? Head : Foot, (J<0 ? Foot : Head)+FVector(6.5,0.,0.),.164,.23,Steel);
			}
		}
	}
}

void BuildFlintWater(FFlintScene& S)
{
	FlintWater::Channel(S);
	FlintWater::PierAndCanoe(S);
	FlintWater::Crossing(S,0.,false);
	FlintWater::Crossing(S,740.,true);
}
