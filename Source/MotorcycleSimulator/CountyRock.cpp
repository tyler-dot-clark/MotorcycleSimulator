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

	// Build one folded sheet on the uphill side. Neighbouring beds share
	// vertices, and every step retreats into the bank. No exposed undersides.
	int32 Exposure(FFlintScene& S,const FCountyEdge& Road,double D,double Sign,
		double HalfLength,FRandomStream& R,int32 Available)
	{
		const auto& Map=FCounty::Get();
		constexpr int32 MaxBeds=6;
		const int32 Beds=R.RandRange(3,MaxBeds);
		const int32 Rows=2*Beds+3;
		const double Dip=R.FRandRange(-.036f,.036f);
		const double Phase=R.FRandRange(.1f,99.f);
		const double Setback=R.FRandRange(10.4f,11.6f);
		const FLinearColor Limestone=FMath::Lerp(FLinearColor(.171f,.178f,.187f),
			FLinearColor(.277f,.257f,.218f),R.FRand());
		// Use the same sequence of harder and softer strata throughout the cut.
		double Thickness[MaxBeds],Total=0.;
		FLinearColor Pigment[MaxBeds];
		for (int32 B=0;B<Beds;++B)
		{
			Thickness[B]=R.FRandRange(.36f,1.47f);
			Total+=Thickness[B];
			Pigment[B]=FMath::Lerp(Limestone,FLinearColor(.196f,.138f,.087f),R.FRandRange(.01f,.24f))
				*R.FRandRange(.72f,1.13f);
		}

		struct FColumn
		{
			FVector V[2*MaxBeds+3];
			FVector Along,Bank,Centre;
			float Stain;
		};
		TArray<FColumn> Cut;
		Cut.Reserve(60);
		double X=-HalfLength;
		bool bJoint=false;
		do
		{
			const auto A=Road.At(D+X);
			auto& C=Cut.AddDefaulted_GetRef();
			C.Bank=A.R*Sign;
			C.Along=A.T;
			const double Edge=FMath::SmoothStep(0.,HalfLength*.32,HalfLength-FMath::Abs(X));
			const double Flute=.68*FMath::PerlinNoise1D(float(.14*X+Phase))+
				.44*FMath::PerlinNoise1D(float(.48*X+Phase))+(bJoint ? .34 : 0.);
			const FVector Toe=A.P+C.Bank*(Setback+Flute);
			const double Ground=Map.Ground(Toe);
			const double Rise=Map.Ground(Toe+C.Bank*7.)-Ground;
			const double Relief=FMath::Clamp(.87+Rise*.89+Dip*X,1.,5.2);
			// Each cross-section fits in a 3 m disc. Include a further 1.75 m
			// allowance for the connecting triangles on curved segments.
			C.Centre=Toe+C.Bank*3.;
			if (Map.Clearance(C.Centre)<MinSetback+4.75 ||
				S.Settlement(Toe) || S.Settlement(C.Centre) || S.Settlement(Toe+C.Bank*6.)) return 0;
			if (Cut.Num()>1 && FVector::DistSquared2D(C.Centre,Cut[Cut.Num()-2].Centre)>3.5*3.5)
				return 0;
			C.Stain=bJoint ? R.FRandRange(.68f,.89f) : R.FRandRange(.89f,1.11f);
			auto Point=[&](int32 I,double Recede,double Z)
			{
				FVector P=Toe+C.Bank*Recede;
				P.Z=FMath::Lerp(Map.Ground(P)-.75,Ground+Z,Edge);
				C.V[I]=P;
			};
			Point(0,0.,-.65);
			double Height=0., SetIn=.09;
			for (int32 B=0;B<Beds;++B)
			{
				const double H=Relief*Thickness[B]/Total;
				Height+=H*(1.+.13*FMath::Sin(.87*X+B+Phase)+R.FRandRange(-.084f,.084f));
				SetIn+=R.FRandRange(.04f,.26f)*H;
				Point(2*B+1,SetIn,Height);
				// Localized shallow erosion along the contact, with occasional
				// broad ledges where a soft bed has weathered away.
				SetIn+=R.FRandRange(.021f,.14f)+(B==1 ? .23*FMath::Square(FMath::Cos(.29*X+Phase)) : 0.);
				Point(2*B+2,SetIn,Height+.032);
			}
			Point(Rows-2,SetIn+R.FRandRange(.45f,1.55f),Height+R.FRandRange(.1f,.38f));
			Point(Rows-1,6.,Map.Ground(Toe+C.Bank*6.)-Ground-.72);
			if (X>=HalfLength) break;
			bJoint=!bJoint && R.FRand()<.25f;
			X=FMath::Min(HalfLength,X+(bJoint ? R.FRandRange(.18f,.38f) : R.FRandRange(.81f,1.86f)));
		} while (true);

		int32 Faces=2*(Rows-1)*(Cut.Num()-1);
		if (Faces>Available) return 0;
		for (int32 I=1;I<Cut.Num();++I)
		{
			const auto& L=Cut[Sign>0. ? I-1 : I];
			const auto& H=Cut[Sign>0. ? I : I-1];
			for (int32 K=0;K<Rows-1;++K)
			{
				const FLinearColor Material=K>=Beds*2 ? FLinearColor(.123f,.125f,.086f) :
					Pigment[K/2]*(K%2 ? .76f : 1.f);
				const FLinearColor Tint=Material*Cut[I].Stain*R.FRandRange(.87f,1.07f);
				S.Tri(L.V[K],H.V[K],H.V[K+1],Tint);
				S.Tri(L.V[K],H.V[K+1],L.V[K+1],Tint);
			}
		}
		// Debris fans at fracture lines, with large angular slabs near the
		// face grading down to loose stones at the grass verge.
		for (int32 I=2;I<Cut.Num()-2;++I)
		{
			const auto& C=Cut[I];
			if (C.Stain>.9f && R.FRand()>.14f) continue;
			const int32 Count=R.RandRange(2,3);
			for (int32 J=0;J<Count && Faces+6*Sides<=Available;++J)
			{
				const double Radius=J==0 ? R.FRandRange(.52f,1.27f) : R.FRandRange(.12f,.48f);
				FVector P=C.V[0]-C.Bank*R.FRandRange(.1f,.9f)*(J+1)+C.Along*R.FRandRange(-1.2f,1.2f);
				P.Z=Map.Ground(P)-Radius*.094;
				const FVector Axis=C.Along.RotateAngleAxis(R.FRandRange(-59.f,59.f),FVector::UpVector);
				const double Height=Radius*R.FRandRange(.36f,.82f);
				Faces+=Block(S,R,P,Axis,Radius,Radius*.69,Height,0.,Limestone*.83f,true);
			}
		}
		for (int32 I=0;I<Cut.Num();I+=2) S.Reserve(Cut[I].Centre,3.8);
		return Faces;
	}
}

