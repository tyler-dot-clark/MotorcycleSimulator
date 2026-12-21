// Development replay inside FCrashReview. One Advance per rendered frame,
// with recorded post-solver samples on the actual 120 Hz clock.
enum EScene { ShoreRide, BankRide, RailRide, ReturnRide, BridgeRide, TipRide,
	Inverted, Glance, Wall, EarlyReset, AirKill, GravelRide, TurfRide, Bend, Downhill, Bush, BendSide, BushSide, Driveway, BrushRail, TreeStrike, SteelStrike, Scrub, WheelPair, SceneCount };
struct FShot { const TCHAR* Name; int32 Seconds; };
static constexpr FShot Shots[]={
	{TEXT("Shore"),5},{TEXT("Bank"),5},{TEXT("Rail"),4},{TEXT("Return"),3},{TEXT("Bridge"),4},
	{TEXT("Tip"),3},{TEXT("Inverted"),3},{TEXT("Glance"),3},{TEXT("Wall"),5},
	{TEXT("Recovery"),3},{TEXT("AirKill"),3},{TEXT("Gravel"),3},{TEXT("Turf"),3},
	{TEXT("Overlook"),5},{TEXT("Slope"),7},{TEXT("Bluff"),5},{TEXT("OverlookFixed"),4},{TEXT("BluffFixed"),4},
	{TEXT("Driveway"),3},{TEXT("Brush"),3},{TEXT("Trunk"),3},{TEXT("Steel"),3},{TEXT("Scrub"),5},{TEXT("WheelPair"),5}};
