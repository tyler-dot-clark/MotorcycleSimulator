#include "FlintScene.h"
#include "Valley.h"
#include "CountyFixtures.h"

namespace FlintHomes
{
	// Reuse the same paints across the valley so repeated pieces share instance batches.
	const FLinearColor Ivory = FLinearColor::FromSRGBColor({238, 229, 202});
	const FLinearColor Wheat = FLinearColor::FromSRGBColor({207, 181, 137});
	const FLinearColor Brick = FLinearColor::FromSRGBColor({155, 86, 61});
	const FLinearColor Sage = FLinearColor::FromSRGBColor({143, 160, 143});
	const FLinearColor Slate = FLinearColor::FromSRGBColor({59, 64, 70});
	const FLinearColor Tin = FLinearColor::FromSRGBColor({152, 157, 153});
	const FLinearColor Glass = FLinearColor::FromSRGBColor({47, 68, 80});
	const FLinearColor Teal = FLinearColor::FromSRGBColor({37, 83, 80});
	const FLinearColor BarnRed = FLinearColor::FromSRGBColor({170, 54, 35});
	const FLinearColor Oak = FLinearColor::FromSRGBColor({108, 78, 52});
	const FLinearColor Gravel = FLinearColor::FromSRGBColor({173, 161, 137});
	const FLinearColor Asphalt = FLinearColor::FromSRGBColor({86, 84, 79});
	const FLinearColor Straw = FLinearColor::FromSRGBColor({210, 168, 88});
	const FLinearColor Hedge = FLinearColor::FromSRGBColor({61, 91, 48});

	// X follows the frontage. Y runs from the road center toward the rear of the lot.
	struct FParcel
	{
		FFlintScene& Scene;
		const FFlintPoint Site;
		const double Side;

		FVector At(double X, double Y, double Z) const
		{
			return Site.P + (Site.T * X + Site.R * Y) * Side + FVector(0, 0, Z);
		}

		void Block(FVector P, FVector Size, FLinearColor Paint, bool bSolid = false) const
		{
			Scene.Box(At(P.X, P.Y, P.Z), Size, Paint, Site.T.Rotation().Yaw, bSolid);
		}

		// Two pitched panels, triangular gables and contrasting verge boards.
		void Roof(double X, double Y, double HalfSpan, double HalfRun, double Eave, double Rise,
			bool bFacesStreet, FLinearColor Wall, FLinearColor Shingle) const
		{
			auto Point = [&](double Across, double Along, double Z)
			{
				return bFacesStreet ? At(X + Across, Y + Along, Z) : At(X + Along, Y + Across, Z);
			};
			for (double Sign : {-1., 1.})
			{
				const double End = Sign * HalfRun;
				Scene.Tri(Point(-HalfSpan, End, Eave), Point(HalfSpan, End, Eave), Point(0, End, Eave + Rise), Wall);
				const double Overhang = Sign * (HalfSpan + .35);
				const double Lower = Eave - .35 * Rise / HalfSpan;
				Scene.Beam(Point(0, 0, Eave + Rise), Point(Overhang, 0, Lower), 2 * HalfRun + .7, .16, Shingle);
				Scene.Beam(Point(Overhang, -HalfRun-.35, Lower-.08), Point(Overhang, HalfRun+.35, Lower-.08), .10, .17, Ivory);
				for (double Edge : {-HalfRun-.36, HalfRun+.36})
					Scene.Beam(Point(0, Edge, Eave+Rise), Point(Overhang, Edge, Lower), .10, .20, Ivory);
			}
			Scene.Beam(Point(0, -HalfRun-.36, Eave+Rise), Point(0, HalfRun+.36, Eave+Rise), .24, .19, Shingle);
		}

