#include "County.h"
#include "Templates/UnrealTemplate.h"

namespace CountyDetails
{
	const FVector Up(0.,0.,1.);
	const FLinearColor Rubber=FLinearColor::FromSRGBColor({31,33,34});
	const FLinearColor Slate=FLinearColor::FromSRGBColor({59,64,70});
	const FLinearColor Steel=FLinearColor::FromSRGBColor({157,170,172});
	const FLinearColor Cream=FLinearColor::FromSRGBColor({238,229,202});
	const FLinearColor Cedar=FLinearColor::FromSRGBColor({175,111,61});
	const FLinearColor Oak=FLinearColor::FromSRGBColor({108,78,52});
	const FLinearColor Red=FLinearColor::FromSRGBColor({180,49,31});
	const FLinearColor Gold=FLinearColor::FromSRGBColor({241,173,41});
	const FLinearColor Fir=FLinearColor::FromSRGBColor({27,88,73});
	const FLinearColor Blue=FLinearColor::FromSRGBColor({36,98,136});
	const FLinearColor Glass=FLinearColor::FromSRGBColor({42,66,76});

	// Ground origin, local X toward the nose, all measurements in metres.
	struct FSite
	{
		FFlintScene& S;
		const FVector Origin, X, Y;
		const double Yaw;
		FSite(FFlintScene& Scene,FVector P,FVector Forward)
			: S(Scene),Origin(P),X(Forward),Y(-X.Y,X.X,0.),Yaw(X.Rotation().Yaw) {}
		FVector At(FVector P) const {return Origin+X*P.X+Y*P.Y+Up*P.Z;}
		void Box(FVector P,FVector Extent,FLinearColor C) const {S.Box(At(P),Extent,C,Yaw);}
		void Beam(FVector A,FVector B,double W,double H,FLinearColor C) const {S.Beam(At(A),At(B),W,H,C);}
		void Rod(FVector A,FVector B,double R,FLinearColor C) const {S.Rod(At(A),At(B),R,C);}
		void Panel(FVector A,FVector B,FVector C,FVector D,FLinearColor Paint) const
		{
			S.Quad(At(A),At(B),At(C),At(D),Paint);
		}
		void Wheel(double Axle,double Side,double Track,double R,double W,bool bTractor=false) const
		{
			const FVector P(Axle,Side*Track,R);
			const FVector Out(0.,Side,0.);
			const FVector Rim=P+Out*(W*.5);
			Rod(P-Out*(W*.5),Rim,R,Rubber);
			Rod(Rim-Out*.012,Rim+Out*.018,R*.62,bTractor ? Gold : Steel);
			Rod(Rim+Out*.017,Rim+Out*.032,R*.41,Slate);
			Rod(Rim+Out*.026,Rim+Out*.044,R*.245,bTractor ? Gold : Steel);
			if (!bTractor) return;
			// Raised chevron treads across the wider rear tyres.
			for (int32 I=0;I<16;++I)
			{
				const double Angle=UE_DOUBLE_TWO_PI*I/16.;
				const FVector Radial(FMath::Sin(Angle),0.,FMath::Cos(Angle));
				const FVector Tangent(Radial.Z,0.,-Radial.X);
				const FVector Tip=P+Radial*R;
				for (double D : {-1.,1.})
				{
					const FVector End=Tip+Out*(D*W*.48)-Tangent*(R*.18);
					Panel(Tip,Tip+Radial*.042,End+Radial*.043,End,Slate);
					Panel(Tip+Radial*.042,Tip+Radial*.042+Tangent*.06,
						End+Radial*.043+Tangent*.06,End+Radial*.043,Slate);
				}
			}
		}
	};

