#include "WorksArt.h"
#include "MotorWorks.h"
#include "CountyFixtures.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/Actor.h"

// The old yard uses the same mesh batches, scanned finishes, shadow pass and
// aerial survey as the rest of the county. Art never supplies wheel support.
namespace WorksYard
{
	const FVector X=FVector::ForwardVector, Y=FVector::RightVector, Z=FVector::UpVector;
	struct FPaint
	{
		FLinearColor Ink;
		ECountyLayer Layer;
		FPaint(FColor Color,ECountyLayer Surface=ECountyLayer::Base)
			: Ink(FLinearColor::FromSRGBColor(Color)),Layer(Surface) {}
	};

	// Limit the palette. A new colour/material combination costs a new batch.
	const FPaint Enamel({241,227,190}), Green({23,72,64}), Orange({196,74,31}),
		Smoke({53,72,76}), Black({32,34,35}), Red({158,36,24}), White({249,243,214}),
		Silver({174,181,176}), Pool({104,148,155}), Honey({230,165,61}),
		Slab({197,190,174},ECountyLayer::Concrete), Pine({150,108,74},ECountyLayer::Wood),
		Oxide({175,105,66},ECountyLayer::Metal), Tin({180,188,184},ECountyLayer::Metal),
		Patina({63,111,98},ECountyLayer::Metal), Steel({75,80,81},ECountyLayer::Metal);

	// All parts are in metres, +x east, +y south, before optional local rotation.
	struct FKit
	{
		FFlintScene& S;
		FVector Origin;
		double Yaw=0.;
		FVector Vector(FVector V) const { return Yaw==0. ? V : V.RotateAngleAxis(Yaw,Z); }
		FVector At(FVector P) const { return Origin+Vector(P); }
		FKit Move(FVector P,double Angle=0.) const { return {S,At(P),Yaw+Angle}; }
		void Box(FVector P,FVector Size,FPaint Paint,double Angle=0.) const
		{
			TGuardValue<ECountyLayer> Layer(S.Layer,Paint.Layer);
			S.Box(At(P),Size,Paint.Ink,Yaw+Angle);
		}
		void Block(FVector P,FVector Size) const
		{
			// The proxy blocks the rider and camera, never a support trace.
			S.Obstacle(At(P),Size,Yaw);
		}
		void Beam(FVector A,FVector B,double W,double H,FPaint Paint) const
		{
			TGuardValue<ECountyLayer> Layer(S.Layer,Paint.Layer);
			S.Beam(At(A),At(B),W,H,Paint.Ink);
		}
		void Rod(FVector A,FVector B,double R,FPaint Paint) const
		{
			TGuardValue<ECountyLayer> Layer(S.Layer,Paint.Layer);
			S.Rod(At(A),At(B),R,Paint.Ink);
		}
		void Quad(FVector A,FVector B,FVector C,FVector D,FPaint Paint) const
		{
			TGuardValue<ECountyLayer> Layer(S.Layer,Paint.Layer);
			S.Quad(At(A),At(B),At(C),At(D),Paint.Ink);
		}
		void Title(FVector P,FVector Right,const FString& Name,double H,double W,FPaint Paint) const
		{
			CountyRoads::Label(S,Vector(Right),At(P),Name,H,W,Paint.Ink);
		}
		void Small(FVector P,double Facing,double H,const TCHAR* Name,FPaint Paint) const
		{
			S.Text(At(P),Yaw+Facing,H,Name,Paint.Ink);
		}
	};

	// Heading for a flat sign, with local X pointing to the viewer's left,
	// local Y pointing away from them. All fasteners sit outside the copy area.
	void TurnBoard(const FKit& K,bool TurnRight)
	{
		Works::SignLight(K.S,K.Origin,K.Vector(-X),true);
		K.Box({0,0,0},{3.99,.109,.98},Steel);
		K.Box({0,-.057,0},{3.92,.025,.91},Enamel);
		K.Box({0,-.073,-.392},{3.92,.014,.091},Orange);
		const double D=TurnRight ? -1. : 1.;
		K.Title({-.401*D,-.078,.045},-X,TEXT("MOTOR WORKS"),.444,2.82,Green);
		const FVector Arrow(1.48*D,-.079,.05);
		K.Box(Arrow,{.664,.014,.131},Green);
		for (double I : {-1.,1.})
		{
			K.Beam(Arrow+FVector(.30*D,0.,0.),Arrow+FVector(.061*D,0.,.217*I),.023,.142,Green);
			K.Rod({1.86*I,-.063,.312},{1.86*I,-.089,.312},.026,Steel);
		}
	}

	void Entrance(const FKit& Road)
	{
		// Mount the westbound panel to the existing canoe rental posts. Do not
		// compete with the public junction guide opposite the apron.
		TurnBoard(Road.Move({31.116,-9.,1.269},90.),true);
		const FKit West=Road.Move({-42.,-8.7,1.86},-108.);
		West.S.Reserve(West.Origin,4.3);
		for (double D : {-1.,1.})
		{
			const FVector Post(D*1.46,.131,-.924);
			West.Box(Post,{.127,.127,2.72},Pine);
			West.Block(Post,{.127,.127,2.72});
		}
		TurnBoard(West,false);

		// Arrow on the bait-shop side of the bench. The central brass rivet
		// doubles as the dot in “Motor Works • Rear Entrance”.
		const FKit Post=Road.Move({16.15,-34.2,1.88},180.);
		Works::SignLight(Post.S,Post.Origin,Post.Vector(-X),true);
		Post.Box({0,.13,-.8},{.162,.162,2.92},Pine);
		Post.Block({0,.13,-.8},{.162,.162,2.92});
		Post.Box({0,0,0},{4.7,.15,.698},Green);
		Post.Box({0,-.082,-.29},{4.7,.018,.063},Orange);
		Post.Small({1.32,-.092,.03},-90.,.29,TEXT("Motor Works"),Enamel);
		Post.Rod({.401,-.081,.04},{.401,-.113,.04},.045,Honey);
		Post.Small({-.584,-.092,.03},-90.,.29,TEXT("Rear Entrance"),Enamel);
		Post.Box({-1.874,-.1,.025},{.522,.019,.074},Enamel);
		for (double D : {-1.,1.})
			Post.Beam({-2.129,-.1,.025},{-1.946,-.1,.025+D*.16},.018,.08,Enamel);

		// A bagged-ice freezer with two handles and a louvred compressor.
		const FKit Ice=Road.Move({14.41,-38.,-.15},136.);
		Ice.Block({0,0,.66},{1.98,.94,1.49});
		Ice.Box({0,0,.71},{1.96,.906,1.37},White);
		Ice.Box({0,0,1.414},{2.018,.96,.083},Silver);
		Ice.Box({0,-.465,1.299},{1.958,.035,.079},Pool);
		for (double D : {-1.,1.})
		{
			Ice.Box({D*.481,-.461,.786},{.894,.035,.879},Smoke);
			Ice.Box({D*.481,-.493,.786},{.834,.05,.82},White);
			Ice.Box({D*.154,-.528,.767},{.045,.088,.247},Silver);
			Ice.Title({D*.521,-.525,.767},-X,TEXT("ICE"),.314,.523,Pool);
			for (int32 I=0;I<4;++I) Ice.Box({D*.981,0.,.14+I*.063},{.02,.59,.037},Smoke);
		}
	}

