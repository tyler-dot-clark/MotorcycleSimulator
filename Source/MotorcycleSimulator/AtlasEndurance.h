#pragma once

#include "DynamicRHI.h"
#include "RHIStats.h"
#include "RenderTimer.h"

// Development-only, real-time. No viewport readbacks or fixed time steps in
// the timed region. Frame intervals include waits. Thread/GPU counters lag.
struct FAtlasEndurance
{
	struct FTiming
	{
		TArray<float> Samples;
		double Total=0.,Game=0.,Render=0.,Gpu=0.;
		int32 Slow=0,Hitch=0,Severe=0;
		void Add(double Ms)
		{
			Samples.Add(float(Ms));
			Total+=Ms;
			Game+=FPlatformTime::ToMilliseconds(GGameThreadTime);
			Render+=FPlatformTime::ToMilliseconds(GRenderThreadTime);
			Gpu+=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
			Slow+=Ms>33.333;
			Hitch+=Ms>50.;
			Severe+=Ms>100.;
		}
		void Print(const TCHAR* Name)
		{
			const int32 N=Samples.Num();
			if (!N) return;
			Samples.Sort();
			const int32 Tail=FMath::CeilToInt(.01*N);
			double Sum=0.;
			for (int32 I=N-Tail; I<N; ++I) Sum+=Samples[I];
			UE_LOG(LogTemp,Display,TEXT("QA221 timing %s n=%d seconds=%.2f fps=%.2f slow1fps=%.2f p95=%.3f p99=%.3f max=%.3f over33=%d over50=%d over100=%d game=%.3f render=%.3f gpu=%.3f"),
				Name,N,Total*.001,N*1000./Total,Tail*1000./Sum,Samples[FMath::CeilToInt(.95*N)-1],
				Samples[N-Tail],Samples.Last(),Slow,Hitch,Severe,Game/N,Render/N,Gpu/N);
		}
	} All,Climb,Menu;

	enum class EPart { Open, Browse, Pan, Focus, Confirm, Travel, Recover, Park, Kill, Arm, Crank, Launch, Select, Engage, Drive };
	EPart Part=EPart::Open;
	const bool bPilot=FParse::Param(FCommandLine::Get(),TEXT("AtlasQuick"));
	bool bPassed=false,bRunning=false;
	int32 Visits=0,Recoveries=0,Climbs=0,Switches=0,Resets=0,PeakJobs=0,PeakEntries=0,Starts=0;
	double Start=0.,Entered=0.,Previous=0.,NextLog=0.,LongestTrip=0.,Distance=0.,LastD=0.;
	FVector2D Anchor;
	double Zoom=0.;
	void Report(FCountyImagery& Images,double Elapsed)
	{
		const auto S=Images.Stats();
		FTextureMemoryStats Textures;
		RHIGetTextureMemoryStats(Textures);
		const auto Memory=FPlatformMemory::GetStats();
		UE_LOG(LogTemp,Display,TEXT("QA221 sample t=%.1f visits=%d climbs=%d m=%.1f working=%.2f peak=%.2f streaming=%.2f nonstreaming=%.2f atlas=%.2f entries=%d jobs=%d hits=%llu misses=%llu requests=%llu evicted=%llu decoded=%llu uploaded=%llu"),
			Elapsed,Visits,Climbs,Distance,Memory.UsedPhysical/1048576.,Memory.PeakUsedPhysical/1048576.,
			Textures.StreamingMemorySize/1048576.,Textures.NonStreamingMemorySize/1048576.,S.Bytes/1048576.,
			Images.Resident(),S.Pending,S.Hits,S.Misses,S.Requests,S.Evictions,S.Decodes,S.Uploads);
		NextLog=Elapsed+30.;
	}

