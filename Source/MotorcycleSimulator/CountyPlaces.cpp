#include "County.h"
#include "CountyClock.h"
#include "CountyFixtures.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/Actor.h"
#include "CountyDestinations.h"
#include "WorksArt.h"
#include "WorksMarkings.h"

namespace FlintHomes
{
	void CountyParcel(FFlintScene& S, FFlintPoint P, double Side, int32 Style);
	void WaterTank(FFlintScene& S, FVector Base, const TCHAR* Name, double Bearing);
}
namespace ValleyFarms
{
	void TradingPost(FFlintScene& S, FVector Origin, bool bCounty);
	void Pylon(FFlintScene& S, FVector Base);
}

namespace CountyPlaces
{
	const FLinearColor Chalk=FLinearColor::FromSRGBColor({242,231,195});
	const FLinearColor Red=FLinearColor::FromSRGBColor({180,49,31});
	const FLinearColor Fir=FLinearColor::FromSRGBColor({27,88,73});
	const FLinearColor Blue=FLinearColor::FromSRGBColor({36,98,136});
	const FLinearColor Glass=FLinearColor::FromSRGBColor({42,66,76});
	const FLinearColor Iron=FLinearColor::FromSRGBColor({53,54,60});
	const FLinearColor Gold=FLinearColor::FromSRGBColor({241,173,41});
	const FLinearColor Timber=FLinearColor::FromSRGBColor({122,80,55});
	const FLinearColor Cedar=FLinearColor::FromSRGBColor({175,111,61});
	const FLinearColor Brick=FLinearColor::FromSRGBColor({137,67,47});
	const FLinearColor Zinc=FLinearColor::FromSRGBColor({157,170,172});
	const FLinearColor Stone=FLinearColor::FromSRGBColor({152,143,128});
	const FVector Up=FVector::UpVector;

	// Frontage coordinates run along the road and out to its right, in metres.
	struct FFrontage
	{
		FFlintScene& S;
		FFlintPoint Frame;

		static ECountyLayer Finish(FLinearColor Color)
		{
			if (Color==Timber || Color==Cedar) return ECountyLayer::Wood;
			if (Color==Stone) return ECountyLayer::Concrete;
			if (Color==Brick) return ECountyLayer::Brick;
			if (Color==Zinc || Color==Iron) return ECountyLayer::Metal;
			return ECountyLayer::Base;
		}

		FVector At(FVector P) const { return Frame.P+Frame.T*P.X+Frame.R*P.Y+Up*P.Z; }
		void Box(FVector P, FVector Size, FLinearColor Color, bool bBlock=false) const
		{
			TGuardValue<ECountyLayer> Surface(S.Layer,Finish(Color));
			S.Box(At(P),Size,Color,Frame.T.Rotation().Yaw,bBlock);
		}
		void Beam(FVector A, FVector B, double Width, double Height, FLinearColor Color) const
		{
			TGuardValue<ECountyLayer> Surface(S.Layer,Finish(Color));
			S.Beam(At(A),At(B),Width,Height,Color);
		}
		void Name(FVector P, double Height, const TCHAR* Title, FLinearColor Color) const
		{
			S.Text(At(P),Frame.T.Rotation().Yaw-90.,Height,Title,Color);
		}
		void Board(const TCHAR* Title, FLinearColor Paint) const
		{
			// Upstream of the driveway. Leave all 56 m of access open.
			const FVector Post(-31.,9.,0.);
			S.Reserve(At(Post),4.);
			for (double Y : {-1.61,1.61}) Box(Post+FVector(0,Y,1.49),{.14,.14,3.31},Timber,true);
			Box(Post+Up*2.52,{.28,4.05,1.29},Chalk);
			Box(Post+Up*2.52,{.32,3.92,1.16},Paint);
			for (double Side : {-1.,1.})
			{
				S.Text(At(Post+FVector(.19*Side,0.,2.52)),Frame.T.Rotation().Yaw+(Side<0. ? 180. : 0.),
					.49,Title,Chalk);
			}
		}
		void Bays(int32 Count, double X) const
		{
			constexpr double Spacing=FCountyDestination::SpacingM;
			for (int32 I=0;I<=Count;++I)
			{
				Box({X+I*Spacing,FCountyDestination::OffsetM,.008},{.087,5.5,.012},Chalk);
				if (I<Count) Box({X+(I+.5)*Spacing,32.4,.008},{Spacing,.087,.012},Chalk);
			}
		}
		void SignRoof(double X, double Y, double Span, double Depth, double H, double Rise, FLinearColor Roof) const
		{
			for (double Side : {-1.,1.})
			{
				Beam({X,Y,H+Rise},{X,Y+Side*Depth,H},2.*Span,.18,Roof);
				S.Tri(At({X+Span*Side,Y-Depth,H}),At({X+Span*Side,Y,H+Rise}),At({X+Span*Side,Y+Depth,H}),Cedar);
			}
		}
	};