	// Diamond wire in one static mesh section. Clip diagonal strips to the
	// opening so the fence remains see-through and casts a patterned shadow.
	void MeshPanel(const FKit& K,double Span)
	{
		constexpr double H=1.92;
		K.Block({Span*.5,0.,H*.5+.14},{Span,.068,H});
		for (double B : {.14,.14+H}) K.Rod({0,0,B},{Span,0,B},.03,Tin);
		for (double D : {-1.,1.})
		{
			for (double T=-H;T<Span;T+=.156)
			{
				const double U=FMath::Max(0.,T), V=FMath::Min(Span,T+H);
				if (V-U<.008) continue;
				const double Base=.14+(D<0. ? H : 0.);
				const FVector A(U,D*.003,Base+D*(U-T)), B(V,D*.003,Base+D*(V-T));
				const FVector Offset(.0035,0.,-.0035*D);
				K.Quad(A-Offset,B-Offset,B+Offset,A+Offset,Steel);
			}
		}
	}

	void Gate(const FKit& K)
	{
		// Leaves swing 100 degrees inwards. A short chain catches each end on a
		// stake. No buried transverse beam or collision across the driveway.
		for (double D : {-1.,1.})
		{
			const FKit Post=K.Move({5.*D,0.,0.});
			Post.Rod({0,0,-.57},{0,0,2.33},.094,Tin);
			Post.Rod({0,0,2.24},{0,0,2.34},.113,Steel);
			Post.Block({0,0,.98},{.2,.2,2.66});
			Post.Rod({0,0,-.41},{0,0,.18},.164,Slab);
			const FKit Leaf=Post.Move({0,-.089,0.},-90.+10.*D);
			MeshPanel(Leaf,4.9);
			for (double U : {0.,2.45,4.9}) Leaf.Rod({U,0,.129},{U,0,2.1},.036,Tin);
			Leaf.Rod({0,0,.15},{4.9,0,2.05},.018,Tin);
			Leaf.Rod({4.9,D*.33,-.55},{4.9,D*.33,1.36},.044,Oxide);
			Leaf.Rod({4.9,D*.33,.85},{4.9,0,.81},.021,Steel);
			for (double H : {.36,1.69})
			{
				Post.Rod({0,0,H},{0,0,H+.126},.112,Oxide);
				Leaf.Box({4.88,0,H},{.102,.101,.245},Orange);
			}
			const FKit Fence=Post.Move(FVector::ZeroVector,D<0. ? 180. : 0.);
			for (int32 I=0;I<3;++I)
			{
				const FKit Piece=Fence.Move({3.14*I,0.,0.});
				MeshPanel(Piece,3.14);
				Piece.Rod({3.14,0.,-.68},{3.14,0.,2.12},.046,Tin);
			}
			const FKit End=K.Move({5.8*D,0.,0.},180.);
			End.Box({0,0.,1.21},{.65,.1,.879},Green);
			End.Title({0,-.063,1.42},-X,D<0. ? TEXT("5") : TEXT("KEEP"),.205,.52,White);
			End.Title({0,-.063,1.108},-X,D<0. ? TEXT("MPH") : TEXT("CLEAR"),.224,.52,Enamel);
			End.Box({0,-.063,.824},{.645,.02,.062},Orange);
		}
	}

	// A turned section, also used for the trailer and the cafe bike on the lift.
	// A ring has an open centre, curved sidewalls and a flattened tread.
	void Tire(const FKit& K,FVector Center,FVector Axis,double Radius,double Width)
	{
		const FVector U=Axis.Equals(Z) ? X : Z, V=Axis.Cross(U);
		const FVector2D Cross[]={{.66,-.43},{.81,-.5},{.94,-.426},{1.,-.242},{1.,.242},
			{.94,.426},{.81,.5},{.66,.43},{.66,-.43}};
		for (int32 I=0;I<24;++I)
		{
			auto Ring=[&](int32 Index)
			{
				const double A=UE_DOUBLE_PI*Index/12.;
				return U*(Radius*FMath::Cos(A))+V*(Radius*FMath::Sin(A));
			};
			const FVector L=Ring(I), R=Ring(I+1);
			auto At=[&](FVector Point,int32 J){ return Center+Point*Cross[J].X+Axis*(Width*Cross[J].Y); };
			for (int32 J=0;J<8;++J) K.Quad(At(L,J),At(R,J),At(R,J+1),At(L,J+1),Black);
		}
	}

	void Skiff(const FKit& K)
	{
		// Hitched end points north. The old transom, outboard and registration
		// are visible on the way up from the bait counter.
		K.Block({0.,-.05,.922},{1.81,4.74,1.22});
		K.Block({0.,.56,.36},{2.28,.62,.71});
		K.Block({0.,2.59,.881},{.55,.75,1.31});
		K.Block({0.,-2.998,.45},{.19,1.16,.14});
		K.Rod({-1.,.56,.309},{1.,.56,.309},.055,Steel);
		for (double D : {-1.,1.})
		{
			const FVector Wheel(D*1.04,.56,.31);
			Tire(K,Wheel,X,.309,.181);
			K.Rod(Wheel-X*.088,Wheel+X*.088,.206,Tin);
			K.Rod(Wheel-X*.11,Wheel+X*.11,.065,Oxide);
			K.Box(Wheel+Z*.368,{.264,.742,.056},Tin);
			K.Beam({D*.81,2.31,.451},{D*.81,-1.395,.451},.096,.115,Steel);
			K.Beam({D*.81,-1.395,.451},{0.,-3.24,.451},.096,.115,Oxide);
			K.Box({D*.84,2.242,.49},{.192,.146,.147},Red);
			for (double A : {-.95,.95,2.027}) K.Beam({0.,A,.417},{D*.8,A,.698},.095,.077,Pine);
			auto Edge=[D](int32 I,double Lift)
			{
				const double Bow=FMath::Max(0.,(I-7)/5.);
				const double Beam=(.717+.226*Lift)*(1.-.957*Bow*Bow);
				return FVector(D*Beam,2.16-I*.37,.695+.698*Lift+.355*Bow*Bow);
			};
			for (int32 I=0;I<12;++I)
			{
				const FVector A=Edge(I,0.), B=Edge(I+1,0.);
				K.Quad(A,B,B*FVector(0,1,1)-Z*.096,A*FVector(0,1,1)-Z*.096,Steel);
				K.Quad(A,B,Edge(I+1,1.),Edge(I,1.),Tin);
				K.Beam(Edge(I,.82),Edge(I+1,.82),.037,.102,Patina);
				K.Rod(Edge(I,1.),Edge(I+1,1.),.042,Silver);
				K.Rod(Edge(I,.239),Edge(I+1,.239),.018,Silver);
				K.Rod(Edge(I,.046),Edge(I,.96),.019,Steel);
			}
		}
		for (double A : {-1.2,.17,1.54}) K.Box({0.,A,1.174},{1.77,.31,.081},Pine);
		K.Beam({0.,-3.73,.456},{0.,-2.38,.456},.148,.134,Tin);
		K.Rod({0.,-3.294,-.18},{0.,-3.294,.67},.038,Steel);
		K.Box({0.,2.16,1.045},{1.64,.116,.69},Pine);
		K.Box({0.,2.54,1.022},{.192,.24,1.293},Smoke);
		K.Box({0.,2.549,1.542},{.49,.688,.554},Smoke);
		K.Box({0.,2.549,1.734},{.507,.703,.093},Orange);
		K.Title({0.,2.9,1.522},X,TEXT("25"),.21,.39,Enamel);
		K.Rod({0.,2.47,.488},{0.,2.93,.488},.074,Steel);
		for (int32 I=0;I<3;++I)
		{
			const FVector Blade=X.RotateAngleAxis(120.*I,Y);
			const FVector Hub(0.,2.88,.488);
			K.Beam(Hub,Hub+Blade*.213,.069,.088,Tin);
		}
		K.Box({.95,-.804,1.065},{.028,1.164,.227},Enamel);
		K.Title({.975,-.804,1.065},-Y,TEXT("AL 4178"),.158,.921,Smoke);
	}