void County::BuildRock(FFlintScene& S)
{
	using namespace CountyRock;
	const bool bArt=Enhanced();
	TGuardValue<bool> Cast(S.bCastLandscapeShadows,bArt || S.bCastLandscapeShadows);
	const FCounty& Map=FCounty::Get();
	FRandomStream R(281274);
	int32 Faces=0,Cuts=0;
	auto Place=[&](const FCountyEdge& Road,double D,double Side,double HalfLength)
	{
		// Keep fracture and debris choices independent of the site survey.
		FRandomStream Detail(FMath::RoundToInt(D*100.)+int32(Road.Id[0])*99991+int32(Road.Id[1])*3019);
		const int32 Added=Exposure(S,Road,D,Side,HalfLength,Detail,Budget-Faces);
		Faces+=Added;
		if (Added) ++Cuts;
	};
	if (bArt)
	{
		// Keep the landmark cut on the right at the South Mountain bend.
		const int32 South=Map.FindEdge(TEXT("SJ"));
		if (South!=INDEX_NONE) Place(Map.Edges[South],2375.,1.,26.);
		UE_LOG(LogTemp,Display,TEXT("County South Mountain landmark triangles=%d"),Faces);
	}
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
			if (bArt)
			{
				Place(E,Station,Side,R.FRandRange(14.f,27.f));
				continue;
			}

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