	void FireTower(const FFrontage& Lot)
	{
		Lot.Board(TEXT("FIRE TOWER"),Fir);
		const FVector Base(-6.,42.,0.);
		auto Corner=[&](int32 Index,int32 Floor)
		{
			const double Radius=5.7-.32*Floor;
			return Base+FVector(Index%4<2 ? Radius : -Radius,(Index+1)%4<2 ? Radius : -Radius,Floor*4.8);
		};
		// Four tapered steel frames, alternating stair flights, glazed cab and wraparound catwalk.
		for (int32 Face=0;Face<4;++Face)
		{
			Lot.Box(Corner(Face,0),{1.65,1.65,1.98},Stone,true);
			for (int32 I=0;I<9;++I)
			{
				const FVector A=Corner(Face,I), B=Corner(Face+1,I);
				const FVector C=Corner(Face,I+1), D=Corner(Face+1,I+1);
				Lot.Beam(A,C,.32,.32,Fir);
				Lot.Beam(C,D,.23,.25,Fir);
				Lot.Beam(A,D,.11,.11,Iron);
				Lot.Beam(B,C,.11,.11,Iron);
			}
		}
		for (int32 I=0;I<9;++I)
		{
			const double Sign=I%2 ? -1. : 1.;
			const FVector A=Base+FVector(-2.1*Sign,Sign,I*4.8);
			const FVector B=Base+FVector(2.1*Sign,Sign,I*4.8+4.8);
			Lot.Beam(A,B,1.68,.24,Cedar);
			Lot.Beam(A+Up,B+Up,.08,.08,Iron);
			Lot.Box(B+FVector(0.,-Sign,0.),{1.18,3.84,.18},Timber);
		}
		Lot.Box(Base+Up*43.3,{10.8,10.8,.42},Fir);
		Lot.Box(Base+Up*44.,{7.15,7.15,1.15},Cedar);
		Lot.Box(Base+Up*45.5,{7.2,7.2,1.92},Glass);
		for (double Side : {-1.,1.})
		{
			Lot.Box(Base+FVector(Side*5.25,0.,44.56),{.1,10.6,.1},Iron);
			Lot.Box(Base+FVector(0.,Side*5.25,44.56),{10.6,.1,.1},Iron);
			for (int32 I=-4;I<=4;++I)
			{
				Lot.Box(Base+FVector(Side*3.6,I*.89,45.4),{.09,.1,2.1},Chalk);
				Lot.Box(Base+FVector(I*.89,Side*3.6,45.4),{.1,.09,2.1},Chalk);
				Lot.Box(Base+FVector(5.25*Side,I*1.3,44.),{.08,.08,1.14},Iron);
				Lot.Box(Base+FVector(I*1.3,5.25*Side,44.),{.08,.08,1.14},Iron);
			}
		}
		Lot.SignRoof(Base.X,Base.Y,4.64,4.62,46.41,2.4,Red);
		Lot.S.Cylinder(Lot.At(Base+Up*51.),.094,5.5,Zinc);
		Lot.S.Cylinder(Lot.At(Base+Up*53.84),.28,.45,Red);
		Lot.Box({-6.,35.,2.13},{9.2,.38,1.66},Fir);
		Lot.Name({-6.,34.77,2.13},.72,TEXT("FLINT  /  LOOKOUT  07"),Chalk);
		for (double X : {-9.7,-2.3}) Lot.Box({X,35.,.62},{.2,.21,2.25},Timber);
	}

	void Mill(const FFrontage& Lot)
	{
		Lot.Board(TEXT("OLD MILL"),Brick);
		Lot.Box({0.,42.,4.55},{21.,12.,10.7},Brick,true);
		Lot.Box({0.,42.,1.06},{21.42,12.4,3.18},Stone);
		Lot.SignRoof(0.,42.,11.1,6.72,9.81,4.5,Iron);
		for (int32 Floor=0;Floor<2;++Floor)
			for (int32 Bay=-3;Bay<=3;++Bay)
			{
				const double X=Bay*2.96, Z=Floor*4.91+2.74;
				Lot.Box({X,35.77,Z},{1.86,.23,2.72},Chalk);
				Lot.Box({X,35.61,Z},{1.58,.16,2.46},Glass);
				Lot.Box({X,35.49,Z},{.089,.085,2.48},Chalk);
				Lot.Box({X,35.49,Z},{1.55,.085,.08},Chalk);
				if (County::Showcase())
				{
					Lot.Box({X,35.64,Z-1.35},{2.17,.67,.169},Stone);
					Lot.Box({X,35.67,Z+1.374},{2.03,.53,.18},Stone);
					for (double Offset : {-.406,.406})
					{
						Lot.Box({X+Offset,35.501,Z},{.05,.069,2.42},Chalk);
						Lot.Box({X,35.497,Z+Offset*1.56},{1.53,.061,.048},Chalk);
					}
					if (Bay<3)
						Lot.Box({X+1.48,35.886,Z},{.45,.58,4.82},Brick);
				}
			}
		if (County::Showcase())
		{
			for (double Side : {-1.,1.})
			{
				for (double Y : {37.42,40.51,43.6,46.69})
				for (double Z : {2.74,7.65})
				{
					Lot.Box({10.73*Side,Y,Z},{.18,2.02,2.64},Stone);
					Lot.Box({10.842*Side,Y,Z},{.075,1.71,2.37},Glass);
					Lot.Box({10.89*Side,Y,Z},{.07,.079,2.37},Chalk);
					Lot.Box({10.89*Side,Y,Z},{.07,1.74,.072},Chalk);
					Lot.Box({10.748*Side,Y,Z-1.29},{.52,2.17,.16},Stone);
				}
				for (int32 I=-13;I<=13;++I)
					Lot.Beam({I*.82,42.,14.422},{I*.82,42.+6.72*Side,9.922},.061,.091,Zinc);
			}
		}
		Lot.Box({0.,35.55,5.22},{15.2,.49,1.85},Timber);
		Lot.Name({0.,35.26,5.22},1.14,TEXT("FLINT  RIVER  GRIST  MILL"),Chalk);
		// The wheel sits over a stone-lined headrace. The rim faces the yard.
		Lot.Box({14.,40.,.035},{6.4,13.,.07},Glass);
		for (double X : {10.9,17.1}) Lot.Box({X,40.,.18},{.47,13.1,.52},Stone);
		const FVector Center(13.8,35.7,3.04);
		Lot.S.Rod(Lot.At(Center-FVector(0.,1.19,0.)),Lot.At(Center+FVector(0.,2.1,0.)),.24,Iron);
		for (int32 I=0;I<24;++I)
		{
			auto Rim=[&](int32 J, double Y)
			{
				const double T=J*UE_DOUBLE_PI/12.;
				return Center+FVector(2.82*FMath::Cos(T),Y,2.82*FMath::Sin(T));
			};
			Lot.Beam(Rim(I,-.86),Rim(I,.86),.46,.2,Cedar);
			for (double Y : {-.72,.72})
			{
				Lot.Beam(Rim(I,Y),Rim(I+1,Y),.25,.25,Timber);
				if (I%3==0) Lot.Beam(Center+FVector(0.,Y,0.),Rim(I,Y),.16,.19,Timber);
			}
		}
	}