	// Recessed sash, dusty upper glass and flush weather seals.
	void Window(const FKit& K)
	{
		K.Box({0,0,0},{2.84,.14,1.36},Steel);
		K.Box({0,-.067,0},{2.72,.035,1.24},Smoke);
		K.Box({0,-.087,.21},{2.65,.014,.802},Pool);
		for (double T : {-.659,0.,.659}) K.Box({T,-.112,0},{.04,.073,1.312},Silver);
		K.Box({0,-.11,-.19},{2.757,.069,.051},Silver);
		K.Box({0,-.126,-.676},{2.99,.262,.065},Tin);
	}

	// One offset at each side of the wall keeps the inner liner clear of the
	// outer corrugations. Local +Y points into the building.
	void Wall(const FKit& K,double Width)
	{
		K.Box({0,.106,3.146},{Width,.211,6.32},Slab);
		K.Block({0,.106,3.146},{Width,.211,6.32});
		K.Box({0,.098,.192},{Width+.026,.324,.695},Slab);
		K.Box({0,.106,.911},{Width+.023,.275,.743},Patina);
		K.Box({0,.106,1.309},{Width+.028,.333,.068},Green);
		K.Box({0,.106,1.397},{Width+.013,.313,.099},Orange);
		const int32 Count=FMath::Max(1,FMath::RoundToInt(Width/.268));
		for (int32 I=0;I<Count;++I)
		{
			const double D=((I+.5)/Count-.5)*Width;
			K.Box({D,-.017,3.867},{.04,.055,4.81},Tin);
			if (I%4==0) K.Box({D,.224,3.867},{.05,.045,4.81},Silver);
			// A few long streaks below the cap and at the base of the steel.
			if (I%7!=2 && I%9!=0) continue;
			const double H=.093+.024*((I*37+Count)%16);
			K.Box({D,-.048,1.46+H*.5},{.017,.009,H},Oxide);
			K.Box({D,-.048,6.279-H*.36},{.026,.012,H*.72},Oxide);
		}
	}

	void Truss(const FKit& K,double Depth,double HalfWidth)
	{
		K.Box({0,Depth,5.904},{2.*HalfWidth,.143,.188},Steel);
		for (double I : {-1.,1.})
		{
			K.Beam({HalfWidth*I,Depth,6.03},{HalfWidth*I,Depth,7.94},.19,.129,Steel);
			K.Box({HalfWidth*I,Depth,3.026},{.15,.192,5.963},Green);
			K.Beam({HalfWidth*I,Depth,4.687},{(HalfWidth-1.6)*I,Depth,5.9},.092,.108,Steel);
		}
		for (int32 J=-7;J<7;++J)
		{
			const double U=HalfWidth/7.;
			const FVector Apex((J+.5)*U,Depth,7.878);
			K.Beam({J*U,Depth,5.964},Apex,.067,.09,Steel);
			K.Beam({(J+1)*U,Depth,5.964},Apex,.067,.09,Steel);
		}
	}

	// Soft work lights confined to the lift and bench. The extra fill is
	// short range, shadowless and fades out before the rider reaches the pad's
	// north edge. The sun and sky still control the rest of the workshop.
	void WorkLight(const FKit& K,FVector Fixture,float Strength)
	{
		if (!County::Enhanced() || !FApp::CanEverRender()) return;
		auto& Owner=K.S.Owner();
		auto* Lamp=NewObject<USpotLightComponent>(&Owner);
		Lamp->SetupAttachment(Owner.GetRootComponent());
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->SetRelativeLocationAndRotation(K.At(Fixture-Z*.18)*100.,FRotator(-90.,0.,0.));
		Lamp->SetIntensityUnits(ELightUnits::Unitless);
		Lamp->SetUseInverseSquaredFalloff(false);
		Lamp->SetLightFalloffExponent(1.65f);
		Lamp->SetIntensity(Strength);
		Lamp->SetLightColor({1.f,.877f,.718f});
		Lamp->SetCastShadows(false);
		Lamp->SetSpecularScale(.38f);
		Lamp->SetVolumetricScatteringIntensity(0.f);
		Lamp->SetAttenuationRadius(766.f);
		Lamp->SetOuterConeAngle(69.f);
		Lamp->SetInnerConeAngle(30.f);
		Lamp->SetMaxDrawDistance(8600.f);
		Lamp->SetMaxDistanceFadeRange(2800.f);
		Lamp->RegisterComponent();
	}

