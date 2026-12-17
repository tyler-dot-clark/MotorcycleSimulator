#include "FlintScene.h"

namespace FlintGroves
{
	// Palette shared by every grove. The lower leaves are cooler than the growing tips.
	struct FLeaves
	{
		FLinearColor Shade;
		FLinearColor Body;
		FLinearColor Tips;
	};

	static const FLeaves Palette[] =
	{
		{{.024f,.061f,.041f}, {.056f,.138f,.054f}, {.128f,.224f,.063f}}, // oak
		{{.036f,.079f,.034f}, {.104f,.184f,.045f}, {.216f,.305f,.077f}}, // hickory
		{{.021f,.074f,.057f}, {.049f,.144f,.084f}, {.104f,.248f,.107f}}, // riverside
		{{.048f,.084f,.032f}, {.154f,.216f,.048f}, {.297f,.342f,.068f}}, // yellow poplar
		{{.106f,.062f,.024f}, {.325f,.156f,.027f}, {.531f,.302f,.048f}}, // early fall
		{{.094f,.036f,.019f}, {.293f,.075f,.024f}, {.495f,.135f,.028f}}, // red maple
		{{.014f,.046f,.039f}, {.029f,.094f,.063f}, {.065f,.151f,.072f}}  // pine
	};
	static const FLinearColor Bark(.077f,.052f,.039f);
	static const FLinearColor Sapwood(.134f,.099f,.067f);
	static const FLinearColor Straw(.454f,.334f,.114f);
	static const FLinearColor Grass(.206f,.251f,.066f);
	static const FLinearColor Reed(.123f,.184f,.058f);
	static const FLinearColor Bloom(.922f,.636f,.161f);

	FVector Radial(double Angle)
	{
		return {FMath::Cos(Angle), FMath::Sin(Angle), 0.};
	}

	struct FWoodland
	{
		FFlintScene& Scene;
		FRandomStream Random{83107};
		int32 Trees = 0;
		int32 Triangles = 0;

		double Roll() { return Random.FRand(); }
		double Range(double A, double B) { return A + (B-A)*Roll(); }

		void Tri(FVector A, FVector B, FVector C, FLinearColor Color)
		{
			Scene.Tri(A,B,C,Color);
			++Triangles;
		}

		bool OnLand(FVector P) const
		{
			return FMath::Abs(P.X - Scene.RiverX(P.Y)) > 33. && !Scene.Settlement(P);
		}

		// Tapered stems and boughs terminate inside the canopy.
		void Stem(FVector A, FVector B, double Radius, int32 Sides)
		{
			FVector X, Y;
			const FVector Axis = (B-A).GetSafeNormal();
			Axis.FindBestAxisVectors(X,Y);
			Y = FVector::CrossProduct(Axis,X);
			FVector Prev = X*Radius;
			for (int32 I=1; I<=Sides; ++I)
			{
				const FVector R = Radial(2.*UE_DOUBLE_PI*I/Sides);
				const FVector Next = (X*R.X+Y*R.Y)*Radius;
				Scene.Quad(A+Prev,A+Next,B+Next*.42,B+Prev*.42,I%3==0 ? Sapwood : Bark);
				Triangles += 2;
				Prev = Next;
			}
		}

		// Offset pentagons let neighbouring lobes share a rounded silhouette without
		// every branch tracing the same sphere. Small clusters use a single ring.
		void Foliage(FVector Center, double Width, double Height, const FLeaves& Leaves, bool bFull)
		{
			const double Phase = Range(0., 2.*UE_DOUBLE_PI);
			const double Step = 2.*UE_DOUBLE_PI/5.;
			const FVector Top = Center + FVector(Width*.13,0,Height);
			const FVector Base = Center - FVector(0,Width*.14,Height*.91);
			FVector Upper[5], Lower[5];
			for (int32 I=0; I<5; ++I)
			{
				const double Angle = Phase + Step*I;
				Upper[I] = Center + Radial(Angle)*Width*Range(.77,1.11)
					+ FVector(0,0,Height*Range(.24,.49)*(bFull ? 1. : 0.));
				if (bFull)
					Lower[I] = Center + Radial(Angle+Step*.5)*Width*Range(.74,1.13)
						- FVector(0,0,Height*Range(.26,.55));
				else Lower[I] = Upper[I];
			}
			for (int32 I=0; I<5; ++I)
			{
				const int32 J=(I+1)%5;
				Tri(Upper[I],Upper[J],Top,Roll()<.65 ? Leaves.Tips : Leaves.Body);
				Tri(Lower[J],Lower[I],Base,Leaves.Shade);
				if (bFull)
				{
					Tri(Upper[I],Lower[I],Upper[J],Leaves.Body);
					Tri(Lower[I],Lower[J],Upper[J],Roll()<.36 ? Leaves.Shade : Leaves.Body);
				}
			}
		}

