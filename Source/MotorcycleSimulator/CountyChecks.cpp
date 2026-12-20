#include "County.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "CountyDestinations.h"
#include "MotorWorks.h"
#include "MotorcyclePawn.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace CountyChecks
{
	struct FSurvey
	{
		UWorld& World;
		const FCounty& Map;
		FCollisionQueryParams Query;
		int32 Failures=0, Probes=0, Spawns=0, Lots=0, Bridges=0, Directed=0, LaneSamples=0;
		double MaxDeckError=0., MaxJoinError=0., MaxJoinDegrees=0., MaxGrade=0., Peak=0.;

		explicit FSurvey(UWorld& In) : World(In),Map(FCounty::Get()),
			Query(SCENE_QUERY_STAT(CountySurvey),false)
		{
			if (const auto* PC=World.GetFirstPlayerController())
				if (APawn* Bike=PC->GetPawn()) Query.AddIgnoredActor(Bike);
		}

		void Expect(bool bOK,const TCHAR* What,const FString& Id,double D=0.)
		{
			if (!bOK && ++Failures<=12)
			{
				UE_LOG(LogTemp,Error,TEXT("CountyTest %s at %s d=%.3f"),What,*Id,D);
			}
		}

		void Probe(FVector P,const FString& Id,double D,bool bJoin=false)
		{
			++Probes;
			FHitResult Hit;
			const FVector Center=P*100.;
			const bool bHit=World.LineTraceSingleByChannel(Hit,Center+FVector(0,0,22),
				Center-FVector(0,0,8),ECC_Visibility,Query);
			const double Error=FMath::Abs(Hit.ImpactPoint.Z-Center.Z);
			if (bHit)
			{
				MaxDeckError=FMath::Max(MaxDeckError,Error);
				if (bJoin) MaxJoinError=FMath::Max(MaxJoinError,Error);
			}
			Expect(bHit && Error<=(bJoin ? 1. : 3.),bHit ? TEXT("surface height cm") : TEXT("missing support"),Id,D);
		}

		// Test each proposed stage as a subgraph of the actual final roads.
		void Topology(int32 Count,int32 ExpectedNodes)
		{
			TSet<int32> Active;
			double Length=0.;
			for (int32 I=0;I<Count;++I)
			{
				Active.Add(Map.Edges[I].A);
				Active.Add(Map.Edges[I].B);
				Length+=Map.Edges[I].Length;
			}
			Expect(Active.Num()==ExpectedNodes,TEXT("stage node count"),TEXT("graph"),Count);
			for (int32 Closed=0;Closed<Count;++Closed)
			{
				TSet<int32> Seen;
				TArray<int32> Pending={Map.FindNode(TEXT("A"))};
				while (Pending.Num())
				{
					const int32 At=Pending.Pop(EAllowShrinking::No);
					if (Seen.Contains(At)) continue;
					Seen.Add(At);
					for (int32 E : Map.Nodes[At].Edges)
						if (E<Count && E!=Closed) Pending.Add(Map.Edges[E].Other(At));
				}
				Expect(Seen.Num()==Active.Num(),TEXT("unreachable after closure"),Map.Edges[Closed].Id);
			}
			UE_LOG(LogTemp,Display,TEXT("CountyTest topology links=%d nodes=%d cycles=%d closures=%d miles=%.3f"),
				Count,Active.Num(),Count-Active.Num()+1,Count,Length/1609.344);
		}

		void Lanes(int32 Index)
		{
			const auto& E=Map.Edges[Index];
			Bridges+=E.bBridge ? 1 : 0;
			for (int32 Dir : {-1,1})
			{
				FCountyPosition Last;
				++Directed;
				for (int32 K=1;K<E.Samples.Num()-2;++K)
				{
					const int32 I=Dir==1 ? K : E.Samples.Num()-2-K;
					const double D=.5*(E.Samples[I].D+E.Samples[I+1].D);
					const auto A=E.At(D);
					const FVector P=A.P+A.R*(1.95*Dir);
					const double Grade=E.Grade(D);
					Peak=FMath::Max(Peak,A.P.Z);
					MaxGrade=FMath::Max(MaxGrade,FMath::Abs(Grade));
					const auto Now=Map.Locate(P,A.T*Dir,Last);
					Expect(Now.bValid && Now.Edge==Index && Now.Direction==Dir && !Now.bLot &&
						Now.Node==INDEX_NONE && FMath::Abs(Now.Grade-Grade*Dir)<.002 &&
						FMath::Abs(Now.Z-A.P.Z)<.01,TEXT("lane, grade or continuity"),E.Id,D);
					Last=Now;
					++LaneSamples;
					Probe(P,E.Id,D);
					if (K%40==1)
					{
						const auto Pose=Map.Spawn(Index,D,Dir);
						const auto Q=Map.Locate(Pose.GetLocation()*.01-FVector(0,0,.96),Pose.GetRotation().GetForwardVector(),{});
						Expect(Q.bValid && Q.Edge==Index && Q.Direction==Dir && FMath::Abs(Q.Offset-1.95*Dir)<.02 &&
							FMath::Abs(FMath::Tan(FMath::DegreesToRadians(Pose.Rotator().Pitch))-Q.Grade)<.002,
							TEXT("lane spawn"),E.Id,D);
						++Spawns;
					}
				}
			}
			for (int32 At : {E.A,E.B})
			{
				const auto Mouth=E.Out(At,County::Cut);
				const auto& Node=Map.Nodes[At];
				const double Angle=FMath::RadiansToDegrees(FMath::Atan(FMath::Abs(E.Grade(Mouth.D))));
				MaxJoinDegrees=FMath::Max(MaxJoinDegrees,Angle);
				Expect(Angle<=1. && FMath::Abs(Mouth.P.Z-Node.P.Z)<=.01,TEXT("junction slope"),E.Id,Mouth.D);
				for (double Side : {-1.,1.})
				{
					const FVector Corner=Mouth.P+Mouth.R*(County::HalfWidth*Side);
					Expect(Node.Polygon.ContainsByPredicate([Corner](FVector P){ return P.Equals(Corner,.01); }),
						TEXT("missing shared vertex"),E.Id,Mouth.D);
				}
				for (double Across : {-5.34,-1.95,0.,1.95,5.34})
					for (double Along : {-.04,.04})
						Probe(Mouth.P+Mouth.T*Along+Mouth.R*Across,E.Id,Mouth.D,true);
			}
			if (!E.bLot) return;
			++Lots;
			for (double D : {37.,64.,91.})
			{
				const auto A=E.At(D);
				FCountyPosition Position;
				for (double L : {1.95,5.2,5.6,12.,23.,32.5,22.,6.,1.95})
				{
					const FVector P=A.P+A.R*L;
					Position=Map.Locate(P,A.R,Position);
					Expect(Position.bValid && Position.Edge==Index && Position.bLot==(L>5.),TEXT("apron"),E.Id,D);
					Probe(P,E.Id,D,true);
				}
				const auto Beyond=Map.Locate(A.P+A.R*34.,A.R,Position);
				if (E.Id==TEXT("KL") && D==37.) // x283, y686 in the service drive
					Expect(Beyond.bValid && Beyond.bWorks && Beyond.Edge==Index,TEXT("drive mouth"),E.Id,D);
				else Expect(!Beyond.bValid,TEXT("apron limit"),E.Id,D);
			}
		}

		// A geometric path through two right-hand lanes. Traverse the 18 m
		// mouths at 9 m/s. Sample every frame, including a stop at the apex.
		bool Turn(int32 N,int32 In,int32 Out,int32 Hz)
		{
			const auto A=Map.Edges[In].Out(N,County::Cut);
			const auto B=Map.Edges[Out].Out(N,County::Cut);
			const FVector Start=A.P-A.R*1.95, End=B.P+B.R*1.95;
			const FVector Apex=Map.Nodes[N].P+(B.R-A.R)*(1.95/(1.-A.T.Dot(B.T)));
			FCountyPosition Last;
			bool bInside=false, bExited=false;
			const int32 Steps=4*Hz;
			for (int32 I=-Hz;I<=Steps+Hz;++I)
			{
				const double T=FMath::Clamp(double(I)/Steps,0.,1.);
				const FVector U=FMath::Lerp(Start,Apex,T), V=FMath::Lerp(Apex,End,T);
				FVector P=FMath::Lerp(U,V,T);
				if (I<0) P-=A.T*(9.*I/Hz);
				if (I>Steps) P+=B.T*(9.*(I-Steps)/Hz);
				auto Now=Map.Locate(P,(V-U).GetSafeNormal(),Last);
				if (Now.Node==N)
				{
					if (Now.Edge!=In || bExited) return false;
					bInside=true;
				}
				else if (Now.Node!=INDEX_NONE) return false;
				else if (bInside)
				{
					if (Now.Edge!=Out || Now.Direction!=(N==Map.Edges[Out].A ? 1 : -1)) return false;
					bExited=true;
				}
				else if (Now.Edge!=In) return false;
				if (!Now.bValid || FMath::Abs(Now.Z-P.Z)>.01) return false;
				if (I==Steps/2)
				{
					Now=Map.Locate(P,FVector::ZeroVector,Now);
					if (!Now.bValid || Now.Node!=N || Now.Edge!=In) return false;
				}
				if (Hz==120 && I%15==7) Probe(P,Map.Nodes[N].Id,I,true);
				Last=Now;
			}
			return bInside && bExited;
		}

		// Move a few samples of CD over BC by 12 m in Z in a throwaway copy.
		// Both segments remain in their shared spatial-index cell by Hickory Rise.
		void Stacked()
		{
			FCounty Fixture=Map;
			const int32 BC=Fixture.FindEdge(TEXT("BC")), CD=Fixture.FindEdge(TEXT("CD"));
			const auto& Lower=Fixture.Edges[BC];
			const FVector P=Lower.At(Lower.Length-25.).P;
			const FVector Q=P+FVector(0,0,12.);
			auto& Upper=Fixture.Edges[CD];
			for (int32 I=1;I<=5;++I)
			{
				auto& Sample=Upper.Samples[I];
				Sample.P=Q+FVector(0.,Sample.D-25.,0.);
				Sample.T=FVector::RightVector;
				Sample.R=-FVector::ForwardVector;
			}
			const auto A=Fixture.Locate(P,FVector::ForwardVector,{});
			const auto B=Fixture.Locate(Q,FVector::RightVector,{});
			Expect(A.bValid && A.Edge==BC && B.bValid && B.Edge==CD &&
				!Fixture.Locate(.5*(P+Q),FVector::ForwardVector,{}).bValid &&
				!Fixture.Locate(Q,FVector::RightVector,A).bValid,TEXT("stacked crossing"),TEXT("BC/CD"));
		}

		void Parking()
		{
			const auto* PC=World.GetFirstPlayerController();
			auto* Rider=PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
			const auto& Sites=CountyDestinations();
			Expect(Rider && Sites.Num()==7,TEXT("seven destinations"),TEXT("registry"));
			if (!Rider || Sites.Num()!=7) return;
			const FTransform Original=Rider->GetActorTransform();
			const int32 Resets=Rider->GetResetCount();
			// Survey points from the candidate brief, independently of the paint generator.
			const FVector Expected[]={{-1135.2,29.7,0.},{4107.,210.3,199.},{269.,690.3,0.},
				{-674.2,690.3,0.},{-2636.,-550.3,0.},{1033.,2669.7,0.}};
			FTransform Pose=FTransform::Identity;
			int32 Edge=INDEX_NONE;
			TSet<int32> Approved;
			const TCHAR* PublicIds[]={TEXT("valley-store"),TEXT("fire-tower"),TEXT("canoe-landing"),
				TEXT("old-mill"),TEXT("milltown"),TEXT("lookout-dam")};
			for (int32 I=0;I<UE_ARRAY_COUNT(Expected);++I)
			{
				const auto& Site=Sites[I];
				const bool bSafe=ResolveCountyTravel(*Rider,Site.Id,Pose,Edge);
				Expect(bSafe && !Site.bWorkshop && Site.Id==PublicIds[I] && Edge==Site.Edge &&
					!Approved.Contains(Edge) && Site.Point.Equals(Expected[I],.01) &&
					Pose.GetLocation().Equals(Site.Point*100.+FVector(0,0,96),.01) &&
					Pose.GetRotation().GetForwardVector().Dot(-Map.Edges[Site.Edge].Samples[0].R)>.9999,
					TEXT("approved bay and heading"),Site.Id);
				Approved.Add(Edge);
			}
			const auto& Shop=Sites.Last();
			Expect(Approved.Num()==6 && Shop.Id==TEXT("flint-river-motor-works") && Shop.bWorkshop &&
				Shop.Edge==Sites[2].Edge && Shop.BayCount==0 && Shop.Point.Equals(FVector(230.,621.,0.),.01) &&
				ResolveCountyTravel(*Rider,Shop.Id,Pose,Edge) && Edge==Shop.Edge &&
				Pose.GetLocation().Equals(Shop.Point*100.+FVector(0,0,96),.01) &&
				Pose.GetRotation().GetForwardVector().Y<-.9999,TEXT("independent rear yard"),Shop.Id);
			for (int32 I=0;I<Works::StartCount;++I)
			{
				const auto Mark=Works::Start(I);
				Expect(ResolveWorksStart(*Rider,I,Pose) && Pose.GetLocation().Equals(Mark.GetLocation()*100.+FVector(0,0,96),.01) &&
					Pose.GetRotation().Equals(Mark.GetRotation(),.0001),TEXT("validated test start"),Shop.Id,I);
			}
			// Every node must have a path to all six lots without route-specific graph data.
			for (int32 Origin=0;Origin<Map.Nodes.Num();++Origin)
			{
				TSet<int32> Seen;
				TArray<int32> Pending={Origin};
				while (Pending.Num())
				{
					const int32 At=Pending.Pop(EAllowShrinking::No);
					if (Seen.Contains(At)) continue;
					Seen.Add(At);
					for (int32 E : Map.Nodes[At].Edges) Pending.Add(Map.Edges[E].Other(At));
				}
				for (const auto& Site : Sites)
					Expect(Seen.Contains(Map.Edges[Site.Edge].A),TEXT("unreachable lot"),Site.Id,Origin);
			}
			for (const TCHAR* Bad : {TEXT(""),TEXT("AB"),TEXT("retired-site"),TEXT("fire-tower-old")})
				Expect(!Rider->RequestTravel(Bad),TEXT("invalid ID accepted"),Bad);

			// Query a real collision object at the bay and in the exit corridor.
			auto* Blocker=World.SpawnActor<AActor>();
			Expect(Blocker!=nullptr,TEXT("blocker fixture"),TEXT("parking"));
			if (!Blocker) return;
			auto* Box=NewObject<UBoxComponent>(Blocker);
			Blocker->SetRootComponent(Box);
			Box->InitBoxExtent(FVector(35,35,35));
			Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Box->SetCollisionResponseToAllChannels(ECR_Ignore);
			Box->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
			Box->RegisterComponent();
			const auto& Site=Sites[0];
			for (double Distance : {0.,12.})
			{
				Blocker->SetActorLocation((Site.Point-Map.Edges[Site.Edge].Samples[0].R*Distance)*100.+FVector(0,0,96));
				Expect(!Rider->RequestTravel(Site.Id),TEXT("blocked travel accepted"),Site.Id,Distance);
			}
			const FTransform Held=Pose;
			const int32 HeldEdge=Edge;
			Expect(!ResolveWorksStart(*Rider,-1,Pose) && !ResolveWorksStart(*Rider,Works::StartCount,Pose) &&
				Pose.Equals(Held),TEXT("invalid start accepted"),Shop.Id);
			for (int32 I=0;I<Works::StartCount;++I)
			{
				const auto Mark=Works::Start(I);
				Blocker->SetActorLocation((Mark.GetLocation()+Mark.GetRotation().GetForwardVector()*3.)*100.+FVector(0,0,96));
				Expect(!ResolveWorksStart(*Rider,I,Pose) && Pose.Equals(Held),TEXT("obstructed launch"),Shop.Id,I);
			}
			// Includes the tight apron turn, second bend and the open gate.
			for (double D : {0.,6.,42.,Works::ExitLength()-58.05})
			{
				Blocker->SetActorLocation(Works::Exit(D).P*100.+FVector(0,0,96));
				Expect(!ResolveCountyTravel(*Rider,Shop.Id,Pose,Edge) && Edge==HeldEdge && Pose.Equals(Held) &&
					!Rider->RequestTravel(Shop.Id),TEXT("obstructed yard travel accepted"),Shop.Id,D);
			}
			Blocker->Destroy();
			Expect(!Rider->HasPendingTravel() && Rider->GetActorTransform().Equals(Original) &&
				Rider->GetResetCount()==Resets,TEXT("travel rejection changed rider"),Site.Id);
			UE_LOG(LogTemp,Display,TEXT("CountyTest parking bays=%d destinations=%d origins=%d invalid=4 blockers=2 worksStarts=%d worksBlocks=%d cumulativeFailures=%d"),
				Approved.Num(),Sites.Num(),Map.Nodes.Num(),Works::StartCount,Works::StartCount+4,Failures);
		}

		bool Run()
		{
			const double Start=FPlatformTime::Seconds();
			if (Map.Nodes.Num()!=14 || Map.Edges.Num()!=24 || Map.FindNode(TEXT("A"))<0 ||
				Map.FindEdge(TEXT("BC"))<0 || Map.FindEdge(TEXT("CD"))<0)
			{
				UE_LOG(LogTemp,Error,TEXT("CountyTest incomplete network"));
				return false;
			}
			Topology(10,9);
			Topology(13,10);
			Topology(21,13);
			Topology(24,14);
			Parking();
			for (int32 I=0;I<Map.Edges.Num();++I) Lanes(I);
			Stacked();
			for (int32 Hz : {30,60,120})
			{
				int32 Turns=0, Copper=0;
				for (int32 N=0;N<Map.Nodes.Num();++N)
				{
					const auto& Node=Map.Nodes[N];
					Expect(Node.Edges.Num()==3 || Node.Edges.Num()==4,TEXT("node degree"),Node.Id);
					for (int32 In : Node.Edges)
					for (int32 Out : Node.Edges)
					{
						if (In==Out) continue;
						const bool bPass=Turn(N,In,Out,Hz);
						if (!bPass) Expect(false,TEXT("turn"),Map.Edges[In].Id+TEXT(" to ")+Map.Edges[Out].Id,Hz);
						++Turns;
						if (In<10 && Out<10 && (Node.Id==TEXT("B") || Node.Id==TEXT("C") || Node.Id==TEXT("N"))) ++Copper;
					}
				}
				Expect(Turns==120 && Copper==14,TEXT("turn counts"),TEXT("graph"),Hz);
				UE_LOG(LogTemp,Display,TEXT("CountyTest geometric transitions Hz=%d turns=%d Copper=%d cumulativeFailures=%d"),
					Hz,Turns,Copper,Failures);
			}
			Expect(Bridges==4 && Lots==6 && Map.Length>24.*1609.344,TEXT("network scope"),TEXT("county"));
			UE_LOG(LogTemp,Display,TEXT("CountyTest geometry directed=%d laneSamples=%d spawns=%d lots=%d bridges=%d probes=%d maxDeckCm=%.4f maxSeamCm=%.4f maxSeamDeg=%.4f maxGrade=%.5f peakM=%.2f failures=%d elapsed=%.3fs"),
				Directed,LaneSamples,Spawns,Lots,Bridges,Probes,MaxDeckError,MaxJoinError,MaxJoinDegrees,
				MaxGrade,Peak,Failures,FPlatformTime::Seconds()-Start);
			return Failures==0;
		}
	};
}

bool VerifyCountyGeometry(UWorld& World)
{
	const bool bTerrain=County::VerifyTerrain();
	return CountyChecks::FSurvey(World).Run() && bTerrain;
}
#endif