	// The fascia faces north. A 1:5 standing seam roof slopes from the long
	// ridge down to both gutters. Look up inside either open door to see
	// the purlins, steel trusses, suspended strip lights and raised sections.
	void Shell(const FKit& K)
	{
		constexpr double W=(Works::ShopE-Works::ShopW)*.5, L=Works::ShopS-Works::ShopN;
		Wall(K.Move({0,L,0},180.),2.*W);
		for (double I : {-1.,1.})
		{
			const FKit Side=K.Move({W*I,L*.5,0},I*90.);
			Wall(Side,L);
			for (double D : {-5.84,-2.08,2.08,5.84})
			{
				if (I>0. && FMath::Abs(D)<5.) continue;
				Window(Side.Move({D,-.081,3.87}));
				Window(Side.Move({D,.306,3.87},180.));
			}
			const FVector A(W*I,0.,6.29), B(W*I,L,6.29), C(W*I,L*.5,7.91);
			K.S.Tri(K.At(A),K.At(B),K.At(C),Enamel.Ink);
			for (double D : {-1.,1.})
			{
				const double Edge=(8.+D*8.14);
				K.Box({I*W,Edge,3.124},{.184,.245,6.3},Green);
				K.Rod({I*(W+.166),Edge,-.07},{I*(W+.166),Edge,5.86},.068,Tin);
				K.Rod({I*(W+.166),Edge,5.86},{I*(W+.166),Edge+D*.748,6.115},.068,Tin);
				for (double H : {1.05,4.31}) K.Rod({I*(W+.166),Edge,H},{I*(W+.166),Edge,H+.089},.077,Steel);
			}
			const FVector Ridge(0.,L*.5,7.927), End(0.,L*.5+I*(L*.5+.93),6.141);
			K.Beam(Ridge,End,2.*W+.94,.182,Patina);
			K.Box(End+Z*.022,{2.*W+1.,.177,.23},Green);
			K.Box(End+Z*.1,{2.*W+1.04,.203,.05},Tin);
			for (int32 J=-24;J<=24;++J)
			{
				const FVector Step(J*.535,0.,.115);
				K.Beam(Ridge+Step,End+Step,.047,.069,Tin);
			}
			for (int32 J=0;J<5;++J)
			{
				K.Box(FMath::Lerp(Ridge,End,J*.213+.02)-Z*.146,{2.*W,.105,.151},Steel);
			}
			for (double D : {6.19,11.68})
			{
				const FVector Light(I*5.73,D,5.49);
				K.Box(Light,{3.198,.302,.121},Silver);
				K.Box(Light-Z*.076,{3.084,.227,.038},White);
				if (I<0.) WorkLight(K,Light,D<8. ? 4.4f : 3.5f);
				for (double EndSign : {-1.,1.})
				{
					const FVector Cable=Light+X*(EndSign*1.29);
					K.Rod(Cable,Cable+Z*1.97,.013,Steel);
				}
			}
		}
		K.Box({0.,L*.5,8.061},{2.*W+1.,.404,.119},Tin);
		for (double D : {3.48,8.,12.52})
		{
			const double Height=7.918-.20*FMath::Abs(D-8.);
			if (D==8.) Truss(K,D,W-.297);
			else
			{
				K.Box({0,D,Height-.312},{2.*W-.38,.184,.213},Steel);
				for (double I : {-1.,1.})
				{
					K.Box({I*(W-.285),D,(Height-.3)*.5},{.137,.183,Height-.3},Steel);
					K.Beam({I*(W-.285),D,Height-1.71},{I*(W-1.956),D,Height-.34},.117,.14,Steel);
				}
			}
		}
		// Continuous lintel and three load-bearing piers. No full building proxy.
		K.Box({0,.116,5.464},{2.*W,.352,1.677},Slab);
		K.Block({0,.116,5.464},{2.*W,.352,1.677});
		Wall(K.Move({-11.624,0,0}),1.752);
		Wall(K.Move({-1.448,0,0}),2.544);
		Wall(K.Move({11.656,0,0}),1.688);

		// The retained eastern gable advertisement is seen first on the
		// driveway. An old porcelain sign with lighter, sun-bleached colours.
		const FKit Ad=K.Move({W+.072,8.,3.76},90.);
		Ad.Box({0,0,0},{7.92,.089,2.518},Steel);
		Ad.Box({0,-.042,0},{7.798,.049,2.418},Slab);
		Ad.Title({0,-.081,.567},-X,TEXT("FLINT RIVER MARINE"),.667,7.28,Smoke);
		Ad.Box({0,-.08,.026},{7.666,.023,.112},Oxide);
		Ad.Title({0,-.081,-.584},-X,TEXT("OUTBOARD REPAIR"),.597,6.736,Green);
		for (int32 I=0;I<10;++I)
		{
			const double D=-3.74+I*.83;
			Ad.Rod({D,-.071,1.109},{D,-.099,1.109},.031,Steel);
			Ad.Box({D,-.083,1.029},{.025,.013,.143},Oxide);
		}
		for (int32 I=-2;I<=2;++I) Ad.Box({0,-.013,3.479+.18*I},{1.774,.12,.107},Green);
	}

	void Door(const FKit& K,double Width,int32 Number)
	{
		// Vertical guides, drum and track returns. Keep the bottom 4.54 m open.
		const double H=Width*.5;
		for (double D : {-1.,1.})
		{
			K.Box({D*H,.133,2.308},{.137,.44,4.616},Steel);
			K.Block({D*H,.133,2.308},{.137,.44,4.616});
			K.Box({D*H,.322,2.308},{.086,.128,4.616},Tin);
			K.Box({D*H,2.936,4.634},{.15,4.931,.152},Tin);
			K.Beam({D*H,.318,4.315},{D*H,.633,4.652},.124,.107,Tin);
			for (double V : {1.31,4.52})
				K.Rod({D*H,V,4.689},{D*H,V,6.361+V*.143},.023,Steel);
			for (int32 I=0;I<3;++I) K.Box({D*H,-.098,.27+.32*I},{.14,.036,.12},Honey);
		}
		K.Rod({-H,.478,4.923},{H,.478,4.923},.169,Steel);
		for (int32 I=0;I<9;++I)
		{
			const double V=.786+.51*I;
			K.Box({0.,V,4.715},{Width-.132,.496,.081},I==6 ? Smoke : Enamel);
			if (I==6) for (int32 N=-3;N<=3;++N) K.Box({N*Width/8.,V,4.67},{.096,.51,.06},Tin);
			K.Box({0.,V+.242,4.66},{Width-.121,.067,.064},Steel);
		}
		K.Box({0.,.109,4.621},{Width,.44,.153},Green);
		const FVector Mark(Number==1 ? -H-.781 : H+.781,-.114,3.394);
		K.Box(Mark,{1.04,.12,1.393},Green);
		K.Box(Mark-Z*.576,{1.048,.131,.094},Orange);
		K.Title(Mark-Y*.069+Z*.044,-X,Number==1 ? TEXT("01") : TEXT("02"),.72,.817,White);
	}

