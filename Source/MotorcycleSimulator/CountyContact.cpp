#include "CountyContact.h"
#include "FireTower.h"
#include "County.h"
#include "CountySurface.h"
#include "MotorWorks.h"
#include "WheelDynamics.h"
#include "Algo/BinarySearch.h"

namespace CountyContact
{
	// The road mesh joins the perpendiculars at neighboring stations. Find the
	// interpolated perpendicular through P. This avoids the gaps in station that
	// a nearest-segment projection produces on the inside of a climbing bend.
	void Patch(const FCountyEdge& Road, int32 Span, FVector P, double Pavement, bool bTown,
		double Roughness, double& Height, double& Grip, EWheelSurface& Surface)
	{
		const auto& Knots=Road.Samples;
		// The axle is < 1 m from the known center station. Interior spans are ~3 m.
		if (Span>1 && (P-Knots[Span].P).Dot(Knots[Span].T)<0.) --Span;
		else if (Span<Knots.Num()-3 && (P-Knots[Span+1].P).Dot(Knots[Span+1].T)>0.) ++Span;
		const auto& A=Knots[Span];
		const auto& B=Knots[Span+1];
		const double Start=(P-A.P).Dot(A.T), End=(P-B.P).Dot(B.T);
		const double U=FMath::Clamp(Start/FMath::Max(.01,Start-End),0.,1.);
		const double D=FMath::Lerp(A.D,B.D,U);
		const double Side=(P-FMath::Lerp(A.P,B.P,U)).Dot(FMath::Lerp(A.R,B.R,U).GetSafeNormal());
		const double Offset=FMath::Abs(Side);
		// C1 vertical interpolation avoids injecting a suspension impulse at
		// every grade knot. Both ends of every road have a flat run-in.
		Height=FMath::CubicInterp(A.P.Z,.5*(B.P.Z-Knots[Span-1].P.Z),
			B.P.Z,.5*(Knots[Span+2].P.Z-A.P.Z),U);
		// Match CountyRoads::Pave. Ease the shoulder drop into the level mouths,
		// bridge deck and right-side parking aprons before their boundaries.
		const double Mouth=FMath::SmoothStep(1.,5.,FMath::Min(D,Road.Length-D)-County::Cut);
		const double Land=Road.bBridge ? FMath::SmoothStep(54.,58.,FMath::Abs(P.X)) : 1.;
		const double OutsideLot=Road.bLot && Side>0. ? FMath::SmoothStep(28.,32.,FMath::Abs(D-64.)) : 1.;
		const double Shoulder=bTown ? 0. : Mouth*Land*OutsideLot;
		const double Loose=Shoulder*FMath::SmoothStep(Pavement,Pavement+.30,Offset);
		// Dry material estimates. The outer band represents turf growing through
		// gravel (M_Verge), independent of graphics quality and texture sampling.
		const double Turf=FMath::SmoothStep(5.,County::HalfWidth,Offset);
		Grip=FMath::Lerp(1.,FMath::Lerp(.66,.40,Turf),Loose);
		Surface=Loose<.5 ? EWheelSurface::Asphalt : Turf<.5 ? EWheelSurface::Gravel : EWheelSurface::Grass;
		Height-=.04*Shoulder*FMath::Clamp((Offset-Pavement)/(County::HalfWidth-Pavement),0.,1.);

		// Fixed spatial phases give the trailing wheel the same disturbance later.
		// Synthetic long waves only, independent of speed, frame rate and direction.
		const double Wave=.48*FMath::Sin(.37*P.X+.21*P.Y)+.32*FMath::Sin(.29*P.X-.68*P.Y)
			+.20*FMath::Cos(.94*P.X+.65*P.Y);
		const double Amplitude=FMath::Lerp(.00075,FMath::Lerp(.003,.005,Turf),Loose);
		Height+=Roughness*Mouth*Land*Amplitude*Wave;
	}

