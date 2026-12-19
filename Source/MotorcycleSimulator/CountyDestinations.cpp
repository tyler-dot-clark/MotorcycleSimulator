#include "CountyDestinations.h"

#include "Components/BoxComponent.h"
#include "County.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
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
		return Result;
	}();
	return Sites;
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

	const auto& Map=FCounty::Get();
	const auto& Road=Map.Edges[Site->Edge];
	const auto Frame=Road.At(Site->StationM);
	const FVector Forward=-Frame.R;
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