	// The two body styles share an underframe, running gear, glazed cab and faceted
	// wings. There are no traffic actors, physics bodies or driveable meshes here.
	void Pickup(const FSite& V,FLinearColor Paint,bool bWagon)
	{
		const double Tail=bWagon ? -2.28 : -2.61;
		const double Back=bWagon ? Tail+.08 : -.78;
		const double RoofBack=bWagon ? Back+.29 : Back+.07;
		const double Floor=(2.38+Tail)*.5;
		V.Box({Floor,0.,.54},{2.38-Tail,1.32,.4},Rubber);
		V.Box({Floor,0.,.955},{2.38-Tail,1.86,.23},Paint);
		V.Box({.006,0.,.561},{2.116,1.865,.58},Paint);
		V.Box({(Tail-1.98)*.5,0.,.601},{-1.98-Tail,1.854,.53},Paint);
		V.Box({2.151,0.,.621},{.47,1.855,.48},Paint);
		V.Box({(RoofBack+.64)*.5,0.,1.78},{.71-RoofBack,1.637,.109},Paint);
		V.Panel({1.24,-.901,1.07},{1.24,.901,1.07},{.64,.806,1.759},{.64,-.806,1.759},Glass);
		V.Panel({Back,.91,1.07},{Back,-.91,1.07},{RoofBack,-.8,1.75},{RoofBack,.8,1.75},Glass);
		V.Box({1.811,0.,1.097},{1.13,1.79,.065},Paint);
		V.Box({2.4,0.,.546},{.17,1.975,.216},Steel);
		V.Box({Tail-.035,0.,.514},{.19,1.933,.169},Steel);
		V.Box({2.4,0.,.888},{.067,1.064,.433},Rubber);
		for (int32 I=0;I<4;++I) V.Box({2.44,0.,.75+.09*I},{.036,1.065,.035},Steel);
		V.Box({Tail-.013,0.,.754},{.043,.417,.2},Cream);
		V.Box({Tail-.028,0.,1.022},{.046,.282,.07},Slate);
		if (!bWagon)
		{
			V.Box({-1.72,0.,1.08},{1.645,1.638,.059},Slate);
			V.Box({Tail+.048,0.,1.148},{.097,1.828,.18},Paint);
		}
		for (double Side : {-1.,1.})
		{
			for (double Axle : {-1.495,1.51})
			{
				V.Wheel(Axle,Side,.842,.386,.247);
				for (int32 I=0;I<6;++I)
				{
					auto Arch=[&](int32 K)
					{
						const double A=K*UE_DOUBLE_PI/6.;
						return FVector(Axle+.43*FMath::Cos(A),.937*Side,.382+.44*FMath::Sin(A));
					};
					const FVector A=Arch(I), B=Arch(I+1);
					if (Side>0.) V.Panel(A,B,{B.X,B.Y,.944},{A.X,A.Y,.944},Paint);
					else V.Panel(B,A,{A.X,A.Y,.944},{B.X,B.Y,.944},Paint);
					V.Beam(A,B,.101,.07,Slate);
				}
			}
			const FVector A(1.25,.912*Side,1.043), B(.642,.81*Side,1.76);
			const FVector C(RoofBack,.81*Side,1.76), D(Back,.912*Side,1.043);
			if (Side<0.) V.Panel(A,B,C,D,Glass);
			else V.Panel(D,C,B,A,Glass);
			V.Beam(A,B,.09,.081,Paint);
			V.Beam(C,D,.136,.157,Paint);
			V.Beam(A,D,.06,.069,Paint);
			V.Beam({.014,.827*Side,1.769},{.014,.924*Side,1.051},.073,.121,Slate);
			V.Box({.163,.94*Side,.943},{.21,.038,.04},Steel);
			V.Box({.983,1.014*Side,1.157},{.161,.263,.131},Paint);
			V.Box({.896,1.021*Side,1.16},{.02,.194,.088},Slate);
			V.Box({2.395,.727*Side,.957},{.085,.362,.184},Cream);
			V.Box({2.4,.88*Side,.876},{.097,.081,.059},Gold);
			V.Box({Tail-.016,.826*Side,.887},{.046,.167,.339},Red);
			V.Box({Tail-.033,.826*Side,.856},{.034,.147,.066},Cream);
			V.Box({.02,.965*Side,.333},{1.945,.158,.082},Slate);
			if (bWagon)
			{
				V.Beam({-1.141,.817*Side,1.757},{-1.23,.919*Side,1.036},.066,.123,Paint);
				V.Box({-.973,.939*Side,.943},{.193,.037,.037},Steel);
				V.Box({-.659,.69*Side,1.858},{2.16,.071,.078},Slate);
			}
			else
			{
				V.Box({-1.679,.875*Side,1.143},{1.834,.113,.177},Paint);
				V.Box({-1.679,.875*Side,1.236},{1.834,.118,.025},Slate);
			}
		}
	}