	void Landing(const FFrontage& Lot)
	{
		Lot.Board(TEXT("CANOE RENTAL"),Blue);
		Lot.Box({-7.,40.,1.8},{11.,8.,4.38},Cedar,true);
		Lot.SignRoof(-7.,40.,6.9,6.6,3.78,2.42,Fir);
		Lot.Box({-7.,35.89,2.1},{8.94,.29,1.97},Glass);
		Lot.Box({-7.,35.48,1.18},{9.4,.79,.16},Chalk);
		Lot.Box({-7.,33.98,3.21},{11.7,.39,1.12},Blue);
		Lot.Name({-7.,33.74,3.21},.85,TEXT("PADDLES   &   BAIT"),Chalk);
		if (County::Enhanced() && FApp::CanEverRender())
		{
			// Enamel shade and a small pool of tungsten light under the sign.
			Lot.Box({-7.,33.93,2.61},{.37,.39,.08},Iron);
			Lot.Box({-7.,33.93,2.53},{.23,.24,.11},Chalk);
			auto& Owner=Lot.S.Owner();
			auto* Lamp=NewObject<UPointLightComponent>(&Owner);
			Lamp->SetupAttachment(Owner.GetRootComponent());
			Lamp->SetMobility(EComponentMobility::Movable);
			Lamp->SetRelativeLocation(Lot.At({-7.,33.42,2.44})*100.);
			Lamp->SetCastShadows(false);
			Lamp->SetUseInverseSquaredFalloff(false);
			Lamp->SetLightFalloffExponent(2.5f);
			Lamp->SetLightColor({1.f,.49f,.18f});
			Lamp->SetIntensity(3.4f);
			Lamp->SetAttenuationRadius(690.f);
			Lamp->SetMaxDrawDistance(24000.f);
			Lamp->SetMaxDistanceFadeRange(6500.f);
			Lamp->RegisterComponent();
			CountyClock::Fixture(*Lamp);
		}
		for (double Side : {-1.,1.})
		{
			Lot.Box({-7.+Side*5.37,34.,1.24},{.19,.19,3.25},Timber);
			Lot.Box({-7.+Side*2.39,35.69,2.11},{.13,.14,1.84},Chalk);
		}
		for (double X : {4.,12.,20.})
		{
			const FLinearColor Colors[]={Gold,Red,Fir};
			for (double Side : {-1.,1.}) Lot.Box({X+Side*1.55,36.5,1.46},{.2,.22,3.54},Timber);
			for (int32 Level=0;Level<3;++Level)
			{
				const double Z=.56+Level*1.05;
				for (double Side : {-1.,1.}) Lot.Box({X+Side*1.55,35.8,Z-.15},{.14,1.72,.15},Timber);
				// Open hull with raised bow, rolled gunwales and two seats.
				auto Hull=[&](int32 I,double Sign)
				{
					const double T=I/6., Width=(1.-T*T)*.58;
					return FVector(X+3.11*T,35.7+Sign*Width,Z+.52+.27*T*T*T*T);
				};
				auto Keel=[&](int32 I){ return Hull(I,0.)-Up*.51; };
				for (int32 I=-6;I<6;++I)
				{
					for (double Y : {-1.,1.})
					{
						Lot.S.Quad(Lot.At(Hull(I,Y)),Lot.At(Hull(I+1,Y)),Lot.At(Keel(I+1)),Lot.At(Keel(I)),Colors[Level]);
						Lot.Beam(Hull(I,Y),Hull(I+1,Y),.054,.065,Chalk);
					}
					if (FMath::Abs(I)==2) Lot.Beam(Hull(I,-1.),Hull(I,1.),.25,.09,Timber);
				}
			}
		}
	}

