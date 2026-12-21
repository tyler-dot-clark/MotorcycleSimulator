#include "County.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "CountyClock.h"
#include "MotorcyclePawn.h"

namespace CountyDrive
{
	// Reference paths belong exclusively to the test rider. Observe actual
	// edge changes, contact and free steering during the entire manoeuvre.
	struct FPath
	{
		TArray<FVector> Line;
		TArray<int32> Edges;
		TArray<int32> Slow;
		int32 Index=0, Road=0, Approach=0;
		FTransform Start;
		double Worst=0., Seconds=0., Distance=0., Braking=0., Peak=0.;
		FRiderBuffer Events;

		void Build(const TArray<int32>& Route, bool Short, bool Evening=false)
		{
			const auto& Map=FCounty::Get();
			for (int32 I=1;I<Route.Num();++I)
			{
				const int32 From=Route[I-1], To=Route[I];
				const int32 Id=*Map.Nodes[From].Edges.FindByPredicate([&](int32 N){return Map.Edges[N].Other(From)==To;});
				const auto& E=Map.Edges[Id];
				Edges.Add(Id);
				const double Begin=I==1 ? (Short ? E.Length-72. : Evening ? 25. : 28.) : County::Cut;
				// JD station 73 faces the Fire Tower bay. Keep three metres
				// of path for the steering controller's final preview.
				const double End=I==Route.Num()-1 ? (Short ? 72. : Evening ? 76. : E.Length-26.) : E.Length-County::Cut;
				if (I==1) Start=Map.Spawn(Id,E.A==From ? Begin : E.Length-Begin,E.A==From ? 1 : -1);
				else
				{
					const auto In=Map.Edges[Edges[I-2]].Out(From,County::Cut);
					const auto Out=E.Out(From,County::Cut);
					const FVector M=Map.Nodes[From].P+1.95*(Out.R-In.R)/(1.-In.T.Dot(Out.T));
					const FVector A=Line.Last(), B=Out.P+Out.R*1.95;
					// A tangent circular arc keeps the test rider from asking for
					// impossible curvature at the apex of the Fire Tower turn.
					const double W=FMath::Sqrt(.5*(1.-In.T.Dot(Out.T)));
					const double Half=FMath::Acos(W);
					const double Ratio=Half<.001 ? 1. : Half/FMath::Sin(Half);
					const int32 Count=FMath::CeilToInt(2.*FVector::Dist(A,B)*Ratio);
					Slow.Add(Line.Num()+Count/2);
					for (int32 J=1;J<Count;++J)
					{
						const double T=double(J)/Count;
						const double L=(1.-T)*(1.-T), Mid=2.*T*(1.-T)*W;
						Line.Add((A*L+M*Mid+B*(T*T))/(L+Mid+T*T));
					}
				}
				const int32 Num=FMath::CeilToInt((End-Begin)*2.);
				for (int32 J=0;J<=Num;++J)
				{
					const auto A=E.Out(From,FMath::Lerp(Begin,End,double(J)/Num));
					Line.Add(A.P+A.R*1.95);
				}
			}
		}

		void Turnaround(int32 Edge)
		{
			const auto& Map=FCounty::Get();
			const auto& E=Map.Edges[Edge];
			Edges.Add(Edge);
			Start=Map.Spawn(Edge,25.);
			for (double D=25.;D<64.;D+=.5)
			{
				const auto A=E.At(D);
				Line.Add(A.P+A.R*(1.95+5.55*FMath::SmoothStep(35.,63.,D)));
			}
			const auto Center=E.At(64.);
			Slow.Add(Line.Num()+26);
			for (int32 I=0;I<=54;++I)
			{
				const double Angle=I*UE_DOUBLE_PI/54.;
				Line.Add(Center.P+Center.T*(8.5*FMath::Sin(Angle))+Center.R*(16.-8.5*FMath::Cos(Angle)));
			}
			for (double D=63.5;D>=42.;D-=.5)
			{
				const auto A=E.At(D);
				Line.Add(A.P+A.R*24.5);
			}
		}