		void Drive(double X, double End, double Width, FLinearColor Finish) const
		{
			// The road ribbon curves away from the tangent on the outside of a turn.
			const FVector Near = At(X, 0, 0);
			double Start = 5.50;
			while (Start < 9. && Scene.RoadDistance(Near + Site.R * (Start * Side)) < 5.40) Start += .25;
			Block({X, (Start + End) * .5, -.09}, {Width, End - Start, .08}, Finish);
			for (double Y = Start + 2.; Y < End; Y += 4.)
				Scene.Reserve(At(X, Y, 0), Width * .5 + 1.7);
		}

		void Mailbox(double X, bool bLight) const
		{
			constexpr double Y = 8.6;
			Scene.Reserve(At(X,Y,0), 1.0);
			Block({X,Y,.54}, {.13,.13,1.3}, Oak);
			Block({X,Y-.22,.98}, {.14,.64,.11}, Oak);
			Block({X,Y-.305,1.17}, {.26,.49,.28}, bLight ? Ivory : Slate);
			Block({X+.145,Y-.26,1.30}, {.035,.045,.22}, BarnRed);
			Block({X+.145,Y-.21,1.4}, {.036,.14,.10}, BarnRed);
		}

		void Window(double X, double Front, double Floor, FLinearColor Accent) const
		{
			Block({X,Front-.035,Floor+1.75}, {1.47,.11,1.63}, Ivory);
			Block({X,Front-.10,Floor+1.75}, {1.28,.04,1.45}, Glass);
			Block({X,Front-.135,Floor+1.75}, {1.3,.04,.068}, Ivory);
			Block({X,Front-.135,Floor+1.75}, {.065,.04,1.45}, Ivory);
			for (double Offset : {-.92,.92})
				Block({X+Offset,Front-.065,Floor+1.75}, {.32,.1,1.57}, Accent);
		}

		void Home(int32 Variant, double Front) const
		{
			const FLinearColor Walls[] = {Brick, Ivory, Sage, Wheat};
			const FLinearColor Wall = Walls[Variant % 4];
			const bool bLoft = Variant % 5 == 1;
			const double Height = bLoft ? 6.25 : 3.65;
			const FLinearColor Accent = Variant % 3 ? Teal : Slate;
			const double Garage = Variant % 2 ? 8.75 : -8.75;
			Scene.Reserve(At(0,Front+3,0), 16);
			Drive(Garage,Front,4.8,Variant%3 ? Gravel : Asphalt);
			Mailbox(Garage - 3.45, Variant%2 == 0);
			Block({0,Front+4,(Height-.15)*.5}, {12,8,Height+.15}, Wall,true);
			Block({0,Front+4,.12}, {12.18,8.14,.56}, Brick);
			Roof(0,Front+4,4.,6.,Height,Variant%2 ? 2.25 : 1.65,false,Wall,Variant%4==1 ? Tin : Slate);
			Block({-3.,Front+5.,(Height+2.6)*.5}, {.98,.86,Height+2.6}, Brick);
			Block({-3.,Front+5.,Height+2.6}, {1.12,1.,.20}, Slate);
			for (double X : {-4.6,-2.1,2.1,4.6})
			{
				Window(X,Front,.3,Accent);
				if (bLoft) Window(X,Front,3.1,Accent);
			}
			for (double Sign : {-1.,1.})
			{
				// Side windows are the first ones seen from the bike.
				for (double Depth : {2.,5.8})
				{
					Block({Sign*6.,Front+Depth,2.05}, {.18,1.7,1.63}, Ivory);
					Block({Sign*6.1,Front+Depth,2.05}, {.055,1.46,1.42}, Glass);
					Block({Sign*6.14,Front+Depth,2.05}, {.04,.08,1.42}, Ivory);
				}
				Block({Sign*5.93,Front-.055,Height*.5}, {.14,.12,Height}, Ivory);
				Block({Sign*3.5,Front-2.65,.4}, {4.35,.85,.9}, Hedge);
			}
			// Covered porch, foundation, painted posts, rail and recessed door surround.
			Block({0,Front-.08,1.51}, {1.35,.2,2.35}, Ivory);
			Block({0,Front-.20,1.49}, {1.10,.08,2.22}, Accent);
			Block({0,Front-.26,1.98}, {.76,.05,.69}, Glass);
			Block({0,Front-1.,.12}, {11.7,2.1,.54}, Gravel);
			Block({0,Front-2.23,.02}, {1.95,.46,.30}, Gravel);
			Scene.Beam(At(0,Front-2.35,2.84),At(0,Front,3.44),11.9,.16,Slate);
			Block({0,Front-2.34,2.82}, {11.95,.13,.22}, Ivory);
			for (double X : {-5.6,-3.35,-1.05,1.05,3.35,5.6})
				Block({X,Front-1.84,1.64}, {.16,.16,2.55}, Ivory);
			for (double Sign : {-1.,1.}) Block({Sign*3.32,Front-1.84,1.18}, {4.55,.12,.12}, Ivory);
			// Lower cross-gable garage with a paneled door and row of lights.
			Block({Garage,Front+3.,1.6}, {5.5,8,3.5}, Wall,true);
			Roof(Garage,Front+3.,2.75,4.,3.35,1.54,true,Wall,Slate);
			Block({Garage,Front-1.06,1.32}, {4.8,.16,2.76}, Ivory);
			for (int32 I=-2; I<=2; ++I)
				Block({Garage+I*.83,Front-1.16,2.14}, {.70,.055,.32}, Glass);
			for (double Z : {.5,1.,1.5}) Block({Garage,Front-1.15,Z}, {4.6,.03,.028}, Tin);
		}

