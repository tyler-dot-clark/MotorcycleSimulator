#include "PracticeGameMode.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "CountyDestinations.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "MotorWorks.h"
#include "PlayerExperience.h"
#include "RiderController.h"
#include "UnrealClient.h"

// This rider only requests control positions. No path constraints or pose
// corrections are applied after the initial condition of each exercise.
struct FWorksVerification
{
	int32 Checks=0,Failed=0,Frame=0,Phase=0,Rate=60,Count=0;
	const bool Shots=FParse::Param(FCommandLine::Get(),TEXT("WorksViews"));
	void Check(bool OK,const TCHAR* Test)
	{
		++Checks;
		if (!OK && ++Failed<20) UE_LOG(LogTemp,Error,TEXT("WorksTest failed %s"),Test);
	}
	void Finish()
	{
		UE_LOG(LogTemp,Display,TEXT("WorksTest %s checks=%d failures=%d"),Failed ? TEXT("FAILED"):TEXT("PASSED"),Checks,Failed);
		FPlatformMisc::RequestExit(false);
		Phase=-1;
	}
	void Survey(AMotorcyclePawn& Bike)
	{
		using namespace Works;
		using Kind=CountySurface::EKind;
		UWorld* World=Bike.GetWorld();
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(WorksProbe),false,&Bike);
		const FVector Up=FVector::UpVector,North(0,-1,0);
		double HeightError=0.,GradeError=0.,MaxGround=-100.;
		int32 Samples=0;
		FTransform PublicPose; int32 KL=INDEX_NONE;
		Check(ResolveCountyTravel(Bike,TEXT("canoe-landing"),PublicPose,KL),TEXT("unchanged KL support"));
		auto Row=[&](double X,double Y,double Expected=0.)
		{
			const FVector A=P(X,Y);
			const auto F=CountySurface::Query(A,North,{});
			const double Slope=F.Normal.Y/F.Normal.Z;
			GradeError=FMath::Max(GradeError,FMath::Abs(Slope-Expected));
			FHitResult Deck;
			const bool bFloor=World->LineTraceSingleByChannel(Deck,100.*A+Up*15.,100.*A-Up*15.,ECC_Visibility,Query);
			HeightError=FMath::Max(HeightError,FMath::Max(FMath::Abs(F.Z-A.Z),FMath::Abs(Deck.ImpactPoint.Z*.01-A.Z)));
			double Land=0.; FVector N;
			const bool bGround=County::TerrainPoint(A,Land,N);
			MaxGround=FMath::Max(MaxGround,Land-A.Z);
			const bool Clear=!World->OverlapBlockingTestByChannel(100.*A+Up*96.,FQuat::Identity,ECC_Pawn,
				FCollisionShape::MakeBox(FVector(26.,26.,89.)),Query);
			const bool OK=bGround && bFloor && Clear && F.bValid && F.Road.bWorks && F.Kind==Kind::Asphalt &&
				FMath::Abs(Slope-Expected)<.0002 && FMath::Abs(Deck.ImpactPoint.Z*.01-A.Z)<.006 && Land<A.Z;
			if (!OK && Failed<4) UE_LOG(LogTemp,Display,TEXT("WorksTest probe %.2f %.2f Z=%.4f contact=%.4f trace=%d %.4f clear=%d soil=%.3f slope=%.4f"),
				X,Y,A.Z,F.Z,bFloor,Deck.ImpactPoint.Z*.01,Clear,Land,Slope);
			Check(OK,TEXT("deck / collision"));
			++Samples;
		};
		for (int32 I=0;I<=60;++I)
			for (int32 J=0;J<=40;++J) Row(FMath::Lerp(PadW+.05,PadE-.05,I/60.),FMath::Lerp(PadN+.05,PadS-.05,J/40.));
		for(double Y=NorthY;Y<=SouthY;Y+=1.)
		{
			for(double D : {-4.89,0.,4.89}) Row(StraightX+D,Y);
			Row(ReturnX,Y);
		}
		for(double Y=TopY+Ease;Y<=ToeY-Ease;Y+=.5)
			for(double X : {UphillX,DownhillX}) Row(X,Y,.05);
		for(int32 I=0;I<StartCount;++I)
		{
			FTransform Pose;
			Check(ResolveWorksStart(Bike,I,Pose) && Pose.GetLocation().Equals(Start(I).GetLocation()*100.+Up*96.,.01) &&
				Pose.GetRotation().Equals(Start(I).GetRotation(),.0001),TEXT("fixed start"));
		}
		const auto Blocked=[&](FVector At)
		{
			return World->OverlapBlockingTestByChannel(100.*At+Up*96.,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeBox(FVector(37.,37.,90.)),Query);
		};
		Check(Blocked(P(230,641)) && Blocked(P(237,634)) && Blocked(P(212,634)) && !Blocked(P(230,625)),TEXT("workshop walls and opening"));
		for(double Y=GravelN+.02;Y<GravelS;Y+=.997)
			for(double X=GravelW+.02;X<GravelE;X+=.999)
			{
				const auto H=CountySurface::Query(P(X,Y),North,{});
				Check(H.bValid && H.Kind==Kind::Gravel && FMath::IsNearlyEqual(H.Grip,.66,.001),TEXT("gravel coverage"));
			}
		const double Rise=P(UphillX,TopY+Ease).Z-P(UphillX,ToeY-Ease).Z;
		Check(FMath::Abs(Rise-3.)<.001 && PadE-PadW==120. && PadS-PadN==80. &&
			ZeroY-FinishY==300. && RingRadius==20.,TEXT("measured geometry"));
		UE_LOG(LogTemp,Display,TEXT("WorksTest survey samples=%d maxSupportErrorMm=%.4f groundDeltaM=%.4f gradeError=%.7f rise60=%.4f"),Samples,HeightError*1000.,MaxGround,GradeError,Rise);
	}

	struct FCourse
	{
		TArray<FVector> Points;
		void To(FVector B)
		{
			if (Points.IsEmpty()) { Points.Add(B); return; }
			const FVector A=Points.Last();
			const int32 N=FMath::CeilToInt(FVector::Dist2D(A,B)*4.);
			for(int32 I=1;I<=N;++I) Points.Add(FMath::Lerp(A,B,double(I)/N));
		}
		void Arc(double X,double Y,double Radius,double StartDeg,double EndDeg)
		{
			const int32 N=FMath::CeilToInt(Radius*FMath::DegreesToRadians(FMath::Abs(StartDeg-EndDeg))*4.);
			for(int32 J=0;J<=N;++J)
			{
				const double Angle=FMath::DegreesToRadians(FMath::Lerp(StartDeg,EndDeg,double(J)/N));
				To(Works::P(X+Radius*FMath::Cos(Angle),Y+Radius*FMath::Sin(Angle)));
			}
		}
	};

	void Follow(AMotorcyclePawn& Bike,const TCHAR* Name,const FCourse& Course,bool bGravel=false,bool bEntry=false,bool bExit=false,bool bVerge=false)
	{
		auto& R=Bike.TestRide();
		const auto& L=Course.Points;
		const auto Heading=(L[1]-L[0]).GetSafeNormal2D();
		R.Reset(FTransform(Heading.Rotation(),L[0]*100.+FVector(0,0,96)));
		R.Manual.Reset();
		FRiderBuffer Events;
		FRiderCommands C;
		C.bValid=C.bMeasuredBars=C.bSteeringValid=true;
		C.SampleTimeSeconds=FPlatformTime::Seconds();
		C.Sequence=1;
		Events.Accept(C,C.SampleTimeSeconds,true);
		Events.Buttons(2,C.SampleTimeSeconds);
		double MaxError=0.,Travel=0.,VMax=0.,MinGrip=1.;
		int32 Index=0,Steps=0;
		bool SplitIn=false,SplitOut=false,AtYard=false,Grass=false,Back=false;
		const auto& W=R.Wheels();
		for(;Steps<Rate*600 && Index<L.Num()-3;++Steps)
		{
			const double T=double(Steps)/Rate,V=R.GetSpeedKmh()/3.6;
			const FVector Here=Bike.GetActorLocation()*.01;
			while(Index+1<L.Num() && FVector::DistSquared2D(Here,L[Index+1])<=FVector::DistSquared2D(Here,L[Index])) ++Index;
			MaxError=FMath::Max(MaxError,FVector::Dist2D(Here,L[Index]));
			const auto Look=L[FMath::Min(Index+12,L.Num()-1)]-Here;
			const double Curvature=2.*Look.Dot(Bike.GetActorRightVector())/FMath::Max(2.,Look.SizeSquared2D());
			C.BarDegrees=float(FMath::RadiansToDegrees(FMath::Atan(Curvature*WheelDynamics::WheelbaseM)));
			C.Clutch=FMath::Max(FMath::Clamp(1.-(T-.4)/1.7,0.,1.),FMath::Clamp(.39+(V-2.65)*.47,0.,1.));
			C.Throttle=T<.4 ? 0.f : float(FMath::Clamp(.10+(2.65-V)*.22,0.,.23));
			C.RearBrake=float(FMath::Clamp((V-2.8)*.36,0.,.38));
			Travel+=.01*R.Advance(1.f/Rate,C,&Events);
			VMax=FMath::Max(VMax,V);
			Bike.TrackRecovery();
			AtYard|=Bike.bWorksRecovery;
			using Kind=CountySurface::EKind;
			Grass|=R.FrontPatch.Kind==Kind::Grass && R.RearPatch.Kind==Kind::Grass;
			Back|=Grass && R.FrontPatch.Kind==Kind::Asphalt && R.RearPatch.Kind==Kind::Asphalt;
			SplitIn|=R.FrontPatch.Kind==Kind::Gravel && R.RearPatch.Kind==Kind::Asphalt;
			SplitOut|=R.FrontPatch.Kind==Kind::Asphalt && R.RearPatch.Kind==Kind::Gravel;
			MinGrip=FMath::Min(MinGrip,FMath::Min(R.FrontPatch.Grip,R.RearPatch.Grip));
			if (R.IsFallen() || R.IsBlocked() || R.IsAirborne() || R.IsStranded() || MaxError>1.75 ||
				!W.Front.bContact || !W.Rear.bContact || (V<.15 && T>5.) || (!bGravel && !bVerge && R.bLeftPavement)) break;
		}
		const bool OK=Index>=L.Num()-3 && (!bGravel || (SplitIn && SplitOut && MinGrip>.60)) &&
			!R.IsFallen() && !R.IsBlocked() && !R.IsStranded() && !R.IsAirborne() &&
			(!bEntry || (AtYard && Bike.AtMotorWorks())) && (!bExit || (AtYard && !Bike.bWorksRecovery)) && (!bVerge || Back);
		UE_LOG(LogTemp,Display,TEXT("WorksTest %s pass=%d distance=%.2f peakMps=%.3f maxError=%.3f split=%d/%d minGrip=%.3f stop=%s blocked=%d fallen=%d rpm=%.0f gear=%d"),Name,OK,Travel,VMax,MaxError,SplitIn,SplitOut,MinGrip,*Bike.GetActorLocation().ToString(),R.IsBlocked(),R.IsFallen(),R.Shaft().Rpm,R.GetGear());
		Check(OK,Name);
	}

	void Courses(AMotorcyclePawn& Bike)
	{
		using namespace Works;
		for (bool East : {false,true})
		{
			FCourse C;
			if (East)
			{
				C.To(P(296,718.05));
				C.Arc(286,712.05,6.,90.,180.);
			}
			else
			{
				C.To(P(226,721.95));
				C.Arc(268,709.95,12.,90.,0.);
			}
			C.To(P(DriveX,BendY));
			C.Arc(DriveX-BendRadius,BendY,BendRadius,0.,-90.);
			C.To(P(221,DriveY));
			Follow(Bike,East?TEXT("east-in"):TEXT("west-in"),C,false,true);
		}
		FCourse Out;
		for(double D=0.;D<ExitLength()-9.;D+=.25) Out.To(Exit(D).P);
		Out.Arc(271,709.05,9.,0.,90.);
		Out.To(P(221,718.05));
		Follow(Bike,TEXT("return-road"),Out,false,false,true);
		FCourse Bay;
		Bay.To(P(232.9,608.));
		Bay.Arc(229.9,634.,3.,0.,180.);
		Bay.To(P(226.9,597.));
		Follow(Bike,TEXT("bay-turn"),Bay);
		for(double Sign : {-1.,1.})
		{
			FCourse C;
			C.To(P(RingX+RingRadius,RingY-Sign*14.));
			C.Arc(RingX,RingY,RingRadius,0.,360.*Sign);
			C.To(P(RingX+RingRadius,RingY+Sign*12.));
			Follow(Bike,Sign>0 ? TEXT("clockwise"):TEXT("counterclockwise"),C);
		}
		FCourse Hill;
		Hill.To(Start(3).GetLocation());
		Hill.Arc((UphillX+DownhillX)*.5,CrestY,13.,180.,360.);
		Hill.To(P(DownhillX,538.));
		Follow(Bike,TEXT("grade-loop"),Hill);
		FCourse River;
		River.To(Start(2).GetLocation());
		River.Arc(StraightX+LoopRadius,NorthY,LoopRadius,180.,360.);
		River.Arc(StraightX+LoopRadius,SouthY,LoopRadius,0.,180.);
		River.To(P(StraightX,ZeroY));
		Follow(Bike,TEXT("river-loop"),River);
		FCourse Loose;
		Loose.To(Start(4).GetLocation());
		Loose.To(P(132.,625.));
		Follow(Bike,TEXT("loose"),Loose,true);
		FCourse Pad;
		Pad.To(Start(1).GetLocation());
		Pad.To(P(247.,536.));
		Follow(Bike,TEXT("creep"),Pad);
		FCourse Verge;
		Verge.To(P(251.,568.));
		Verge.Arc(265.,573.,5.,-90.,90.);
		Verge.To(P(251.,578.));
		Follow(Bike,TEXT("off-and-back"),Verge,false,false,false,true);
	}

	void Coast(AMotorcyclePawn& Bike,FVector Ground,double Yaw,double Speed,double Slope=0.)
	{
		auto& R=Bike.TestRide();
		R.Reset(FTransform(FRotator(FMath::RadiansToDegrees(FMath::Atan(Slope)),Yaw,0.),Ground*100.+FVector(0,0,96)));
		R.Manual.Reset();
		R.Manual.bParked=false;
		R.Speed=float(Speed);
		R.Manual.Wheels.Front.Omega=Speed/.295;
		R.Manual.Wheels.Rear.Omega=Speed/.31;
	}
	void Dynamics(AMotorcyclePawn& Bike)
	{
		using namespace Works;
		auto& R=Bike.TestRide();
		for(int32 I=0;I<3;++I)
		{
			const bool Straight=I==0;
			const double Sign=I==1 ? 1. : -1.;
			Coast(Bike,Straight ? P(StraightX,FinishY+20.) : P(I==1 ? UphillX:DownhillX,460.),Straight || I==1 ? -90. : 90.,
				Straight ? 26.8224 : 5.,Straight ? 0. : .05*Sign);
			FRiderCommands Input;
			Input.bValid=Input.bSteeringValid=true;
			Input.Clutch=1.f;
			double AtLine=0.,Stopped=0.,Brake=0.;
			for(int32 K=0;K<Rate*11;++K)
			{
				if (!Straight || Bike.GetActorLocation().Y*.01<=FinishY)
				{
					if (!AtLine) AtLine=R.GetSpeedKmh()/3.6;
					Brake=FMath::Min(1.,Brake+4./Rate);
					Input.FrontBrake=float(.58*Brake);
					Input.RearBrake=float(.23*Brake);
				}
				R.Advance(1.f/Rate,Input,nullptr);
				if(R.IsFallen() || R.IsAirborne() || R.IsBlocked()) break;
				if(!Stopped && R.GetSpeedKmh()<.01) Stopped=Bike.GetActorLocation().Y*.01;
			}
			const double Y=Bike.GetActorLocation().Y*.01;
			UE_LOG(LogTemp,Display,TEXT("WorksTest braking lane=%d entryMps=%.2f stopY=%.3f driftM=%.5f"),I,AtLine,Stopped,Y-Stopped);
			Check(Stopped>0. && !R.IsFallen() && FMath::Abs(Stopped-Y)<.02 &&
				(Straight ? (Y>NorthY+5. && Y<FinishY && AtLine>25.) : (Y>430. && Y<490.)),TEXT("brake and hold"));
		}
		FRiderCommands Free;
		Free.bValid=Free.bSteeringValid=true;
		Coast(Bike,P(259.,567.),0.,4.);
		bool OnGrass=false;
		for(int32 K=0;K<4*Rate;++K)
		{
			R.Advance(1.f/Rate,Free,nullptr);
			OnGrass|=R.RearPatch.Kind==CountySurface::EKind::Grass && R.FrontPatch.Kind==CountySurface::EKind::Grass;
		}
		UE_LOG(LogTemp,Display,TEXT("WorksTest edge grass=%d fallen=%d stranded=%d position=%s"),OnGrass,R.IsFallen(),R.IsStranded(),*Bike.GetActorLocation().ToString());
		Check(OnGrass && !R.IsStranded() && !R.IsFallen(),TEXT("free verge"));
		Coast(Bike,P(230.,616.),90.,9.);
		for(int32 K=0;K<6*Rate;++K) R.Advance(1.f/Rate,Free,nullptr);
		Check(R.IsCrashed() && !R.IsStranded() && Bike.AtMotorWorks(),TEXT("wall crash"));
		Bike.RequestRecovery();
	}

	void Frames(ARiderController& PC,AMotorcyclePawn& Bike)
	{
		if(FScreenshotRequest::IsScreenshotRequested()) return;
		struct FShot { const TCHAR* Id; double X,Y,Yaw; };
		static constexpr FShot Views[]={
			{TEXT("MillBridge"),190,721.95,0},{TEXT("Canoe"),298,718.05,-158},
			{TEXT("Bait"),269,703,-81},{TEXT("Drive"),280,690,-90},{TEXT("Gate"),280,670,-90},
			{TEXT("Reveal"),265,618,162},{TEXT("Apron"),239,596,115},{TEXT("Bay"),230,618,90},
			{TEXT("Lift"),221,635,-122},{TEXT("Door"),230,636,-90},{TEXT("Pad"),230,620,-90},
			{TEXT("Directions"),227,612,-159},{TEXT("Picnic"),196,639,104},
			{TEXT("Circle"),208,590,-135},{TEXT("Lane"),247,598,-90},{TEXT("Straight"),110,590,-90},
			{TEXT("Return"),131,130,90},{TEXT("Grade"),158,518,-90},{TEXT("Gravel"),196,625,180},
			{TEXT("Stop"),247,551,-90},{TEXT("Cones"),259,596,-80},
			{TEXT("Brakes"),110,330,-90},{TEXT("Runout"),110,266,-90},
			{TEXT("Turn"),110,132,-72},{TEXT("SouthTurn"),131,585,106},
			{TEXT("DriveBay"),221,616,90},{TEXT("Bend"),279,643,-109},
			{TEXT("Distant"),110,520,-90},{TEXT("Approach"),110,460,-90},
			{TEXT("Overhead"),195,590,-90},{TEXT("River"),119,340,-90}};
		const bool Extra=FParse::Param(FCommandLine::Get(),TEXT("WorksNight"));
		int32 Index=Frame/45;
		const int32 Step=Frame++%45;
		// Keep the original 21-view daylight sequence and final two aerials.
		if (!Extra && Index>=19) Index+=10;
		if(Index>=UE_ARRAY_COUNT(Views)) { Check(true,TEXT("render sequence")); return Finish(); }
		const auto& V=Views[Index];
		if(!Step)
		{
			PC.GetHUD()->bShowHUD=false;
			const FVector A=Works::P(V.X,V.Y,.96);
			if(Index>=UE_ARRAY_COUNT(Views)-2)
			{
				Bike.SetActorHiddenInGame(true);
				Bike.SetActorTickEnabled(false);
				const bool River=Index==UE_ARRAY_COUNT(Views)-1;
				auto* Cam=Bike.GetWorld()->SpawnActor<ACameraActor>();
				Cam->SetActorLocationAndRotation(100.*(A+FVector(0.,River?350.:118.,River?260.:141.)),
					FRotator(River?-36.:-51.,-90.,0.));
				Cam->GetCameraComponent()->SetFieldOfView(65.f);
				Cam->GetCameraComponent()->bConstrainAspectRatio=false;
				PC.SetViewTarget(Cam);
			}
			else
			{
				Bike.TestRide().Reset(FTransform(FRotator(0.,V.Yaw,0.),A*100.));
				Bike.SetActorTickEnabled(true);
			}
		}
		if(Step==43)
		{
			Check(Index>=UE_ARRAY_COUNT(Views)-2 || (PC.GetViewTarget()==&Bike &&
				!Bike.GetRide().IsFallen() && Bike.GetRide().GetSpeedKmh()<.01),V.Id);
			FScreenshotRequest::RequestScreenshot(FString(TEXT("Works-"))+V.Id,false,true);
		}
	}

	// Exercise the marked positions only from this replay. Use the normal
	// deferred pawn reset so held inputs still have to pass the release gate.
	bool QueueMark(AMotorcyclePawn& Bike,int32 Index)
	{
		if(!Bike.AtMotorWorks() || Bike.HasPendingTravel() ||
			!ResolveWorksStart(Bike,Index,Bike.PendingTravelPose)) return false;
		Bike.PendingTravelEdge=FCounty::Get().FindEdge(TEXT("KL"));
		Bike.PendingStation=INDEX_NONE;
		Bike.bRecover=false;
		return Bike.HasPendingTravel();
	}

	int32 TestIndex=0;
	void Tick(UWorld& World)
	{
		auto* PC=Cast<ARiderController>(World.GetFirstPlayerController());
		auto* B=PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
		if(!B || !PC->Experience || Phase<0) return;
		auto& E=*PC->Experience;
		auto& R=B->TestRide();
		PC->bReplayPadAxes=true;
		auto Send=[&](FKey K,EInputEvent Type,float V){PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Type,V,Type==IE_Axis ? 1 : 0,FInputDeviceId::CreateFromInternalId(424)));};
		auto Tap=[&](FKey K){ Send(K,IE_Pressed,1.f); Send(K,IE_Released,0.f); };
		const auto Start=EKeys::Gamepad_Special_Right,A=EKeys::Gamepad_FaceButton_Bottom,Down=EKeys::Gamepad_DPad_Down;
		auto CheckPause=[&]()
		{
			const TArray<FName> Rows={"Resume","Recover","Home","Bike","Controls","Graphics","Audio","Title","Exit"};
			Check(E.IsOpen() && E.Menu.Ids()==Rows && E.Menu.SelectedId()=="Resume",TEXT("standard pause rows and focus"));
		};
		if(Shots) { Frames(*PC,*B); return; }
		if(++Frame>240) { Check(false,TEXT("timeout")); return Finish(); }
		if(Phase==0)
		{
			if(Frame<8) return;
			FParse::Value(FCommandLine::Get(),TEXT("FPS="),Rate);
			Check(E.Enabled() && R.UsesCoupled(),TEXT("manual live play"));
			Tap(Start);
			CheckPause();
			Tap(Start);
			Survey(*B);
			Courses(*B);
			Count=B->GetResetCount();
			Dynamics(*B);
			Phase=1;
			return;
		}
		if(Phase==1)
		{
			Check(B->AtMotorWorks() && !R.IsFallen() && B->GetResetCount()==Count+1 && R.GetSpeedKmh()==0.f &&
				B->GetActorLocation().Equals(Works::Start(0).GetLocation()*100.+FVector(0,0,96),.1),TEXT("workshop crash recovery"));
			Phase=2;
		}
		if(Phase==2)
		{
			Count=B->GetResetCount();
			Send(EKeys::Gamepad_RightTriggerAxis,IE_Axis,1.f);
			Tap(Start);
			CheckPause();
			Tap(Down);
			Check(E.Menu.SelectedId()=="Recover",TEXT("recover follows resume"));
			Tap(Down);
			Check(E.Menu.SelectedId()=="Home",TEXT("home follows recover"));
			Phase=5;
			if (TestIndex==0 && Rate==60)
			{
				FScreenshotRequest::RequestScreenshot(TEXT("WorksPause"),true,true);
				return;
			}
		}
		if(Phase==5)
		{
			if(FScreenshotRequest::IsScreenshotRequested()) return;
			Tap(A);
			Check(E.Menu.IsConfirming() && !B->HasPendingTravel(),TEXT("home requests confirmation"));
			Tap(EKeys::Gamepad_FaceButton_Right);
			Check(!E.Menu.IsConfirming() && E.Menu.SelectedId()=="Home" && B->GetResetCount()==Count,TEXT("cancel stays on home"));
			if(TestIndex==Works::StartCount)
			{
				Tap(EKeys::Gamepad_DPad_Up);
				Tap(A);
				Check(!E.IsOpen() && B->bRecover && !B->HasPendingTravel(),TEXT("recover without travel"));
			}
			else
			{
				Tap(Start);
				Check(!E.IsOpen() && !B->HasPendingTravel() && !B->bRecover,TEXT("resume without relocation"));
				Check(QueueMark(*B,TestIndex),TEXT("automated marked pose"));
			}
			Phase=3;
			return;
		}
		if(Phase==3)
		{
			const auto At=Works::Start(TestIndex%Works::StartCount);
			Check(B->GetActorLocation().Equals(At.GetLocation()*100.+FVector(0,0,96),.1) &&
				B->GetActorQuat().Equals(At.GetRotation(),.001) && R.GetSpeedKmh()==0.f &&
				B->GetResetCount()==Count+1 && R.GetCommands().Throttle==0.f,TEXT("fixed start, held gas"));
			if((Frame%6)!=0) return;
			Send(EKeys::Gamepad_RightTriggerAxis,IE_Axis,0.f);
			if(++TestIndex<=Works::StartCount) {Phase=2; return;}
			Tap(EKeys::Escape);
			CheckPause();
			Tap(EKeys::Down); Tap(EKeys::Down); Tap(EKeys::Enter);
			Check(E.Menu.IsConfirming(),TEXT("keyboard home confirmation"));
			Tap(EKeys::Right); Tap(EKeys::Enter);
			Check(!E.IsOpen() && B->PendingStation==0,TEXT("confirm return to start"));
			Phase=4;
			return;
		}
		Check(!B->AtMotorWorks() && !B->bWorksRecovery && R.CountyPose.Edge==0,TEXT("return to start"));
		Finish();
	}
};

void StartWorksVerification(APracticeGameMode* Mode)
{
	auto Test=MakeShared<FWorksVerification>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,Test](UWorld* World,ELevelTick,float)
	{
		if(World==Mode->GetWorld()) Test->Tick(*World);
	});
}
#endif