	// Street-level shop finishes. Reuse the tint palette across the
	// businesses, with dark recessed sashes, brighter transoms and blind slats.
	void Storefront(const FFrontage& Lot,double X,double Span,double Height,FLinearColor Trim,bool bGarage)
	{
		// Limestone cornice, dentils, coping and the shadow line under the sign.
		Lot.Box({X,34.27,Height-.25},{2.*Span,.54,.22},Stone);
		Lot.Box({X,34.13,Height-.15},{2.*Span,.43,.1},Chalk);
		Lot.Box({X,34.05,5.887},{2.*Span-.12,.28,.125},Iron);
		Lot.Box({X,34.04,4.115},{2.*Span-.12,.29,.095},Stone);
		const int32 Teeth=FMath::FloorToInt(2.*Span/.44);
		if (Height>6.3)
		{
			for (int32 I=0;I<Teeth;++I)
				Lot.Box({X-Span+(I+.5)*2.*Span/Teeth,34.197,Height-.49},{.211,.21,.29},Stone);
		}
		// Steel firewalls and parapets cast a different roof silhouette per building.
		for (double Side : {-1.,1.})
		{
			const double End=X+Side*(Span-.29);
			Lot.Box({End,40.,Height+.28},{.43,11.14,.39},Stone);
			Lot.Box({End,40.,Height+.506},{.51,11.22,.089},Iron);
			Lot.Box({End,34.26,.58},{.57,.4,1.1},Stone);
			Lot.Box({End,34.22,3.906},{.58,.41,.26},Stone);
			const double Mid=X+Side*(Span+1.)*.5;
			if (bGarage)
			{
				// Divided glazed strip and rails in the sectional overhead door.
				for (int32 J=-2;J<=2;++J)
					Lot.Box({Mid+J*(Span-.94)*.19,34.098,2.52},{.092,.068,.34},Iron);
				for (double Edge : {-1.,1.})
					Lot.Box({Mid+Edge*(Span-.86)*.5,34.081,2.04},{.119,.104,3.76},Iron);
				Lot.Box({Mid,34.08,.248},{Span-.84,.103,.104},Iron);
			}
			else
			{
				const double W=Span-1.6;
				Lot.Box({Mid,34.184,.837},{W+.17,.391,.128},Stone);
				for (double Edge : {-1.,1.})
					Lot.Box({Mid+Edge*W*.5,34.182,1.96},{.092,.142,2.26},Trim);
				for (int32 I=0;I<4;++I)
				{
					const double Pane=Mid+(I-1.5)*W*.25;
					Lot.Box({Pane,34.232,2.766},{W*.25-.074,.073,.454},Glass*1.64f);
					Lot.Box({Pane,34.226,1.11},{W*.25-.057,.063,.376},Glass*.44f);
					// Show a mix of lowered and raised blinds behind the divided lights.
					const int32 Count=(I+int32(FMath::Abs(X))+int32(Side+1))%3==0 ? 8 : 3;
					for (int32 K=0;K<Count;++K)
						Lot.Box({Pane,34.233,2.36-.104*K},{W*.25-.079,.059,.067},Glass*2.12f);
				}
			}
			// Six small gooseneck shades sit above each painted fascia.
			for (int32 K=0;K<3;++K)
			{
				const double L=X+Side*Span*(.18+.32*K);
				Lot.Beam({L,34.05,5.86},{L,33.6,6.023},.052,.052,Iron);
				Lot.Beam({L,33.6,6.023},{L,33.43,5.85},.052,.052,Iron);
				Lot.S.Cylinder(Lot.At({L,33.43,5.81}),.101,.121,Iron);
				Lot.S.Cylinder(Lot.At({L,33.43,5.738}),.181,.052,Iron);
				Lot.S.Cylinder(Lot.At({L,33.43,5.702}),.139,.037,Chalk);
			}
		}
		if (!bGarage)
		{
			for (double Side : {-1.,1.})
			{
				Lot.Box({X+Side*.44,33.964,.562},{.78,.065,.411},Iron);
				Lot.Box({X+Side*.149,33.913,1.37},{.057,.113,.51},Zinc);
			}
			Lot.Box({X,34.07,2.99},{1.98,.14,.196},Trim);
			Lot.Box({X,33.819,.204},{2.15,.553,.045},Stone);
		}
		if (Height>8.)
		{
			for (int32 I=-2;I<=2;++I)
			{
				const double Bay=X+I*Span*.36;
				Lot.Box({Bay,34.196,6.457},{2.26,.58,.18},Stone);
				Lot.Box({Bay,34.12,7.82},{1.7,.233,.086},Chalk);
				for (double Offset : {-.424,.424})
					Lot.Box({Bay+Offset,34.05,7.689},{.052,.063,2.256},Iron);
				if (I%2==0)
					for (int32 K=0;K<6;++K)
						Lot.Box({Bay,34.064,8.779-.139*K},{1.66,.054,.09},Glass*2.12f);
				if (Height>9.3) Lot.Box({Bay,34.22,9.028},{2.23,.41,.215},Stone);
			}
		}
		// Roof-mounted air handler, vented shroud and flashing.
		for (int32 I=0;I<6;++I)
			Lot.Box({X-1.7,38.969,Height+.32+.097*I},{2.91,.079,.052},Iron);
		Lot.Box({X-1.7,40.,Height+.962},{3.27,2.21,.084},Iron);
	}