	void Tractor(const FSite& V)
	{
		V.Box({0.,0.,.685},{3.545,1.04,.52},Slate);
		V.Box({1.094,0.,1.257},{1.795,1.137,.842},Fir);
		V.Box({-.77,0.,1.81},{1.82,1.391,1.728},Glass);
		V.Box({-.77,0.,2.75},{2.147,1.92,.208},Fir);
		V.Box({1.99,0.,1.212},{.079,.964,.661},Rubber);
		V.Box({2.056,0.,.65},{.469,1.153,.46},Steel);
		V.Rod({.45,-.454,1.6},{.45,-.454,2.81},.067,Slate);
		V.Rod({.45,-.454,2.81},{.58,-.454,2.97},.059,Slate);
		for (double Side : {-1.,1.})
		{
			V.Wheel(-1.021,Side,.988,.852,.541,true);
			V.Wheel(1.293,Side,.921,.566,.374,true);
			V.Box({-1.139,.995*Side,1.83},{1.423,.644,.144},Fir);
			V.Box({-1.865,.995*Side,1.837},{.083,.258,.134},Red);
			for (double X : {-1.664,.106})
			{
				V.Box({X,.699*Side,1.875},{.091,.09,1.631},Fir);
				V.Box({X,.729*Side,2.871},{.193,.216,.154},Cream);
			}
			V.Box({1.111,.57*Side,1.556},{1.661,.031,.069},Gold);
			V.Box({1.998,.391*Side,1.526},{.121,.258,.137},Cream);
			for (int32 I=0;I<3;++I) V.Box({.176,.752*Side,.463+.217*I},{.576,.487,.047},Steel);
		}
	}

	void Hydrant(const FSite& V)
	{
		V.Rod({0.,0.,-.09},{0.,0.,.771},.147,Red);
		for (double H : {.084,.724,.786}) V.Rod({0.,0.,H},{0.,0.,H+.037},.182,Red);
		V.Rod({0.,0.,.812},{0.,0.,.87},.123,Gold);
		V.Rod({0.,-.251,.53},{0.,.251,.53},.098,Red);
		V.Rod({-.237,0.,.486},{.042,0.,.486},.114,Red);
		for (double Sign : {-1.,1.})
			V.Rod({0.,.245*Sign,.53},{0.,.279*Sign,.53},.104,Steel);
	}

	// Small concessions at established recreation sites. X follows the paved
	// frontage and Y projects out from it. Everything sits beyond Y=33 m.
	void Kiosk(const FSite& V,const TCHAR* Trail)
	{
		TGuardValue<ECountyLayer> Wood(V.S.Layer,ECountyLayer::Wood);
		V.Box({0.,0.,1.46},{2.14,.16,1.61},Oak);
		for (double Side : {-1.,1.})
		{
			V.Box({1.126*Side,0.,1.06},{.17,.196,2.724},Oak);
			V.Beam({0.,0.,2.678},{0.,.562*Side,2.379},2.681,.126,Fir);
		}
		V.S.Layer=ECountyLayer::Base;
		V.Box({0.,-.081,1.882},{2.04,.07,.446},Fir);
		V.Box({-.39,-.086,1.248},{1.093,.064,.703},Cream);
		V.Box({.624,-.085,1.256},{.545,.061,.689},Gold);
		V.S.Text(V.At({0.,-.122,1.887}),V.Yaw-90.,.183,Trail,Cream);
		for (int32 I=0;I<5;++I)
			V.Box({.622,-.123,1.465-.076*I},{I%2 ? .315 : .418,.017,.019},Slate);
		for (int32 I=0;I<8;++I)
		{
			auto MapPin=[](int32 J){return FVector(-.84+.109*J,-.126,1.248+.174*FMath::Sin(J*1.18));};
			V.Beam(MapPin(I),MapPin(I+1),.018,.037,Blue);
		}
	}

