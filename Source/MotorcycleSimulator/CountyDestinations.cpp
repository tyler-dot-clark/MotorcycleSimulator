#include "CountyDestinations.h"

#include "Components/BoxComponent.h"
#include "County.h"
#include "CountySurface.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "MotorWorks.h"
#include "WheelDynamics.h"

const TArray<FCountyDestination>& CountyDestinations()
{
	static const auto Sites=[]()
	{
		const auto& Map=FCounty::Get();
		TArray<FCountyDestination> Result;
		auto Add=[&](const TCHAR* Id,const TCHAR* Link,const TCHAR* Kind,const TCHAR* Tip,double Stripe,int32 Count,int32 Bay)
		{
			const int32 Index=Map.FindEdge(Link);
			if (!Map.Edges.IsValidIndex(Index) || !Map.Edges[Index].bLot || Bay<0 || Bay>=Count) return;
			const auto& Road=Map.Edges[Index];
			const auto Frame=Road.At(FCountyDestination::StationM);
			auto& Site=Result.AddDefaulted_GetRef();
			Site.Id=Id;
			Site.EdgeId=Road.Id;
			Site.Edge=Index;
			Site.Name=Map.Nodes[Road.A].Name;
			Site.Kind=Kind;
			Site.Road=Road.Name;
			Site.Caption=Tip;
			Site.FirstStripeM=Stripe;
			Site.BayCount=Count;
			Site.BayIndex=Bay;
			Site.Point=Frame.P+Frame.T*(Stripe+(Bay+.5)*Site.SpacingM)+Frame.R*Site.OffsetM;
			Site.Forward=-Frame.R;
		};
		// Stable LB/RB order. The image filename uses the ID, never the display name.
		Add(TEXT("valley-store"),TEXT("AB"),TEXT("Trading post"),
			TEXT("Cross the red truss bridge on Winchester Pike."),-24.,4,1);
		Add(TEXT("fire-tower"),TEXT("JD"),TEXT("Scenic overlook"),
			TEXT("Descend the ridge toward High Bluff."),1.,6,2);
		Add(TEXT("canoe-landing"),TEXT("KL"),TEXT("River access"),
			TEXT("Cross the river for a short ride to Old Mill."),-21.,5,2);
		Add(TEXT("old-mill"),TEXT("LA"),TEXT("Historic mill"),
			TEXT("Follow Gristmill Lane north to Valley Store."),-21.,7,3);
		Add(TEXT("milltown"),TEXT("WH"),TEXT("Town center"),
			TEXT("Leave town on Depot Street toward Old County."),-14.4,9,4);
		Add(TEXT("lookout-dam"),TEXT("SJ"),TEXT("Reservoir"),
			TEXT("Climb South Mountain toward Fire Tower."),1.,6,2);
		const int32 KL=Map.FindEdge(TEXT("KL"));
		if (Map.Edges.IsValidIndex(KL))
		{
			const FTransform Bay=Works::Start(0);
			auto& Shop=Result.AddDefaulted_GetRef();
			Shop.Id=TEXT("flint-river-motor-works");
			Shop.Name=TEXT("Flint River Motor Works");
			Shop.Kind=TEXT("Workshop & test yard");
			Shop.Caption=TEXT("Behind Paddles & Bait. Enter by the old boat yard.");
			Shop.Edge=KL;
			Shop.EdgeId=Map.Edges[KL].Id;
			Shop.Road=Map.Edges[KL].Name;
			Shop.bWorkshop=true;
			Shop.Point=Bay.GetLocation();
			Shop.Forward=Bay.GetRotation().GetForwardVector();
		}
		return Result;
	}();
	return Sites;
}