	bool Tick(ARiderController& PC,AMotorcyclePawn& Bike)
	{
		auto& Atlas=*PC.GetCountyMap();
		auto& Ride=Bike.TestRide();
		const auto& Pos=Bike.CountyPosition();
		const auto& Map=FCounty::Get();
		const auto& Sites=CountyDestinations();
		const auto& Shaft=Ride.Shaft();
		const int32 Edge=Map.FindEdge(TEXT("BN"));
		const double Now=FPlatformTime::Seconds();
		auto Next=[&](EPart P){ Part=P; Entered=Now; };
		auto Fail=[&](const TCHAR* Reason)
		{
			UE_LOG(LogTemp,Error,TEXT("QA221 FAIL %s stage=%d t=%.2f visits=%d reset=%d gate=%d engine=%d killed=%d rpm=%.1f gear=%d speed=%.1f edge=%d selected=%d"),
				Reason,int32(Part),Now-Start,Visits,Bike.GetResetCount(),PC.IsAwaitingNeutral(),Shaft.bRunning,
				Shaft.bKilled,Shaft.Rpm,Ride.GetGear(),Ride.GetSpeedKmh(),Pos.Edge,Atlas.Selected);
			return true;
		};
		if (!Atlas.Imagery || Sites.Num()!=7 || Edge<0) return Fail(TEXT("fixture"));
		auto& Images=*Atlas.Imagery;
		if (!Start)
		{
			All.Samples.Reserve(320000);
			Climb.Samples.Reserve(220000);
			Menu.Samples.Reserve(100000);
			Start=Entered=Previous=Now;
			return false;
		}
		const double T=Now-Entered,Elapsed=Now-Start,Ms=(Now-Previous)*1000.;
		Previous=Now;
		All.Add(Ms);
		if (Part==EPart::Drive) Climb.Add(Ms);
		else if (PC.IsMapOpen()) Menu.Add(Ms);
		if (Ms>50.) UE_LOG(LogTemp,Display,TEXT("QA221 spike t=%.1f ms=%.1f stage=%d"),Elapsed,Ms,int32(Part));
		PeakEntries=FMath::Max(PeakEntries,Images.Resident());
		PeakJobs=FMath::Max(PeakJobs,Images.Pending());
		if (PeakEntries>55 || PeakJobs>4 || Images.Stats().Bytes>125ull*1024*1024) return Fail(TEXT("cache"));
		if (Elapsed>=NextLog) Report(Images,Elapsed);
		if (T>6. && Part!=EPart::Drive) return Fail(TEXT("timeout"));
		auto Send=[&](FKey Key,EInputEvent Event,float Value)
		{
			PC.InputKey(FInputKeyEventArgs::CreateSimulated(Key,Event,Value));
		};
		auto Press=[&](FKey Key){ Send(Key,IE_Pressed,1.f); };
		auto Release=[&](FKey Key){ Send(Key,IE_Released,0.f); };
		auto Tap=[&](FKey Key){ Press(Key); Release(Key); };
		const int32 Site=Visits%Sites.Num();
		const FKey Accept=EKeys::Gamepad_FaceButton_Bottom;
		const FKey RB=EKeys::Gamepad_RightShoulder;
		switch (Part)
		{
		case EPart::Open:
			if (T<.35 || PC.IsAwaitingNeutral()) break;
			bRunning=Shaft.bRunning;
			Resets=Bike.GetResetCount();
			Tap(Visits%2 ? EKeys::M : EKeys::Gamepad_Special_Left);
			if (!PC.IsMapOpen()) return Fail(TEXT("open"));
			Switches=0;
			Next(EPart::Browse);
			break;
		case EPart::Browse:
			if (T<.075*(Switches+1)) break;
			Tap(Switches%3==2 ? EKeys::PageUp : RB);
			if (Atlas.Selected<0) return Fail(TEXT("switch"));
			if (++Switches<8) break;
			Anchor=Atlas.View.Center;
			Zoom=Atlas.View.Scale;
			Press(EKeys::Right);
			Next(EPart::Pan);
			break;
		case EPart::Pan:
		{
			const bool Stop=T>1.45;
			const bool In=FMath::FloorToInt(T*5.)%2==0;
			Send(EKeys::Gamepad_LeftX,IE_Axis,Stop?0.f:-.65f);
			Send(EKeys::Gamepad_LeftY,IE_Axis,Stop?0.f:.86f);
			Send(EKeys::Gamepad_RightTriggerAxis,IE_Axis,!Stop && In?.97f:0.f);
			Send(EKeys::Gamepad_LeftTriggerAxis,IE_Axis,!Stop && !In?.85f:0.f);
			if (!Stop) break;
			Release(EKeys::Right);
			if (Atlas.View.Center.Equals(Anchor,1.) || FMath::IsNearlyEqual(Zoom,Atlas.View.Scale,.001)) return Fail(TEXT("navigation"));
			Tap(EKeys::Gamepad_FaceButton_Left);
			Next(EPart::Focus);
			break;
		}
		case EPart::Focus:
			if (T<.12) break;
			for (int32 I=0;I<=Site;++I) Tap(RB);
			if (Atlas.Selected!=Site) return Fail(TEXT("selection"));
			Next(EPart::Confirm);
			break;
		case EPart::Confirm:
			if (T<.50) break;
			Tap(Accept); Tap(EKeys::Gamepad_DPad_Right); Tap(Accept);
			if (!Atlas.bDeparting) return Fail(TEXT("confirm"));
			Next(EPart::Travel);
			break;
		case EPart::Travel:
			if (PC.Experience->IsOpen() || Bike.HasPendingTravel() || T<1.3 || PC.IsAwaitingNeutral()) break;
			if (!Pos.bLot || Pos.bWorks!=Sites[Site].bWorkshop || Pos.Edge!=Sites[Site].Edge || Ride.GetSpeedKmh() || Ride.GetGear() ||
				Bike.GetResetCount()!=Resets+1 || Shaft.bRunning!=bRunning ||
				(Atlas.View.ToMetres(Bike.GetActorLocation())-FVector2D(Sites[Site].Point)).Size()>.03) return Fail(TEXT("arrival"));
			LongestTrip=FMath::Max(LongestTrip,T);
			++Visits;
			Press(EKeys::R);
			Next(EPart::Recover);
			break;
		case EPart::Recover:
			if (Bike.GetResetCount()!=Resets+2) break;
			Release(EKeys::R);
			if (!Pos.bLot || Pos.bWorks!=Sites[(Visits-1)%Sites.Num()].bWorkshop ||
				Pos.Edge!=Sites[(Visits-1)%Sites.Num()].Edge) return Fail(TEXT("recovery"));
			++Recoveries;
			Next(EPart::Park);
			break;
		case EPart::Park:
			if (T<.35 || PC.IsAwaitingNeutral()) break;
			if ((bPilot && Visits>=7) || (!bPilot && Visits>=100 && Elapsed>=1800.))
			{
				if (!Climbs || !Starts || Visits!=Recoveries) return Fail(TEXT("coverage"));
				Report(Images,Elapsed);
				All.Print(TEXT("all")); Menu.Print(TEXT("map")); Climb.Print(TEXT("ride"));
				UE_LOG(LogTemp,Display,TEXT("QA221 PASS t=%.2f trips=%d recoveries=%d starts=%d climbs=%d metres=%.1f peakEntries=%d peakJobs=%d maxTravelWait=%.2f"),
					Elapsed,Visits,Recoveries,Starts,Climbs,Distance,PeakEntries,PeakJobs,LongestTrip);
				bPassed=true;
				return true;
			}
			if (Visits%(bPilot ? 6 : 10)==0)
			{
				Ride.Reset(Map.Spawn(Edge,25.));
				Bike.RoadTestInput=FVector2D::ZeroVector;
				Next(EPart::Launch);
			}
			else if (Visits%3==2 && Shaft.bRunning)
			{
				Tap(EKeys::K);
				Next(EPart::Kill);
			}
			else if (!Shaft.bRunning)
			{
				Tap(EKeys::I);
				Next(EPart::Crank);
			}
			else Next(EPart::Open);
			break;
		case EPart::Kill:
			if (T<.3 || !Shaft.bKilled || Shaft.bRunning) break;
			Tap(EKeys::I);
			Next(EPart::Arm);
			break;
		case EPart::Arm:
			if (T<.3 || PC.IsAwaitingNeutral()) break;
			if (Shaft.bRunning) return Fail(TEXT("arm"));
			Next(EPart::Open);
			break;
		case EPart::Crank:
			if (!Shaft.bRunning) break;
			++Starts;
			Next(EPart::Open);
			break;
		case EPart::Launch:
			if (T<.6) break;
			if (!Shaft.bRunning) Tap(EKeys::I);
			Press(EKeys::C);
			Next(EPart::Select);
			break;
		case EPart::Select:
			if (T<1.) break;
			if (!Shaft.bRunning) return Fail(TEXT("crank"));
			Tap(EKeys::Q);
			Next(EPart::Engage);
			break;
		case EPart::Engage:
			if (T<.22) break;
			if (Ride.GetGear()!=1) return Fail(TEXT("first"));
			Release(EKeys::C);
			LastD=Pos.D;
			Next(EPart::Drive);
			break;
		case EPart::Drive:
		{
			// Same feedback as the CountyProfile fixture. Only throttle and
			// steering intent are injected during timed riding.
			const auto& E=Map.Edges[Edge];
			const auto Here=E.At(Pos.D);
			const double V=Ride.GetSpeedKmh()/3.6;
			const FVector Velocity=Bike.GetActorForwardVector()*V+Bike.GetActorRightVector()*Ride.Balance().SideMps;
			const double K=(E.At(Pos.D+V*.8+6.).T-E.At(Pos.D+V*.8-6.).T).Dot(Here.R)/12.;
			const double A=V*V*K-.55*(Pos.Offset-1.95)-1.14*Velocity.Dot(Here.R);
			const double Demand=FMath::Atan(A/9.81)/FMath::DegreesToRadians(double(Ride.BalanceSetup().LeanDeg));
			Bike.RoadTestInput=FVector2D(FMath::Clamp(.15+(14.-V)*.25,0.,T<1.4 ? .25 : .6),FMath::Clamp(Demand,-1.,1.));
			Distance+=Pos.D-LastD;
			LastD=Pos.D;
			if (Ride.IsFallen() || Ride.IsBlocked() || !Pos.bValid || !Shaft.bRunning || Pos.Edge!=Edge ||
				(T>4. && V<3.) || Images.MiniPixelsPerPixel()<1.) return Fail(TEXT("drive"));
			if (T<(bPilot ? 12. : 105.)) break;
			Bike.RoadTestInput.Reset();
			++Climbs;
			Next(EPart::Open);
			break;
		}
		}
		return false;
	}
};
