#include "CountyMap.h"
#include "RiderController.h"
#include "PlayerExperience.h"

#include "County.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/HUD.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "MotorcyclePawn.h"

FCountyMap::FCountyMap()
{
	const auto& Map = FCounty::Get();
	const bool bTest = FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) ||
		FParse::Param(FCommandLine::Get(),TEXT("ManualTest")) || FApp::IsUnattended();
	static const FString TestId = FGuid::NewGuid().ToString();
	const FString Folder = bTest ? FPaths::ProjectSavedDir() / TEXT("Automation/County") / TestId
		: FPaths::ProjectSavedDir() / TEXT("County");
	File = Folder / TEXT("Visited-v1.txt");
	TArray<FString> Visited;
	if (IFileManager::Get().FileExists(*File)) FFileHelper::LoadFileToStringArray(Visited,*File);
	for (const auto& E : Map.Edges)
	{
		auto& Line = Roads.AddDefaulted_GetRef();
		Line.bVisited = Visited.Contains(E.Id);
		if (Line.bVisited) ++Discovered;
		const int32 N = FMath::CeilToInt(E.Length / 40.);
		for (int32 I=0; I<=N; ++I)
		{
			const FVector2D P(E.At(E.Length * I / N).P);
			Line.Points.Add(P);
			Bounds += P;
		}
	}
}

void FCountyMap::Track(const AMotorcyclePawn& Bike)
{
	const auto& P = Bike.CountyPosition();
	if (!P.bValid || P.bLot || P.Node != INDEX_NONE || !Roads.IsValidIndex(P.Edge) ||
		Roads[P.Edge].bVisited || Bike.OffRoute())
	{
		LastRoad = INDEX_NONE;
		return;
	}
	// Require 25 m of net movement on this road. No credit for sampling a
	// junction mouth or jumping to a different spawn on the same road.
	if (P.Edge != LastRoad || Bike.GetResetCount()!=LastReset || FMath::Abs(P.D-LastD)>10.)
	{
		LastRoad = P.Edge;
		LastReset = Bike.GetResetCount();
		EntryD = P.D;
	}
	LastD = P.D;
	if (FMath::Abs(P.D-EntryD) < 25.) return;
	Roads[P.Edge].bVisited = true;
	++Discovered;
	TArray<FString> Visited;
	const auto& Map = FCounty::Get();
	for (int32 I=0; I<Roads.Num(); ++I)
		if (Roads[I].bVisited) Visited.Add(Map.Edges[I].Id);
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(File),true);
	if (!FFileHelper::SaveStringArrayToFile(Visited,*File))
		UE_LOG(LogTemp,Warning,TEXT("County map could not save visited roads"));
}

FString FCountyMap::Location(const FCountyPosition& P) const
{
	const auto& Map = FCounty::Get();
	if (Map.Nodes.IsValidIndex(P.Node)) return Map.Nodes[P.Node].Name;
	if (!Map.Edges.IsValidIndex(P.Edge)) return TEXT("Flint County");
	const auto& E = Map.Edges[P.Edge];
	return P.bLot ? Map.Nodes[E.A].Name + TEXT("  /  Parking") : E.Name;
}

int32 FCountyMap::HomeNode(const FCountyPosition& P) const
{
	const auto& Map = FCounty::Get();
	if (Map.Nodes.IsValidIndex(P.Node))
	{
		const int32 Next = Map.HomeEdge[P.Node];
		return Next == INDEX_NONE ? P.Node : Map.Edges[Next].Other(P.Node);
	}
	if (!Map.Edges.IsValidIndex(P.Edge)) return 0;
	const auto& E = Map.Edges[P.Edge];
	return P.D + Map.ToHome[E.A] <= E.Length - P.D + Map.ToHome[E.B] ? E.A : E.B;
}