		bool Drive(AMotorcyclePawn& Bike, int32 Rate, TFunctionRef<void(const FCountyPosition&)> Observe=[](const FCountyPosition&){})
		{
			auto& Ride=Bike.TestRide();
			const float Dt=1.f/Rate;
			if (!Seconds)
			{
				Ride.Reset(Start);
				FRiderCommands Arm;
				Arm.bValid=true; Arm.Sequence=1; Arm.SampleTimeSeconds=FPlatformTime::Seconds();
				Events.Accept(Arm,Arm.SampleTimeSeconds,true);
				if (!Ride.Shaft().bRunning) Events.Buttons(4,FPlatformTime::Seconds());
			}
			for (int32 Step=0;Step<Rate*70 && Index<Line.Num()-6;++Step)
			{
				const FVector P=Bike.GetActorLocation()*.01;
				while (Index<Line.Num()-1 && FVector::DistSquared2D(P,Line[Index+1])<FVector::DistSquared2D(P,Line[Index])) ++Index;
				while (Slow.IsValidIndex(Approach) && Slow[Approach]<Index-44) ++Approach;
				const double Target=Slow.IsValidIndex(Approach) && Slow[Approach]-Index<155 ? 5.9 : 13.;
				const double V=Ride.GetSpeedKmh()/3.6;
				auto Tangent=[&](int32 At)
				{
					const int32 Left=FMath::Clamp(At-3,0,Line.Num()-2), Right=FMath::Clamp(At+3,1,Line.Num()-1);
					return (Line[Right]-Line[Left]).GetSafeNormal2D();
				};
				const FVector T=Tangent(Index), R(-T.Y,T.X,0);
				const int32 Preview=Index+FMath::RoundToInt(V*1.6);
				const double K=(Tangent(Preview+8)-Tangent(Preview-8)).Dot(R)/8.;
				const double Error=(P-Line[Index]).Dot(R);
				Worst=FMath::Max(Worst,FMath::Abs(Error));
				const FVector Velocity=Bike.GetActorForwardVector()*V+Bike.GetActorRightVector()*Ride.Balance().SideMps;
				const double Acc=V*V*K-.55*Error-1.14*Velocity.Dot(R);
				FRiderCommands Input;
				Input.bValid=Input.bSteeringValid=true;
				Input.Clutch=FMath::Clamp(1.-(Seconds-1.2)/1.3,0.,1.);
				if (Seconds>=.9) Events.Buttons(2,FPlatformTime::Seconds());
				Input.Steer=FMath::Clamp(FMath::Atan(Acc/9.81)/FMath::DegreesToRadians(double(Ride.BalanceSetup().LeanDeg)),-1.,1.);
				if (Seconds>1.2) Input.Throttle=FMath::Clamp(.15+(Target-V)*.25,0.,Seconds<2.7 ? .25 : .6);
				Input.FrontBrake=FMath::Clamp((V-Target-.65)*.18,0.,.28);
				if (Input.FrontBrake>0.) Braking+=Dt;
				Distance+=Ride.Advance(Dt,Input,&Events)*.01;
				Seconds+=Dt;
				const auto& Now=Ride.CountyPose;
				Peak=FMath::Max(Peak,Now.Z);
				if (Now.Edge!=Edges[Road] && Edges.IsValidIndex(Road+1) && Now.Edge==Edges[Road+1]) ++Road;
				if (Now.Edge!=Edges[Road] || !Now.bValid || Worst>4.7 || Ride.IsBlocked() || Ride.IsFallen() ||
					!Ride.Wheels().Front.bContact || !Ride.Wheels().Rear.bContact || (Seconds>5. && V<1.) ||
					Seconds>Line.Num()*.2+8.)
				{
					UE_LOG(LogTemp,Error,TEXT("CountyTest drive failure road=%d expected=%d D=%.2f t=%.2f mph=%d gear=%d offset=%.2f blocked=%d off=%d contact=%d/%d"),
						Now.Edge,Edges[Road],Now.D,Seconds,Ride.GetDisplaySpeedMph(),Ride.GetGear(),Error,Ride.IsBlocked(),Ride.bLeftPavement,
						int32(Ride.Wheels().Front.bContact),int32(Ride.Wheels().Rear.bContact));
					return false;
				}
				Observe(Now);
			}
			return true;
		}
		bool Done() const {return Index>=Line.Num()-6 && Road==Edges.Num()-1;}
	};

	// Real pawn dynamics, batched at 60 Hz. Map the measured ride times back
	// to the same 18:00 start for station captures. Do not drive the live sky
	// from a batch or change the ordinary rider's clock.
	struct FEvening
	{
		FPath Path;
		int32 Trip=0;
		FCountyPosition Previous;

