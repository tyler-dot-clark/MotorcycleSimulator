#include "CountySurface.h"
#include "FireTower.h"
#include "Algo/BinarySearch.h"
#include "CountyContact.h"
#include "MotorWorks.h"
#include "WheelDynamics.h"

namespace CountySurface
{
	// Intersect the vertical probe with a rendered shoulder triangle in plan
	// view. Only the exposed part of the fill, above the terrain, can support.
	static void Fill(FHit& Hit,FVector P,FVector A,FVector B,FVector C,double Grip)
	{
		if (P.X<FMath::Min3(A.X,B.X,C.X) || P.X>FMath::Max3(A.X,B.X,C.X) ||
			P.Y<FMath::Min3(A.Y,B.Y,C.Y) || P.Y>FMath::Max3(A.Y,B.Y,C.Y)) return;
		const FVector U=B-A,V=C-A,W=P-A;
		const FVector N=FVector::CrossProduct(U,V);
		if (FMath::Abs(N.Z)<1.e-8) return;
		const double S=(W.X*V.Y-W.Y*V.X)/N.Z;
		const double T=(U.X*W.Y-U.Y*W.X)/N.Z;
		if (S<-.00001 || T<-.00001 || S+T>1.00001) return;
		const double Z=A.Z+S*U.Z+T*V.Z;
		if (Z<=Hit.Z || Z>P.Z+.35) return;
		Hit.Z=Z;
		Hit.Normal=(N.Z<0. ? -N : N).GetSafeNormal();
		Hit.Kind=Grip>.5 ? EKind::Gravel : EKind::Grass;
		Hit.Grip=Grip;
	}

	static FHit Probe(FVector P,FVector Forward,const FCountyPosition& Last,double Roughness)
	{
		if (FireTower::Enabled()) return FireTower::Probe(P,Forward,Last);
		FHit Hit;
		if (Forward.ContainsNaN() || !County::TerrainPoint(P,Hit.Z,Hit.Normal))
		{
			Hit.Kind=EKind::Outside;
			return Hit;
		}
		const auto& Map=FCounty::Get();
		FCountyPosition Road=Map.Locate(P,Forward,Last,true);
		bool bLoose=false;
		if (Works::Sample(P,Hit.Z,Hit.Normal,Hit.Grip,bLoose))
		{
			Hit.bValid=true;
			Hit.Kind=bLoose ? EKind::Gravel : EKind::Asphalt;
			if (Road.bWorks) Hit.Road=Road;
			return Hit;
		}
		const auto& E=Map.Edges[Road.Edge];
		const double End=FMath::Min(Road.D,E.Length-Road.D);
		// Locate's 5.38 m navigation margin is narrower than the 5.50 m mesh.
		// A surface probe below a bridge must never attach to a deck overhead.
		const bool bNearStrip=End>=County::Cut-.001 && FMath::Abs(Road.Offset)<6.6;
		if ((Road.bValid || bNearStrip) && P.Z>=Road.Z-.35)
		{
			if (Road.bValid && (Road.bLot || Road.Node!=INDEX_NONE))
				return {true,Road.Z,1.,FVector::UpVector,EKind::Asphalt,Road};

			// Nearest centerline segment and rendered strip can differ on a
			// bend. The ends of a strip follow station perpendiculars.
			const auto& Knots=E.Samples;
			int32 Span=FMath::Clamp(Algo::UpperBoundBy(Knots,Road.D,&FFlintPoint::D)-1,1,Knots.Num()-3);
			if (Span>1 && (P-Knots[Span].P).Dot(Knots[Span].T)<0.) --Span;
			else if (Span<Knots.Num()-3 && (P-Knots[Span+1].P).Dot(Knots[Span+1].T)>0.) ++Span;
			const auto& A=E.Samples[Span];
			const auto& B=E.Samples[Span+1];
			const auto Point=E.At(Road.D);
			const double Side=Road.Offset<0. ? -1. : 1.;
			const double Offset=FVector::Dist2D(P,Point.P);
			const bool bTown=E.Id==TEXT("AW") || E.Id==TEXT("WG");
			const bool bLocal=E.Id==TEXT("WH") || E.Id==TEXT("LG") || E.Id==TEXT("BK");
			const double Pavement=(bLocal ? 3.36 : 3.81)+.115;
			const double D=.5*(A.D+B.D);
			const bool bDeck=E.bBridge && FMath::Abs(A.P.X+B.P.X)<108.;
			const bool bApron=E.bLot && Side>0. && D>36. && D<92.;
			const double Margin=FMath::Min(D,E.Length-D)-County::Cut;
			const double Drop=bTown || bDeck || bApron ? 0. : -.04*FMath::SmoothStep(0.,3.,Margin);
			const FVector TopA=A.P+A.R*(Side*County::HalfWidth)+FVector(0.,0.,Drop);
			const FVector TopB=B.P+B.R*(Side*County::HalfWidth)+FVector(0.,0.,Drop);
			if (Side*FVector::CrossProduct(TopB-TopA,P-TopA).Z<=0.)
			{
				// Keep the existing C1 contact and dry-grip transition on the
				// paved strip. Project the normal down the shoulder crossfall.
				EWheelSurface Material;
				CountyContact::Patch(E,Span,P,Pavement,bTown,Roughness,Hit.Z,Hit.Grip,Material);
				Hit.Kind=Material==EWheelSurface::Asphalt ? EKind::Asphalt :
					Material==EWheelSurface::Gravel ? EKind::Gravel : EKind::Grass;
				const double Cross=Offset>Pavement ? Side*Drop/(County::HalfWidth-Pavement) : 0.;
				Hit.Normal=(FVector::UpVector-E.Grade(Road.D)*Point.T-Cross*Point.R).GetSafeNormal();
				Hit.bValid=true;
				Road.Z=Hit.Z;
				Hit.Road=Road;
				return Hit;
			}
			if (!bDeck && !bApron)
			{
				const FVector FootA=County::RoadToe(A,Side),FootB=County::RoadToe(B,Side);
				// Match the diagonal chosen by CountyRoads::Pave on each side.
				const FVector U=Side>0. ? TopA : TopB, V=Side>0. ? TopB : TopA;
				const FVector W=Side>0. ? FootB : FootA, X=Side>0. ? FootA : FootB;
				const double Grip=bTown ? .66 : .40;
				Fill(Hit,P,U,V,W,Grip);
				Fill(Hit,P,U,W,X,Grip);
			}
		}

		// On the first or last segment End may be zero. Far outside the
		// network the empty grid search also returns D=0, so cull by XY too.
		const auto& Junction=Map.Nodes[Road.D<.5*E.Length ? E.A : E.B];
		if (End<110. && FVector::DistSquared2D(P,Junction.P)<110.*110.)
		{
			for (const auto& Q : County::Fillets())
			{
				if (FMath::Abs(P.X-Q.A.X)>60. || FMath::Abs(P.Y-Q.A.Y)>60.) continue;
				Fill(Hit,P,Q.A,Q.B,Q.C,.66);
				Fill(Hit,P,Q.A,Q.C,Q.D,.66);
			}
		}
		const double Width=P.Y>=1750. && P.Y<=2660. ? 600. : 108.;
		if (Hit.Z<County::WaterZ && FMath::Abs(P.X)<=Width)
			return {false,County::WaterZ,0.,FVector::UpVector,EKind::Water,{}};
		Hit.bValid=true;
		if (Hit.Kind==EKind::None)
		{
			Hit.Grip=.40;
			Hit.Kind=EKind::Grass;
		}
		return Hit;
	}