	void Shop(const FFrontage& Lot,double X, double Width, double Height, FLinearColor Wall,
		FLinearColor Trim, const TCHAR* Name, bool bGarage=false)
	{
		const double Span=Width*.5;
		Lot.S.Reserve(Lot.At({X,40.,0.}),Span+6.);
		Lot.Box({X,40.,(Height-1.5)*.5},{Width,11.,Height+1.5},Wall,true);
		Lot.Box({X,40.,Height},{Width+(County::Showcase() ? 0. : .34),11.37,.39},Chalk);
		Lot.Box({X,40.,.36},{Width+.13,11.22,.94},Stone);
		Lot.Box({X,34.36,4.99},{Width-.17,.5,1.75},Trim);
		Lot.Box({X,34.06,4.2},{Width,.13,.12},Chalk);
		Lot.Name({X,34.,5.01},1.06,Name,Chalk);
		Lot.Box({X-1.7,40.,Height+.53},{3.1,2.,.8},Zinc);
		for (double Side : {-1.,1.})
		{
			const double Mid=X+Side*(Span+1.)*.5;
			if (bGarage)
			{
				Lot.Box({Mid,34.39,2.04},{Span-.61,.25,3.74},Iron);
				for (int32 I=0;I<10;++I)
					Lot.Box({Mid,34.21,.42+I*.35},{Span-.94,.18,.31},I==6 ? Glass : Zinc);
			}
			else
			{
				Lot.Box({Mid,34.37,1.95},{Span-1.6,.23,2.25},Glass);
				for (int32 I=-1;I<=1;++I)
					Lot.Box({Mid+I*(Span-1.6)*.25,34.2,1.94},{.09,.1,2.28},Chalk);
				Lot.Box({Mid,34.17,2.47},{Span-1.6,.11,.09},Chalk);
			}
			const double End=X+Side*(Span-.29);
			Lot.Box({End,34.43,Height*.5},{.39,.39,Height},Wall);
			for (double Y : {36.,38.5,41.,43.5})
				Lot.Box({End+.33*Side,Y,2.42},{.11,1.55,1.14},Glass);
		}
		if (!bGarage)
		{
			Lot.Box({X,34.28,1.46},{1.93,.44,2.8},Trim);
			for (double Side : {-1.,1.}) Lot.Box({X+Side*.44,34.04,1.68},{.76,.14,1.77},Glass);
			for (int32 I=0;I<20;++I)
			{
				const double Bay=X-Span+(I+.5)*Width/20.;
				const FLinearColor Paint=I%2 ? Trim : Chalk;
				Lot.Beam({Bay,33.25,3.25},{Bay,34.56,3.95},Width/20.,.112,Paint);
				Lot.Box({Bay,33.23,3.14},{Width/20.,.13,.23},Paint);
			}
		}
		if (County::Showcase()) Storefront(Lot,X,Span,Height,Trim,bGarage);
		if (Height>8.)
		{
			for (int32 I=-2;I<=2;++I)
			{
				const double Bay=X+I*Width*.18;
				Lot.Box({Bay,34.39,7.72},{1.96,.31,2.58},Chalk);
				Lot.Box({Bay,34.16,7.72},{1.7,.16,2.37},Glass);
				Lot.Box({Bay,34.04,7.72},{.1,.09,2.37},Chalk);
			}
		}
	}

