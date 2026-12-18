#include "County.h"

namespace CountyRock
{
	// Horizontal distances in metres. All rings contract inside the surveyed
	// footprint. This also keeps the bevels clear of other legs of a switchback.
	constexpr int32 Sides=8;
	constexpr int32 Budget=80000;
	// Five courses plus two end caps, one optional boulder and up to four talus fragments.
	constexpr int32 MaxPairFaces=(12+5*6)*Sides;
	constexpr double MinSetback=County::HalfWidth+1.6;

	// One joint-bounded mass. A soft bed recesses between two harder ledges.
	// Small fallen blocks have a single chipped crown instead.
	int32 Block(FFlintScene& S,FRandomStream& R,FVector Centre,FVector T,
		double Radius,double Depth,double Height,double Split,FLinearColor Stone,bool bFallen)
	{
		const FCounty& Map=FCounty::Get();
		if (S.Settlement(Centre) || Map.Clearance(Centre)<MinSetback+Radius) return 0;

		const FVector Across(-T.Y,T.X,0.);
		FVector Foot[Sides],Previous[Sides];
		double Floor=FMath::Min(Centre.Z,Map.Ground(Centre));
		float Stain[Sides];
		for (int32 I=0;I<Sides;++I)
		{
			const double Angle=(I+.5+R.FRandRange(-.21f,.21f))*UE_DOUBLE_TWO_PI/Sides;
			Foot[I]=(T*(Radius*FMath::Cos(Angle))+Across*(Depth*FMath::Sin(Angle)))*R.FRandRange(.82f,1.f);
			const FVector P=Centre+Foot[I];
			if (S.Settlement(P)) return 0;
			Floor=FMath::Min(Floor,Map.Ground(P));
			Stain[I]=float(R.FRandRange(.72,1.09));
		}
		// Bury the entire lower rim below the low side of the slope, including
		// the two ends. No exposed skirts or suspended upper shelves.
		const FVector Base(Centre.X,Centre.Y,Floor-.7);
		for (int32 I=0;I<Sides;++I) Previous[I]=Base+Foot[I];
		for (int32 I=0;I<Sides;++I)
			S.Tri(Previous[(I+1)%Sides],Previous[I],Base,Stone*.54f);
		// Secondary detail has its own stream so changing a fracture does not
		// move the next outcrop or consume the next stretch's random choices.
		FRandomStream Detail(R.GetCurrentSeed());
		const double Dip=R.FRandRange(-.31f,.31f)*Height/Radius;
		const double Bedding=Detail.FRandRange(-.19f,.19f)*Height/Depth;
		const double Recess=Detail.FRandRange(.58f,.86f);
		const double CapHeight=Detail.FRandRange(.69f,1.05f);
		const double Joint=FMath::Clamp(Split+Detail.FRandRange(-.17f,.16f),.23,.71);
		Height*=CapHeight;
		int32 Faces=Sides;
		auto Course=[&](double Z,double Scale,double Roughness,FLinearColor Tint)
		{
			FVector Next[Sides];
			for (int32 I=0;I<Sides;++I)
			{
				Next[I]=Centre+Foot[I]*(Scale*R.FRandRange(.82f,1.f));
				Next[I].Z+=Z*(Height+Dip*T.Dot(Foot[I])+Bedding*Across.Dot(Foot[I]))
					+Roughness*Height*(R.FRand()-.5);
				Next[I].Z=FMath::Max(Next[I].Z,Previous[I].Z+.014*Height);
			}
			for (int32 I=0;I<Sides;++I)
			{
				const int32 J=(I+1)%Sides;
				const FLinearColor Layer=Tint*Stain[I]*Detail.FRandRange(.76f,1.07f);
				S.Tri(Previous[I],Previous[J],Next[J],Layer);
				S.Tri(Previous[I],Next[J],Next[I],Layer*Detail.FRandRange(.85f,1.08f));
				Faces+=2;
			}
			for (int32 I=0;I<Sides;++I) Previous[I]=Next[I];
		};
		if (!bFallen)
		{
			Course(Joint-.091,.96,.053,Stone*.72f);
			Course(Joint-.02,Recess,.03,Stone*.88f);
			Course(Joint+.043,Detail.FRandRange(.71f,.96f),.029,Stone*.68f);
		}
		Course(bFallen ? .44 : .865,Detail.FRandRange(.58f,.87f),.079,Stone);
		const FLinearColor Cap=FMath::Lerp(Stone,FLinearColor(.117f,.13f,.061f),float(R.FRandRange(.15,.74)));
		Course(1.,R.FRandRange(.31f,.61f),.075,Cap);
		const FVector Peak=Centre+FVector(0.,0.,Height*Detail.FRandRange(.96f,1.14f));
		for (int32 I=0;I<Sides;++I)
			S.Tri(Previous[I],Previous[(I+1)%Sides],Peak,Cap*Stain[I]);
		return Faces+Sides;
	}
}