	void Fascia(const FKit& K)
	{
		// Four porcelain sections, rolled top and bottom trim and a thin oxide
		// stripe. Keep the letter faces matte under both lighting presets.
		K.Box({0.,-.16,5.457},{25.16,.186,1.542},Green);
		for (double D : {-9.306,-3.102,3.102,9.306})
			K.Box({D,-.251,5.474},{6.195,.083,1.319},Enamel);
		K.Box({0.,-.303,4.89},{24.81,.035,.122},Orange);
		K.Title({0.,-.316,5.563},-X,TEXT("FLINT RIVER MOTOR WORKS"),.882,18.921,Green);
		for (double D : {-1.,1.})
		{
			// A spoked hub with two speed lines carries the same colours as the
			// gate. The machinery is fixed to the fascia, not view-aligned.
			const FVector Hub(D*9.802,-.314,5.542);
			K.Rod(Hub,Hub-Y*.021,.449,Green);
			K.Rod(Hub-Y*.019,Hub-Y*.032,.369,Enamel);
			K.Rod(Hub-Y*.031,Hub-Y*.049,.151,Orange);
			for (int32 J=0;J<6;++J)
			{
				const FVector U=X.RotateAngleAxis(60.*J,Y);
				K.Beam(Hub+U*.105-Y*.041,Hub+U*.395-Y*.041,.018,.052,Green);
			}
			K.Box(Hub+X*(D*1.387)+Z*.086,{1.628,.034,.122},Green);
			K.Box(Hub+X*(D*1.209)-Z*.098,{1.27,.034,.093},Orange);
		}
		for (int32 I=-2;I<=2;++I)
		{
			const FVector P(I*5.26,-.876,6.216);
			K.Rod(P,P+FVector(0.,-.416,.339),.03,Steel);
			K.Rod(P+FVector(0.,-.416,.339),P+FVector(0.,-.718,.259),.03,Steel);
			const FVector Shade=P+FVector(0.,-.718,.259);
			K.Rod(Shade,Shade-Z*.188,.11,Green);
			K.Rod(Shade-Z*.176,Shade-Z*.269,.235,Green);
			K.Rod(Shade-Z*.255,Shade-Z*.283,.198,White);
		}
		// Retained personnel door and brass service plaque in the central pier.
		const FKit Office=K.Move({-1.45,-.098,0.});
		Office.Box({0.,0.,1.226},{1.51,.164,2.458},Green);
		Office.Box({0.,-.089,1.213},{1.316,.059,2.354},Patina);
		Office.Box({0.,-.13,1.694},{1.091,.036,.958},Smoke);
		Office.Box({-.422,-.18,1.034},{.24,.094,.059},Silver);
		Office.Box({0.,0.,2.949},{2.279,.135,.759},Green);
		Office.Small({0.,-.088,3.108},-90.,.244,TEXT("Motorcycle Service"),White);
		Office.Small({0.,-.088,2.82},-90.,.228,TEXT("& Development"),White);
		Office.Title({0.,-.167,1.683},-X,TEXT("OFFICE"),.181,.87,Enamel);
	}

	// A cafe twin mid-restoration. Hand-built scenery, no second pawn, sound
	// source or animation. All parts on the lift share one tight crash proxy.
	void ProjectBike(const FKit& K)
	{
		for (double D : {-1.,1.})
		{
			const FVector Hub(D*.718,0.,.323);
			Tire(K,Hub,Y,.319,.137);
			for (int32 I=0;I<16;++I)
			{
				const FVector L=X.RotateAngleAxis(I*22.5,Y), R=X.RotateAngleAxis((I+1)*22.5,Y);
				K.Rod(Hub+L*.21,Hub+R*.21,.015,Silver);
				K.Rod(Hub+Y*(I%2 ? .031 : -.031),Hub+L*.21,.004,Tin);
			}
			K.Rod(Hub-Y*.062,Hub+Y*.062,.065,Steel);
			K.Rod(Hub-Y*.057,Hub-Y*.042,.121,Tin);
			const double Side=.093*D;
			K.Rod({.718,Side,.323},{.483,Side,.986},.024,Silver);
			K.Rod({.718,Side,.323},{.611,Side,.642},.033,Steel);
			K.Rod({-.718,Side,.323},{-.07,Side,.342},.021,Steel);
			K.Rod({-.73,Side,.341},{-.624,Side,.724},.037,Silver);
			K.Rod({-.712,Side,.416},{-.646,Side,.663},.043,Orange);
			K.Rod({-.889,Side,.72},{-.19,Side,.72},.019,Black);
			K.Rod({-.634,Side,.719},{-.096,Side,.304},.017,Black);
			K.Rod({-.096,Side,.304},{.206,Side,.245},.019,Black);
			K.Rod({.206,Side,.245},{.504,Side,.862},.02,Black);
			K.Rod({.507,Side,.862},{-.347,Side,.717},.028,Black);
			for (int32 I=0;I<7;++I)
				K.Box({.083,Side,.466+I*.036},{.197,.151,.023},Steel);
			K.Rod({.14,Side,.576},{.324,Side,.526},.025,Tin);
			K.Rod({.324,Side,.526},{.252,Side,.197},.025,Tin);
			K.Rod({.252,Side,.197},{-.415,Side*1.74,.218},.028,Tin);
			K.Rod({-.415,Side*1.74,.218},{-.965,Side*1.75,.332},.051,Silver);
			K.Rod({.499,Side,.977},{.454,Side*3.98,.999},.013,Silver);
			K.Rod({.469,Side*2.5,.989},{.454,Side*3.98,.999},.02,Black);
		}
		K.Rod({.017,-.191,.372},{.017,.191,.372},.144,Steel);
		K.Rod({-.014,-.202,.355},{-.014,.202,.355},.09,Tin);
		K.Rod({.519,0.,.826},{.694,0.,.826},.133,Black);
		K.Rod({.689,0.,.826},{.715,0.,.826},.123,Silver);
		K.Rod({.71,0.,.826},{.721,0.,.826},.107,Enamel);
		K.Rod({.513,0.,.949},{.513,0.,1.051},.058,Steel);
		K.Box({-.502,0.,.763},{.732,.272,.093},Black);
		K.Box({-.867,0.,.757},{.052,.168,.062},Red);
		// Form the fuel tank from a set of stamped elliptical sections.
		auto Tank=[](int32 I,int32 J)
		{
			const double U=UE_DOUBLE_PI*I/10., V=UE_DOUBLE_PI*J/8.;
			return FVector(.134+.314*FMath::Cos(U),.182*FMath::Sin(U)*FMath::Cos(V),
				.834+.168*FMath::Sin(U)*FMath::Sin(V)+.034*FMath::Cos(U));
		};
		for (int32 I=0;I<10;++I)
		for (int32 J=0;J<16;++J)
		{
			const FPaint Tint=J==0 || J==7 ? Orange : J<8 ? Enamel : Green;
			K.Quad(Tank(I,J),Tank(I,J+1),Tank(I+1,J+1),Tank(I+1,J),Tint);
		}
		K.Rod({.186,0.,.974},{.186,0.,1.013},.042,Silver);
	}

	void Lift(const FKit& K)
	{
		K.Block({0.,0.,.827},{2.636,.897,1.65});
		K.Box({0,0,.046},{1.95,.693,.092},Steel);
		for (double D : {-1.,1.})
		{
			const double Side=.281*D;
			K.Beam({-.839,Side,.097},{.829,Side,.629},.076,.108,Red);
			K.Beam({.829,Side*.661,.097},{-.839,Side*.661,.629},.076,.108,Red);
			K.Rod({0,0,.365},{0,Side*1.3,.365},.049,Silver);
			K.Box({0.,D*.428,.648},{2.605,.05,.105},Red);
		}
		K.Box({0,0,.663},{2.624,.82,.076},Steel);
		K.Box({1.032,0,.834},{.084,.396,.309},Red);
		K.Beam({-1.312,0,.661},{-2.155,0,.053},.703,.052,Tin);
		K.Block({-1.734,0,.258},{.841,.68,.5});
		ProjectBike(K.Move({0.,0.,.706}));
	}