	void Milltown(const FFrontage& Lot)
	{
		Lot.Board(TEXT("MAIN STREET"),Fir);
		Lot.Box({0.,33.68,.07},{54.,1.29,.23},Stone);
		Shop(Lot,-18.,17.9,6.45,Chalk,Red,TEXT("RIDGE  DINER"));
		Shop(Lot,0.,17.8,9.68,Brick,Fir,TEXT("MILLTOWN  GOODS"));
		Shop(Lot,18.,17.9,6.,Blue,Iron,TEXT("COUNTY  MOTOR  CO."),true);
		for (double X : {-22.,-9.,9.,22.})
		{
			Lot.Box({X,33.31,2.7},{.135,.135,5.4},Iron);
			Lot.Box({X,32.81,5.33},{.15,1.19,.13},Iron);
			Lot.Box({X,32.12,5.3},{.5,.72,.25},Chalk);
			Lot.Box({X+.55,33.21,3.27},{1.1,.18,1.91},Red);
			Lot.Box({X+.56,33.07,3.45},{.73,.14,.71},Gold);
		}
		// Living fronts opposite the commercial block, then the water tower.
		const FFrontage Opposite{Lot.S,{Lot.Frame.P,-Lot.Frame.T,-Lot.Frame.R,0.}};
		Shop(Opposite,-14.,21.9,6.7,Brick,Red,TEXT("FEED   &   SEED"));
		Shop(Opposite,6.,17.8,8.97,Stone,Blue,TEXT("RIVER   BANK"));
		FlintHomes::WaterTank(Lot.S,Opposite.At({32.,39.,0.}),TEXT("MILLTOWN"),30.);
		if (!CountyFixtures::Enabled()) return;

		const double Yaw=Lot.Frame.T.Rotation().Yaw;
		const CountyFixtures::FCircuit Lamps(Lot.S,{3.25f,1.958f,.95f},.13f,{.21f,.195f,.156f});
		const FLinearColor Sodium(1.f,.638f,.34f);
		for (double X : {-22.,-9.,9.,22.})
		{
			Lamps.Panel(Lot.At({X,32.12,5.156}),{.42,.646,.055},Yaw);
			const auto Lens=Lot.At({X,32.12,5.1});
			CountyFixtures::Pool(Lot.S,Lens,Lot.At({X,29.4,0.}),Sodium,2.95f,13.f,39.f,68.f,.13f,185.f);
			// The two central lanterns also throw a softer lobe out to
			// the road across the broad forecourt. Leave the far verge dark.
			if (FMath::Abs(X)<10.)
				CountyFixtures::Pool(Lot.S,Lens,Lot.At({X,9.,0.}),Sodium,1.37f,39.f,12.f,27.f,.13f,194.f);
		}

		// The diner is open. Only the stock room above Goods and two
		// upper rooms across the street are still occupied.
		const CountyFixtures::FCircuit Diner(Lot.S,{.218f,.097f,.031f},.052f);
		const CountyFixtures::FCircuit Booths(Lot.S,{.077f,.035f,.017f},.052f);
		const CountyFixtures::FCircuit Rooms(Lot.S,{.171f,.096f,.046f},.248f);
		for (double Side : {-1.,1.})
		{
			const double Mid=-18.+Side*4.975;
			Diner.Panel(Lot.At({Mid,34.238,2.047}),{7.19,.018,.914},Yaw);
			Booths.Panel(Lot.At({Mid,34.238,1.35}),{7.19,.018,.48},Yaw);
			CountyFixtures::Pool(Lot.S,Lot.At({Mid,33.12,2.95}),Lot.At({Mid,33.95,1.9}),
				{1.f,.47f,.22f},.96f,5.26f,37.f,73.f,.052f,142.f);
			Rooms.Panel(Opposite.At({6.+Side*3.204,34.071,7.72}),{1.60,.012,2.19},Yaw);
			// Switch on the six gooseneck shades above each painted sign.
			// The closed garage keeps its fascia dark.
			for (double X : {-18.,0.})
			{
				const double Span=X<0. ? 8.95 : 8.9;
				for (int32 I=0;I<3;++I)
				{
					const double L=X+Side*Span*(.18+.32*I);
					CountyFixtures::Pool(Lot.S,Lot.At({L,33.38,5.642}),Lot.At({L,34.,4.97}),
						Sodium,X<0. ? 1.04f : .82f,3.65f,51.f,78.f,X<0. ? .052f : .13f,162.f);
				}
			}
		}
		Rooms.Panel(Lot.At({6.408,34.071,7.72}),{1.60,.012,2.19},Yaw);
	}

	void Dam(const FFrontage& Lot)
	{
		Lot.Board(TEXT("LOOKOUT DAM"),Blue);
		for (double X : {-18.,0.,18.})
		{
			for (double Side : {-1.,1.})
				for (double Y : {35.,40.}) Lot.Box({X+3.1*Side,Y,1.66},{.19,.19,4.12},Timber);
			Lot.SignRoof(X,37.5,4.4,3.6,3.34,1.58,Fir);
			for (double Y : {36.,39.})
			{
				Lot.Box({X,Y,.83},{4.,.92,.14},Cedar);
				for (double Side : {-1.,1.})
				{
					Lot.Box({X+1.4*Side,Y,.28},{.14,1.87,.83},Timber);
					Lot.Box({X,Y+Side*.84,.49},{4.,.38,.12},Timber);
				}
			}
		}
	}

	void Spillway(FFlintScene& S)
	{
		// Floodgates on the lake side and stepped concrete buttresses on the downstream side.
		const FVector Crest(0.,2640.,0.);
		S.Box(Crest+FVector(0.,0.,-4.6),{104.,10.,8.86},Stone);
		for (int32 I=-4;I<=4;++I)
		{
			const FVector Pier=Crest+FVector(I*12.,-9.,0.);
			S.Box(Pier+Up*1.2,{3.,7.,19.2},Stone);
			S.Box(Pier+Up*10.89,{3.34,7.33,.49},Chalk);
			S.Box(Pier+Up*6.66,{3.12,7.09,1.51},Blue);
			S.Box(Pier+Up*6.68,{3.23,7.32,.97},Glass);
			S.Box(Pier+Up*11.7,{1.14,1.15,1.3},Gold);
			const FVector Toe=Crest+FVector(I*12.,5.,-.75);
			S.Beam(Toe,Toe+FVector(0.,9.,-6.5),2.21,1.68,Stone);
			if (I==4) continue;
			S.Box(Pier+FVector(6.,0.,-3.22),{9.24,1.97,7.63},Iron);
			S.Box(Pier+FVector(6.,0.,8.9),{9.42,2.,.81},Blue);
			for (double X : {3.,9.}) S.Box(Pier+FVector(X,0.,4.24),{.29,.36,8.71},Zinc);
			for (double Y : {-1.,1.}) S.Box(Pier+FVector(6.,Y,10.4),{9.42,.11,.1},Gold);
			for (int32 J=0;J<7;++J) S.Box(Pier+FVector(1.5+J*1.5,.98,9.84),{.09,.09,1.12},Gold);
		}
	}