bool ResolveWorksStart(const APawn& Rider,int32 Index,FTransform& Pose)
{
	const auto* Body=Cast<UBoxComponent>(Rider.GetRootComponent());
	UWorld* World=Rider.GetWorld();
	if (!World || !Body || Index<0 || Index>=Works::StartCount) return false;
	const auto& Map=FCounty::Get();
	const int32 KL=Map.FindEdge(TEXT("KL"));
	const auto Start=Works::Start(Index);
	const FVector Origin=Start.GetLocation(),Forward=Start.GetRotation().GetForwardVector();
	if (KL==INDEX_NONE || Start.ContainsNaN() || FMath::Abs(Forward.Z)>.001) return false;
	const FVector Half=Body->GetScaledBoxExtent();
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(WorksParking),false,&Rider);
	bool bExit=false;
	double D=0.;
	auto Fail=[&](FVector P,const TCHAR* Why,double ErrorCm=0.,const FHitResult* Hit=nullptr)
	{
		UE_LOG(LogTemp,Display,TEXT("WorksStart rejected index=%d exit=%d D=%.3f P=%s reason=%s errorCm=%.3f component=%s"),
			Index,bExit,D,*P.ToString(),Why,ErrorCm,Hit ? *GetNameSafe(Hit->GetComponent()) : TEXT("-"));
		return false;
	};
	auto Supported=[&](FVector P,FVector Direction)
	{
		// An open route must have both the wheel model's level asphalt and
		// visibility-channel deck support. The last part crosses the public lot.
		const auto Hit=CountySurface::Query(P,Direction,{});
		if (!Hit.bValid || !Hit.Road.bValid || Hit.Road.Edge!=KL || Hit.Road.Node!=INDEX_NONE ||
			Hit.Kind!=CountySurface::EKind::Asphalt || Hit.Normal.Z<.9999 || FMath::Abs(P.Z-Hit.Z)>.01)
			return Fail(P,TEXT("surface"),(Hit.Z-P.Z)*100.);
		const FVector At=P*100.,Margin(0.,0.,20.);
		FHitResult Deck;
		if (!World->LineTraceSingleByChannel(Deck,At+Margin,At-Margin,ECC_Visibility,Query))
			return Fail(P,TEXT("missing deck"));
		if (FMath::Abs(Deck.ImpactPoint.Z-At.Z)>=1. || Deck.ImpactNormal.Z<=.999)
			return Fail(P,TEXT("deck height or normal"),Deck.ImpactPoint.Z-At.Z,&Deck);
		return true;
	};
	const auto Footprint=[&](FVector P,FVector T)
	{
		if (!Supported(P,T)) return false;
		const FVector Right(-T.Y,T.X,0.);
		for (double End : {-1.,1.})
		{
			if (!Supported(P+T*(.5*WheelDynamics::WheelbaseM*End),T)) return false;
			for (double Side : {-1.,1.})
				if (!Supported(P+(End*Half.X*T+Side*Half.Y*Right)*.01,T)) return false;
		}
		return true;
	};
	const FVector Lift(0.,0.,96.);
	const FTransform Candidate(Start.GetRotation(),Origin*100.+Lift);
	const auto Bay=Map.Locate(Origin,Forward,{});
	if (!Bay.bValid || !Bay.bWorks) return Fail(Origin,TEXT("outside works"));
	if (!Footprint(Origin,Forward)) return false;
	if (World->OverlapBlockingTestByChannel(Candidate.GetLocation(),Candidate.GetRotation(),ECC_Pawn,
			FCollisionShape::MakeBox(Half),Query)) return Fail(Origin,TEXT("occupied start"));

	// Every marked start has a clear launch. In addition the apron needs a
	// continuous exit around the building and through the gate to the KL lane.
	auto ClearPath=[&](bool bToRoad)
	{
		bExit=bToRoad;
		const double Length=bExit ? Works::ExitLength() : 5.;
		FVector Prev=Origin,Heading=Forward;
		if (!(Length>0.) || !FMath::IsFinite(Length)) return false;
		const int32 Steps=FMath::CeilToInt(Length*2.);
		for (int32 I=1;I<=Steps;++I)
		{
			D=Length*I/Steps;
			const FFlintPoint At=bExit ? Works::Exit(D) : FFlintPoint{Origin+Forward*D,Forward,{},D};
			const FVector Aim=(Heading+At.T).GetSafeNormal();
			if (Aim.IsNearlyZero() || (At.P-Prev).Size()>.51) return Fail(At.P,TEXT("discontinuous path"));
			if (!Footprint(At.P,At.T)) return false;
			// A sweep keeps one orientation. Inflate by the corner motion either
			// side of the segment's mid-heading plus 1 cm for the arc sagitta.
			const double Pad=1.+Half.Size2D()*(Heading-Aim).Size();
			const auto Bounds=FCollisionShape::MakeBox(Half+FVector(Pad,Pad,0.));
			FHitResult Obstacle;
			if (World->SweepSingleByChannel(Obstacle,Prev*100.+Lift,At.P*100.+Lift,Aim.Rotation().Quaternion(),
				ECC_Pawn,Bounds,Query)) return Fail(At.P,TEXT("path blocked"),Obstacle.Distance,&Obstacle);
			Prev=At.P;
			Heading=At.T;
		}
		if (!bExit) return true;
		const auto Lane=Map.Locate(Prev,Heading,{});
		if (!Lane.bValid || Lane.bLot || Lane.Edge!=KL || FMath::Abs(Lane.Offset-1.95)>=.05)
			return Fail(Prev,TEXT("lane"),(Lane.Offset-1.95)*100.);
		return true;
	};
	if (!ClearPath(false) || (!Index && !ClearPath(true))) return false;
	Pose=Candidate;
	return true;
}