	FHit Query(FVector P,FVector Forward,const FCountyPosition& Last)
	{
		return Probe(P,Forward,Last,0.);
	}

	void Sample(FVector P,FVector Forward,const FCountyPosition& Last,
		FWheelContact& Contact,FHit& Front,FHit& Rear)
	{
		const FVector Half=Forward*(.5*WheelDynamics::WheelbaseM);
		const double Roughness=FMath::Clamp(Contact.Roughness,0.,2.);
		Front=Probe(P+Half,Forward,Last,Roughness);
		Rear=Probe(P-Half,Forward,Last,Roughness);
		Contact.CenterZ=P.Z;
		auto Wheel=[&](const FHit& H,double Expected,double& Z,double& Grip,EWheelSurface& Material)
		{
			const bool bReachable=H.bValid && FMath::Abs(H.Z-Expected)<=.25;
			Z=bReachable ? H.Z-P.Z : Expected-P.Z;
			Grip=bReachable ? H.Grip : 0.;
			Material=H.Kind==EKind::Asphalt ? EWheelSurface::Asphalt :
				H.Kind==EKind::Gravel ? EWheelSurface::Gravel : EWheelSurface::Grass;
			return bReachable;
		};
		Contact.Front=Wheel(Front,P.Z+Half.Z,Contact.FrontZ,Contact.FrontGrip,Contact.FrontSurface);
		Contact.Rear=Wheel(Rear,P.Z-Half.Z,Contact.RearZ,Contact.RearGrip,Contact.RearSurface);
		Contact.SlopeSin=Forward.Z;
		if (FireTower::Enabled() && Contact.Front && Contact.Rear)
		{
			// Use the plane through the two actual patches. A triangle normal
			// changes discretely on the inside of the hairpin and would feed
			// a spurious vertical velocity into the coupled suspension.
			const double Rise=Front.Z-Rear.Z;
			Contact.SlopeSin=Rise/FMath::Max(1.e-6,FMath::Sqrt(4.*Half.SizeSquared2D()+Rise*Rise));
		}
		else if ((Contact.Front || Contact.Rear) && (FireTower::Enabled() || Front.Kind!=EKind::Asphalt || Rear.Kind!=EKind::Asphalt ||
			Front.Road.bWorks || Rear.Road.bWorks))
		{
			const FVector N=(Contact.Front ? Front.Normal : FVector::ZeroVector)+
				(Contact.Rear ? Rear.Normal : FVector::ZeroVector);
			const double Grade=-N.Dot(Forward.GetSafeNormal2D())/FMath::Max(.01,N.Z);
			Contact.SlopeSin=Grade/FMath::Sqrt(1.+Grade*Grade);
		}
	}
}
