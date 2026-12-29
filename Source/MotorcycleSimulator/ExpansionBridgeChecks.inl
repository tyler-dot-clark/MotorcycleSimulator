// FFireTowerVerification, -CountyTest -SaddleCheck -MapCDrive -ExpansionBridgeChecks.
// Separate from powered laps. Pin a crossing, query the actual scene, then use
// the pawn's normal crash and recovery paths at both banks and below the span.
struct FBridgeAudit
{
	int32 Index=0,Stage=0,Wait=0,Trials=0;
	FTransform Approach;
};
FBridgeAudit BridgeAudit;

#include "ExpansionCulvertChecks.inl"

void InspectBridge(AMotorcyclePawn& Bike,const ExpansionBridge::FSpan& Span)
{
	const auto& M=FireTower::Data();
	const auto& R=*Saddle::ByRoad(Span.Road);
	const double Middle=(Span.Start+Span.Stop)*.5;
	const auto K=M.At(R.Begin+Middle);
	const FVector P(K.X,K.Y,K.Z),F(K.TX,K.TY,0.),Side(-K.TY,K.TX,0.),Up(0.,0.,1.);
	auto& World=*Bike.GetWorld();
	const FCollisionQueryParams Rays(SCENE_QUERY_STAT(BridgeGeometry),true,&Bike);
	const FCollisionQueryParams Sweeps(SCENE_QUERY_STAT(BridgeObstacle),false,&Bike);
	double Water=0.;
	Check(ExpansionBridge::WaterHeight(P,Water),TEXT("wet crossing"),Middle);
	const auto Bed=CountySurface::Query(FVector(P.X,P.Y,Water),F,{});
	const auto Top=CountySurface::Query(P,F,{});
	Check(Top.bValid && Top.Road.RoadId==R.Road && FMath::Abs(Top.Z-P.Z)<.01 &&
		Bed.bValid && !Bed.Road.bValid && Water-Bed.Z>.5 && Water-Bed.Z<.8,TEXT("layer separation"),Middle,Bed.Z);
	FTransform Pose;
	auto Sunken=Top.Road;
	Sunken.Z=Bed.Z;
	Check(!FireTower::RecoveryTarget(Bed.Road,Pose) && !FireTower::RecoveryTarget(Sunken,Pose),
		TEXT("reject submerged anchors"),Middle);
	FWheelContact Pair;
	CountySurface::FHit Front,Rear;
	const FVector Floor(P.X,P.Y,Bed.Z);
	CountySurface::Sample(Floor,F,{},Pair,Front,Rear);
	Check(Pair.Front && Pair.Rear && !Front.Road.bValid && !Rear.Road.bValid,TEXT("bed wheels"),Middle);
	CountySurface::Sample(Floor+Up*1.08,F,{},Pair,Front,Rear);
	Check(!Pair.Front && !Pair.Rear && !Front.Road.bValid && !Rear.Road.bValid,TEXT("under deck air"),Middle);
	FHitResult Hit;
	auto Ray=[&](FVector A,FVector B)
	{
		return World.LineTraceSingleByChannel(Hit,100.*A,100.*B,ECC_Visibility,Rays);
	};
	auto TraceTop=[&](FVector Q,double Height,double Station,double Lateral)
	{
		const bool Found=Ray(Q+Up*Height,Q-Up*.18);
		const bool Agrees=Found && FMath::Abs(Hit.ImpactPoint.Z*.01-Q.Z)<.01;
		if (!Agrees && Failures<5)
		{
			UE_LOG(LogTemp,Display,TEXT("ExpansionBridge trace %s at %.3f lateral %.3f wanted=%s got=%s actor=%s component=%s normal=%s"),
				*Span.Key,Station,Lateral,*Q.ToString(),*(Hit.ImpactPoint*.01).ToString(),*GetNameSafe(Hit.GetActor()),
				*GetNameSafe(Hit.GetComponent()),*Hit.ImpactNormal.ToString());
		}
		return Agrees;
	};
	Check(TraceTop(Floor,1.15,Middle,0.),TEXT("bed trace through water"),Middle);
	const bool Ceiling=Ray(Floor+Up*1.15,P);
	const double Clearance=Hit.ImpactPoint.Z*.01-Water;
	Check(Ceiling && Clearance>1.95 && Clearance<2.20,TEXT("soffit trace from below"),Middle,Clearance);
	Check(World.SweepSingleByChannel(Hit,100.*(Floor+Up*1.15),100.*P,FQuat::Identity,ECC_Pawn,
		FCollisionShape::MakeSphere(10.f),Sweeps) && Hit.Normal.Z<-.85,TEXT("underside blocks upward impact"),Middle);

	int32 Wheels=0,DeckRecoveries=0;
	double MaxStep=0.;
	for (int32 Sign:{-1,1})
	{
		for (double Joint:{Span.Start,Span.Stop})
		for (double Offset:{-2.,-.1,0.,.1,2.})
		{
			const auto A=M.At(R.Begin+Joint+Offset);
			const auto Contact=CountySurface::Query(FVector(A.X,A.Y,A.Z),F*double(Sign),{});
			const bool Valid=FireTower::RecoveryTarget(Contact.Road,Pose);
			Check(Valid,TEXT("dry joint recovery"),Joint,Offset);
			DeckRecoveries+=int32(Valid);
		}
		for (int32 Path=-3;Path<=3;++Path)
		{
			double Prior=0.;
			for (int32 I=0;I<=FMath::RoundToInt((Span.Stop-Span.Start+6.)*20.);++I)
			{
				const double D=Span.Start-3.+I*.05;
				const auto A=M.At(R.Begin+D);
				const double Cross=FMath::Abs(Path)==3 ? Path*.032 : 0.;
				const double L=Cross!=0. ? Cross*(D-Middle) :
					FMath::Abs(Path)==2 ? Path*.5*(R.HalfWidth+.25) : Path*R.HalfWidth*.48;
				FVector Q(A.X-L*A.TY,A.Y+L*A.TX,A.Z);
				const FVector Heading=FVector(A.TX-Cross*A.TY,A.TY+Cross*A.TX,0.).GetSafeNormal()*double(Sign);
				const auto Contact=CountySurface::Query(Q,Heading,{});
				Check(Contact.bValid && Contact.Road.RoadId==R.Road && FMath::Abs(Contact.Z-A.Z)<.16,
					TEXT("continuous deck or margin"),D,L);
				Q.Z=Contact.Z;
				if (I) MaxStep=FMath::Max(MaxStep,FMath::Abs(Q.Z-Prior));
				Prior=Q.Z;
				CountySurface::Sample(Q,Heading,{},Pair,Front,Rear);
				const bool Loose=Span.Key==TEXT("W14") && FMath::Abs(Path)==2;
				const auto Surface=Loose ? Kind::Gravel : Kind::Asphalt;
				const double Grip=Loose ? .66 : 1.;
				Check(Pair.Front && Pair.Rear && Front.Road.RoadId==R.Road && Rear.Road.RoadId==R.Road &&
					Front.Kind==Surface && Rear.Kind==Surface && Front.Grip==Grip && Rear.Grip==Grip,
					TEXT("paired wheel support and traction"),D,L);
				Wheels+=2;
				if (I%10==2)
					Check(TraceTop(Q,.18,D,L),
						TEXT("Chaos agrees with deck and margin"),D,L);
			}
		}
		const FVector Across=Side*double(Sign);
		FCrashBody::FSnapshot From,To;
		From.VisualRoot=FTransform(F.Rotation(),100.*(P+Up*.96));
		To=From;
		To.VisualRoot.AddToTranslation(Across*700.);
		int32 Probe=INDEX_NONE;
		Check(FCrashBody::Sweep(Bike,From,To,Hit,Probe) && Hit.GetComponent() &&
			Hit.GetComponent()->ComponentHasTag(FName(*Span.Key)) && Hit.Normal.Dot(Across)<-.25,
			TEXT("bike strikes guard"),Middle,Sign);
		// The old crossing has a post exactly at midspan.
		const FVector Sight=P+F*.65+Up*.42;
		Check(Ray(Sight,Sight+Across*7.)==(Span.Key==TEXT("W04")),TEXT("post opening or continuous wall"),Middle,Sign);
	}
	Check(MaxStep<.005,TEXT("joint step over 50 mm"),Middle,MaxStep);
	UE_LOG(LogTemp,Display,TEXT("ExpansionBridge audit %s wheelSamples=%d maxStepMm=%.3f dryRecoveries=%d deck=%.4f bed=%.4f water=%.4f clearance=%.4f failures=%d"),
		*Span.Key,Wheels,MaxStep*1000.,DeckRecoveries,Top.Z,Bed.Z,Water,Clearance,Failures);
}