	void Chapel(const FFrontage& Lot)
	{
		// Tin roof, clapboard nave, arched steeple with a bell between the posts.
		Lot.S.Reserve(Lot.At({0.,32.,0.}),24.);
		Lot.Box({0.,32.,3.03},{12.,19.,6.59},Chalk,true);
		for (double Side : {-1.,1.})
		{
			Lot.Beam({0.,32.,10.2},{6.65*Side,32.,6.1},20.4,.28,Iron);
			Lot.S.Tri(Lot.At({-6.,32.+Side*9.5,6.2}),Lot.At({6.,32.+Side*9.5,6.2}),
				Lot.At({0.,32.+Side*9.5,10.21}),Chalk);
			for (int32 I=-2;I<=2;++I)
			{
				Lot.Box({6.*Side,32.+I*3.2,3.64},{.23,1.47,3.31},Glass);
				Lot.Box({6.14*Side,32.+I*3.2,3.64},{.084,.083,3.31},Chalk);
			}
			for (double Y : {18.5,22.5})
			{
				Lot.Box({2.*Side,Y,11.5},{.32,.32,3.72},Chalk);
				Lot.S.Tri(Lot.At({-2.46,Y,13.19}),Lot.At({2.46,Y,13.19}),Lot.At({0.,20.5,22.}),Iron);
			}
			Lot.S.Tri(Lot.At({2.46*Side,18.5,13.19}),Lot.At({2.46*Side,22.5,13.19}),Lot.At({0.,20.5,22.}),Iron);
		}
		Lot.Box({0.,20.5,4.91},{4.4,4.4,10.37},Chalk);
		Lot.Box({0.,20.5,10.1},{4.96,4.91,.4},Stone);
		Lot.Box({0.,20.5,13.13},{4.96,4.91,.4},Chalk);
		Lot.S.Cylinder(Lot.At({0.,20.5,12.19}),.65,1.74,Gold);
		Lot.S.Cylinder(Lot.At({0.,20.5,11.32}),.92,.18,Gold);
		Lot.Box({0.,20.5,22.6},{.15,.18,2.62},Gold);
		Lot.Box({0.,20.5,23.},{1.41,.18,.15},Gold);
		Lot.Box({0.,18.22,1.61},{2.37,.34,3.34},Red);
		Lot.Box({0.,18.01,1.61},{.13,.12,3.34},Chalk);
		Lot.Box({0.,18.26,6.17},{2.51,.32,1.89},Blue);
		Lot.Box({0.,12.,-.07},{3.,12.5,.08},Stone);
		Lot.Box({9.,11.,1.61},{5.1,.34,1.77},Fir);
		Lot.Name({9.,10.79,1.61},.57,TEXT("CEDAR CHAPEL"),Chalk);
		for (double X : {7.,11.}) Lot.Box({X,11.,.38},{.21,.21,1.46},Timber);
	}

	void FarmRoad(FFlintScene& S,const FCountyEdge& Road)
	{
		const bool bTown=Road.Id==TEXT("WH") || Road.Id==TEXT("AW");
		const bool bMain=Road.Id==TEXT("AB");
		const double Start=Road.bLot ? 142. : 110.;
		const double End=Road.Length-106.;
		// Close-boarded paddocks with gates. Short segments follow the shoulder.
		for (double D=Start+18.;D<End-80.;D+=355.)
		{
			if (bTown || FMath::Abs(Road.At(D).P.X)<220.) continue;
			FVector Last;
			for (int32 I=0;I<=24;++I)
			{
				const auto P=Road.At(D+I*3.5);
				const FVector Base=P.P+P.R*10.8;
				S.Box(Base+Up*.51,{.15,.15,1.42},Timber,P.T.Rotation().Yaw);
				if (I>0)
				{
					for (double Z : {.48,1.05}) S.Beam(Last+Up*Z,Base+Up*Z,.11,.144,bMain ? Chalk : Cedar);
				}
				Last=Base;
			}
		}
		const double Spacing=bTown ? 78. : 325.;
		for (int32 I=0;Start+I*Spacing<End;++I)
		{
			const auto P=Road.At(Start+I*Spacing);
			if (P.P.X>-165.) continue;
			const double Side=bTown && I%2==1 ? 1. : -1.;
			const bool bFarm=!bTown && (I%3==0);
			if (FCounty::Get().Clearance(P.P+P.R*Side*(bFarm ? 42. : 23.)) < (bFarm ? 35. : 19.)) continue;
			if (Road.Id==TEXT("WH") && I==1) Chapel({S,P});
			else if (Road.Id==TEXT("WH") && I==3) Shop({S,P},0.,22.,6.12,Timber,Fir,TEXT("DEPOT  AUTO  SERVICE"),true);
			else
			{
				const int32 Style=bFarm ? -1 : I+int32(Road.Id[1]);
				FlintHomes::CountyParcel(S,P,Side,Style);
				County::DressDrive(S,P,Side,Style);
			}
		}

		if (bTown || bMain)
		{
			FVector Previous=FVector::ZeroVector;
			FVector PreviousRight=FVector::ZeroVector;
			for (double D=Start+27.;D<End;D+=43.)
			{
				const auto P=Road.At(D);
				if (P.P.X>-111.) break;
				const FVector Root=P.P-P.R*9.2;
				const FVector Tip=Root+Up*10.4;
				S.Cylinder(Root+Up*5.,.137,10.5,Timber);
				S.Box(Tip-Up*.33,{.19,3.1,.18},Timber,P.T.Rotation().Yaw);
				if (County::Showcase())
				{
					for (double Sign : {-1.,1.})
					{
						const FVector Pin=Tip+P.R*(Sign*1.38);
						S.Cylinder(Pin-Up*.139,.056,.29,Iron);
						for (int32 I=0;I<3;++I) S.Cylinder(Pin-Up*(.04+.054*I),.11,.031,Chalk);
						S.Beam(Tip-Up*1.21,Pin-Up*.35,.059,.07,Iron);
					}
					if (FMath::Fmod(D-Start-27.,172.)<1.)
					{
						const FVector Can=Tip-Up*1.42-P.R*.418;
						S.Cylinder(Can,.31,.997,Zinc);
						S.Cylinder(Can+Up*.493,.337,.093,Iron);
						S.Rod(Can+Up*.51,Tip-P.R*.89-Up*.32,.024,Iron);
						S.Beam(Can,Tip-Up*1.42,.168,.28,Iron);
					}
				}
				if (!Previous.IsNearlyZero())
				{
					for (double Side : {-1.,1.})
					{
						const FVector A=Previous+PreviousRight*(1.38*Side);
						const FVector B=Tip+P.R*(1.38*Side);
						if (County::Showcase())
						{
							FVector Last=A;
							for (int32 Seg=1;Seg<=7;++Seg)
							{
								const double U=Seg/7.;
								const FVector Next=FMath::Lerp(A,B,U)-Up*(5.68*U*(1.-U));
								S.Rod(Last,Next,.018,Iron);
								Last=Next;
							}
						}
						else
						{
							const FVector Mid=(A+B)*.5-Up*1.42;
							S.Beam(A,Mid,.056,.056,Iron);
							S.Beam(Mid,B,.056,.056,Iron);
						}
					}
				}
				Previous=Tip;
				PreviousRight=P.R;
			}
		}
	}