#include "CrashWeight.inl"
int32 Hz=30,Scene=0,Index=0,Steps=0,First=0,Limit=Scrub;
const bool ListenRoute=Weight && FParse::Param(FCommandLine::Get(),TEXT("ImpactRoute"));
bool SawSkid=false;
double LastTime=0.;
TArray<double> Intervals;
TUniquePtr<FRiderSoundtrack> Mix;
const bool FollowToRest=Weight && FParse::Param(FCommandLine::Get(),TEXT("CrashSettle"));
const bool Film=FParse::Param(FCommandLine::Get(),TEXT("CrashFilm"));
void SeedShot(AMotorcyclePawn& B)
{
	auto& R=B.TestRide();
	FVector P=Works::P(110.,560.,.96);
	double Yaw=-90.,Speed=0.,Roll=0.,Rate=0.,Vertical=0.;
	switch (Scene)
	{
	case WheelPair: case Scrub: Speed=21.; break;
	case ShoreRide: P=FVector(50.,60.,.143584); Yaw=180.; Speed=14.; break;
	case BankRide: P=FVector(1455.,-1675.,117.623467); Yaw=FVector(-.584402,-4.965730,0.).Rotation().Yaw; Speed=13.; Roll=.1; Rate=.5; break;
	case RailRide: case Glance: case BrushRail: P=FVector(-32.,3.35,.96); Yaw=Scene!=RailRide ? 5. : 37.; Speed=14.; break;
	case ReturnRide: P.Z+=.64; Speed=10.; break;
	case BridgeRide: P=FVector(0.,0.,-2.); Yaw=90.; Speed=16.; Roll=.4; Rate=.4; Vertical=-12.; break;
	case Driveway: case TipRide: case EarlyReset: Roll=1.04; Rate=1.2; break;
	case Inverted: P.Z+=12.; Roll=3.14; break;
	case AirKill: P.Z+=18.; Speed=5.; Roll=.2; break;
	case Wall: P=Works::P(230.,616.,.96); Yaw=90.; Speed=9.; break;
	case GravelRide: P=Works::P(185.,625.,.96); Yaw=180.; Speed=10.; Roll=1.04; Rate=1.2; break;
	case TurfRide: P=Works::P(120.,560.,.96); Speed=10.; Roll=1.04; Rate=1.2; break;
	}
	double Pitch=0.;
	if (Weight) WeightStart(B,P,Yaw,Pitch,Speed,Roll);
	R.Reset(FTransform(FRotator(Pitch,Yaw,0.),100.*P));
	R.Manual.Reset();
	R.Manual.bParked=false;
	R.Speed=float(Speed);
	auto& M=R.Manual;
	M.State.Rpm=Scene==Wall ? 1700. : Scene==Driveway ? 1350. : Speed>30. ? 9000. : 4900.;
	M.State.Omega=M.State.Rpm*UE_DOUBLE_PI/30.;
	M.Wheels.Front.Omega=Speed/.295;
	M.Wheels.Rear.Omega=Speed/.31;
	M.Wheels.HeaveRate=Vertical+FMath::Sin(FMath::DegreesToRadians(Pitch))*Speed;
	if (Weight) M.Balance.State.SideMps=Scene==Downhill ? -1. : Speed>30. ? .8 : 0.;
	M.Balance.State.RollRad=Roll;
	M.Balance.State.RollRate=Rate;
	if (Scene==Inverted || Scene==AirKill) R.Transfer(B.GetActorTransform(),true,TEXT("fixture"));
	B.HeadYaw=B.HeadPitch=B.RearBlend=0.f;
	B.ViewIndex=Weight ? 0 : 1;
	++B.ResetCount;
	Steps=0;
	B.UpdateView(0.f,0.f);
	R.ManualRecorder=[this](const UAssistedRide& Ride,TConstArrayView<ERiderEvent>)
	{
		const FVector A=Ride.GetOwner()->GetActorLocation()*.01;
		const FQuat Q=Ride.GetOwner()->GetActorQuat();
		const auto& C=Ride.Crash;
		const auto& Ignition=Ride.Manual.CrashEngine;
		Trace.Appendf(TEXT("%s,%d,%.6f,%.6f,%.6f,%.7f,%.7f,%.7f,%.7f,%d,%d,%d,%u,%.3f,%d,%.4f,%.5f,%d,%.5f,%.5f,%d,%u,%u,%.6f,%.6f\n"),
			Shots[Scene].Name,++Steps,A.X,A.Y,A.Z,Q.X,Q.Y,Q.Z,Q.W,int32(C.bCrashed),int32(C.Stop),
			int32(C.bSleeping),C.EventCount,Ride.Shaft().Rpm,int32(Ride.Shaft().bRunning),Ride.Speed,Ride.Commands.Throttle,
			int32(Ignition.Stop),Ignition.OverturnSeconds,Ride.Shaft().IntakeDistress,C.SplashCount,Ride.CrashSound.Evidence,
			Ride.CrashSound.Hits.Total,C.FrontSpin,C.RearSpin);
		if (Weight) WeightStep(Ride);
		if (Scene==Scrub)
		{
			const auto& Rear=Ride.Wheels().Rear;
			const bool Locked=Rear.bContact && Rear.LoadN>120. && Rear.Surface==EWheelSurface::Asphalt && Rear.bLocked;
			SawSkid|=Locked;
			if (Steps%12==0) UE_LOG(LogTemp,Display,TEXT("ImpactScrub tick=%d speed=%.2f rearN=%.1f slip=%.3f patch=%.3f lock=%d"),
				Steps,Ride.Speed,Rear.LoadN,Rear.Slip,Rear.PatchSlip,int32(Locked));
		}
		bValid &= !A.ContainsNaN() && !Q.ContainsNaN() && C.Stop!=FCrashBody::EStop::Invalid;
		if (C.bCrashed) bValid &= Ignition.bCommitted && !Ride.Commands.Throttle && !Ride.Shaft().DriveNm && !Ride.Shaft().ClutchNm;
		if (Scene==EarlyReset && Steps>24) bValid &= !Ride.Shaft().bRunning && !Ride.Shaft().CrankSteps && !Ride.CrashSound.Hits.Total;
		if (Scene==Inverted && Steps<=60) bValid &= Ride.Shaft().bRunning==(Steps<60);
		if (Scene==AirKill) bValid &= Ride.Shaft().bRunning==(Steps<=60);
		if (Scene==TipRide && Steps<=60) bValid &= Ride.Shaft().bRunning;
	};
}
void FrameTick(UWorld& World)
{
	if (bComplete || ++Frame<10) return;
	auto* PC=World.GetFirstPlayerController();
	auto* B=PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
	if (!B) { bValid=false; bComplete=true; FPlatformMisc::RequestExit(false); return; }
	auto& R=B->TestRide();
	if (Frame==10)
	{
		B->SetActorTickEnabled(false);
		PC->GetHUD()->bShowHUD=false;
		FParse::Value(FCommandLine::Get(),TEXT("CrashHz="),Hz);
		FParse::Value(FCommandLine::Get(),TEXT("CrashFirst="),First);
		FParse::Value(FCommandLine::Get(),TEXT("CrashEnd="),Limit);
		if (Weight) { First=Bend; Limit=FollowToRest ? BendSide : ListenRoute ? SceneCount : Scrub; }
		if ((Hz!=30 && Hz!=60 && Hz!=120) || Limit>SceneCount || First<0 || First>=Limit)
		{ bComplete=true; FPlatformMisc::RequestExit(false); return; }
		Scene=First;
		if (FParse::Param(FCommandLine::Get(),TEXT("CrashMix"))) Mix=MakeUnique<FRiderSoundtrack>();
		Trace=TEXT("case,step,x,y,z,qx,qy,qz,qw,crash,stop,sleep,events,rpm,running,speed,throttle,shutdown,turnover,distress,splashes,evidence,cues,front,rear\n");
	}
	if (FScreenshotRequest::IsScreenshotRequested()) return;
	if (Scene==Limit)
	{
		if (Mix && !Mix->Ready(World,0,TEXT("End"))) return;
		if (Mix) bValid &= Mix->Finish(World);
		R.ManualRecorder=nullptr;
		if (Weight) SaveWeight();
		bValid &= FFileHelper::SaveStringToFile(Trace,*(FPaths::ProjectSavedDir()/TEXT("CrashFrames.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		Intervals.Sort();
		double Sum=0.;
		for (double X:Intervals) Sum+=X;
		if (Intervals.Num()) UE_LOG(LogTemp,Display,TEXT("CrashFrames wall n=%d meanMs=%.3f p95Ms=%.3f maxMs=%.3f"),
			Intervals.Num(),Sum/Intervals.Num(),Intervals[Intervals.Num()*95/100],Intervals.Last());
		UE_LOG(LogTemp,Display,TEXT("CrashFrames %s Hz=%d"),bValid?TEXT("PASSED"):TEXT("FAILED"),Hz);
		bComplete=true;
		FPlatformMisc::RequestExit(false);
		return;
	}
	const auto& Shot=Shots[Scene];
	if (Mix && !Mix->Ready(World,Index,Shot.Name)) return;
	const double Now=FPlatformTime::Seconds();
	if (LastTime>0.) Intervals.Add((Now-LastTime)*1000.);
	LastTime=Now;
	if (!Index) SeedShot(*B);
	const float Dt=1.f/Hz;
	float Cm=0.f;
	// Brief slate at the identical start pose for camera streaming and audio pre-roll.
	if (Index>=Hz/2)
	{
		if (Scene==EarlyReset && Index==Hz*7/10) { R.Reset(FTransform(FRotator(0.,-90.,0.),100.*Works::P(110.,560.,.96))); ++B->ResetCount; }
		FRiderCommands U;
		U.bValid=U.bSteeringValid=true;
		if (Scene==AirKill && Index==Hz) R.Manual.Kill();
		if (Scene==TipRide || Scene==EarlyReset) U.Throttle=1.f;
		if (Scene==Scrub && Steps>=120 && Steps<204)
		{
			U.FrontBrake=.55f;
			U.RearBrake=1.f;
		}
		// Audio controls only. Neither diagnostic load is sent to the solver.
		if (Scene==WheelPair && (Steps==120 || Steps==360)) R.CrashSound.ReviewWheel(Steps==360);
		Cm=R.Advance(Dt,U,nullptr);
	}
	B->UpdateView(Dt,Cm);
	if (R.Crash.bWet && R.Crash.bCrashed) bValid &= B->Helmet->GetComponentLocation().Z>100.*County::WaterZ;
	if (Mix) B->UpdateEnvironment();
	// Fixed witnesses are independent of the bike and crash orbit.
	if (Scene==BendSide || Scene==BushSide)
	{
		B->Helmet->SetWorldLocationAndRotation(WitnessEye*100.,(WitnessAim-WitnessEye).Rotation());
		B->Helmet->SetFieldOfView(68.f);
	}
	if (Scene==ShoreRide || Scene==BridgeRide)
	{
		const FVector Eye=Scene==ShoreRide ? FVector(35.,71.,-3.4) : FVector(-12.,8.,-3.);
		const FVector Aim=Scene==ShoreRide ? FVector(38.,60.,-4.8) : FVector(0.,8.,-5.6);
		B->Helmet->SetWorldLocationAndRotation(Eye*100.,(Aim-Eye).Rotation());
		B->Helmet->SetFieldOfView(67.f);
	}
	bValid &= !B->Helmet->GetComponentTransform().ContainsNaN();
	if (Film) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Crash-%s-%04d"),Shot.Name,Index),false,false);
	const int32 Duration=FollowToRest ? 30 : ListenRoute && Scene==Bend ? 24 : Shot.Seconds;
	if (++Index==Duration*Hz)
	{
		bValid &= Steps==(Duration*2-1)*60;
		if (FollowToRest)
			UE_LOG(LogTemp,Display,TEXT("Settle %s sleeping=%d speed=%.4f caps=%d"),
				Shot.Name,int32(R.Crash.bSleeping),R.Crash.Velocity.Size(),R.Crash.Exhausted);
		const auto Cause=R.Manual.CrashEngine.Stop;
		if (Scene==TipRide || Scene==Inverted || Scene==TurfRide || Scene==GravelRide) bValid &= Cause==FCrashEngine::EStop::Turnover;
		if (Scene==AirKill) bValid &= Cause==FCrashEngine::EStop::Manual;
		if (Scene==ShoreRide || Scene==BridgeRide) bValid &= Cause==FCrashEngine::EStop::Water && R.CrashSound.Splashes==1;
		if (Scene==Wall) bValid &= R.IsCrashed() && R.Shaft().bRunning && R.Shaft().Rpm>1100.;
		if (Scene==Glance || Scene==ReturnRide) bValid &= !R.IsCrashed() && R.Shaft().bRunning;
		if (Scene==Glance) bValid &= R.CrashSound.Evidence>0;
		if (Scene==ReturnRide) bValid &= !R.CrashSound.Hits.Total && !R.bDynamic;
		if (Scene==WheelPair) bValid &= R.CrashSound.Hits.Total==2 && !R.IsFallen();
		if (Scene==Scrub) bValid &= SawSkid && !R.IsFallen() && !R.Wheels().Rear.bLocked &&
			R.Wheels().Rear.bContact && FMath::Abs(R.Wheels().Rear.Slip)<.1 && !R.CrashSound.Hits.Total;
		UE_LOG(LogTemp,Display,TEXT("CrashShot %s steps=%d hits=%u crash=%d stop=%d rpm=%.1f ok=%d"),Shot.Name,Steps,
			R.Crash.EventCount,int32(R.IsCrashed()),int32(R.Crash.Stop),R.Shaft().Rpm,int32(bValid));
		Index=0;
		Scene=ListenRoute && Scene==Bend ? Scrub : Scene+1;
	}
}