		void Farm() const
		{
			Scene.Reserve(At(0,41,0),33.);
			Drive(0,35.,5.,Gravel);
			Mailbox(3.8,true);
			constexpr double Front = 31.;
			Block({0,Front+9,2.9}, {15.,18.,6.1}, BarnRed,true);
			Roof(0,Front+9,7.5,9,5.95,4.4,true,BarnRed,Slate);
			Block({0,Front-.11,2.35}, {6.7,.25,5.}, Ivory);
			Block({0,Front-.27,2.25}, {6.2,.12,4.68}, Brick);
			for (double Sign : {-1.,1.})
			{
				for (double Z : {.12,4.42})
					Scene.Beam(At(0,Front-.37,Z),At(3*Sign,Front-.37,4.54-Z),.09,.16,Ivory);
				Block({7.45*Sign,Front-.06,2.95}, {.28,.18,6.}, Ivory);
				for (double Depth : {2.,6.,10.,14.})
				{
					Block({Sign*7.55,Front+Depth,3.57}, {.22,2.4,1.71}, Ivory);
					Block({Sign*7.69,Front+Depth,3.57}, {.12,2.11,1.42}, Glass);
					Block({Sign*7.76,Front+Depth,3.57}, {.04,.12,1.45}, Ivory);
				}
				Window(Sign*5.4,Front,1.45,Slate);
			}
			Block({0,Front-.36,2.25}, {.15,.12,4.68}, Ivory);
			Block({0,Front-.13,6.68}, {2.2,.32,1.84}, Ivory);
			Block({0,Front-.32,6.68}, {1.94,.12,1.56}, Slate);
			// Galvanized grain bin with raised lid, hoop seams and an access ladder.
			Scene.Cylinder(At(13.,44.,6.),3.35,12.3,Tin,true);
			for (int32 I=0; I<=9; ++I) Scene.Cylinder(At(13.,44.,.45+I*1.28),3.39,.09,Slate);
			for (int32 I=0; I<20; ++I)
			{
				auto Rim = [&](int32 J)
				{
					const double Angle = J * UE_DOUBLE_PI / 10.;
					return At(13.+3.5*FMath::Cos(Angle),44.+3.5*FMath::Sin(Angle),12.1);
				};
				Scene.Tri(Rim(I),Rim(I+1),At(13.,44.,14.),Tin);
			}
			Scene.Cylinder(At(13.,44.,14.),.54,.37,Slate);
			for (double X : {12.65,13.35}) Block({X,40.48,6.1}, {.074,.08,12.4}, Slate);
			for (int32 I=1; I<29; ++I) Block({13.,40.48,I*.42}, {.72,.07,.055}, Slate);
			for (int32 I=0; I<14; ++I)
			{
				const double X = (I%2 ? 1. : -1.)*(6.+I*1.33);
				const double Y = 17.+(I*7)%12;
				Scene.Rod(At(X-.8,Y,.85),At(X+.8,Y,.85),.93,Straw);
				for (double D : {-.59,.59}) Scene.Rod(At(X+D-.04,Y,.85),At(X+D+.04,Y,.85),.95,Wheat);
			}
		}
	};