		void Pine(FVector Base, double H, bool bNear)
		{
			const FLeaves& Needles = Palette[6];
			Stem(Base,Base+FVector(0,0,H*.81),H*.012,bNear ? 5 : 3);
			const int32 Tiers = bNear ? 5 : 3;
			const int32 Segments = bNear ? 11 : 6;
			const double Start = Range(.19,.4);
			const double Radius = H*Range(.118,.18);
			for (int32 Tier=0; Tier<Tiers; ++Tier)
			{
				const double Lift = double(Tier)/(Tiers-1);
				const double Rise = H*(Start + (.79-Start)*Lift);
				const FVector Crown = Base + FVector(0,0,Rise);
				const double Width = Radius*(1.-.54*Lift);
				const FVector Apex = Crown + FVector(.08*Width,0,H*(Tier==Tiers-1 ? .21 : .27));
				const FVector Core = Crown + FVector(0,0,H*.035);
				const double Phase = Range(0.,2.*UE_DOUBLE_PI);
				FVector First = FVector::ZeroVector, Prev = First;
				for (int32 I=0; I<=Segments; ++I)
				{
					const double Scale = (I%2==0) ? Range(.92,1.17) : Range(.6,.84);
					const FVector Next = I==Segments ? First : Crown +
						Radial(Phase+I*2.*UE_DOUBLE_PI/Segments)*Width*Scale + FVector(0,0,H*(1.-Scale)*.12);
					if (I==0) First=Next;
					else
					{
						Tri(Prev,Next,Apex,(Tier==Tiers-1 || Roll()<.24) ? Needles.Tips : Needles.Body);
						Tri(Next,Prev,Core,Needles.Shade);
					}
					Prev=Next;
				}
			}
		}

		void Tree(FVector Base, double H, bool bNear, bool bPines)
		{
			++Trees;
			if (Roll() < (bPines ? .7 : .11))
			{
				Pine(Base,H*1.13,bNear);
				return;
			}
			const FLeaves& Leaves = Palette[Roll()<.087 ? Random.RandRange(4,5) : Random.RandRange(0,3)];
			const double Phase=Range(0.,2.*UE_DOUBLE_PI);
			const FVector Lean = Radial(Phase)*H*Range(.01,.086);
			const FVector Fork = Base + Lean*.56 + FVector(0,0,H*Range(.22,.38));
			const FVector Top = Base + Lean + FVector(0,0,H*.72);
			const double Spread = H*Range(.2,.32);
			Stem(Base,bNear ? Fork : Top,H*Range(.011,.021),bNear ? 6 : 3);
			Foliage(Top,Spread*(bNear ? 1. : 1.43),H*(bNear ? .29 : .41),Leaves,true);
			const int32 Arms = bNear ? 5 : 2;
			for (int32 I=0; I<Arms; ++I)
			{
				const FVector Across = Radial(Phase+I*2.*UE_DOUBLE_PI/Arms);
				const FVector Tip = Base + Lean + Across*Spread*Range(.63,1.03)
					+ FVector(0,0,H*Range(.47,.68));
				if (bNear) Stem(Fork,Tip,H*Range(.006,.013),3);
				Foliage(Tip,Spread*Range(.63,.88),H*Range(.165,.253),Leaves,bNear);
				if (bNear && I%2==0)
					Foliage(Tip+Across*Spread*.59+FVector(0,0,H*.065),Spread*.47,H*.127,Leaves,false);
			}
		}

		void Tuft(FVector P)
		{
			const bool bDry = Roll()<.34;
			const double Height = Range(.17,.51);
			const double Phase = Range(0.,2.*UE_DOUBLE_PI);
			for (int32 I=0; I<6; ++I)
			{
				const FVector R=Radial(Phase+I*2.4);
				const FVector Root = P+R*Range(.01,.18);
				const FVector Across = FVector(-R.Y,R.X,0)*Range(.025,.061);
				const FVector Tip = Root+R*Range(.04,.21)+FVector(0,0,Height*Range(.61,1.15));
				Tri(Root+Across,Root-Across,Tip,bDry ? Straw : (I%2==0 ? Reed : Grass));
				if (I==0 && Roll()<.14)
					Tri(Tip-Across,Tip+Across,Tip+FVector(0,0,.093),Bloom);
			}
		}

		// The river banks and switchbacks are shaded. Intermittent breaks leave
		// sight lines through pasture to the layered ridges beyond the circuit.
		double Density(FVector P, double D, double Side) const
		{
			const double River = FMath::Abs(P.X-Scene.RiverX(P.Y));
			if (River<129.) return .97;
			const double Patches = .33*FMath::Sin(.0177*D+Side) + .19*FMath::Sin(.047*D-1.35*Side);
			const double Base = P.X < -400. || P.Y > 450. ? .61 : .35;
			return FMath::Clamp(Base+Patches,.025,.97);
		}