	void Sample(const FCountyPosition& Center, FVector PositionM, FVector Forward, FWheelContact& Contact)
	{
		// Do not project the private deck back onto the public KL centerline.
		// Include the shared seam where one wheel can still be on the public apron.
		if (FireTower::Enabled() || Center.bWorks || (Center.bLot && Works::Inside(PositionM)))
		{
			CountySurface::FHit Front,Rear;
			const bool bFront=Contact.Front, bRear=Contact.Rear;
			CountySurface::Sample(PositionM,Forward,Center,Contact,Front,Rear);
			Contact.Front &= bFront;
			Contact.Rear &= bRear;
			return;
		}
		Contact.CenterZ=PositionM.Z;
		Contact.FrontZ=Contact.RearZ=0.;
		Contact.FrontGrip=Contact.RearGrip=1.;
		Contact.FrontSurface=Contact.RearSurface=EWheelSurface::Asphalt;
		const auto& Map=FCounty::Get();
		if (!Center.bValid || Center.Node!=INDEX_NONE || !Map.Edges.IsValidIndex(Center.Edge)) return;
		const auto& Road=Map.Edges[Center.Edge];
		const bool bLocal=Road.Id==TEXT("WH") || Road.Id==TEXT("LG") || Road.Id==TEXT("BK");
		const bool bTown=Road.Id==TEXT("AW") || Road.Id==TEXT("WG");
		const double Pavement=(bLocal ? 3.36 : 3.81)+.115;
		const int32 Span=FMath::Clamp(Algo::UpperBoundBy(Road.Samples,Center.D,&FFlintPoint::D)-1,1,Road.Samples.Num()-3);
		const FVector Half=Forward*(.5*WheelDynamics::WheelbaseM);
		const double Roughness=FMath::Clamp(double(Contact.Roughness),0.,2.);
		Patch(Road,Span,PositionM+Half,Pavement,bTown,Roughness,Contact.FrontZ,Contact.FrontGrip,Contact.FrontSurface);
		Patch(Road,Span,PositionM-Half,Pavement,bTown,Roughness,Contact.RearZ,Contact.RearGrip,Contact.RearSurface);
		Contact.FrontZ-=PositionM.Z;
		Contact.RearZ-=PositionM.Z;
	}

#if WITH_DEV_AUTOMATION_TESTS
	bool Verify()
	{
		const auto& Map=FCounty::Get();
		int32 Stations=0, Mouths=0, Lots=0, Bridges=0, Failures=0;
		double GradeError=0., JoinError=0., MaxRipple=0.;
		auto Expect=[&](bool bOk,const TCHAR* Test,const FCountyEdge& Road,double D)
		{
			if (!bOk && ++Failures<=8)
				UE_LOG(LogTemp,Error,TEXT("CountyContact %s on %s at %.3f m"),Test,*Road.Id,D);
		};
		for (int32 I=0;I<Map.Edges.Num();++I)
		{
			const auto& Road=Map.Edges[I];
			FCountyPosition Position;
			Position.Edge=I;
			Position.bValid=true;
			for (int32 K=1;K<Road.Samples.Num()-1;++K)
			{
				const auto& A=Road.Samples[K];
				Position.D=A.D;
				Position.Z=A.P.Z;
				const double Grade=Road.Grade(A.D);
				const FVector Heading=(A.T+FVector(0.,0.,Grade)).GetSafeNormal();
				FWheelContact Smooth, Along, Reverse;
				Smooth.Roughness=0.;
				Smooth.Front=false;
				Smooth.SlopeSin=Heading.Z;
				Sample(Position,A.P,Heading,Smooth);
				Sample(Position,A.P,Heading,Along);
				Sample(Position,A.P,-Heading,Reverse);
				const double Slope=(Smooth.FrontZ-Smooth.RearZ)/(WheelDynamics::WheelbaseM*Heading.Size2D());
				const double Ripple=FMath::Abs(Along.FrontZ-Smooth.FrontZ);
				MaxRipple=FMath::Max(MaxRipple,Ripple);
				GradeError=FMath::Max(GradeError,FMath::Abs(Slope-Grade));
				Expect(!Smooth.Front && Smooth.Rear && Smooth.SlopeSin==Heading.Z && Smooth.CenterZ==A.P.Z
					&& FMath::Abs(Slope-Grade)<.002 && Ripple<=.000751
					&& Along.FrontZ==Reverse.RearZ && Along.RearZ==Reverse.FrontZ
					&& Along.FrontGrip==1. && Along.RearGrip==1.,TEXT("profile"),Road,A.D);
				++Stations;
			}
			auto At=[&](FVector P,FVector T)
			{
				const auto Hit=Map.Locate(P,T,{});
				Expect(Hit.bValid && (Hit.Edge==I || Hit.Node!=INDEX_NONE),TEXT("locator"),Road,Hit.D);
				FWheelContact C;
				Sample(Hit,P,T,C);
				return C;
			};
			auto CheckJoin=[&](FVector P,FVector T,double D)
			{
				const auto L=At(P-T*.001,T);
				const auto R=At(P+T*.001,T);
				const double Step=FMath::Max(FMath::Abs(L.FrontZ-R.FrontZ),FMath::Abs(L.RearZ-R.RearZ));
				JoinError=FMath::Max(JoinError,Step);
				Expect(Step<.00005 && FMath::Abs(L.FrontGrip-R.FrontGrip)<.001 &&
					FMath::Abs(L.RearGrip-R.RearGrip)<.001,TEXT("join"),Road,D);
			};
			for (int32 Node : {Road.A,Road.B})
			{
				const auto Mouth=Road.Out(Node,County::Cut);
				CheckJoin(Mouth.P+Mouth.R*4.5,Mouth.T,Mouth.D);
				++Mouths;
			}
			if (Road.bLot)
			{
				const auto A=Road.At(64.);
				CheckJoin(A.P+A.R*5.,A.R,A.D);
				for (double D : {36.,92.})
				{
					const auto End=Road.At(D);
					CheckJoin(End.P+End.R*5.1,End.T,D);
				}
				const auto Bay=At(A.P+A.R*15.,A.T);
				Expect(Bay.FrontGrip==1. && Bay.RearGrip==1.,TEXT("apron"),Road,A.D);
				++Lots;
			}
			if (Road.bBridge)
			{
				const auto* Mid=Road.Samples.FindByPredicate([](const FFlintPoint& A){return FMath::Abs(A.P.X)<5.;});
				if (!Mid) { ++Failures; continue; }
				const auto Deck=At(Mid->P+Mid->R*4.2,Mid->T);
				Expect(Deck.FrontGrip==1. && Deck.RearGrip==1. && FMath::Abs(Deck.FrontZ)<1.e-7,TEXT("bridge"),Road,Mid->D);
				++Bridges;
			}
			if (Road.Id==TEXT("AB"))
			{
				const auto A=Road.At(180.);
				const auto Wheel=At(A.P+A.R*3.90,A.R);
				const auto Verge=At(A.P+A.R*4.63,A.R);
				Expect(Wheel.FrontSurface==EWheelSurface::Gravel && Wheel.RearSurface==EWheelSurface::Asphalt &&
					Wheel.FrontGrip<Wheel.RearGrip && Verge.FrontSurface==EWheelSurface::Grass &&
					Verge.FrontGrip<Wheel.FrontGrip && Verge.FrontZ<Wheel.FrontZ,TEXT("split grip"),Road,A.D);
				const auto First=At(A.P,A.T);
				const auto Later=At(A.P+A.T*WheelDynamics::WheelbaseM,A.T);
				Expect(FMath::Abs(First.FrontZ-Later.RearZ)<1.e-9,TEXT("trailing wheel"),Road,A.D);
				UE_LOG(LogTemp,Display,TEXT("CountyContact asphalt=%.3f gravel=%.3f verge=%.3f"),
					Wheel.RearGrip,Wheel.FrontGrip,Verge.FrontGrip);
			}
			if (Road.Id==TEXT("AW") || Road.Id==TEXT("BK"))
			{
				const auto A=Road.At(60.);
				const bool bTown=Road.Id==TEXT("AW");
				const auto C=At(A.P+A.R*(bTown ? 5.2 : 3.85),A.T);
				Expect(C.FrontSurface==(bTown ? EWheelSurface::Asphalt : EWheelSurface::Gravel),TEXT("width"),Road,A.D);
			}
		}
		UE_LOG(LogTemp,Display,TEXT("CountyContact stations=%d mouths=%d lots=%d bridges=%d maxGradeError=%.7f maxJoinMm=%.5f rippleMm=%.4f failures=%d"),
			Stations,Mouths,Lots,Bridges,GradeError,JoinError*1000.,MaxRipple*1000.,Failures);
		return Failures==0 && Stations>0 && MaxRipple>.0005 && Mouths==48 && Lots==6 && Bridges==4;
	}
#endif
}