		int32 Step(AMotorcyclePawn& Bike)
		{
			const auto& Map=FCounty::Get();
			const TCHAR* Route=Trip ? TEXT("ABNJD") : TEXT("ABCJD");
			if (Path.Line.IsEmpty())
			{
				TArray<int32> Nodes;
				for (TCHAR Id:FString(Route)) Nodes.Add(Map.FindNode(*FString::Chr(Id)));
				Path.Build(Nodes,false,true);
				Bike.TestRide().Park(Path.Start);
				Previous={};
			}
			auto Report=[&](const FCountyPosition& P,const TCHAR* Mark)
			{
				const double Hour=FMath::Fmod(18.+Path.Seconds/CountyClock::HourSeconds,24.);
				UE_LOG(LogTemp,Display,TEXT("EveningRoute %s %s edge=%s D=%.2f t=%.3f hour=%.5f metres=%.1f maxError=%.2f"),
					Route,Mark,*Map.Edges[P.Edge].Id,P.D,Path.Seconds,Hour,Path.Distance,Path.Worst);
			};
			auto Sample=[&](const FCountyPosition& P)
			{
				const auto& E=Map.Edges[P.Edge];
				if (!Previous.bValid || Previous.Edge!=P.Edge) Report(P,TEXT("enter"));
				else if (P.Node!=INDEX_NONE && Previous.Node==INDEX_NONE) Report(P,TEXT("junction"));
				else if (P.Node==INDEX_NONE)
				{
					if (int32(P.D/300.)>int32(Previous.D/300.)) Report(P,TEXT("station"));
					if (E.bBridge && E.At(Previous.D).P.X<0. && E.At(P.D).P.X>=0.) Report(P,TEXT("bridge"));
					if (E.Id==TEXT("CJ") && Previous.D<556. && P.D>=556.) Report(P,TEXT("chevrons"));
				}
				Previous=P;
			};
			if (!Path.Drive(Bike,60,Sample)) return -1;
			if (!Path.Done()) return 0;
			if (Map.Edges[Previous.Edge].Id!=TEXT("JD") || FMath::Abs(Previous.D-73.)>2.) return -1;
			Report(Previous,TEXT("arrival"));
			if (++Trip==2) return 1;
			Path=FPath{};
			return 0;
		}
	};

	// The first straight on Hurricane Creek is long enough to launch on
	// the ramp in either direction, pull the clutch and brake to a stop.
	bool Hill(AMotorcyclePawn& Bike, int32 Rate, int32 Sign)
	{
		auto& Ride=Bike.TestRide();
		const auto& Map=FCounty::Get();
		const int32 Id=Map.FindEdge(TEXT("BC"));
		Ride.Reset(Map.Spawn(Id,Sign>0 ? 121. : 157.,Sign));
		const double Z=Ride.CountyPose.Z;
		FRiderBuffer Events;
		FRiderCommands Input;
		Input.bValid=Input.bSteeringValid=true;
		Input.Sequence=1;
		Input.SampleTimeSeconds=FPlatformTime::Seconds();
		Events.Accept(Input,Input.SampleTimeSeconds,true);
		Events.Buttons(2,FPlatformTime::Seconds());
		double Peak=0.;
		for (int32 I=0;I<Rate*7;++I)
		{
			const double T=double(I)/Rate;
			Input.Clutch=T>=3. ? 1.f : FMath::Clamp(1.-(T-.32)/1.8,0.,1.);
			if (T>.32 && T<3.) Input.Throttle=T<1.05 ? .25f : .54f;
			else Input.Throttle=0.f;
			Input.FrontBrake=T>3. ? .52f : 0.f;
			Input.RearBrake=T>3. ? .3f : 0.f;
			Ride.Advance(1.f/Rate,Input,&Events);
			Peak=FMath::Max(Peak,Ride.GetSpeedKmh()/3.6);
			if (Ride.IsBlocked() || Ride.IsFallen() || !Ride.Wheels().Front.bContact || !Ride.Wheels().Rear.bContact) return false;
		}
		const double Rise=Ride.CountyPose.Z-Z;
		UE_LOG(LogTemp,Display,TEXT("CountyTest hill dir=%d deltaZ=%.3f peakMps=%.2f endKmh=%.3f running=%d gear=%d"),Sign,Rise,Peak,Ride.GetSpeedKmh(),int32(Ride.Shaft().bRunning),Ride.GetGear());
		return Ride.CountyPose.Edge==Id && Rise*Sign>.2 && Peak>3. && Ride.GetSpeedKmh()==0. && Ride.Shaft().bRunning;
	}