void County::BuildRock(FFlintScene& S)
{
	using namespace CountyRock;
	const FCounty& Map=FCounty::Get();
	FRandomStream R(281274);
	int32 Faces=0,Cuts=0;
	for (const FCountyEdge& E : Map.Edges)
	{
		// Find the strongest uphill bank in each stretch, alternating sides as
		// the road winds along the ridge. Keep junction sight lines open.
		for (double D=190.;D<E.Length-170. && Faces+MaxPairFaces<=Budget;D+=R.FRandRange(320.f,490.f))
		{
			double Station=D,Side=0.,BestRise=1.2;
			for (double Probe=D;Probe<FMath::Min(D+212.,E.Length-170.);Probe+=19.)
			{
				const auto A=E.At(Probe);
				if (A.P.Z<26.) continue;
				for (double Sign : {-1.,1.})
				{
					const FVector Bank=A.R*Sign;
					const double Rise=Map.Ground(A.P+Bank*21.)-Map.Ground(A.P+Bank*9.);
					if (Rise>BestRise)
					{
						Station=Probe;
						Side=Sign;
						BestRise=Rise;
					}
				}
			}
			if (Side==0.) continue;

			const int32 Count=R.RandRange(4,9);
			const double Split=R.FRandRange(.31f,.62f);
			const double Offset=R.FRandRange(12.8f,16.4f);
			const FLinearColor Stone=FMath::Lerp(FLinearColor(.124f,.137f,.148f),
				FLinearColor(.238f,.212f,.174f),R.FRand());
			TArray<FVector,TInlineAllocator<9>> Plots;
			for (int32 I=0;I<Count && Faces+MaxPairFaces<=Budget;++I)
			{
				const double T=double(I)/(Count-1);
				const auto A=E.At(Station+6.4*(I-.5*(Count-1)));
				const FVector Bank=A.R*Side;
				FVector P=A.P+Bank*(Offset+R.FRandRange(-1.f,1.f));
				const double Front=Map.Ground(P-Bank*3.);
				const double Rise=Map.Ground(P+Bank*5.)-Front;
				if (Rise<.48 || Front<A.P.Z-.55) continue;

				// Taper the exposure into turf at each end. The cap follows
				// the higher ground behind the road, with a little extra relief.
				P.Z=Front;
				const double Height=(.94+FMath::Min(Rise,4.8))*(.46+.54*FMath::Sin(UE_DOUBLE_PI*T));
				const FVector Axis=A.T.RotateAngleAxis(R.FRandRange(-16.f,16.f),FVector::UpVector);
				const double Radius=R.FRandRange(3.7f,5.3f);
				const int32 Added=Block(S,R,P,Axis,Radius,3.4,Height,Split,Stone*float(R.FRandRange(.78,1.15)),false);
				if (!Added) continue;
				Faces+=Added;
				Plots.Add(P);
				FRandomStream Talus(R.GetCurrentSeed());
				const int32 Chips=Talus.RandRange(1,4);
				for (int32 J=0;J<Chips;++J)
				{
					const double Scale=Talus.FRandRange(.22f,1.61f);
					FVector Chip=P-Bank*Talus.FRandRange(2.3f,5.7f)+A.T*Talus.FRandRange(-3.4f,3.4f);
					Chip.Z=Map.Ground(Chip)-Scale*.15;
					const double H=Scale*Talus.FRandRange(.41f,.87f);
					Faces+=Block(S,Talus,Chip,Axis,Scale,Scale*.73,H,0.,Stone*.82f,true);
				}
				if (R.FRand()<.42f)
				{
					FVector Chip=P-Bank*4.+A.T*R.FRandRange(-3.f,3.f);
					Chip.Z=Map.Ground(Chip);
					const double Size=R.FRandRange(.41f,1.24f);
					Faces+=Block(S,R,Chip,Axis,Size,Size*.72,Size*.82,0.,Stone*.77f,true);
				}
			}
			// Adjacent blocks can interlock. Only exclude trees once the whole cut is built.
			for (const FVector& P : Plots) S.Reserve(P,5.6);
			if (Plots.Num()) ++Cuts;
		}
	}
	UE_LOG(LogTemp,Display,TEXT("County limestone cuts=%d triangles=%d"),Cuts,Faces);
}