	void Powerline(FFlintScene& S)
	{
		// Transmission corridor through the opening field beyond the trading post.
		for (double Y=14.;Y<86.;Y+=1.2)
		{
			const FVector A(-980.,Y,.32), B(-854.,Y,.32);
			const FVector L(0.,-.6,-.48), R(0.,.6,-.48);
			S.Quad(A+L,B+L,B,A,Fir*.81f);
			S.Quad(A,B,B+R,A+R,Fir);
		}
		S.Reserve({-917.,49.,0.},76.);
		for (int32 I=-2;I<=2;++I)
		{
			const FVector A(-830.,38.+I*180.,0.);
			ValleyFarms::Pylon(S,A);
			if (I==-2) continue;
			for (double X : {-9.7,0.,9.7})
			{
				const FVector Tip=A+FVector(X,0.,X==0. ? 29. : 22.3);
				auto Wire=[&](double T){ return Tip+FVector(0.,-180.*T,-26.*T*(1.-T)); };
				for (int32 J=0;J<12;++J) S.Beam(Wire(J/12.),Wire((J+1)/12.),.056,.056,Iron);
			}
		}
	}
}

void County::BuildPlaces(FFlintScene& S)
{
	using namespace CountyPlaces;
	const bool bBefore=S.bCastLandscapeShadows;
	S.bCastLandscapeShadows=true;
	for (const auto& Road : FCounty::Get().Edges)
	{
		if (Road.bLot)
		{
			const FFrontage Lot{S,Road.At(FCountyDestination::StationM)};
			for (const auto& Site : CountyDestinations())
				if (Site.BayCount>0 && Site.EdgeId==Road.Id) Lot.Bays(Site.BayCount,Site.FirstStripeM);
			S.Reserve(Lot.At({0.,23.,0.}),39.);
			if (Road.Id==TEXT("AB"))
			{
				S.Reserve(Lot.At({-31.,10.,0.}),5.);
				ValleyFarms::TradingPost(S,Lot.At({0.,18.,0.}),true);
				Lot.Bays(4,11.2);
				Powerline(S);
			}
			else if (Road.Id==TEXT("JD")) CountyPlaces::FireTower(Lot);
			else if (Road.Id==TEXT("KL"))
			{
				Landing(Lot);
				Works::BuildArt(S,Lot.Frame);
				Works::Markings(S);
			}
			else if (Road.Id==TEXT("WH")) Milltown(Lot);
			else if (Road.Id==TEXT("LA")) Mill(Lot);
			else if (Road.Id==TEXT("SJ")) Dam(Lot);
		}
		if (Road.Id==TEXT("SF")) Spillway(S);
		if (Road.Id==TEXT("AB") || Road.Id==TEXT("WH") || Road.Id==TEXT("AW") || Road.Id==TEXT("WG") ||
			Road.Id==TEXT("FG") || Road.Id==TEXT("GH") || Road.Id==TEXT("HA") || Road.Id==TEXT("LG") || Road.Id==TEXT("LA"))
			FarmRoad(S,Road);
	}
	S.bCastLandscapeShadows=bBefore;
}