#include "RoadsLotChecks.inl"

void CheckExpansionBridges(AMotorcyclePawn& Bike)
{
	auto& B=BridgeAudit;
	const auto& Spans=ExpansionBridge::Spans();
	if (Failures || ++B.Wait>4000 || !Spans.IsValidIndex(B.Index))
	{
		Check(B.Wait<=4000 && B.Index==Spans.Num() && Spans.Num()>=2,TEXT("complete creek audit"),B.Index,B.Stage);
		if (!Failures && Saddle::Roads01() && !CheckRoadsParking(Bike)) return;
		Finish();
		return;
	}
	const auto& Span=Spans[B.Index];
	const auto& R=*Saddle::ByRoad(Span.Road);
	const auto K=FireTower::Data().At(R.Begin+(Span.Start+Span.Stop)*.5);
	const FVector P(K.X,K.Y,K.Z);
	auto& Ride=Bike.TestRide();
	const bool FromEnd=B.Trials==1;
	const double Station=FromEnd ? Span.Stop+6. : Span.Start-6.;
	if (B.Stage==0)
	{
		Bike.SetActorTickEnabled(false);
		Saddle::EndSurvey();
		// The simulated jump must retain the previous bank until the pawn
		// publishes its next safe pose. Otherwise it can stall on a fresh
		// read of the last bank while the five-frame anchor check runs.
		if (!Saddle::PinCells(P,Bike.GetSafePose().GetLocation()*.01)) return;
		if (!FireTower::SpawnOn(R.Edge,Station,FromEnd ? -1 : 1,B.Approach))
		{
			Check(false,TEXT("bridge approach spawn"),Station);
			return;
		}
		Ride.Park(B.Approach);
		Bike.SetActorTickEnabled(true);
		B.Stage=1;
		return;
	}
	if (++B.Stage<6) return;
	if (B.Stage==6)
	{
		Check(Bike.GetSafePose().GetLocation().Equals(B.Approach.GetLocation(),30.),TEXT("approach anchor"),Station);
		if (Span.Key==TEXT("W15"))
		{
			InspectCulvert(Bike,Span);
			++B.Index;
			B.Stage=0;
			return;
		}
		if (B.Trials==0) InspectBridge(Bike,Span);
		FTransform Pose=B.Approach;
		if (B.Trials==2)
		{
			double Water=0.;
			if (!ExpansionBridge::WaterHeight(P,Water)) { Check(false,TEXT("missing water")); return; }
			Pose=FTransform(FVector(K.TX,K.TY,0.).Rotation(),FVector(P.X,P.Y,Water+.80)*100.);
		}
		Ride.Transfer(Pose,true,TEXT("ExpansionBridge"));
		for (int32 I=0;I<20;++I) Ride.Advance(1.f/120,FRiderCommands{},nullptr);
		Check(Ride.IsCrashed() && (B.Trials!=2 || (Ride.BodyState().bWet && Ride.BodyState().Root().GetLocation().Z<P.Z*100.-100.)),
			TEXT("bank or bed crash without lifting through deck"),Station,B.Trials);
		Bike.RequestRecovery();
		return;
	}
	if (B.Stage<10 || Bike.bRecover) return;
	Check(!Ride.IsFallen() && !Ride.IsCrashed() && !Ride.Shaft().bRunning &&
		Bike.GetActorLocation().Equals(B.Approach.GetLocation(),35.),TEXT("recovered to dry lane"),Station,B.Trials);
	UE_LOG(LogTemp,Display,TEXT("ExpansionBridge recovery %s trial=%d bank=%.2f failures=%d"),*Span.Key,B.Trials,Station,Failures);
	if (++B.Trials==3) { B.Trials=0; ++B.Index; }
	B.Stage=0;
}
