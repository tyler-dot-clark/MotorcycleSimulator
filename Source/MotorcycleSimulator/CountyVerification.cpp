#include "County.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "BikeVisuals.h"
#include "CountyContact.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CountyMap.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "InputKeyEventArgs.h"
#include "MotorcyclePawn.h"
#include "PracticeGameMode.h"
#include "RiderController.h"
#include "SCountyGraphics.h"
#include "UnrealClient.h"

bool VerifyCountyGeometry(UWorld& World);
bool VerifySteering18();
bool VerifyRoad18();
bool VerifyDynamics19();
bool VerifyReliability20();
bool VerifyTrail19();
TFunction<int32(AMotorcyclePawn&)> MakeCountyDrive();

namespace CountyTest
{
	struct FRun
	{
		bool bViews=FParse::Param(FCommandLine::Get(),TEXT("CountyViews"));
		bool bGraphics=FParse::Param(FCommandLine::Get(),TEXT("CountyGraphicsTest"));
		TWeakObjectPtr<AMotorcyclePawn> TestBike;
		FTransform Original;
		int32 KnownRoads=0;
		CountyGraphics::FSettings Initial;
		bool bDistance=FParse::Param(FCommandLine::Get(),TEXT("CountyDistanceViews"));
		bool bTerrainViews=bDistance || FParse::Param(FCommandLine::Get(),TEXT("CountyTerrainViews"));
		FString TerrainPrefix;
		int32 TerrainFrames=0;
		double TerrainWait=.4;
		int32 Phase=0;
		int32 Resets=0;
		bool bReleased=false;
		double Time=0.;
		bool bDone=false;
		TFunction<int32(AMotorcyclePawn&)> Drive;
		bool bProfile=FParse::Param(FCommandLine::Get(),TEXT("CountyProfile"));
		int32 Pass=0;
		double Clock=0., LastFrame=0., Worst=0.;
		float NormalPull=0.f;
		bool bPitchView=FParse::Param(FCommandLine::Get(),TEXT("PitchView"));
		// Camera and terrain sequences also pass through phase 43.
		// Only a pitch capture or the completed controls exercise enters this replay.
		bool bPitchRun=bPitchView;
		double PeakGap=0., ReleaseTime=0.;
		bool bCaptured=false;
		TArray<double> Frames;

		void Finish(const TCHAR* Error=nullptr)
		{
			bDone=true;
			if (Error)
			{
				UE_LOG(LogTemp,Error,TEXT("CountyTest FAILED phase=%d %s"),Phase,Error);
			}
			else
			{
				UE_LOG(LogTemp,Display,TEXT("CountyTest PASSED"));
			}
			FPlatformMisc::RequestExitWithStatus(false,Error ? 1 : 0);
		}