	void CountyParcel(FFlintScene& S, FFlintPoint P, double Side, int32 Style)
	{
		const FParcel Lot{S,P,Side};
		if (Style<0) Lot.Farm();
		else
		{
			const double Front=19.+(Style*7)%9;
			Lot.Home(Style,Front);
			// Lay out rooms once from the parcel coordinates. No independent
			// nighttime dice rolls, wildlife RNG changes or moving light actors.
			const int32 House=FMath::Abs(FMath::RoundToInt32(P.P.X*.33+P.P.Y*.12)+Style);
			if (CountyFixtures::Enabled() && House%7<3)
			{
				const double Yaw=P.T.Rotation().Yaw;
				const double OpenSide=Style%2 ? -1. : 1.; // opposite garage
				const float Threshold=.075f+.044f*float(House%6);
				const FLinearColor Tone=House%2 ? FLinearColor(.173f,.082f,.029f) : FLinearColor(.125f,.079f,.036f);
				const CountyFixtures::FCircuit Rooms(S,Tone,Threshold);
				Rooms.Panel(Lot.At(OpenSide*4.6,Front-.129,2.05),{1.22,.013,1.39},Yaw);
				Rooms.Panel(Lot.At(OpenSide*6.138,Front+2.,2.05),{.014,1.399,1.35},Yaw);
				if (Style%5==1)
					Rooms.Panel(Lot.At(-OpenSide*2.1,Front-.129,4.85),{1.22,.013,1.39},Yaw);
				if (House%7==0)
				{
					Rooms.Panel(Lot.At(0.,Front-.296,1.98),{.705,.015,.62},Yaw);
					CountyFixtures::Pool(S,Lot.At(0.,Front-1.47,2.868),Lot.At(0.,Front-1.2,.43),
						{1.f,.535f,.27f},1.47f,5.2f,34.f,68.f,Threshold,134.f);
				}
			}
		}
		// A closed farm gate distinguishes private driveways from the six public lots.
		const double X=Style<0 ? 0. : Style%2 ? 8.75 : -8.75;
		for (double Sign : {-1.,1.})
		{
			Lot.Block({X+Sign*2.5,10.,.64},{.19,.19,1.67},Oak);
			Lot.Block({X,10.,.82+Sign*.36},{5.,.12,.14},Ivory);
			S.Beam(Lot.At(X+Sign*2.5,10.,.46),Lot.At(X-Sign*2.5,10.,1.18),.08,.08,Ivory);
		}
	}

	// Follow the centerline rather than the tangent for extended fences and power runs.
	double Station(const FFlintScene& Scene, double X, double Y)
	{
		double Best = TNumericLimits<double>::Max();
		double Distance = 0.;
		for (const FFlintPoint& Point : Scene.Road)
		{
			const double Test = FVector::DistSquared(Point.P, FVector(X,Y,0));
			if (Test < Best)
			{
				Distance = Point.D;
				Best = Test;
			}
		}
		return Distance;
	}

