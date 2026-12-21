#include "PracticeGameMode.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AssistedRide.h"
#include "AudioDevice.h"
#include "AudioDeviceManager.h"
#include "CountyClock.h"
#include "CountyMap.h"
#include "CountyDestinations.h"
#include "Engine/World.h"
#include "FlintEnvironment.h"
#include "FlintMixMenu.h"
#include "FlintTap.h"
#include "FlintWildlife.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "MotorcyclePawn.h"
#include "MT07Reference.h"
#include "PlayerExperience.h"
#include "RiderController.h"

struct FFlintSoundReview
{
	TSharedRef<FFlintTap,ESPMode::ThreadSafe> Tap=MakeShared<FFlintTap,ESPMode::ThreadSafe>();
	bool bActive=false,bDone=false,bFailed=false,bLoose=false;
	const bool bMax=FParse::Param(FCommandLine::Get(),TEXT("SoundMax"));
	const bool bMixer=FParse::Param(FCommandLine::Get(),TEXT("SoundMix"));
	const bool bSlide=FParse::Param(FCommandLine::Get(),TEXT("SoundSlide"));
	const bool bWind=FParse::Param(FCommandLine::Get(),TEXT("SoundWind"));
	const bool bNight=FParse::Param(FCommandLine::Get(),TEXT("SoundNight"));
	const bool bMissing=FParse::Param(FCommandLine::Get(),TEXT("SoundNightMissing"));
	const bool bPrevious=FParse::Param(FCommandLine::Get(),TEXT("PreviousRiderExperience"));
	double CruiseMps=0.,ReleaseMps=0.;
	uint32 LastContact=0;
	double PavementSeconds=0.,NightParkedAt=0.;
	int32 CheckFrom=0;
	enum class EListen { Skip, Audible, Quiet };
	EListen Listen=EListen::Skip;
	void CheckWindow(int32 End)
	{
		if (Listen==EListen::Skip) return;
		float Peak=0.f;
		for (int32 I=CheckFrom;I<End;++I) Peak=FMath::Max(Peak,FMath::Abs(Tap->Audio[I]));
		UE_LOG(LogTemp,Display,TEXT("SoundMix window=%d muted=%d peak=%.8f"),Phase,int(Listen==EListen::Quiet),Peak);
		Check(End>CheckFrom && (Listen==EListen::Quiet ? Peak<1.e-6f : Peak>1.e-5f),TEXT("preview output or leakage"));
		Listen=EListen::Skip;
	}
	void CheckPair(int32 End,int32 Hz)
	{
		// Detect the first audible frame of the isolated pair after the mixer
		// latency. The louder onset must land 50 ms later in actual game output.
		auto At=[&](int32 Index){ return FMath::Max(FMath::Abs(Tap->Audio[Index]),FMath::Abs(Tap->Audio[Index+1])); };
		int32 First=CheckFrom;
		while (First<End && At(First)<.0001f) First+=2;
		float Light=0.f,Heavy=0.f;
		int32 HeavyOnset=-1;
		for (int32 I=First;I<End;++I)
		{
			const float Amplitude=FMath::Abs(Tap->Audio[I]);
			const double Age=.5*(I-First)/Hz;
			if (Age<.045) Light=FMath::Max(Light,Amplitude);
			else
			{
				if (HeavyOnset<0 && Amplitude>Light*1.7f) HeavyOnset=I;
				Heavy=FMath::Max(Heavy,Amplitude);
			}
		}
		const double GapMs=500.*(HeavyOnset-First)/Hz;
		UE_LOG(LogTemp,Display,TEXT("SoundSlide pair gapMs=%.3f firstPeak=%.6f secondPeak=%.6f"),GapMs,Light,Heavy);
		Check(Light>.0001f && Heavy>Light*2.f && GapMs>47. && GapMs<59.,TEXT("two audible hits at 50 ms"));
	}
	uint64 Freeze=0;
	int32 Phase=0,Resets=0;
	double Start=FPlatformTime::Seconds(),Next=0.;
	FString Marks;
	void Check(bool Value,const TCHAR* What)
	{
		if (Value) return;
		UE_LOG(LogTemp,Error,TEXT("SoundReview failure %d %s"),Phase,What);
		bFailed=true;
	}
	void Finish(UWorld& World)
	{
		bDone=true;
		auto Device=World.GetAudioDevice();
		if (bActive && Device) Device->UnregisterSubmixBufferListener(Tap,Device->GetMainSubmixObject());
		const int32 N=Tap->Count.load(std::memory_order_acquire),Hz=Tap->Rate.load();
		double Sum=0.,Peak=0.,Side=0.;
		int32 Clips=0;
		for (int32 I=0;I<N;I+=2)
		{
			const double L=Tap->Audio[I],R=Tap->Audio[I+1];
			Peak=FMath::Max3(Peak,FMath::Abs(L),FMath::Abs(R));
			Sum+=L*L+R*R;
			Side+=(L-R)*(L-R);
			if (FMath::Abs(L)>=1. || FMath::Abs(R)>=1.) ++Clips;
		}
		Check(N>0 && Hz>0 && Peak>.001 && !Clips && FMath::IsFinite(Sum),TEXT("game output"));
		Check(Tap->Save(N,Hz,Marks),TEXT("capture and markers"));
		if (bNight && !bMissing && !bFailed)
			Check(FlintEnvironment::SaveCricketComparison(),TEXT("cricket stereo level, splice continuity and source-length recurrence"));
		UE_LOG(LogTemp,Display,TEXT("SoundReview %s Hz=%d samples=%d peak=%.6f rms=%.6f stereo=%.6f clips=%d"),
			bFailed ? TEXT("FAILED") : TEXT("PASSED"),Hz,N,Peak,FMath::Sqrt(Sum/FMath::Max(1,N)),Side,Clips);
		FPlatformMisc::RequestExit(false);
	}
	// Seed each pass on the straight used by RiderReview. Only feed throttle
	// after that point. Normal pawn ticks publish speed, tuck and shaft load.
	void SeedWind(AMotorcyclePawn& Bike,int32 Mph,int32 Gear)
	{
		const auto& County=FCounty::Get();
		auto& R=Bike.TestRide();
		R.Reset(County.Spawn(County.FindEdge(TEXT("KL")),48.));
		R.Manual.Reset();
		R.Manual.bParked=false;
		CruiseMps=Mph*.44704;
		R.Speed=float(CruiseMps);
		R.Manual.Wheels.Front.Omega=CruiseMps/WheelDynamics::FrontRadiusM;
		R.Manual.Wheels.Rear.Omega=CruiseMps/MT07::RadiusM;
		auto& Shaft=R.Manual.State;
		Shaft.Gear=Gear;
		Shaft.Omega=MT07::RadPerMetre(Gear)*CruiseMps;
		Shaft.Rpm=Shaft.Omega*30./UE_DOUBLE_PI;
		HoldSpeed(Bike);
	}
	void HoldSpeed(AMotorcyclePawn& Bike)
	{
		const auto& R=Bike.TestRide();
		if (R.GetGear()<1 || R.GetGear()>6) return;
		const double Drag=FEngineParameters::DragNm(R.GetRpm());
		const double Load=.5*1.225*MT07::CdAreaM2*CruiseMps*CruiseMps+265.*9.81*MT07::Rolling;
		const double Hold=(Drag+Load/(MT07::RadPerMetre(R.GetGear())*MT07::Efficiency))/
			(Drag+FEngineParameters{}.FullThrottleNm(R.GetRpm()));
		Bike.RoadTestInput=FVector2D(FMath::Clamp(Hold+.17*(CruiseMps-R.Speed),0.,1.),0.);
	}
	void Tick(UWorld& World)
	{
		if (bDone) return;
		if (FPlatformTime::Seconds()-Start>(bNight ? 180. : 72.)) { Check(false,TEXT("timeout")); return Finish(World); }
		auto* PC=Cast<ARiderController>(World.GetFirstPlayerController());
		auto* Bike=PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
		if (!Bike || !PC->Experience || !PC->GetCountyMap()) return;
		auto& E=*PC->Experience;
		auto& R=Bike->TestRide();
		if (!bActive)
		{
			auto Device=World.GetAudioDevice();
			if (!Device) return;
			PC->bReplayPadAxes=true;
			if (bNight && !bMissing) Tap->Audio.SetNumUninitialized(2*96000*160);
			if (bMax)
			{
				E.Settings.Master=E.Settings.Interface=E.Settings.Environment=E.Settings.Music=E.Settings.Motor=1.f;
				E.Settings.EnvironmentMix.fill(2.f);
			}
			Device->RegisterSubmixBufferListener(Tap,Device->GetMainSubmixObject());
			bActive=true;
		}
		const int32 N=Tap->Count.load(std::memory_order_acquire), Hz=Tap->Rate.load();
		if (!N || !Hz || (!Phase && !E.Ready())) return;
		const double Time=.5*N/Hz;
		if (bNight && Phase>=3 && Phase<=5 && (R.Shaft().bRunning || R.GetDisplaySpeedMph()!=0))
		{
			Check(false,TEXT("Canoe Landing remained parked with engine off"));
			return Finish(World);
		}
		if ((bWind || bNight) && CruiseMps>0.) HoldSpeed(*Bike);
		if (Phase==29 && R.IsOffRoad()) bLoose=true;
		if (bSlide && Phase==4)
		{
			if (R.IsSlidingBody() && R.SlidingGrassShare()==0.f &&
				CountySurface::Query(Bike->GetActorLocation()*.01,Bike->GetActorForwardVector(),{}).Kind==CountySurface::EKind::Asphalt)
				PavementSeconds+=World.GetDeltaSeconds();
			const auto& Contact=R.LastImpact();
			if (Contact.Serial!=LastContact)
			{
				LastContact=Contact.Serial;
				UE_LOG(LogTemp,Display,TEXT("SoundSlide t=%.3f normal=%.3f grass=%d speed=%.2f"),
					Time,Contact.NormalMps,int32(Contact.bGrass),R.Speed);
			}
		}
		if (Time<Next) return;
		auto Key=[&](FKey K,bool Down){ PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f)); };
		auto Press=[&](FKey K){Key(K,true); Key(K,false);};
		auto MenuRow=[&](FName Id)
		{
			const int32 D=E.Menu.IndexOf(Id)-E.Menu.GetSelection();
			for(int32 I=0;I<FMath::Abs(D);++I) Press(D<0 ? EKeys::Up : EKeys::Down);
			Check(E.Menu.SelectedId()==Id,TEXT("menu focus"));
		};
		auto Mark=[&](const TCHAR* What,double Seconds)
		{
			UE_LOG(LogTemp,Display,TEXT("SoundReview t=%.3f %s scene=%d rpm=%.0f mph=%d steps=%llu"),Time,What,int32(E.Screen),R.GetRpm(),R.GetDisplaySpeedMph(),R.Clock.Total.Executed);
			Marks+=FString::Printf(TEXT("%d\t%s\n"),N/2,What);
			Next=Time+Seconds;
			++Phase;
		};
		auto Frozen=[&](){Check(R.Clock.Total.Executed==Freeze,TEXT("simulation frozen throughout menu"));};
		const auto& County=FCounty::Get();
		if (bNight)
		{
			// Record the actual submix, including the water, menu fades and
			// engine. Only owl scheduling is forced for this isolated review.
			CheckWindow(N);
			auto Hear=[&](const TCHAR* Label,double Seconds)
			{
				CheckFrom=N+Hz;
				Listen=EListen::Audible;
				Mark(Label,Seconds);
			};
			switch (Phase)
			{
			case 0: Mark(TEXT("Title"),1.); break;
			case 1:
			{
				Press(EKeys::Enter);
				Check(E.WorldAudible(),TEXT("night ride"));
				FTransform Bay;
				int32 Link=INDEX_NONE;
				if (!ResolveCountyTravel(*Bike,TEXT("canoe-landing"),Bay,Link))
				{
					Check(false,TEXT("Canoe Landing bay"));
					return Finish(World);
				}
				R.Park(Bay);
				CountyClock::Seek(&World,22.);
				Hear(TEXT("Canoe Landing - engine off"),2.);
				break;
			}
			case 2:
				Check(!R.Shaft().bRunning && CountyClock::Hour(&World)>=22.,TEXT("engine off at night"));
				NightParkedAt=Time;
				FlintEnvironment::SetReviewCall(FlintWildlife::Deep);
				Hear(TEXT("OwlDeep"),bMissing ? 4.2 : 9.);
				break;
			case 3:
				FlintEnvironment::SetReviewCall(FlintWildlife::FarA);
				Hear(TEXT("OwlFarA"),bMissing ? 2.5 : 13.);
				break;
			case 4:
				FlintEnvironment::SetReviewCall(FlintWildlife::FarB);
				Hear(bMissing ? TEXT("Missing OwlFarB") : TEXT("OwlFarB"),bMissing ? 3.4 : 71.);
				break;
			case 5:
			{
				uint32 Transitions=0, Finished=0;
				FlintEnvironment::ReadNightReview(Transitions,Finished);
				UE_LOG(LogTemp,Display,TEXT("SoundNight fades=%u completed=%u missing=%d parked=%.3f"),
					Transitions,Finished,int32(bMissing),Time-NightParkedAt);
				Check(Finished==(bMissing ? 6u : 14u),TEXT("completed owl phrases"));
				Check(Transitions>=(bMissing ? 1u : 9u),TEXT("cricket crossfades at rest"));
				Check(bMissing || Time-NightParkedAt>=90.,TEXT("uninterrupted night recording"));
				FlintEnvironment::SetReviewCall(0);
				if (bMissing) return Finish(World);
				Freeze=R.Clock.Total.Executed;
				Press(EKeys::Escape);
				Mark(TEXT("Pause"),1.7);
				break;
			}
			case 6: Frozen(); Press(EKeys::Escape); Hear(TEXT("Resume"),1.5); break;
			case 7:
				Freeze=R.Clock.Total.Executed;
				Press(EKeys::M);
				Check(PC->IsMapOpen(),TEXT("night map"));
				Mark(TEXT("Map"),1.7);
				break;
			case 8: Frozen(); Press(EKeys::M); Hear(TEXT("Return"),1.5); break;
			// Include a natural bird interval without forcing its scheduler.
			case 9: CountyClock::Seek(&World,5.47); Hear(TEXT("Dawn"),28.5); break;
			case 10: CountyClock::Seek(&World,12.); Hear(TEXT("Midday"),3.2); break;
			case 11: CountyClock::Seek(&World,20.); Hear(TEXT("Dusk"),3.2); break;
			case 12:
				CountyClock::Seek(&World,22.);
				SeedWind(*Bike,80,5);
				Hear(TEXT("Night 80 mph"),3.6);
				break;
			default:
				Check(R.Shaft().bRunning && R.GetDisplaySpeedMph()>75 && !R.IsFallen(),TEXT("night cruise"));
				Bike->RoadTestInput.Reset();
				return Finish(World);
			}
			return;
		}
		if (bWind && Phase>=3)
		{
			// Each mark is an audio frame index. The WAV exporter skips the
			// seed, mixer ramps and posture acquisition on steady passes.
			CheckWindow(N);
			Check(R.Shaft().bRunning && !R.IsFallen() && E.WorldAudible(),TEXT("wind ride active"));
			if (CruiseMps>0.)
			{
				Check(FMath::Abs(CruiseMps-R.Speed)<.44704,TEXT("wind cruise speed"));
				if (CruiseMps>44. && !bPrevious)
					Check(R.RiderPose().Tuck>.85,TEXT("wind cruise tuck"));
			}
			UE_LOG(LogTemp,Display,TEXT("SoundWind end=%d mph=%.2f rpm=%.0f tuck=%.3f"),
				Phase-1,R.Speed/.44704,R.GetRpm(),R.RiderPose().Tuck);
			auto Window=[&](const FString& Label,double Seconds,EListen Expected=EListen::Audible)
			{
				CheckFrom=N+2*FMath::RoundToInt(.7*Hz);
				Listen=Expected;
				Mark(*Label,Seconds);
			};
			auto Solo=[&](bool bIsolate)
			{
				E.Settings.Motor=bIsolate ? 0.f : 1.f;
				E.Settings.EnvironmentMix.fill(bIsolate ? 0.f : 1.f);
				E.Settings.EnvironmentMix[int32(FlintMix::ELayer::Wind)]=1.f;
			};
			if (Phase<11)
			{
				constexpr int32 Speeds[]={30,60,80,100};
				constexpr int32 Gears[]={3,5,6,6};
				const int32 Index=(Phase-3)%4;
				const bool bIsolate=Phase<7;
				Solo(bIsolate);
				SeedWind(*Bike,Speeds[Index],Gears[Index]);
				Window(FString::Printf(TEXT("%s-%03d"),bIsolate ? TEXT("Wind") : TEXT("Full"),Speeds[Index]),4.8);
			}
			else if (Phase==11)
			{
				SeedWind(*Bike,68,6);
				CruiseMps=0.;
				Bike->RoadTestInput=FVector2D(1.,0.);
				Window(TEXT("Acceleration"),3.6);
			}
			else if (Phase==12)
			{
				ReleaseMps=R.Speed;
				Check(ReleaseMps>73.*.44704,TEXT("wind acceleration"));
				Bike->RoadTestInput=FVector2D::ZeroVector;
				Window(TEXT("Release"),2.8);
			}
			else if (Phase==13)
			{
				Check(R.Speed<ReleaseMps-.5 && R.Speed>50.*.44704,TEXT("wind overrun"));
				Solo(true);
				SeedWind(*Bike,100,6);
				FlintEnvironment::SetReviewTuck(0.f);
				Window(TEXT("Upright-100"),2.9);
			}
			else if (Phase==14)
			{
				FlintEnvironment::SetReviewTuck(1.f);
				Window(TEXT("Tucked-100"),2.9);
			}
			else if (Phase==15)
			{
				FlintEnvironment::SetReviewTuck(-1.f);
				E.Settings.EnvironmentMix[int32(FlintMix::ELayer::Wind)]=0.f;
				Window(TEXT("Muted-100"),1.1,EListen::Quiet);
			}
			else
			{
				Bike->RoadTestInput.Reset();
				return Finish(World);
			}
			return;
		}
		// Isolate the hard-contact bus, then let the live solver own the entire fall.
		if (bSlide && Phase>=2)
		{
			CheckWindow(N);
			if (Phase==2)
			{
				E.Settings.EnvironmentMix.fill(0.f);
				E.Settings.EnvironmentMix[static_cast<int32>(FlintMix::ELayer::Impacts)]=1.f;
				CheckFrom=N+Hz;
				Listen=EListen::Quiet;
				Mark(TEXT("Before fall"),1.);
			}
			else if (Phase==3)
			{
				constexpr float Speed=22.f;
				R.Park(County.Spawn(County.FindEdge(TEXT("AB")),380.));
				R.Speed=Speed;
				R.Manual.bParked=false;
				R.Manual.Wheels.Front.Omega=Speed/.295;
				R.Manual.Wheels.Rear.Omega=Speed/.31;
				R.Manual.Balance.State.RollRad=1.04;
				R.Manual.Balance.State.RollRate=1.2;
				CheckFrom=N+Hz; // exclude the initial impact from the slide check
				Listen=EListen::Audible;
				Mark(TEXT("Pavement fall"),7.);
			}
			else if (Phase==4)
			{
				Check(R.IsCrashed() && R.Crash.bSleeping && PavementSeconds>.5,TEXT("pavement slide to rest"));
				UE_LOG(LogTemp,Display,TEXT("SoundSlide pavement=%.2f distance=%.2f contacts=%u"),PavementSeconds,R.Crash.Distance,LastContact);
				CheckFrom=N;
				Listen=EListen::Quiet;
				Mark(TEXT("At rest"),1.);
			}
			else if (Phase==5)
			{
				R.CrashSound.Reset();
				R.CrashSound.SeedPair();
				Check(R.CrashSound.Evidence==2 && R.CrashSound.Hits.Total==2,TEXT("two physical candidates"));
				CheckFrom=N;
				Mark(TEXT("Glance then barrier"),.85);
			}
			else if (Phase==6)
			{
				CheckPair(N,Hz);
				Bike->RequestRecovery();
				CheckFrom=N+Hz;
				Listen=EListen::Quiet;
				Mark(TEXT("Clear crash transients"),1.);
			}
			else if (Phase>=7 && Phase<=11)
			{
				// Controlled device observations. Only material and active gain
				// change. These do not replace the real County impact replays.
				using FlintContact::ESurface;
				using FlintMix::ELayer;
				const ESurface Kind=Phase==7 ? ESurface::Steel : Phase==8 ? ESurface::Wood : ESurface::Turf;
				E.Settings.EnvironmentMix.fill(0.f);
				if (Phase<11)
					E.Settings.EnvironmentMix[int32(Phase==10 ? ELayer::Grass : ELayer::Impacts)]=1.f;
				R.CrashSound.Reset();
				R.CrashSound.Hits.Add({0.,.80f,.70f,Kind,uint8(FCrashBody::EPart::Fork),750.f,11.f,3800.f});
				CheckFrom=N;
				Listen=Phase==11 ? EListen::Quiet : EListen::Audible;
				const TCHAR* Labels[]={TEXT("Steel fork"),TEXT("Trunk fork"),TEXT("Turf chassis solo"),
					TEXT("Soil solo"),TEXT("Turf fully muted")};
				Mark(Labels[Phase-7],.86);
			}
			else if (Phase>=12 && Phase<=16 && FParse::Param(FCommandLine::Get(),TEXT("ImpactAudit")))
			{
				// Same event, pose and gains across the material controls.
				// The last two controls isolate the load path through rubber.
				using FlintContact::ESurface;
				using FlintMix::ELayer;
				const ESurface Kind=Phase==13 ? ESurface::Wood : Phase==14 ? ESurface::Turf : ESurface::Steel;
				E.Settings.EnvironmentMix.fill(0.f);
				E.Settings.EnvironmentMix[int32(ELayer::Grass)]=E.Settings.EnvironmentMix[int32(ELayer::Impacts)]=1.f;
				R.CrashSound.Reset();
				if (Phase>=15) R.CrashSound.ReviewWheel(Phase==16);
				else
				{
					FCrashBody::FEvent Hit;
					Hit.bStrike=true;
					Hit.bGrass=Kind==ESurface::Turf;
					Hit.bObstacle=!Hit.bGrass;
					Hit.Material=Kind;
					Hit.Part=FCrashBody::EPart::Frame;
					Hit.NormalNs=2300.;
					Hit.NormalMps=16.;
					Hit.WorkJ=-17600.;
					Hit.SlipMps=5.;
					R.CrashSound.ReviewStrike(Hit);
				}
				CheckFrom=N;
				Listen=EListen::Audible;
				const TCHAR* Labels[]={TEXT("Frame steel"),TEXT("Frame wood"),TEXT("Frame soil"),TEXT("Bump"),TEXT("Post")};
				Mark(Labels[Phase-12],1.15);
			}
			else return Finish(World);
			return;
		}
		// Use the actual pause menu and audio device, with a fresh disposable profile.
		if (bMixer && Phase>=2)
		{
			constexpr int32 First=3, After=First+3*FlintMixMenu::ResetRow;
			if (Phase>2 && Phase<=After+3) Frozen();
			CheckWindow(N);
			auto Window=[&](const FString& Name,double Length,EListen Expected,double Settle=.32)
			{
				CheckFrom=N+2*FMath::RoundToInt(Settle*Hz);
				Listen=Expected;
				Mark(*Name,Length);
			};
			auto Repeat=[&](FKey K,int32 Times){ for(int32 I=0;I<Times;++I) Press(K); };
			if (Phase==2)
			{
				Freeze=R.Clock.Total.Executed;
				Press(EKeys::Escape);
				MenuRow("Audio"); Press(EKeys::Enter);
				MenuRow("EnvironmentMix"); Press(EKeys::Enter);
				Window(TEXT("Pause score"),1.65,EListen::Audible,1.1);
			}
			else if (Phase<After)
			{
				const int32 Row=(Phase-First)/3, Stage=(Phase-First)%3;
				if (Stage==0)
				{
					if (Row)
					{
						Repeat(EKeys::Right,20);
						Press(EKeys::Down);
					}
					Press(Row%2 ? EKeys::Gamepad_FaceButton_Bottom : EKeys::Enter);
				}
				else if (Stage==1) Repeat(EKeys::Right,20);
				else Repeat(EKeys::Left,40);
				const int32 Level=Stage==0 ? 1 : Stage==1 ? 2 : 0;
				Check(E.EnvironmentPreviewRow()==Row && E.Settings.EnvironmentMix[Row]==float(Level),TEXT("live preview gain"));
				Window(FString::Printf(TEXT("%s %d"),FlintMixMenu::Channels[Row].Label,Level*100),
					Level ? 1.7 : .7,Level ? EListen::Audible : EListen::Quiet,Level ? .21 : .43);
			}
			else if (Phase==After)
			{
				Press(EKeys::Enter);
				Window(TEXT("Score return"),1.3,EListen::Audible,.55);
			}
			else if (Phase==After+1)
			{
				Repeat(EKeys::Right,20);
				E.Settings.Environment=0.f;
				Press(EKeys::Enter);
				Window(TEXT("Environment mute"),1.,EListen::Quiet,.5);
			}
			else if (Phase==After+2)
			{
				E.Settings.Environment=.6f;
				Window(TEXT("Preview restored"),1.35,EListen::Audible);
			}
			else if (Phase==After+3)
			{
				// With engine off and the environment muted, only the resume gesture
				// should play. Detect a score burst or a preview left running.
				E.Settings.Environment=0.f;
				Press(EKeys::Gamepad_Special_Right);
				Check(E.WorldAudible() && E.EnvironmentPreviewRow()==INDEX_NONE,TEXT("resume stops preview"));
				Window(TEXT("Resume"),1.35,EListen::Quiet,.45);
			}
			else return Finish(World);
			return;
		}
		switch (Phase)
		{
		case 0: Mark(TEXT("Title"),bWind ? .95 : 3.3); break;
		case 1:
			Press(EKeys::Enter);
			Check(E.WorldAudible(),TEXT("begin"));
			R.Park(County.Spawn(0,45.));
			Mark(TEXT("Quiet stop"),bWind ? 1.2 : 3.6); break;
		case 2: Press(EKeys::I); Mark(TEXT("Starter"),2.45); break;
		case 3: Check(R.Shaft().bRunning,TEXT("ignition")); Key(EKeys::C,true); Mark(TEXT("Clutch"),.28); break;
		case 4: Press(EKeys::Q); Mark(TEXT("First gear"),.25); break;
		case 5:
			Check(R.GetGear()==1,TEXT("first"));
			Key(EKeys::C,false); Key(EKeys::T,true); Mark(TEXT("Pull away"),1.55); break;
		case 6: Key(EKeys::T,false); Key(EKeys::W,true); Mark(TEXT("Roll on"),1.25); break;
		case 7:
			Check(R.GetDisplaySpeedMph()>10,TEXT("direct map at speed"));
			Freeze=R.Clock.Total.Executed;
			Press(EKeys::M); Key(EKeys::W,false); Mark(TEXT("Map at speed"),1.7); break;
		case 8: Frozen(); Check(PC->IsMapOpen(),TEXT("map")); Press(EKeys::PageDown); Mark(TEXT("Select store"),.55); break;
		case 9: Press(EKeys::PageDown); Mark(TEXT("Select tower"),.6); break;
		case 10: Press(EKeys::Enter); Mark(TEXT("Choose"),.62); break;
		case 11: Press(EKeys::Escape); Mark(TEXT("Cancel"),.65); break;
		case 12: Frozen(); Press(EKeys::M); Mark(TEXT("Return to road"),1.35); break;
		case 13:
			Check(E.WorldAudible() && R.Clock.Total.Executed>Freeze,TEXT("resumed"));
			Freeze=R.Clock.Total.Executed; Press(EKeys::Escape); Mark(TEXT("Pause"),1.65); break;
		case 14: MenuRow("Controls"); Mark(TEXT("Menu step"),.45); break;
		case 15: Press(EKeys::Enter); Check(E.Menu.SelectedId()=="Steering",TEXT("controls")); Mark(TEXT("Controls"),1.6); break;
		case 16: Press(EKeys::Escape); Check(E.Menu.SelectedId()=="Controls",TEXT("controls to pause")); Mark(TEXT("Back to pause"),1.3); break;
		case 17: Frozen(); Press(EKeys::Escape); Mark(TEXT("Resume"),1.35); break;
		case 18: Press(EKeys::M); Mark(TEXT("Quick open"),.15); break;
		case 19: Press(EKeys::M); Mark(TEXT("Quick return"),1.05); break;
		case 20: Press(EKeys::M); Mark(TEXT("Travel map"),1.1); break;
		case 21: Press(EKeys::PageDown); Mark(TEXT("Store"),.37); break;
		case 22: Press(EKeys::PageDown); Mark(TEXT("Tower"),.37); break;
		case 23: Press(EKeys::PageDown); Mark(TEXT("Canoe Landing"),.65); break;
		case 24: Check(PC->GetCountyMap()->Selected==2,TEXT("river selection")); Press(EKeys::Enter); Mark(TEXT("Travel prompt"),.46); break;
		case 25: Press(EKeys::Right); Mark(TEXT("Accept"),.42); break;
		case 26: Resets=Bike->GetResetCount(); Press(EKeys::Enter); Mark(TEXT("Depart"),1.9); break;
		case 27:
			Check(E.WorldAudible() && Bike->GetResetCount()==Resets+1,TEXT("arrived"));
			Press(EKeys::K); Mark(TEXT("Kill by the river"),4.8); break;
		case 28:
		{
			Check(!R.Shaft().bRunning,TEXT("kill"));
			// Match the live crash fixture's shoulder crossing with the engine off.
			const auto Point=County.Edges[County.FindEdge(TEXT("AB"))].At(270.);
			R.Park(FTransform(Point.T.Rotation()+FRotator(0.,-9.,0.),100.*(Point.P-3.45*Point.R+FVector(0,0,.96))));
			R.Speed=8.7f;
			R.Manual.bParked=false;
			R.Manual.Wheels.Front.Omega=8.7/.295;
			R.Manual.Wheels.Rear.Omega=8.7/.31;
			Mark(TEXT("Coasting across shoulder"),3.8); break;
		}
		case 29:
			Check(bLoose,TEXT("grass transition")); Bike->RequestRecovery(); Mark(TEXT("Recovery"),1.1); break;
		case 30:
			if (PC->Events.NeedsArm())
			{
				Press(EKeys::I);
				Next=Time+.35;
				break;
			}
			if (!R.Shaft().bRunning) Press(EKeys::I);
			Mark(TEXT("Restart"),1.8); break;
		case 31:
			Check(R.Shaft().bRunning,TEXT("restart"));
			Freeze=R.Clock.Total.Executed;
			Press(EKeys::Escape); Mark(TEXT("Long pause"),2.2); break;
		case 32: Press(EKeys::K); Mark(TEXT("Kill in pause"),.83); break;
		case 33: Frozen(); Check(!R.Shaft().bRunning,TEXT("paused kill")); Press(EKeys::Escape); Mark(TEXT("Silent motor return"),2.3); break;
		case 34: E.Settings.Master=0.f; Mark(TEXT("Master mute"),1.5); break;
		default: return Finish(World);
		}
	}
};

void StartSoundReview(APracticeGameMode* Mode)
{
	auto Test=MakeShared<FFlintSoundReview>();
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Mode,[Mode,Test](UWorld* World,ELevelTick,float)
	{
		if (World==Mode->GetWorld()) Test->Tick(*World);
	});
}
#endif
