#include "County.h"

namespace CountyMeadows
{
	// A patch covers a few square metres. Its short, overlapping strips each
	// carry the photographed grass tile, with individual stalks rising above.
	// Points are in metres. Alpha carries FFlintScene's atlas/solid marker.
	struct FPatch
	{
		FName Name;
		TArray<FVector> Points;
		TArray<FLinearColor> Colors;

		void Point(FVector P,FLinearColor Color,float Marker)
		{
			Color.A=Marker;
			Colors.Add(Color);
			Points.Add(P);
		}

		void Strip(FVector Foot,FVector Top,FVector Side,FLinearColor Hue)
		{
			const FVector Curl=Side*.85;
			const FLinearColor Root=Hue*.67f,Tip=Hue*1.18f;
			Point(Foot-Side,Root,-13.f);
			Point(Foot+Side,Root,-14.f);
			Point(Top+Curl,Tip,-15.f);
			Point(Foot-Side,Root,-13.f);
			Point(Top+Curl,Tip,-15.f);
			Point(Top-Curl,Tip*.89f,-16.f);
		}

		void Stalk(FVector Base,FVector Tip,FVector Side)
		{
			const FLinearColor Stem(.081f,.116f,.017f);
			const FLinearColor Straw(.35f,.257f,.075f);
			const FVector Neck=FMath::Lerp(Base,Tip,.85);
			Point(Base-Side*.0035,Stem,.32f);
			Point(Base+Side*.0035,Stem,.32f);
			Point(Neck,Straw*.65f,.32f);
			Point(Neck-Side*.008,Straw*.6f,.32f);
			Point(Neck+Side*.008,Straw,.32f);
			Point(Tip,Straw*1.27f,.32f);
		}

		FPatch(const TCHAR* Id,int32 Seed,FLinearColor Hue,bool bSeed)
			: Name(Id)
		{
			FRandomStream Stream(Seed);
			// Spread out the grass roots in a disc with no repeated facing.
			for (int32 I=0;I<19;++I)
			{
				const double Radius=1.92*FMath::Sqrt((I+.5)/19.);
				const double Angle=I*2.4+Stream.FRandRange(-.25f,.25f);
				const FVector Base(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,-.114);
				const double Heading=Stream.FRandRange(0.f,2.f*UE_PI);
				const FVector Axis(FMath::Cos(Heading),FMath::Sin(Heading),0.);
				const FVector Cross(-Axis.Y,Axis.X,0.);
				const double Height=Stream.FRandRange(.32f,.63f);
				const FLinearColor Tint=Hue*Stream.FRandRange(.79f,1.09f);
				Strip(Base,Base+Cross*.147+FVector::UpVector*Height,Axis*Stream.FRandRange(.38f,.71f),Tint);
				Strip(Base,Base-Axis*.124+FVector::UpVector*(.8*Height),Cross*.45,Tint);
				if (bSeed && I%3==0)
				{
					const FVector Tip=Base+Cross*.066+FVector::UpVector*(Height+.18);
					Stalk(Base,Tip,Axis);
					Stalk(Base,Tip+Axis*.128+FVector::UpVector*.074,Cross);
				}
			}
		}
	};
}

void BuildCountyMeadows(FFlintScene& S)
{
	if (!County::Enhanced()) return;
	using CountyMeadows::FPatch;
	const FPatch Pasture(TEXT("ValleyGrassMeadowPasture"),1701,{.72f,.85f,.52f},false);
	const FPatch Timothy(TEXT("ValleyGrassMeadowTimothy"),1702,{.88f,.84f,.44f},true);
	const FPatch Rush(TEXT("ValleyGrassMeadowRush"),1703,{.52f,.75f,.48f},true);
	const auto& Map=FCounty::Get();
	FRandomStream Seed(178113);
	int32 Count=0,Heads=0;
	const double Start=FPlatformTime::Seconds();
	// Work from the roads outward during scene construction. Keep the verge,
	// planted by BuildForest, intact. Thin progressively out into the fields
	// where the ground material carries the smaller-scale shading.
	constexpr double Pitch=2.65;
	const FVector E(1.5,0.,0.),SouthAxis(0.,1.5,0.);
	for (const auto& Road : Map.Edges)
	{
		for (double D=18.;D<Road.Length-18.;D+=Pitch)
		{
			const FFlintPoint At=Road.At(D);
			for (const double Side : {-1.,1.})
			{
				for (int32 Band=0;Band<30;++Band)
				{
					const double Offset=10.32+Band*Pitch+Seed.FRandRange(-1.11f,1.11f);
					const double Limit=1.-FMath::SmoothStep(32.,88.,Offset);
					if (Seed.FRand()>Limit) continue;
					FVector P=At.P+At.R*(Offset*Side)+At.T*Seed.FRandRange(-1.43f,1.43f);
					P.Z=Map.Ground(P);
					if (P.Z< -3.8 || FMath::Abs(P.X)<44.) continue;
					const double Cover=County::ForestCover(P);
					const double Vigor=FMath::PerlinNoise2D(FVector2D(P.X*.082,P.Y*.068));
					if (Seed.FRand()>1.01+.32*Vigor-.85*Cover || County::Slope(P)>.32) continue;
					if (Map.Clearance(P)<9.05 || S.Settlement(P)) continue;

					// Fit a local plane under each group and skip sharp drainage cuts
					// that would otherwise leave the strip edges hanging in the air.
					const double West=Map.Ground(P-E),East=Map.Ground(P+E);
					const double North=Map.Ground(P-SouthAxis),South=Map.Ground(P+SouthAxis);
					if (FMath::Min(West+East,South+North)<2.*P.Z-.081) continue;
					const FVector Normal=FVector(West-East,North-South,3.).GetSafeNormal();
					const double Angle=Seed.FRandRange(0.f,2.f*UE_PI);
					const FVector Forward(FMath::Cos(Angle),FMath::Sin(Angle),0.);
					const FQuat Rotation=FRotationMatrix::MakeFromZX(Normal,Forward).ToQuat();

					// Agree with the wide swales and harvesting pattern of M_Ground.
					const double Drain=FMath::Abs(FMath::Sin(.094*P.Y+.028*P.X+.91*FMath::Sin(.034*P.X)));
					const double Hay=FMath::Sin(.012*P.X+.008*P.Y)+.36*FMath::Cos(.015*P.Y);
					const bool bWet=Drain<.26 && Cover<.5;
					const bool bCut=Hay>.46 && !bWet;
					const bool bSeed=!bWet && !bCut && Vigor+Seed.FRand()>.49;
					const FPatch& Model=bWet ? Rush : bSeed ? Timothy : Pasture;
					const double Mow=bCut ? .55+.17*FMath::Sin(1.27*P.X+.29*P.Y) : 1.;
					const double Height=Mow*Seed.FRandRange(.78f,1.19f)*(1.+.58*Vigor+(bWet ? .34 : .0));
					const double Width=Seed.FRandRange(1.04f,1.37f);
					S.Plant(Model.Name,FTransform(Rotation,P,FVector(Width,Width,Height)),Model.Points,Model.Colors);
					++Count;
					if (bWet || bSeed) ++Heads;
				}
			}
		}
	}
	UE_LOG(LogTemp,Display,TEXT("County meadow patches=%d headed=%d setup=%.3fs"),Count,Heads,FPlatformTime::Seconds()-Start);
}