	void Pasture(FFlintScene& S, double Start, double Side, int32 Bays, FLinearColor Paint)
	{
		FVector Last = FVector::ZeroVector;
		for (int32 I=0; I<=Bays; ++I)
		{
			const FFlintPoint Site = S.At(Start + I * 3.6);
			const FVector Post = Site.P + Site.R * (Side * 12.);
			S.Box(Post + FVector(0,0,.61), {.148,.148,1.48}, Paint, Site.T.Rotation().Yaw);
			if (I>0)
			{
				for (double Height : {.49, 1.13})
					S.Beam(Last+FVector(0,0,Height),Post+FVector(0,0,Height),.095,.145,Paint);
				if (I==1 || I==Bays)
					S.Beam(Last+FVector(0,0,.49),Post+FVector(0,0,1.13),.09,.105,Paint);
			}
			Last = Post;
		}
	}

	void Power(FFlintScene& S, double Start, double Side, int32 Count, double Spacing)
	{
		FVector Last[3];
		for (int32 I=0; I<Count; ++I)
		{
			const FFlintPoint P = S.At(Start + I * Spacing);
			const FVector Pole = P.P + P.R * (Side * 9.1);
			S.Reserve(Pole,2.1);
			S.Cylinder(Pole+FVector(0,0,5.1),.154,10.48,Oak,true);
			S.Box(Pole+FVector(0,0,9.64),{.16,3.4,.17},Oak,P.T.Rotation().Yaw);
			if (I%4==1)
			{
				const FVector Can = Pole+P.T*.43;
				S.Cylinder(Can+FVector(0,0,8),.31,.89,Tin);
				S.Cylinder(Can+FVector(0,0,8.46),.353,.075,Slate);
			}
			for (double Sign : {-1.,1.})
				S.Beam(Pole+FVector(0,0,8.75),Pole+P.R*Sign+FVector(0,0,9.6),.07,.08,Slate);
			for (int32 K=0; K<3; ++K)
			{
				const FVector Tip = Pole + P.R * ((K-1)*1.39) + FVector(0,0,K==1 ? 10.56 : 9.95);
				S.Cylinder(Tip-FVector(0,0,.105),.10,.27,Glass);
				if (I)
				{
					FVector Prev = Last[K];
					for (int32 J=1; J<=5; ++J)
					{
						const double T = J/5.;
						const FVector Next = Last[K] + (Tip-Last[K])*T - FVector(0,0,4.*T*(1.-T));
						S.Beam(Prev,Next,.032,.032,Slate);
						Prev = Next;
					}
				}
				Last[K] = Tip;
			}
		}
	}

	void WaterTank(FFlintScene& S, FVector Base, const TCHAR* Name, double Bearing)
	{
		S.Reserve(Base,16.);
		auto Ring = [&](int32 Index, int32 Divisions, double R, double Z)
		{
			const double Angle = 2.*UE_DOUBLE_PI*Index/Divisions;
			return Base+FVector(R*FMath::Cos(Angle),R*FMath::Sin(Angle),Z);
		};
		S.Cylinder(Base+FVector(0,0,11.),.85,22.3,Tin);
		for (int32 I=0; I<6; ++I)
		{
			S.Rod(Ring(I,6,8.,-.12),Ring(I,6,6.,24.),.32,Ivory);
			for (int32 Level=0; Level<3; ++Level)
			{
				auto Joint = [&](int32 N, int32 J)
				{
					return Ring(N,6,8.-J*2./3.,J*8.);
				};
				S.Rod(Joint(I,Level),Joint(I+1,Level+1),.06,Slate);
				S.Rod(Joint(I+1,Level),Joint(I,Level+1),.06,Slate);
				S.Rod(Joint(I,Level+1),Joint(I+1,Level+1),.14,Tin);
			}
		}
		S.Cylinder(Base+FVector(0,0,28.),7.7,8.,Ivory);
		for (double Z : {24.7,31.3}) S.Cylinder(Base+FVector(0,0,Z),7.78,1.,Teal);
		for (int32 I=0; I<32; ++I)
		{
			S.Tri(Ring(I,32,7.7,24.),Ring(I+1,32,7.7,24.),Base+FVector(0,0,20.),Ivory);
			S.Tri(Ring(I,32,8.,32.),Ring(I+1,32,8.,32.),Base+FVector(0,0,34.8),Teal);
		}
		S.Cylinder(Base+FVector(0,0,35.),.55,.85,Ivory);
		S.Cylinder(Base+FVector(0,0,35.6),.22,.4,BarnRed);
		for (double Yaw : {Bearing,Bearing+90.})
		{
			const FVector Face = FRotator(0,Yaw,0).Vector();
			S.Text(Base+Face*7.85+FVector(0,0,28.),Yaw,1.87,Name,Teal);
		}
	}