		void TerrainView(ARiderController& PC,AMotorcyclePawn& Bike)
		{
			// Negative stations count back from the far junction. Look through the
			// possessed helmet, holding the chassis still once both wheels settle.
			struct FSite { const TCHAR* Edge; double Station; bool bTower=false; int32 Direction=1; double Look=0.; };
			static constexpr FSite DistanceSites[]={
				{TEXT("CJ"),-128.}, {TEXT("CJ"),-98.}, {TEXT("CJ"),-73.},
				{TEXT("NJ"),-190.,false,-1,39.}, {TEXT("NJ"),-340.,false,-1,66.},
				{TEXT("SF"),-772.,false,1,-36.}, {TEXT("SF"),-740.,false,1,-36.},
				{TEXT("AB"),1075.}, {TEXT("SJ"),64.}, {TEXT("JD"),128.,false,-1},
				{TEXT("BN"),-128.}, {TEXT("NJ"),-1260.,false,-1,65.},
				{TEXT("SJ"),-128.}, {TEXT("NJ"),-128.},
				{TEXT("NJ"),-29.,false,-1,38.}, {TEXT("NJ"),-71.,false,-1,57.},
				{TEXT("WG"),-724.,false,1,-75.}, {TEXT("FG"),315.,false,1,80.},
				{TEXT("GH"),724.,false,-1,-83.}
			};
			static constexpr FSite Sites[]={
				{TEXT("JD"),58.,true}, // directly across the apron from the tower
				{TEXT("CD"),205.}, {TEXT("BC"),-120.}, {TEXT("CJ"),1660.},
				{TEXT("NJ"),-790.}, {TEXT("BN"),-540.}, {TEXT("AB"),1450.}, {TEXT("KL"),325.},
				{TEXT("DE"),355.}, {TEXT("EF"),905.}, {TEXT("FG"),254.}, {TEXT("GH"),440.},
				{TEXT("HA"),377.}, {TEXT("NC"),1010.}, {TEXT("BK"),385.}, {TEXT("KE"),640.},
				{TEXT("LA"),575.}, {TEXT("LG"),580.}, {TEXT("AW"),995.}, {TEXT("WH"),635.},
				{TEXT("WG"),1290.}, {TEXT("ES"),840.}, {TEXT("SF"),885.}, {TEXT("SJ"),2375.}
			};
			const int32 Headings=bDistance ? 1 : 5, Steps=1+2*Headings;
			const int32 Site=Phase/Steps, Step=Phase%Steps;
			const int32 Count=bDistance ? UE_ARRAY_COUNT(DistanceSites) : UE_ARRAY_COUNT(Sites);
			if (Site>=Count) return Finish();
			const auto& Map=FCounty::Get();
			const auto& Target=bDistance ? DistanceSites[Site] : Sites[Site];
			const int32 Id=Map.FindEdge(Target.Edge);
			if (!Map.Edges.IsValidIndex(Id)) return Finish(TEXT("terrain road"));
			const auto& Road=Map.Edges[Id];
			const double D=Target.Station<0. ? Road.Length+Target.Station : Target.Station;
			if (D<County::Cut || D>Road.Length-County::Cut) return Finish(TEXT("terrain station range"));
			if (!Step)
			{
				if (!Phase) TerrainPrefix=(bDistance ? TEXT("CountyDistance_") : TEXT("CountyTerrain_"))+FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(12);
				FTransform Pose=Map.Spawn(Id,D,Target.Direction);
				if (Target.bTower) Pose.AddToTranslation(Road.At(D).R*((18.-1.95)*100.));
				Bike.SetActorTickEnabled(true);
				Bike.TestRide().Reset(Pose);
				return;
			}
			auto* Helmet=Bike.FindComponentByClass<UCameraComponent>();
			const auto& Pos=Bike.CountyPosition();
			if (!Helmet || !Helmet->IsActive() || PC.GetViewTarget()!=&Bike || !PC.PlayerCameraManager ||
				Pos.Edge!=Id || Pos.bLot!=Target.bTower || FMath::Abs(Pos.D-D)>.15 || Bike.GetRide().GetSpeedKmh()>.01)
				return Finish(TEXT("terrain helmet or station"));
			const int32 Heading=(Step-1)/2;
			const double Yaw=FRotator::NormalizeAxis(Road.At(D).T.Rotation().Yaw+(Target.bTower ? 90. : 0.)+
				(Target.Direction<0 ? 180. : 0.)+Target.Look+Heading*360./Headings);
			const FRotator Aim(-4.,Yaw,0.);
			if (Step%2)
			{
				Bike.SetActorTickEnabled(false);
				Helmet->SetWorldRotation(Aim);
				return;
			}
			const auto& Camera=*PC.PlayerCameraManager;
			if (!Camera.GetCameraRotation().Equals(Aim,.1) || !Camera.GetCameraLocation().Equals(Helmet->GetComponentLocation(),1.) ||
				Camera.GetFOVAngle()<85.f) return Finish(TEXT("terrain camera coverage"));
			const FString Name=FString::Printf(TEXT("%s_%s_%d"),*TerrainPrefix,*Road.Id,bDistance ? Site : Heading);
			FScreenshotRequest::RequestScreenshot(Name,false,false);
			TerrainWait=.08; // finish the screenshot before turning to the next heading
			UE_LOG(LogTemp,Display,TEXT("CountyTest terrain capture %s road=%s stationM=%.2f offsetM=%.2f deckM=%.2f eyeCm=%s yaw=%.2f pitch=%.1f fov=%.1f"),
				*Name,*Road.Name,Pos.D,Pos.Offset,Pos.Z,*Camera.GetCameraLocation().ToString(),Yaw,Aim.Pitch,Camera.GetFOVAngle());
		}