	struct FTest
	{
		TSet<int32> DrivenEdges; // Test coverage of completed junction paths.
		FPath Soak;
		int32 Node=0, Count=0;
		double Worst=0.;
		int32 Rate=60;
		bool bLong=FParse::Param(FCommandLine::Get(),TEXT("CountySoak"));
		FTest() { FParse::Value(FCommandLine::Get(),TEXT("fps="),Rate); Rate=FMath::Clamp(Rate,30,120); }

		int32 Step(AMotorcyclePawn& Bike)
		{
			const auto& Map=FCounty::Get();
			if (Map.Nodes.IsValidIndex(Node))
			{
				if (!Node && (!Hill(Bike,Rate,1) || !Hill(Bike,Rate,-1))) return -1;
				for (int32 A : Map.Nodes[Node].Edges)
				for (int32 B : Map.Nodes[Node].Edges)
				{
					if (A==B) continue;
					FPath Turn;
					Turn.Build({Map.Edges[A].Other(Node),Node,Map.Edges[B].Other(Node)},true);
					if (!Turn.Drive(Bike,Rate) || !Turn.Done())
					{
						UE_LOG(LogTemp,Error,TEXT("CountyTest movement %s > %s"),*Map.Edges[A].Id,*Map.Edges[B].Id);
						return -1;
					}
					for (const int32 Edge:Turn.Edges) DrivenEdges.Add(Edge);
					++Count;
					Worst=FMath::Max(Worst,Turn.Worst);
				}
				++Node;
				if (Node<Map.Nodes.Num()) return 0;
				UE_LOG(LogTemp,Display,TEXT("CountyTest ridden turns=%d Hz=%d maxPathErrorM=%.3f drivenEdges=%d"),Count,Rate,Worst,DrivenEdges.Num());
				if (Count!=120 || DrivenEdges.Num()!=24 || DrivenEdges.Num()!=Map.Edges.Num()) return -1;
				int32 Lots=0;
				for (int32 I=0;I<Map.Edges.Num();++I)
				{
					if (!Map.Edges[I].bLot) continue;
					FPath Bay;
					Bay.Turnaround(I);
					if (!Bay.Drive(Bike,Rate) || !Bay.Done() || !Bike.CountyPosition().bLot ||
						Bike.CountyPosition().Direction!=-1 || Bike.GetActorForwardVector().Dot(Map.Edges[I].At(44.).T)>-.9) return -1;
					++Lots;
				}
				UE_LOG(LogTemp,Display,TEXT("CountyTest ridden parking U-turns=%d"),Lots);
				if (!bLong) return 1;
				TArray<int32> Tour;
				for (TCHAR C : FString(TEXT("ABNCBAHGFEDCNJCDJNBKEFSJDESFGHWALKBCJSEKLGWHAWGLA")))
					Tour.Add(Map.FindNode(*FString::Chr(C)));
				Soak.Build(Tour,false);
			}
			if (!Soak.Drive(Bike,Rate)) return -1;
			if (!Soak.Done()) return 0;
			UE_LOG(LogTemp,Display,TEXT("CountyTest tour legs=%d seconds=%.2f metres=%.1f maxPathErrorM=%.3f peakM=%.2f brakingS=%.1f"),
				Soak.Road+1,Soak.Seconds,Soak.Distance,Soak.Worst,Soak.Peak,Soak.Braking);
			return Soak.Seconds>3600. && Soak.Distance>99000. ? 1 : -1;
		}
	};
}

TFunction<int32(AMotorcyclePawn&)> MakeCountyDrive()
{
	if (FParse::Param(FCommandLine::Get(),TEXT("EveningRoutes")))
		return [Test=MakeShared<CountyDrive::FEvening>()](AMotorcyclePawn& Bike){return Test->Step(Bike);};
	return [Test=MakeShared<CountyDrive::FTest>()](AMotorcyclePawn& Bike){return Test->Step(Bike);};
}
#endif