	// Valley's two west-side roads run past the same family of rural buildings.
	// These parcel models assume the verge is 8 cm below the datum.
	void WesternLots(FFlintScene& S)
	{
		auto Lot = [&](double D, double Side)
		{
			FFlintPoint Site = S.At(D);
			Site.P = Valley::Ground(Site, Side * 12.) - Site.R * (Side * 12.) + FVector(0,0,.08);
			return FParcel{S,Site,Side};
		};
		auto Farm = [&](double D, double Side)
		{
			Lot(D,Side).Farm();
			Pasture(S,D-80.,Side,21,Oak);
			Pasture(S,D+5.,Side,25,Oak);
		};
		Farm(114.,-1.);
		Power(S,-78.,-1.,25,42.);
		Pasture(S,80.,1.,51,Ivory);
		Pasture(S,403.,1.,32,Oak);
		Lot(548.,1.).Home(1,22.);
		Pasture(S,571.,1.,27,Oak);
		Lot(805.,-1.).Home(2,20.);

		const double Return = Station(S,0.,1450.);
		Farm(Return+335.,1.);
		WaterTank(S, Valley::Ground(S.At(Return+508.),-39.),TEXT("FLINT"),-5.);
		Power(S,Return+178.,-1.,21,44.);
		Pasture(S,Return+181.,-1.,73,Ivory);
		Pasture(S,Return+549.,1.,48,Oak);
		for (int32 I=0; I<4; ++I)
			Lot(Return+935.+I*56.,1.).Home(I,18.+I*2.);
		Pasture(S,Return+1130.,1.,64,Ivory);
		Power(S,Return+1190.,1.,16,38.);
		Lot(S.Length-338.,-1.).Home(3,22.);
		Pasture(S,S.Length-309.,-1.,60,Oak);
	}
}

void BuildFlintHomes(FFlintScene& S)
{
	using namespace FlintHomes;
	auto Village = [&](double X, double Y, double Side, int32 Count, int32 Style)
	{
		const double First = Station(S,X,Y);
		for (int32 I=0; I<Count; ++I)
		{
			const FFlintPoint Site = S.At(First + I*39.);
			const FParcel Lot{S,Site,Side};
			Lot.Home(I+Style, 19.+(I*5+Style)%9);
		}
		Power(S, First - 19.5, Side, Count+1, 39.);
	};
	auto Farmland = [&](double X, double Y, double Side)
	{
		const double D = Station(S,X,Y);
		const FParcel Lot{S,S.At(D),Side};
		Lot.Farm();
		Pasture(S, D-77., Side, 20, Oak);
		Pasture(S, D+5., Side, 22, Oak);
	};

	Farmland(-180,0,-1.);
	Pasture(S,Station(S,-257,0),1.,75,Ivory);
	Power(S, Station(S,-242,0), -1., 12, 41.);
	Village(467,0,1.,4,0);
	Village(502,0,-1.,3,3);
	Pasture(S,Station(S,630,0),-1.,47,Oak);
	WaterTank(S,FVector(1050,-246,0),TEXT("RIVERTON"),45.);
	Village(1300,60,-1.,7,2);
	Farmland(675,740,-1.);
	Pasture(S,Station(S,784,732),1.,68,Ivory);
	Power(S, Station(S,827,737), 1., 9, 40.);
	Village(-225,550,-1.,6,6);
	Farmland(-730,330,-1.);
}