void FCountyMap::Draw(AHUD& HUD, UCanvas& Canvas, const AMotorcyclePawn& Bike, bool bExpanded) const
{
	const auto* PC=Cast<ARiderController>(Bike.GetController());
	const bool Pad=PC && PC->Experience && PC->Experience->IsPad();
	const auto& P = Bike.CountyPosition();
	const auto& Map = FCounty::Get();
	if (!Map.Edges.IsValidIndex(P.Edge)) return;
	const auto& Road = Map.Edges[P.Edge];
	const bool bJunction = Map.Nodes.IsValidIndex(P.Node);
	const int32 Forward = P.Direction > 0 ? Road.B : Road.A;
	const int32 Target = bHome ? HomeNode(P) : bJunction ? P.Node : Forward;
	const double Approach = bJunction ? 0. : Target == Road.A ? P.D : Road.Length-P.D;
	const double Distance = Approach + (bHome ? Map.ToHome[bJunction ? P.Node : Target] : 0.);
	const auto& Place = Map.Nodes[Target];
	const bool bArrived = bHome && (P.Node==0 || (P.Edge==0 && P.D<=94. && !bJunction));
	const bool bBehind = bHome && !bJunction && Target != Forward;
	const auto& Nodes = Map.Nodes;
	const float Scale = bExpanded ? FMath::Min(Canvas.SizeX/1160.f,Canvas.SizeY/674.f)
		: FMath::Clamp(FMath::Min(Canvas.SizeX/1440.f,Canvas.SizeY/740.f),.75f,2.f);
	const float X = bExpanded ? (Canvas.SizeX/Scale-1120.f)*.5f : Canvas.SizeX/Scale-268.f;
	const float Y = bExpanded ? (Canvas.SizeY/Scale-630.f)*.5f : 24.f;
	const FLinearColor Panel(.008f,.017f,.028f,bExpanded ? .99f : .92f);
	const FLinearColor Field(.018f,.043f,.058f);
	const FLinearColor Grid(.034f,.082f,.102f);
	const FLinearColor Mint(.10f,.95f,.72f);
	const FLinearColor Gold(1.f,.57f,.11f);
	const FLinearColor White(.94f,.97f,1.f);
	const FLinearColor Blue(.039f,.237f,.37f);
	const FLinearColor Muted(.56f,.72f,.78f);
	const FLinearColor Quiet(.28f,.40f,.46f);
	auto Text = [&](const FString& Value,float Left,float Top,FLinearColor Ink,float Size=1.f)
	{
		HUD.DrawText(Value,Ink,(Left+X)*Scale,(Top+Y)*Scale,GEngine->GetMediumFont(),Scale*Size);
	};
	auto Rect = [&](float Left,float Top,float W,float H,FLinearColor Ink)
	{
		HUD.DrawRect(Ink,(Left+X)*Scale,(Top+Y)*Scale,W*Scale,H*Scale);
	};
	auto Line = [&](FVector2D A,FVector2D B,FLinearColor Ink,float Width)
	{
		HUD.DrawLine(float(A.X+X)*Scale,float(A.Y+Y)*Scale,float(B.X+X)*Scale,float(B.Y+Y)*Scale,Ink,Width*Scale);
	};
	const double W = bExpanded ? 800. : 215.;
	const double H = bExpanded ? 408. : 107.;
	const FVector2D Center = bExpanded ? FVector2D(424.,295.) : FVector2D(122.,86.);
	const double Zoom = FMath::Min(W/Bounds.GetSize().X,H/Bounds.GetSize().Y);
	auto Project = [&](FVector2D World) { return Center + (World-Bounds.GetCenter())*Zoom; };
	const FString Progress = FString::Printf(TEXT("%d / %d"),Discovered,Map.Edges.Num());
	if (bExpanded)
	{
		HUD.DrawRect({.002f,.008f,.013f,.63f},0,0,float(Canvas.SizeX),float(Canvas.SizeY));
		Rect(0,0,1120,630,Panel);
		Rect(0,0,1120,3,Mint);
		Text(TEXT("FLINT COUNTY"),24,20,Mint,1.55f);
		Text(FString::Printf(TEXT("FREE RIDE     /     %.1f mi     /     %s roads discovered"),Map.Length/1609.344,*Progress),246,26,Muted);
		Text(TEXT("PAUSED"),1005,24,Gold,1.1f);
		Rect(20,66,808,498,Field);
		for (double T=0.; T<800.; T+=50.) Line({24.+T,66.},{24.+T,564.},Grid,.8f);
		for (double T=0.; T<498.; T+=50.) Line({20.,66.+T},{828.,66.+T},Grid,.8f);
		Text(TEXT("N"),39,80,Muted,.95f);
		Line({44.,102.},{44.,127.},Muted,1.8f);
		Line({38.,111.},{44.,102.},Muted,1.8f);
		Line({50.,111.},{44.,102.},Muted,1.8f);
		Text(TEXT("JUNCTIONS"),852,74,Muted,.9f);
		Text(TEXT("ELEV  FT"),1028,74,Muted,.9f);
		for (int32 I=0; I<Nodes.Num(); ++I)
		{
			const float Row = 108.f+I*29.f;
			const auto& Node = Nodes[I];
			if (I==Target) Rect(844,Row-4,257,26,Grid);
			Text(Node.Id,852,Row,I==Target ? Gold : Mint);
			Text(Node.Name,884,Row,White);
			Text(FString::Printf(TEXT("%.0f"),Node.P.Z/.3048),1045,Row,Muted);
		}
		Text(Pad ? TEXT("B   Back") : TEXT("M   Back"),24,587,White,1.1f);
		Text(Pad ? (bHome ? TEXT("A   Clear route") : TEXT("A   Route to store")) : bHome ? TEXT("G   Clear route") : TEXT("G   Route to store"),180,587,bHome ? Gold : White,1.1f);
		Text(Location(P),437,587,Mint,1.1f);
	}
	else
	{
		Rect(0,0,244,218,Panel);
		Text(TEXT("FLINT COUNTY"),14,8,Mint,.96f);
		Text(Progress,170,8,White,.96f);
		Rect(14,147,216,1,Grid);
		Text(Pad ? TEXT("BACK   Map       START   Pause") : TEXT("M  Map    N  Jump    Home  Start"),14,194,Muted,.85f);
	}

	// The river carries a constant east coordinate through all four crossings.
	const FVector2D River = Project({0.,0.});
	Line({River.X,Center.Y-H*.5},{River.X,Center.Y+H*.5},Blue,bExpanded ? 9.f : 3.f);
	const FVector2D Shore = Project({-400.,1950.});
	Rect(float(Shore.X),float(Shore.Y),float(800.*Zoom),float(690.*Zoom),Blue);
	if (bExpanded)
	{
		Line({43.,546.},{74.,546.},Mint,3.f);
		Text(TEXT("Discovered"),85,537,White,.95f);
		Line({202.,546.},{233.,546.},Quiet,3.f);
		Text(TEXT("Unvisited"),244,537,White,.95f);
		Line({355.,546.},{386.,546.},Gold,4.f);
		Text(bHome ? TEXT("To store") : TEXT("Current road"),397,537,White,.95f);
		Text(TEXT("You"),745,537,White,.95f);
		Text(TEXT("Gold arrow to store"),546,537,Gold,.92f);
		Rect(727,542,9,9,White);
	}

	// Route home uses real link lengths. Only trace the remaining section of
	// the occupied road up to the suggested exit, even when returning behind.
	auto Trace = [&](int32 Index,FLinearColor Ink,float Width,int32 Exit=INDEX_NONE)
	{
		const auto& Points = Roads[Index].Points;
		const int32 End = Points.Num()-1;
		int32 First=0, Last=End;
		if (Exit!=INDEX_NONE)
		{
			const int32 At = FMath::Clamp(FMath::RoundToInt(P.D/Road.Length*End),0,End);
			if (Exit==Road.A) Last=At;
			else First=At;
		}
		for (int32 I=First; I<Last;)
		{
			const int32 Next = FMath::Min(I+(bExpanded ? 1 : 3),Last);
			Line(Project(Points[I]),Project(Points[Next]),Ink,Width);
			I=Next;
		}
	};
	for (int32 I=0; I<Roads.Num(); ++I)
		Trace(I,Roads[I].bVisited ? Mint : Quiet,bExpanded ? 2.8f : 1.5f);
	const float Weight = bExpanded ? 5.f : 2.7f;
	if (bHome)
	{
		if (!bJunction) Trace(P.Edge,Gold,Weight,Target);
		int32 Next = bJunction ? P.Node : Target;
		for (int32 I=0; I<Nodes.Num() && Map.HomeEdge[Next]!=INDEX_NONE; ++I)
		{
			const int32 Edge = Map.HomeEdge[Next];
			Trace(Edge,Gold,Weight);
			Next = Map.Edges[Edge].Other(Next);
		}
	}
	else Trace(P.Edge,Gold,Weight);

	for (int32 I=0; I<Nodes.Num(); ++I)
	{
		const FVector2D A = Project(FVector2D(Nodes[I].P));
		const float R = bExpanded ? 10.f : 2.f;
		const FLinearColor Ink = I==Target ? Gold : I==0 ? Mint : White;
		Rect(float(A.X)-R-1,float(A.Y)-R-1,2*R+2,2*R+2,Panel);
		Rect(float(A.X)-R,float(A.Y)-R,2*R,2*R,Ink);
		if (bExpanded) Text(Nodes[I].Id,float(A.X)-5,float(A.Y)-9,Panel);
	}
	const FVector2D Pos = Project(FVector2D(Bike.GetActorLocation()*.01));
	const FVector2D Front = FVector2D(Bike.GetActorForwardVector()).GetSafeNormal()*(bExpanded ? 1.6 : 1.);
	const FVector2D Side(-Front.Y,Front.X);
	for (int32 Pass=0; Pass<2; ++Pass)
	{
		for (double Sign : {-1.,1.})
			Line(Pos+Front*9.,Pos-Front*4.+Side*(Sign*6.),Pass ? White : Panel,Pass ? 3.f : 6.f);
	}
	const float InfoY = bExpanded ? 587.f : 154.f;
	const float InfoX = bExpanded ? 830.f : 14.f;
	const FString Via = bBehind ? TEXT("Turn back") : bHome ? TEXT("Via") : bJunction ? TEXT("At") : TEXT("Next");
	if (bArrived)
	{
		Text(TEXT("Valley Store"),InfoX,InfoY,Gold);
		Text(TEXT("Trading post parking"),InfoX,InfoY+18,Muted,.88f);
	}
	else if (bExpanded && !bHome)
		Text(FString::Printf(TEXT("Altitude   %.0f ft"),P.Z/.3048),InfoX,InfoY,Muted);
	else
	{
		const bool bExit = bHome && !bJunction && !bBehind && Approach<165. && Map.HomeEdge[Target]!=INDEX_NONE;
		const FString Guide = bExit ? TEXT("Take   ")+Nodes[Map.Edges[Map.HomeEdge[Target]].Other(Target)].Name
			: Via+TEXT("   ")+Place.Name;
		Text(Guide,InfoX,InfoY,bHome ? Gold : White,.95f);
		if (bHome || !bJunction)
		{
			const FString Miles = FString::Printf(TEXT("%.2f mi%s"),Distance/1609.344,bHome ? TEXT(" to store") : TEXT(""));
			Text(Miles,InfoX,InfoY+18,Muted,.88f);
		}
		else Text(TEXT("Choose a road"),InfoX,InfoY+18,Mint,.88f);
	}
}