	void RollingChest(const FKit& K)
	{
		K.Block({0,0,.589},{1.413,.702,1.169});
		K.Box({0,0,.622},{1.315,.668,.976},Red);
		K.Box({0,0,1.138},{1.371,.696,.057},Pine);
		for (double D : {-1.,1.})
		{
			for (double V : {-.243,.243})
				K.Rod({D*.542,V-.039,.091},{D*.542,V+.039,.091},.088,Black);
			K.Box({D*.656,-.339,.63},{.069,.046,.906},Steel);
		}
		for (int32 I=0;I<6;++I)
		{
			K.Box({0.,-.349,.291+I*.143},{1.161,.042,.118},Red);
			K.Box({0.,-.379,.327+I*.143},{1.111,.032,.029},Silver);
			K.Box({.45,-.383,.282+I*.143},{.119,.023,.042},Enamel);
		}
		K.Box({-.27,0.,1.2},{.547,.343,.076},Steel);
		for (int32 I=0;I<8;++I)
			K.Rod({-.485+.062*I,0.,1.238},{-.485+.062*I,0.,1.283},.013+I*.002,Silver);
	}

	void Bench(const FKit& K)
	{
		K.Block({0.,0.,.528},{4.882,.892,1.056});
		K.Box({0.,0.,.94},{4.93,.935,.127},Pine);
		K.Box({0.,0.,.25},{4.852,.846,.057},Tin);
		for (double U : {-2.32,0.,2.32})
		{
			for (double D : {-1.,1.}) K.Box({U,D*.348,.47},{.067,.072,.94},Steel);
			K.Box({U,.42,1.677},{.07,.054,1.58},Steel);
		}
		K.Box({0.,.411,1.738},{4.761,.053,1.268},Green);
		K.Box({0.,.27,2.435},{4.923,.421,.083},Pine);
		// Wrench set in descending order beside the screwdrivers.
		for (int32 I=0;I<10;++I)
		{
			const double U=-2.144+I*.138, H=2.091-.051*I;
			const double V=H-.384+.021*I;
			K.Box({U,.355,(H+V)*.5},{.029,.028,H-V},Silver);
			K.Rod({U,.368,H},{U,.321,H},.044,Silver);
			K.Rod({U,.319,H},{U,.313,H},.022,Green);
			for (double D : {-1.,1.}) K.Rod({U,.353,V},{U+D*.033,.353,V-.042},.012,Silver);
			K.Rod({U+1.511,.34,2.147},{U+1.511,.34,2.005},.028,I%3==0 ? Honey : Red);
			K.Rod({U+1.511,.34,2.005},{U+1.511,.34,1.876},.009,Silver);
		}
		for (int32 I=0;I<8;++I)
		{
			const FPaint Can=I%3==0 ? Honey : I%2 ? Red : Pool;
			const FVector P(.931+.177*I,.208,1.007);
			K.Rod(P,P+Z*.228,.062,Can);
			K.Rod(P+Z*.224,P+Z*.276,.064,Silver);
			K.Rod(P+Z*.082,P+Z*.142,.065,Enamel);
			K.Box({-2.045+I*.562,.041,.509},{.491,.629,.451},I%3 ? Smoke : Tin);
		}
		K.Box({-1.318,-.318,1.084},{.348,.284,.171},Red);
		K.Rod({-1.369,-.571,1.157},{-1.369,-.203,1.157},.033,Steel);
		K.Rod({-1.369,-.555,1.008},{-1.369,-.555,1.314},.011,Silver);
	}

	void Interior(const FKit& K)
	{
		Lift(K.Move({-6.44,5.51,0.},-28.));
		RollingChest(K.Move({-4.314,4.25,0.},126.));
		Bench(K.Move({-6.196,15.21,0.}));
		Bench(K.Move({-11.712,7.809,0.},90.));
		for (int32 I=0;I<4;++I)
		{
			const double D=-10.95+I*.762;
			const int32 Count=I%2 ? 4 : 6;
			for (int32 J=0;J<Count;++J)
				Tire(K,{D,11.793,.102+J*.198},Z,.332,.194);
			K.Block({D,11.793,Count*.099},{.626,.626,Count*.198});
		}
		for (int32 I=0;I<4;++I)
		{
			const double D=-2.917+.746*I;
			K.Box({D,15.296,1.137},{.726,.821,2.274},I%2 ? Green : Patina);
			K.Box({D+.22,14.868,1.095},{.035,.076,.274},Silver);
			for (int32 J=0;J<5;++J) K.Box({D,14.878,2.027-.059*J},{.427,.034,.024},Black);
		}
		K.Block({-1.79,15.296,1.137},{2.97,.821,2.274});
		K.Box({-6.196,15.736,3.53},{6.184,.079,1.374},Green);
		K.Title({-6.196,15.686,3.617},-X,TEXT("MOTOR WORKS"),.621,5.83,White);
		K.Box({-6.196,15.683,3.013},{6.147,.037,.112},Orange);
		const FVector Clock(-1.43,15.739,3.535);
		K.Rod(Clock,Clock-Y*.11,.614,Green);
		K.Rod(Clock-Y*.11,Clock-Y*.133,.563,Enamel);
		const FVector Pivot=Clock-Y*.147;
		for (int32 I=0;I<12;++I)
		{
			const auto D=Z.RotateAngleAxis(I*30.,Y);
			K.Beam(Pivot+D*.429,Pivot+D*.521,.02,.039,Black);
		}
		K.Beam(Pivot,Pivot+FVector(.282,0.,.179),.036,.05,Black);
		K.Beam(Pivot,Pivot+FVector(-.356,0.,.262),.033,.035,Red);

		// Clear turning bay. Flush expansion lines and fixed wall colour give
		// the rider reference scale without adding targets to the cockpit.
		for (int32 I=0;I<3;++I)
			Window(K.Move({2.59+3.641*I,15.694,3.863}));
		K.Box({6.06,15.713,2.161},{5.611,.09,.84},Green);
		K.Title({6.06,15.65,2.161},-X,TEXT("CLEAR BAY   02"),.383,5.271,White);
		for (int32 I=1;I<4;++I)
			K.Box({0.,4.*I,.002},{24.533,.013,.004},Smoke);
		for (double D : {-8.,-4.,0.,4.,8.})
			K.Box({D,8.,.002},{.014,15.467,.004},Smoke);
		for (double D : {-11.714,-1.418,11.752})
		{
			K.Box({D,.527,1.047},{.316,.287,.926},Red);
			K.Rod({D,.67,.547},{D,.67,1.239},.116,Red);
			K.Rod({D,.67,1.239},{D,.67,1.342},.047,Black);
			K.Box({D,.786,.941},{.182,.03,.26},Enamel);
		}
	}