		void Verge(double Side)
		{
			for (double D=0.; D<Scene.Length; D+=Range(1.2,2.9))
			{
				const FFlintPoint Road = Scene.At(D);
				const FVector Right=Road.R*Side;
				const FVector Edge=Road.P-FVector(0,0,.105);
				const FVector P=Edge+Right*Range(6.05,8.6);
				if (!OnLand(P)) continue;
				Tuft(P);
				if (Roll()<.51) Tuft(P+Road.T*Range(.18,.77));
				if (Roll()<.31*Density(P,D,Side))
				{
					const FVector Shrub = Edge+Right*Range(7.7,10.2);
					if (!OnLand(Shrub)) continue;
					const double Size=Range(.45,1.35);
					const FLeaves& Leaves=Palette[Random.RandRange(0,3)];
					Foliage(Shrub+FVector(0,0,.45*Size),Size,.85*Size,Leaves,true);
					Foliage(Shrub+Road.T*Size+FVector(0,0,.29*Size),.79*Size,.71*Size,Leaves,false);
				}
			}
		}

		void Grove(double Side, double Inner, double Outer, bool bNear)
		{
			for (double D=0.; D<Scene.Length && Triangles<409000; D+=Range(3.9,7.7))
			{
				const FFlintPoint Road = Scene.At(D);
				const FVector Base = Road.P+Road.R*(Side*Range(Inner,Outer))-FVector(0,0,.15);
				if (!OnLand(Base) || Roll()>Density(Base,D,Side)) continue;
				if (Outer>70. && Scene.RoadDistance(Base)<14.) continue;
				Tree(Base,Range(8.3,16.4),bNear,FMath::Sin(.0283*D+Side)>.74);
			}
		}

		void Ridges()
		{
			const FLinearColor Stone[]={{.044f,.098f,.117f},{.086f,.151f,.203f},{.154f,.229f,.305f}};
			const FLinearColor Bluff[]={{.052f,.112f,.131f},{.095f,.159f,.212f},{.172f,.246f,.318f}};
			const FVector Center(305.,285.,0.);
			constexpr int32 Segments=520;
			for (int32 Layer=0; Layer<3; ++Layer)
			{
				FVector Prev[3]={},First[3]={};
				for (int32 I=0; I<=Segments; ++I)
				{
					const double Angle=2.*UE_DOUBLE_PI*I/Segments;
					const FVector Dir=Radial(Angle);
					const double Phase=Angle+Layer*1.07;
					const double Radius=1780.+Layer*830.+145.*FMath::Sin(4.*Phase)+55.*FMath::Sin(17.*Phase);
					const double H=78.+120.*Layer+31.*FMath::Sin(7.*Phase)+17.*FMath::Sin(14.*Angle+Layer)
						+8.*FMath::Sin(31.*Angle+Layer)+Range(-4.,4.);
					FVector Rim[]={
						Center+Dir*(Radius-235.)-FVector(0,0,30.),
						Center+Dir*(Radius-Range(60.,180.))+FVector(0,0,H*Range(.41,.68)),
						Center+Dir*Radius+FVector(0,0,H)};
					for (int32 J=0; J<3; ++J)
					{
						if (I==0) First[J]=Rim[J];
						if (I==Segments) Rim[J]=First[J];
					}
					if (I>0)
					{
						for (int32 J=0; J<2; ++J)
						{
							Tri(Prev[J],Prev[J+1],Rim[J],Stone[Layer]);
							Tri(Rim[J],Prev[J+1],Rim[J+1],J==0 ? Stone[Layer] : Bluff[Layer]);
						}
					}
					for (int32 J=0; J<3; ++J) Prev[J]=Rim[J];
				}
			}
		}
	};
}

void BuildFlintGroves(FFlintScene& S)
{
	FlintGroves::FWoodland W{S};
	W.Ridges();
	S.bCastLandscapeShadows=true;
	for (double Side : {-1.,1.}) W.Verge(Side);
	for (double Side : {-1.,1.}) W.Grove(Side,10.7,18.,true);
	for (double Side : {-1.,1.}) W.Grove(Side,19.,33.,false);
	S.bCastLandscapeShadows=false;
	// Lines of trees trace the banks across the open center and beyond both bridges.
	for (double Y=-420.; Y<1070.; Y+=W.Range(5.,10.))
	{
		for (double Side : {-1.,1.})
		{
			const FVector Base(S.RiverX(Y)+Side*W.Range(34.,49.),Y,-.15);
			if (W.OnLand(Base) && S.RoadDistance(Base)>20.)
				W.Tree(Base,W.Range(9.,17.),false,false);
		}
	}
	for (double Side : {-1.,1.}) W.Grove(Side,35.,65.,false);
	for (double Side : {-1.,1.}) W.Grove(Side,73.,136.,false);
	UE_LOG(LogTemp,Display,TEXT("Flint groves: %d trees, %d source triangles"), W.Trees,W.Triangles);
}