bool ResolveCountyTravel(const APawn& Rider,const FString& Id,FTransform& Pose,int32& Edge)
{
	const auto* Site=CountyDestinations().FindByPredicate([&Id](const FCountyDestination& D)
	{
		return D.Id.Equals(Id,ESearchCase::CaseSensitive);
	});
	const UBoxComponent* Body=Cast<UBoxComponent>(Rider.GetRootComponent());
	UWorld* World=Rider.GetWorld();
	if (!Site || !Body || !World) return false;
	if (Site->bWorkshop)
	{
		if (!ResolveWorksStart(Rider,0,Pose)) return false;
		Edge=Site->Edge;
		return true;
	}

	const auto& Map=FCounty::Get();
	const auto& Road=Map.Edges[Site->Edge];
	const auto Frame=Road.At(Site->StationM);
	const FVector Forward=Site->Forward;
	const FVector Half=Body->GetScaledBoxExtent();
	if (Half.Y>=Site->SpacingM*50. || Half.X>=270. || FMath::Abs(Forward.Z)>.001) return false;
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(CountyParking),false,&Rider);
	const auto Supported=[&](FVector P,bool bRequireLot)
	{
		const auto Hit=Map.Locate(P,Forward,{});
		if (!Hit.bValid || Hit.Edge!=Site->Edge || Hit.Node!=INDEX_NONE || (bRequireLot && !Hit.bLot) ||
			FMath::Abs(Hit.Grade)>.01 || FMath::Abs(P.Z-Hit.Z)>.01) return false;
		FHitResult Deck;
		const FVector At=P*100., Margin(0.,0.,20.);
		return World->LineTraceSingleByChannel(Deck,At+Margin,At-Margin,ECC_Visibility,Query) &&
			FMath::Abs(Deck.ImpactPoint.Z-At.Z)<1. && Deck.ImpactNormal.Z>.999;
	};
	// Probe the actual axle spacing, all four corners and the way to the near lane.
	if (!Supported(Site->Point,true)) return false;
	for (double End : {-1.,1.})
	{
		if (!Supported(Site->Point+Forward*(.5*WheelDynamics::WheelbaseM*End),true)) return false;
		for (double Side : {-1.,1.})
			if (!Supported(Site->Point+(Forward*(End*Half.X)+Frame.T*(Side*Half.Y))*.01,true)) return false;
	}
	const double ExitM=Site->OffsetM-1.95;
	for (int32 Step=1;Step<=14;++Step)
		if (!Supported(Site->Point+Forward*(ExitM*Step/14.),false)) return false;

	// Support is visibility-only. The full upright body must clear actual blockers
	// both at the bay and along the entire straight path out of the parking area.
	const FQuat Facing=Forward.Rotation().Quaternion();
	const FVector Center=Site->Point*100.+FVector(0,0,96);
	const FCollisionShape Shape=FCollisionShape::MakeBox(Half);
	if (World->OverlapBlockingTestByChannel(Center,Facing,ECC_Pawn,Shape,Query) ||
		World->SweepTestByChannel(Center,Center+Forward*(100.*ExitM),Facing,ECC_Pawn,Shape,Query)) return false;
	Pose=FTransform(Facing,Center);
	Edge=Site->Edge;
	return true;
}