	void Shelter(const FKit& K)
	{
		// A reused launch shelter. Seats run north/south and look west over
		// the lower bank. Extend posts into the ground on the uphill side.
		K.Block({0.,0.,.43},{1.921,2.429,.854});
		for (double I : {-1.,1.})
		{
			for (double D : {-1.,1.})
			{
				const FVector Base(1.89*I,1.935*D,0.);
				K.Box(Base+Z*.927,{.147,.147,3.404},Pine);
				K.Block(Base+Z*.927,{.147,.147,3.404});
				K.Beam(Base+Z*1.841,Base-X*(.716*I)+Z*2.586,.103,.124,Pine);
				K.Beam({-.79*I,.858*D,-.378},{.192*I,.858*D,.766},.129,.101,Pine);
			}
			K.Box({0.,1.935*I,2.546},{4.07,.139,.182},Pine);
			K.Box({0.,.858*I,.396},{1.914,.201,.101},Green);
			K.Beam({0.,0.,3.432},{2.302*I,0.,2.512},4.61,.126,Patina);
			for (int32 J=-5;J<=5;++J)
				K.Beam({0.,J*.419,3.512},{2.302*I,J*.419,2.592},.033,.044,Tin);
			for (double D : {-1.,1.}) K.Box({.754*I+D*.091,0.,.473},{.172,2.427,.058},Pine);
		}
		for (int32 I=-2;I<=2;++I) K.Box({I*.157,0.,.789},{.15,2.531,.074},Pine);
		K.Rod({-.114,.796,.82},{-.114,.796,1.124},.066,Red);
		K.Rod({-.114,.796,1.11},{-.114,.796,1.153},.068,Silver);
	}

	void Pole(const FKit& K)
	{
		K.Rod({0.,0.,-.571},{0.,0.,.568},.214,Slab);
		K.Rod({0.,0.,.538},{0.,0.,7.833},.09,Steel);
		K.Block({0.,0.,.23},{.403,.403,1.071});
		K.Block({0.,0.,4.127},{.176,.176,7.351});
		K.Rod({0.,0.,7.687},{.761,0.,7.687},.061,Steel);
		K.Rod({0.,0.,7.132},{.534,0.,7.687},.031,Steel);
		K.Box({.891,0.,7.687},{.688,.389,.141},Green);
		K.Box({.891,0.,7.604},{.57,.331,.057},White);
		K.Box({0.,.082,1.637},{.213,.192,.386},Tin);
	}

	// Clamp lights and die-cast shades on the existing building and gate.
	// Keep the two original short-range bench lights on their daytime settings.
	void ServiceLights(const FKit& K)
	{
		using namespace CountyFixtures;
		const FLinearColor Warm(1.f,.58f,.29f), Neutral(1.f,.867f,.735f);
		const FCircuit Strip(K.S,{2.6f,2.22f,1.76f},.055f,{.21f,.21f,.19f});
		const FCircuit Shade(K.S,{3.1f,1.59f,.69f},.1f,{.16f,.15f,.12f});
		for (double D : {6.19,11.68})
		{
			for (double Side : {-1.,1.})
				Strip.Panel(K.At({Side*5.73,D,5.39}),{3.02,.205,.022},K.Yaw);
			const FVector Place=K.At({5.73,D,5.31});
			CountyFixtures::Pool(K.S,Place,Place-Z,Neutral,3.65f,9.5f,38.f,69.f,.055f,118.f);
		}
		for (int32 I=-2;I<=2;++I)
		{
			const double U=I*5.26;
			Shade.Panel(K.At({U,-1.594,6.192}),{.251,.251,.04},K.Yaw);
			CountyFixtures::Pool(K.S,K.At({U,-1.594,6.152}),K.At({U,-.28,5.28}),Warm,1.52f,5.45f,49.f,78.f,.1f,170.f);
		}
		// Bay thresholds and the open apron, with no projected light through the rear wall.
		for (double U : {-6.737,5.328})
		{
			Strip.Panel(K.At({U,-.57,5.933}),{1.59,.212,.065},K.Yaw);
			CountyFixtures::Pool(K.S,K.At({U,-.57,5.86}),K.At({U,-5.,0.}),Neutral,1.9f,16.f,33.f,61.f,.055f,175.f);
			// Angled inward below the overhead door, above the clear opening.
			// Front light on the project bike and the front of the rolling chest.
			Strip.Panel(K.At({U,1.27,4.61}),{2.06,.128,.057},K.Yaw);
			CountyFixtures::Pool(K.S,K.At({U,1.27,4.567}),K.At({U,6.,1.37}),Neutral,U<0. ? 2.12f : .93f,
				12.5f,32.f,65.f,.055f,130.f);
		}
		// Rake the bench and enamel wall sign from the second strip.
		CountyFixtures::Pool(K.S,K.At({-5.73,11.68,5.28}),K.At({-6.19,15.65,2.93}),Warm,1.78f,8.f,31.f,66.f,.09f,136.f);
	}

	// Slender portable work lamps in grass only. The open mast, brackets and
	// emitter strips are trim below the aerial survey's minimum cross section.
	// No new ground pads, collision proxies or tree clearances.
	void FieldLamp(const FKit& K,const CountyFixtures::FCircuit& LEDs,bool bFlood)
	{
		constexpr double H=13.2;
		for (double Side : {-1.,1.})
		{
			K.Rod({0.,Side*.114,-.38},{0.,Side*.044,H},.036,Steel);
			K.Rod({-.34,Side*.52,-.14},{0.,Side*.112,1.47},.032,Tin);
			K.Rod({.34,Side*.52,-.14},{0.,Side*.112,1.47},.032,Tin);
			K.Rod({0.,Side*.044,H-.34},{0.,Side*.51,H},.026,Steel);
		}
		for (int32 I=0;I<6;++I)
		{
			const double Span=.114-I*.0133;
			K.Rod({0.,-Span,I*2.5+.31},{0.,Span,I*2.5+.31},.03,Tin);
		}
		for (double U : {-.12,0.,.12})
		{
			K.Rod({U,-.62,H},{U,.62,H},.0365,Steel);
			LEDs.Panel(K.At({U,0.,H-.058}),{.102,1.15,.044},K.Yaw);
		}
		const FVector Lens=K.At({0.,0.,H-.1});
		if (bFlood)
			CountyFixtures::Pool(K.S,Lens,K.At({10.,0.,0.}),{1.f,.82f,.66f},3.4f,60.f,33.f,65.f,.115f,253.f);
		else
			CountyFixtures::Pool(K.S,Lens,Lens-Z,{1.f,.772f,.55f},2.85f,41.f,55.f,78.f,.185f,330.f);
	}