	void Bench(const FSite& V)
	{
		TGuardValue<ECountyLayer> Wood(V.S.Layer,ECountyLayer::Wood);
		for (int32 I=0;I<5;++I) V.Box({0.,.105*I,.461},{2.155,.098,.064},Cedar);
		for (int32 I=0;I<3;++I) V.Box({0.,.475,.638+.112*I},{2.155,.066,.099},Cedar);
		V.S.Layer=ECountyLayer::Metal;
		for (double X : {-.83,.83})
		{
			V.Box({X,0.,.148},{.103,.103,.555},Slate);
			V.Box({X,.524,.392},{.103,.079,1.092},Slate);
			V.Box({X,.248,.397},{.081,.658,.091},Slate);
		}
	}

	void Market(const FSite& V)
	{
		// Non-rideable gravel forecourt beside the feed and seed store,
		// separated from the marked public apron by the entire road.
		V.S.Layer=ECountyLayer::Gravel;
		V.Panel({-24.,-33.,-.077},{16.,-33.,-.077},{16.,-8.,-.077},{-24.,-8.,-.077},Steel);
		V.S.Layer=ECountyLayer::Base;
		for (int32 I=0;I<4;++I)
		{
			const double X=-20.+I*8.4;
			const FLinearColor Paint[]={Blue,Red,Cream,Slate};
			Pickup({V.S,V.At({X,-27.,-.077}),V.Y*(I==1 ? -1. : 1.)},Paint[I],I%2!=0);
		}
		for (int32 I=0;I<6;++I)
		{
			const double X=-22.+I*4.4;
			V.Box({X,-8.,.282},{.214,.214,1.323},Oak);
			V.Box({X,-8.,.73},{.238,.238,.117},Cream);
		}
		V.S.Reserve(V.At({-4.,-21.,0.}),25.);
	}

	// A stand of row crops between farmyards. The checks reject town parcels,
	// riverbanks and any field near a second road or a reserved property.
	bool Field(FFlintScene& S,FFlintPoint Station,FRandomStream& Stream)
	{
		const auto& Map=FCounty::Get();
		const FVector Center=Station.P+Station.R*49.;
		if (Center.X>-195. || Map.Clearance(Center)<41.) return false;
		const FSite V(S,Center,Station.T);
		for (int32 I=-4;I<=4;++I)
		for (int32 J=-3;J<=3;++J)
		{
			const FVector Site=V.At({I*9.,J*9.,0.});
			if (S.Settlement(Site) || FMath::Abs(Map.Ground(Site)+.14)>.022 || Map.Clearance(Site)<16.) return false;
		}
		S.Reserve(Center,45.);
		TGuardValue<bool> Cast(S.bCastLandscapeShadows,false);
		const FLinearColor Crop=FMath::Lerp(FLinearColor(.085f,.174f,.029f),FLinearColor(.202f,.268f,.049f),Stream.FRand());
		V.Panel({-36.,-27.,-.092},{36.,-27.,-.092},{36.,27.,-.092},{-36.,27.,-.092},{.098f,.064f,.035f});
		for (int32 Row=0;Row<60;++Row)
		{
			const double X=Row*1.2-35.4;
			const double H=Stream.FRandRange(.24f,.56f);
			const FLinearColor Leaf=Crop*Stream.FRandRange(.72f,1.15f);
			auto Bud=[&](int32 J)
			{
				return FVector(X+.092*FMath::Sin(.237*Row+J),J*6.-24.,H+.084*FMath::Cos(.19*Row+J*1.73));
			};
			for (int32 J=0;J<8;++J)
			{
				const FVector A=Bud(J), B=Bud(J+1);
				const double Y=A.Y;
				V.Panel({X-.54,Y,-.09},A,B,{X-.54,Y+6.,-.09},Leaf*.84f);
				V.Panel(A,{X+.54,Y,-.09},{X+.54,Y+6.,-.09},B,Leaf);
			}
			for (double Side : {-1.,1.})
			{
				const double Y=Side*24.;
				const FVector Cap(X,Y+Side*Stream.FRandRange(.29f,1.92f),-.091);
				const FVector Top=Bud(Side>0. ? 8 : 0);
				S.Tri(V.At(Top),V.At(Cap),V.At({X-.54*Side,Y,-.09}),Leaf*.77f);
				S.Tri(V.At(Top),V.At({X+.54*Side,Y,-.09}),V.At(Cap),Leaf*.77f);
			}
		}
		return true;
	}
}