		void Tick(UWorld* World,float Dt)
		{
			if (bDone) return;
			Time+=Dt;
			auto* PC=Cast<ARiderController>(World->GetFirstPlayerController());
			auto* Bike=PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
			if (Drive && Bike)
			{
				const int32 Status=Drive(*Bike);
				if (Status) Finish(Status<0 ? TEXT("dynamic county ride") : nullptr);
				return;
			}
			if (bTerrainViews && ++TerrainFrames<4) return;
			if (!bPitchRun && (!bProfile || Phase==0) && Time<(Phase==0 ? 2. : bViews ? 1.25 : bTerrainViews ? TerrainWait : .33)) return;
			if (bPitchRun && Phase==0 && Time<2.) return;
			if (!Bike || !Bike->IsCounty() || !Bike->GetRide().UsesBalance() || !PC->GetCountyMap())
				return Finish(TEXT("map or possession"));
			auto Key=[&](FKey K,bool bDown)
			{
				PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f));
			};
			auto Tap=[&](FKey K){Key(K,true); Key(K,false);};
			if (bGraphics)
			{
				// Drive the real controller, then the focused Slate widget in the offscreen viewport.
				const auto Panel=PC->GetGraphicsPanel();
				auto Press=[&](FKey K)
				{
					Panel->OnPreviewKeyDown(FGeometry(),FKeyEvent(K,FModifierKeysState(),0,false,0,0));
				};
				const auto S=CountyGraphics::Current();
				if (Phase && (TestBike.Get()!=Bike || !Bike->GetActorTransform().Equals(Original,.1) ||
					PC->GetCountyMap()->Count()!=KnownRoads || Bike->GetResetCount()!=Resets))
					return Finish(TEXT("F5 changed ride or discovery"));
				if (Phase>0 && Phase<6 && Phase!=3 && !Panel) return Finish(TEXT("F5 panel missing"));
				switch (Phase)
				{
				case 0:
					if (FParse::Param(FCommandLine::Get(),TEXT("CountyReloadGraphics")) &&
						(S.Light!=1 || S.Haze!=55 || S.Grass!=0 || S.Scale!=100 || S.AA || S.HighGain!=110))
						return Finish(TEXT("local settings relaunch with TSR disabled"));
					TestBike=Bike; Original=Bike->GetActorTransform(); Resets=Bike->GetResetCount();
					Initial=S; KnownRoads=PC->GetCountyMap()->Count();
					FScreenshotRequest::RequestScreenshot(TEXT("CountyLightingBefore"),false,true);
					Tap(EKeys::F5);
					break;
				case 1:
					Tap(EKeys::M); Tap(EKeys::F2); Tap(EKeys::W);
					if (PC->IsMapOpen() || PC->IsTuningOpen()) return Finish(TEXT("overlapping menus"));
					FScreenshotRequest::RequestScreenshot(TEXT("CountyGraphicsMenu"),true,true);
					break;
				case 2:
					Press(EKeys::Right);
					// Wrap to high pitch and edit all six optical controls.
					for (int32 Row=0; Row<6; ++Row)
					{
						Press(EKeys::Up);
						Press(EKeys::Left);
					}
					Press(EKeys::Enter);
					Press(EKeys::F5);
					break;
				case 3:
					if (S.LowGain!=95 || S.HighGain!=Initial.HighGain-5 || S.LowSpread!=31 || S.HighSpread!=8 ||
						S.LowCutoff!=11 || S.HighPitch!=-11 || S.Preset!=Initial.Preset ||
						!Bike->FindComponentByClass<UBikeVisuals>() ||
						!Bike->FindComponentByClass<UBikeVisuals>()->CheckLighting(false,0,false))
						return Finish(TEXT("F5 optical adjustments"));
					if (Panel || S.Light==Initial.Light || !CountyGraphics::CheckState()) return Finish(TEXT("light or persistence"));
					FScreenshotRequest::RequestScreenshot(TEXT("CountyLightingAfter"),false,true);
					Tap(EKeys::F5);
					if (!PC->IsGraphicsOpen()) return Finish(TEXT("reopen graphics"));
					PC->GetGraphicsPanel()->OnPreviewKeyDown(FGeometry(),FKeyEvent(EKeys::B,FModifierKeysState(),0,false,0,0));
					break;
				case 4:
					// Saving the preceding screenshot can consume a full test interval
					// before Slate has processed its two deferred benchmark ticks.
					if (Panel->IsBenchmarkPending()) return;
					if (S.Light==Initial.Light) return Finish(TEXT("benchmark committed draft"));
					Press(EKeys::D); Press(EKeys::Enter);
					break;
				case 5:
					if (!(S==CountyGraphics::Defaults()) || !CountyGraphics::CheckState()) return Finish(TEXT("restore sky"));
					Press(EKeys::Right); Press(EKeys::Escape);
					break;
				case 6:
					if (Panel || !(S==CountyGraphics::Defaults())) return Finish(TEXT("cancel draft"));
					{
						auto Candidate=S;
						CountyGraphics::SetPreset(Candidate,0);
						Candidate.AA=1;
						Candidate.Light=1;
						Candidate.Sun=75; Candidate.Haze=55; Candidate.Wind=40;
						Candidate.Clouds=20; Candidate.Exposure=2;
						Candidate.HighGain=110;
						if (!CountyGraphics::Apply(Candidate)) return Finish(TEXT("quality apply"));
					}
					break;
				default:
					if (!CountyGraphics::CheckState() || S.AA!=int32(CountyGraphics::SupportsTSR()) ||
						S.Scale!=(S.AA ? 75 : 100) || S.Grass!=0 || S.Trees!=0 ||
						S.Sun!=75 || S.Haze!=55 || S.Wind!=40 || S.Clouds!=20 || S.Exposure!=2 ||
						S.Light!=1) return Finish(TEXT("quality fallback"));
					UE_LOG(LogTemp,Display,TEXT("County graphics controls passed AA=%s"),S.AA ? TEXT("TSR") : TEXT("TAA"));
					return Finish();
				}
				Time=0.; ++Phase;
				return;
			}
			auto& Ride=Bike->TestRide();
			const auto& Map=FCounty::Get();
			const auto Pos=Bike->CountyPosition();
			// Actual keyboard path, including first gear launch, upshift and
			// a rapid second-gear release on the store straight. No pose injection.
			if (bPitchRun)
			{
				if (Time>12. || Ride.IsBlocked() || Ride.IsFallen() || !Ride.UsesCoupled())
					return Finish(TEXT("pitch replay timeout, impact or fall"));
				const auto Next=[&](){++Phase; Time=0.;};
				const double Mph=Ride.GetSignedSpeedKmh()*RideUnits::MphPerKmh;
				if (Phase==0 || Phase==43)
				{
					Ride.Reset(Map.Spawn(0,45.));
					if (!Ride.Shaft().bRunning) Tap(EKeys::I);
					Key(EKeys::C,true);
					if (bPitchView && !PC->ShowTelemetry()) Tap(EKeys::F3);
					Phase=44; Time=0.;
				}
				else if (Phase==44 && Time>.8)
				{
					if (!Ride.Shaft().bRunning) return Finish(TEXT("pitch start"));
					Tap(EKeys::Q); Next();
				}
				else if (Phase==45 && Time>.2)
				{
					if (Ride.GetGear()!=1) return Finish(TEXT("pitch gear one"));
					Key(EKeys::C,false); Key(EKeys::T,true); Next();
				}
				else if (Phase==46 && Time>1.5)
				{
					Key(EKeys::T,false); Key(EKeys::W,true); Next();
				}
				else if (Phase==47 && Mph>=31.)
				{
					Key(EKeys::C,true); Next();
				}
				else if (Phase==48 && Time>.2) { Tap(EKeys::E); Next(); }
				else if (Phase==49 && Mph<=30.05 && Ride.GetRpm()>9750.)
				{
					if (Ride.GetGear()!=2 || Mph<29. || Ride.GetCommands().Clutch<.99f)
						return Finish(TEXT("pitch gear two or release speed"));
					UE_LOG(LogTemp,Display,TEXT("CountyTest release19 gear=2 mph=%.3f rpm=%.1f"),Mph,Ride.GetRpm());
					Key(EKeys::Z,true); Key(EKeys::C,false); Next();
				}
				else if (Phase==50 || Phase==51)
				{
					PeakGap=FMath::Max(PeakGap,Ride.Wheels().Front.GapM);
					if (Phase==50 && !ReleaseTime && Ride.GetCommands().Clutch==0.f) ReleaseTime=Time;
					if (bPitchView && !bCaptured && PeakGap>.045)
					{
						bCaptured=true;
						FScreenshotRequest::RequestScreenshot(TEXT("CountyPitch19"),true,true);
					}
					if (Phase==50 && (PeakGap>.12 || Time>1.65))
					{
						Key(EKeys::W,false); Key(EKeys::Z,false); Key(EKeys::C,true); Next();
					}
					else if (Phase==51 && Time>1.1)
					{
						Key(EKeys::C,false);
						UE_LOG(LogTemp,Display,TEXT("CountyTest landing19 leverMs=%.1f frontMm=%.1f loaded=%d"),
							ReleaseTime*1000.,PeakGap*1000.,int32(Ride.Wheels().Front.bContact));
						if (ReleaseTime<=0. || ReleaseTime>.13 || PeakGap<.01 || !Ride.Wheels().Front.bContact)
							return Finish(TEXT("pitch lift or landing"));
						if (bPitchView) return Finish(bCaptured ? nullptr : TEXT("pitch capture"));
						Bike->SetActorTickEnabled(false);
						Drive=MakeCountyDrive();
					}
				}
				return;
			}
			// A fast render frame immediately after Reset can precede the first
			// fixed step. Contact is populated by that step, never by Reset.
			if (bProfile && Phase==1 && Time<FEngineModel::StepSeconds) return;
			if (Ride.IsBlocked() || Ride.IsFallen() || !Pos.bValid || !Ride.Wheels().Front.bContact ||
				!Ride.Wheels().Rear.bContact) return Finish(TEXT("spawn clearance or support"));
			if (bTerrainViews)
			{
				if (!Phase) Tap(EKeys::H);
				TerrainFrames=0;
				TerrainWait=.4;
				TerrainView(*PC,*Bike);
				Time=0.; ++Phase;
				return;
			}
			if (bProfile)
			{
				// Three repeats up Copper Gap on the live pawn. Use the real clutch,
				// event queue, wheel contacts, HUD and audio. Only intent and gas are analog.
				const int32 Edge=Map.FindEdge(TEXT("BN"));
				if (!Phase)
				{
					Ride.Reset(Map.Spawn(Edge,25.));
					Bike->RoadTestInput=FVector2D::ZeroVector;
					Time=0.; Phase=1;
				}
				else if (Phase==1 && Time>.6)
				{
					if (!Ride.Shaft().bRunning) Tap(EKeys::I);
					Key(EKeys::C,true); Phase=2; Time=0.;
				}
				else if (Phase==2 && Time>1.)
				{
					if (!Ride.Shaft().bRunning) return Finish(TEXT("crank"));
					Tap(EKeys::Q); Phase=3; Time=0.;
				}
				else if (Phase==3 && Time>.22)
				{
					if (Ride.GetGear()!=1) return Finish(TEXT("first"));
					Key(EKeys::C,false);
					Phase=4; Time=0.; Worst=0.; Frames.Reset();
					if (Pass) GEngine->Exec(World,TEXT("csvprofile start"));
					Clock=LastFrame=FPlatformTime::Seconds();
				}
				else if (Phase==4)
				{
					const auto& E=Map.Edges[Edge];
					const auto Here=E.At(Pos.D);
					const double V=Ride.GetSpeedKmh()/3.6;
					const FVector Velocity=Bike->GetActorForwardVector()*V+Bike->GetActorRightVector()*Ride.Balance().SideMps;
					const double K=(E.At(Pos.D+V*.8+6.).T-E.At(Pos.D+V*.8-6.).T).Dot(Here.R)/12.;
					const double Error=Pos.Offset-1.95;
					Worst=FMath::Max(Worst,FMath::Abs(Error));
					const double A=V*V*K-.55*Error-1.14*Velocity.Dot(Here.R);
					const double Demand=FMath::Atan(A/9.81)/FMath::DegreesToRadians(double(Ride.BalanceSetup().LeanDeg));
					Bike->RoadTestInput=FVector2D(FMath::Clamp(.15+(14.-V)*.25,0.,Time<1.4 ? .25 : .6),FMath::Clamp(Demand,-1.,1.));
					const double Now=FPlatformTime::Seconds();
					Frames.Add((Now-LastFrame)*1000.);
					LastFrame=Now;
					if (Time>4. && (!Ride.Shaft().bRunning || V<3. || Edge!=Pos.Edge)) return Finish(TEXT("profile drive"));
					if (Now-Clock>=(Pass ? 120. : 60.))
					{
						if (Pass) GEngine->Exec(World,TEXT("csvprofile stop"));
						Frames.Sort();
						const auto Memory=FPlatformMemory::GetStats();
						UE_LOG(LogTemp,Display,TEXT("CountyTest profile pass=%d frames=%d seconds=%.3f fps=%.2f p95ms=%.3f maxMs=%.3f memoryMB=%llu station=%.1f Z=%.1f errorM=%.2f cappedTotal=%d"),
							Pass,Frames.Num(),Now-Clock,Frames.Num()/(Now-Clock),Frames[FMath::CeilToInt(.95*Frames.Num())-1],Frames.Last(),
							uint64(Memory.UsedPhysical/1048576),Pos.D,Pos.Z,Worst,Ride.GetDroppedFrames());
						const bool Short=FParse::Param(FCommandLine::Get(),TEXT("CountyShort"));
						// Capture only after timing. A synchronous viewport readback
						// on clutch release would count as the first climb frame.
						if (Short && Ride.UsesRoadModel())
						{
							Tap(EKeys::F3);
							if (!PC->ShowTelemetry()) return Finish(TEXT("road telemetry"));
							FScreenshotRequest::RequestScreenshot(TEXT("CountyRoadTelemetry"),true,true);
						}
						if (++Pass==4 || Short) { Phase=5; Time=0.; }
						else Phase=0;
					}
				}
				else if (Phase==5 && Time>4.) return Finish();
				return;
			}
			if (bViews)
			{
				const TCHAR* Shots[]={TEXT("AB"),TEXT("BN"),TEXT("NC"),TEXT("NJ"),TEXT("CJ"),TEXT("JD"),
					TEXT("BK"),TEXT("KL"),TEXT("LA"),TEXT("WH"),TEXT("SJ"),TEXT("SF"),TEXT("CD"),TEXT("BC"),TEXT("ES"),
					TEXT("AB"),TEXT("NC"),TEXT("BN"),TEXT("JD"),TEXT("AB"),TEXT("AB"),TEXT("WH"),TEXT("EF"),TEXT("SF")};
				if (!Phase) { Tap(EKeys::M); Tap(EKeys::G); }
				else if (Phase==1)
				{
					if (!PC->IsMapOpen() || PC->GetCountyMap()->Selected!=INDEX_NONE) return Finish(TEXT("open map"));
					FScreenshotRequest::RequestScreenshot(TEXT("CountyAtlas"),false,true);
				}
				else if (Phase==2) { Tap(EKeys::M); Tap(EKeys::H); }
				else
				{
					const int32 Index=(Phase-3)/2;
					if (Index>=int32(UE_ARRAY_COUNT(Shots))) return Finish();
					const int32 Id=Map.FindEdge(Shots[Index]);
					const auto& Road=Map.Edges[Id];
					if (Phase%2)
					{
						Bike->SetActorTickEnabled(true);
						double D=Road.bLot ? 25. : .45*Road.Length;
						if (Road.Id==TEXT("SF")) D=885.;
						if (Road.Id==TEXT("BC")) D=Road.Length-82.;
						if (Road.Id==TEXT("CD")) D=930.;
						if (Index==15) D=1075.;
						if (Index==16) D=Road.Length-67.;
						if (Index==17) D=Road.Length-63.;
						if (Index==18) D=132.;
						if (Index==19) { Tap(EKeys::H); D=Road.Length-89.; }
						if (Index==20) Tap(EKeys::H);
						if (Index>=20) D=Index==22 ? 905. : Index==23 ? 885. : 64.;
						Ride.Reset(Map.Spawn(Id,D,Index==18 ? -1 : 1));
					}
					else
					{
						if (Index>=20 && Bike->IsActorTickEnabled())
						{
							auto* Camera=Bike->FindComponentByClass<UCameraComponent>();
							if (!Camera || !Camera->IsActive()) return Finish(TEXT("side camera"));
							Bike->SetActorTickEnabled(false);
							Camera->SetWorldRotation(FRotator(-3.,Road.At(Pos.D).T.Rotation().Yaw+(Index>=22 ? 72. : 90.),0.));
							Time=0.;
							return;
						}
						const FString Name=Index<15 ? TEXT("CountyRoad")+Road.Id :
							FString::Printf(TEXT("CountyPreview%d"),Index);
						FScreenshotRequest::RequestScreenshot(Name,false,true);
						UE_LOG(LogTemp,Display,TEXT("CountyTest capture %s Z=%.2f"),*Name,Pos.Z);
					}
				}
			}
			else if (Phase==0)
			{
				if (Pos.Edge!=0 || Ride.Shaft().bRunning || !VerifyCountyGeometry(*World)) return Finish(TEXT("graph"));
				if (Ride.UsesRoadModel())
				{
					const bool Samples=CountyContact::Verify();
					const bool Handling=VerifySteering18();
					const bool Wheels=VerifyRoad18();
					if (!Samples || !Handling || !Wheels) return Finish(TEXT("road model"));
					if (Ride.UsesCoupled() && !VerifyReliability20()) return Finish(TEXT("simulation reliability"));
					if (Ride.UsesCoupled() && (!VerifyDynamics19() || !VerifyTrail19())) return Finish(TEXT("coupled model"));
				}
				Tap(EKeys::M); Tap(EKeys::G);
			}
			else if (Phase==1)
			{
				if (!PC->IsMapOpen() || PC->GetCountyMap()->Selected!=INDEX_NONE) return Finish(TEXT("map toggle"));
				Tap(EKeys::N); Tap(EKeys::I); Key(EKeys::W,true);
				Tap(EKeys::M);
			}
			else if (Phase==2 && !bReleased)
			{
				if (!PC->IsAwaitingNeutral() || Ride.GetCommands().bValid || Ride.GetCommands().Throttle) return Finish(TEXT("map rearm"));
				Key(EKeys::W,false);
				bReleased=true;
				Time=0.;
				return;
			}
			else if (Phase<=25)
			{
				const int32 Id=Phase-2;
				if (PC->IsMapOpen() || PC->IsAwaitingNeutral() || Pos.Edge!=Id || Ride.GetSpeedKmh() || Ride.Shaft().bRunning ||
					PC->GetCountyMap()->Count()!=0) return Finish(TEXT("map pause or station"));
				Tap(Id==23 ? EKeys::Home : EKeys::N);
			}
			else if (Phase==26)
			{
				if (Pos.Edge!=0) return Finish(TEXT("home"));
				Ride.Reset(Map.Spawn(Map.FindEdge(TEXT("BN")),670.,-1));
			}
			else if (Phase==27)
			{
				Resets=Bike->GetResetCount();
				Key(EKeys::R,true);
			}
			else if (Phase==28)
			{
				Key(EKeys::R,false);
				if (Bike->GetResetCount()!=Resets+1 || Pos.Direction!=-1 || Pos.Edge!=Map.FindEdge(TEXT("BN")) || FMath::Abs(Pos.D-670.)>.1 ||
					Pos.Offset>0.) return Finish(TEXT("reverse grade reset"));
				Ride.Reset(Map.Spawn(0,Map.Edges[0].Length-32.));
			}
			else if (Phase==29)
			{
				const auto& Fork=Map.Nodes[Map.FindNode(TEXT("B"))];
				Ride.Reset(FTransform(Fork.P*100.+FVector(0,0,96.)));
				Tap(EKeys::I);
			}
			else if (Phase==30)
			{
				if (Pos.Node!=Map.FindNode(TEXT("B"))) return Finish(TEXT("junction position"));
				Key(EKeys::C,true);
				Key(EKeys::SpaceBar,true);
				Key(EKeys::S,true);
			}
			else if (Phase==31) Tap(EKeys::Q);
			else if (Phase==32) Key(EKeys::C,false);
			else if (Phase==33)
			{
				if (Time<2.) return;
				if (!Ride.Shaft().bStalled || Ride.GetGear()!=1) return Finish(TEXT("junction stall"));
				Key(EKeys::C,true);
			}
			else if (Phase==34) Tap(EKeys::I);
			else if (Phase==35)
			{
				if (Time<.75) return;
				if (!Ride.Shaft().bRunning || Pos.Node!=Map.FindNode(TEXT("B"))) return Finish(TEXT("junction restart"));
				Key(EKeys::C,false);
				Key(EKeys::SpaceBar,false);
				Key(EKeys::S,false);
				Key(EKeys::R,true);
			}
			else if (Phase==36)
			{
				Key(EKeys::R,false);
				if (Bike->GetResetCount()!=Resets+2 || Pos.Edge!=0 || Pos.Node!=INDEX_NONE ||
					FMath::Abs(Pos.D-Map.Edges[0].Length+32.)>.1 || Ride.GetGear()) return Finish(TEXT("junction recovery"));
				UE_LOG(LogTemp,Display,TEXT("CountyTest 24 stops, atlas, Home, reverse R, East Fork stall/restart and approach recovery passed"));
				if (!Ride.UsesCoupled()) { Bike->SetActorTickEnabled(false); Drive=MakeCountyDrive(); }
			}
			else if (Phase==37)
			{
				Ride.Reset(Map.Spawn(Map.FindEdge(TEXT("BC")),121.,1));
				Key(EKeys::C,true);
				Key(EKeys::U,true);
			}
			else if (Phase==38)
			{
				if (Ride.GetCommands().Clutch<.99 || Ride.Wheels().RiderShift<.6) return Finish(TEXT("pull or forward shift"));
				Key(EKeys::C,false);
				Key(EKeys::U,false);
				Key(EKeys::J,true);
			}
			else if (Phase==39)
			{
				NormalPull=Ride.GetCommands().Clutch;
				if (NormalPull<.6f || NormalPull>.85f || Ride.Wheels().RiderShift>-.5 || Ride.GetSignedSpeedKmh()>=0.)
					return Finish(TEXT("slow release, rollback or rear shift"));
				Key(EKeys::J,false);
				Key(EKeys::Z,true);
				Key(EKeys::X,true);
			}
			else if (Phase==40)
			{
				if (FMath::Abs(Ride.GetCommands().Clutch-NormalPull)>.01f) return Finish(TEXT("X pause"));
				Key(EKeys::X,false);
				Key(EKeys::S,true);
			}
			else if (Phase==41)
			{
				if (!PC->IsRapidReleaseHeld() || Ride.GetCommands().Clutch>0.) return Finish(TEXT("Z release"));
				Key(EKeys::Z,false);
			}
			else
			{
				Key(EKeys::S,false);
				if (Ride.GetSpeedKmh()!=0. || Pos.D>=121.) return Finish(TEXT("rollback rear brake catch"));
				bPitchRun=true;
				UE_LOG(LogTemp,Display,TEXT("CountyTest controls19 normal=%.3f U/J X Z rollbackM=%.3f caught"),NormalPull,121.-Pos.D);
			}
			Time=0.; ++Phase;
		}
	};
}

void StartCountyVerification(APracticeGameMode* Mode)
{
	auto Test=MakeShared<CountyTest::FRun>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,Test](UWorld* World,ELevelTick,float Dt)
	{
		if (World==Mode->GetWorld()) Test->Tick(World,Dt);
	});
}
#endif