	void ServiceDrive(const FKit& K)
	{
		// The last short stretch before the shop still has worn trailer
		// markings and irregular tar patches below the new seal.
		FRandomStream Age(7164);
		for (double D : {-1.,1.})
		{
			for (int32 I=0;I<28;++I)
			{
				if (Age.FRand()<.29f) continue;
				const double U=.56+I*.486;
				const double End=U+Age.FRandRange(.26f,.49f);
				const FVector A(U,D*2.65,.005), B(End,D*2.65,.005);
				const FVector C=Y*(D*.037);
				K.Quad(A-C,B-C,B+C+X*.065,A+C-X*.042,Slab);
			}
			FVector Last(7.56,D*2.13,.006);
			for (int32 I=0;I<18;++I)
			{
				const FVector Next=Last+FVector(Age.FRandRange(-.121f,.105f),-.119*D,0.);
				K.Quad(Last-X*.019,Last+X*.019,Next+X*.019,Next-X*.019,Black);
				Last=Next;
			}
		}
	}
}

// Small hooded task lights on selected wayfinding panels. Leave the
// distance markers to the field lamps. No light reaches the public lane.
void Works::SignLight(FFlintScene& S,FVector Center,FVector Right,bool bWide)
{
	if (!CountyFixtures::Enabled()) return;
	const FVector Up=FVector::UpVector;
	const FVector Out=Up.Cross(Right);
	const FVector Mount=Center+Up*(bWide ? .67 : .52);
	const FVector Arm=Mount+Out*(bWide ? 1.14 : .53);
	S.Rod(Center,Mount,.023,WorksYard::Steel.Ink);
	S.Rod(Mount,Arm,.023,WorksYard::Steel.Ink);
	S.Rod(Arm-Right*.18,Arm+Right*.18,.036,WorksYard::Green.Ink);
	CountyFixtures::Pool(S,Arm-Up*.055,Center,{1.f,.781f,.48f},1.54f,bWide ? 3.65f : 2.1f,50.f,77.f,.094f,120.f);
}

void Works::BuildArt(FFlintScene& S,const FFlintPoint& Frontage)
{
	using namespace WorksYard;
	TGuardValue<bool> Shadows(S.bCastLandscapeShadows,true);
	TGuardValue<ECountyLayer> Base(S.Layer,ECountyLayer::Base);
	const double Heading=(-Frontage.T).Rotation().Yaw;
	auto OnLand=[&](double U,double V,double Angle=0.)
	{
		FVector Foot=P(U,V);
		Foot.Z=FCounty::Get().Ground(Foot);
		return FKit{S,Foot,Heading+Angle};
	};
	Entrance({S,Frontage.P,Heading});
	Gate(OnLand(DriveX,GateY));
	Skiff(OnLand(DriveX-6.73,GateY+10.2,9.));
	ServiceDrive({S,P(ShopE,DriveY),Heading});
	const FKit Shop{S,P((ShopW+ShopE)*.5,ShopN),Heading};
	Shell(Shop);
	Door(Shop.Move({-6.737,0,0}),8.022,1);
	Door(Shop.Move({5.328,0,0}),11.008,2);
	Fascia(Shop);
	Interior(Shop);
	Shelter(OnLand(194.,648.));
	Pole(OnLand(DriveX-BendRadius+2.,DriveY-7.3,90.));
	Pole(OnLand(ShopW-2.,DriveY-3.));
	Pole(OnLand(DriveX+6.14,GateY+12.1,180.));
	if (CountyFixtures::Enabled())
	{
		ServiceLights(Shop);
		const CountyFixtures::FCircuit Lenses(S,{3.65f,2.85f,2.13f},.115f,{.21f,.20f,.18f});
		const CountyFixtures::FCircuit GateCaps(S,{2.43f,1.03f,.38f},.065f,{.14f,.135f,.12f});
		auto Shoebox=[&](const FKit& Post)
		{
			Lenses.Panel(Post.At({.891,0.,7.572}),{.538,.301,.025},Post.Yaw);
			CountyFixtures::Pool(S,Post.At({.891,0.,7.53}),Post.At({7.6,0.,0.}),{1.f,.717f,.48f},3.1f,26.f,43.f,73.f,.115f,180.f);
		};
		Shoebox(OnLand(DriveX-BendRadius+2.,DriveY-7.3,90.));
		Shoebox(OnLand(ShopW-2.,DriveY-3.));
		Shoebox(OnLand(DriveX+6.14,GateY+12.1,180.));
		for (double Side : {-1.,1.})
		{
			const auto Post=OnLand(DriveX,GateY).Move({5.*Side,0.,2.34});
			GateCaps.Panel(Post.At({0.,0.,.076}),{.133,.133,.166},Heading);
			Post.Rod({0.,0.,.147},{0.,0.,.179},.087,Green);
			CountyFixtures::Pool(S,Post.At({0.,.54,.023}),Post.At({.68*Side,0.,-1.21}),{1.f,.55f,.235f},1.52f,4.f,38.f,66.f,.065f,118.f);
		}
		// Keep the approaches legible all the way to the outside of the curve.
		FieldLamp(OnLand(DriveX+5.8,BendY-10.),Lenses,false);
		for (double U : {171.,210.,246.})
			FieldLamp(OnLand(U,PadN-4.,90.),Lenses,true);
		for (double U : {171.,246.})
			FieldLamp(OnLand(U,PadS+4.,-90.),Lenses,true);
		FieldLamp(OnLand(ShopW-2.,DriveY+2.,-90.),Lenses,true);
		FieldLamp(OnLand(PadE+4.,RingY,180.),Lenses,true);
		FieldLamp(OnLand(PadW-4.,RingY),Lenses,true);
		// Inside the oval, just south of the braking boards so the numbers
		// face the light. The western edge stays well short of the river.
		const double Infield=(StraightX+ReturnX)*.5;
		for (double V=ZeroY+10.;V>NorthY;V-=50.)
			FieldLamp(OnLand(Infield,V),Lenses,false);
		FieldLamp(OnLand(Infield,NorthY),Lenses,false);
		FieldLamp(OnLand(142.,611.),Lenses,false);
		FieldLamp(OnLand(171.,GravelS+4.),Lenses,false);
		for (double V : {CrestY,CrestY+37.,CrestY+73.,ToeY-7.})
			FieldLamp(OnLand((UphillX+DownhillX)*.5,V),Lenses,false);
	}

	// Keep the entry framed by trees while leaving a clean line of sight
	// through the opening. Reuse species already growing at the landing.
	const FVector Plantings[]={
		{264.,669.,13.6},{251.,661.,15.4},{268.,650.,11.4},
		{271.,643.,3.4},{267.,648.,2.36},{269.,649.,1.67},
		{292.,666.,16.3},{293.,643.,18.3},{294.,652.,12.8},
		{250.,649.,13.1},{244.,645.,10.4},{244.,624.,2.21},
		{189.,642.,10.7},{203.,651.,14.6},{180.,656.,16.8}
	};
	FRandomStream Seed(29947);
	for (auto Tree : Plantings)
	{
		const auto Plant=OnLand(Tree.X,Tree.Y);
		County::QueueHedgerow(S,Plant.Origin,Tree.Z,Seed.FRandRange(0.f,360.f));
	}
}