// Existing parcel generation calls this after checking the building's clearance.
// Park only on the gated drive slab. No markers or vehicles in the public bays.
void County::DressDrive(FFlintScene& S,FFlintPoint Site,double Side,int32 Style)
{
	using namespace CountyDetails;
	TGuardValue<ECountyLayer> Surface(S.Layer,ECountyLayer::Base);
	const bool bFarm=Style<0;
	const double Garage=bFarm ? 0. : Style%2 ? 8.75 : -8.75;
	const FSite Plot(S,Site.P,Site.T*Side);
	const FVector Center=Plot.At({Garage,bFarm ? 21. : 14.63,-.05});
	if (FCounty::Get().Clearance(Center)<10.) return;
	if (bFarm) Tractor({S,Center,-Plot.Y});
	else if (Style%3)
	{
		const FLinearColor Paint[]={Blue,Slate,Cream,Red,Steel,Fir};
		const int32 Index=(Style+FMath::RoundToInt(Site.D*.13))%6;
		Pickup({S,Center,Plot.Y*(Style%4==0 ? 1. : -1.)},Paint[Index],Style%2==0);
	}
	const FVector Post=Plot.At({bFarm ? 3.8 : Garage-3.45,8.6,.705});
	const int32 Number=100+FMath::RoundToInt(Site.D*.47);
	S.Box(Post-Plot.Y*.095,{.383,.063,.175},Fir,Plot.Yaw);
	S.Text(Post-Plot.Y*.134,Plot.Yaw-90.,.111,FString::FromInt(Number),Cream);
}

void County::Reflector(FFlintScene& S,FVector P,FVector Q)
{
	using namespace CountyDetails;
	TGuardValue<ECountyLayer> Surface(S.Layer,ECountyLayer::Base);
	const FSite Post(S,(P+Q)*.5,(Q-P).GetSafeNormal2D());
	Post.Box({0.,0.,.217},{.058,.115,.181},Slate);
	for (double Side : {-1.,1.}) Post.Box({Side*.032,0.,.245},{.013,.098,.085},Gold);
}

void County::BuildDetails(FFlintScene& S)
{
	using namespace CountyDetails;
	TGuardValue<ECountyLayer> Surface(S.Layer,ECountyLayer::Base);
	TGuardValue<bool> Cast(S.bCastLandscapeShadows,true);
	FRandomStream Stream(341958);
	int32 Fields=0, Hydrants=0;
	const auto& Map=FCounty::Get();
	for (const FCountyEdge& E : Map.Edges)
	{
		if (E.bLot)
		{
			const auto Lot=E.At(64.);
			const FSite V(S,Lot.P,Lot.T);
			if (E.Id==TEXT("JD"))
			{
				Kiosk({S,V.At({7.,35.8,0.}),V.X},TEXT("RIDGE TRAIL"));
				for (double X : {-18.,15.}) Bench({S,V.At({X,35.,0.}),V.X});
			}
			if (E.Id==TEXT("WH")) Market(V);
			if (E.Id==TEXT("SJ")) Kiosk({S,V.At({9.,36.,0.}),V.X},TEXT("LAKE ACCESS"));
			if (E.Id==TEXT("LA")) Bench({S,V.At({-16.,35.,0.}),V.X});
			if (E.Id==TEXT("KL")) Bench({S,V.At({-19.,35.,0.}),V.X});
		}
		if (E.Id==TEXT("WH") || E.Id==TEXT("AW"))
		{
			for (double D=177.;D<E.Length-88.;D+=183.)
			{
				const auto A=E.At(D);
				FVector Root=A.P+A.R*7.61;
				if (S.Settlement(Root) || Map.Clearance(Root)<7.3) continue;
				Root.Z=Map.Ground(Root);
				Hydrant({S,Root,A.T});
				S.Reserve(Root,1.15);
				++Hydrants;
			}
		}
		if (E.Id==TEXT("WG") || E.Id==TEXT("GH") || E.Id==TEXT("FG") ||
			E.Id==TEXT("LG") || E.Id==TEXT("HA") || E.Id==TEXT("LA"))
		{
			for (double D=242.;D<E.Length-145. && Fields<18;D+=325.)
				if (Field(S,E.At(D),Stream)) ++Fields;
		}
	}
	UE_LOG(LogTemp,Display,TEXT("County details crop plots=%d hydrants=%d"),Fields,Hydrants);
}
