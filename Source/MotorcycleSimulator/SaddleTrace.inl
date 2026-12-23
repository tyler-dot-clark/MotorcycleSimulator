// R07 game world only. Sample at the end of the game frame, including the
// camera cache for the rendered view. A renderer message is a delayed signal,
// never an attribution to a particular submitted frame or primitive.
#include "AssistedRide.h"
#include "MotorcyclePawn.h"
#include "Camera/PlayerCameraManager.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Async/Async.h"

namespace Saddle
{
	struct FShadowSample
	{
		uint64 Frame;
		double Time,Ms,Station;
		FVector Position,Eye,Sun;
		FRotator Look;
		float Fov,Speed,Lean;
		int32 Dir,CellId,Chunks,Relief,Blocks,Plants,Added,Removed,Mirror,Crash,Reset,Lost,Warning;
	};
	static bool WriteSamples(const TArray<FShadowSample>& Rows,const FString& Path)
	{
		FString Out=TEXT("frame,seconds,ms,station,x,y,z,eyeX,eyeY,eyeZ,pitch,yaw,roll,fov,sunX,sunY,sunZ,mps,lean,dir,cell,chunks,relief,blocks,plants,added,removed,mirror,crash,reset,dropped,warning\n");
		Out.Reserve(Rows.Num()*220+512);
		for (const auto& A:Rows)
			Out.Appendf(TEXT("%llu,%.5f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.2f,%.5f,%.5f,%.5f,%.3f,%.2f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n"),
				A.Frame,A.Time,A.Ms,A.Station,A.Position.X,A.Position.Y,A.Position.Z,A.Eye.X,A.Eye.Y,A.Eye.Z,
				A.Look.Pitch,A.Look.Yaw,A.Look.Roll,A.Fov,A.Sun.X,A.Sun.Y,A.Sun.Z,A.Speed,A.Lean,A.Dir,A.CellId,
				A.Chunks,A.Relief,A.Blocks,A.Plants,A.Added,A.Removed,A.Mirror,A.Crash,A.Reset,A.Lost,A.Warning);
		return FFileHelper::SaveStringToFile(Out,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	struct FWatch final : FOutputDevice
	{
		std::atomic<int32> Flags{0};
		TArray<FShadowSample> Rows;
		double Start=FPlatformTime::Seconds(),Previous=Start;
		int32 Next=0;
		bool bSweep=false;
		FDelegateHandle Tick;

		virtual void Serialize(const TCHAR* Message,ELogVerbosity::Type Level,const FName&) override
		{
			if (Level!=ELogVerbosity::Warning || (!FCString::Stristr(Message,TEXT("[VSM]")) &&
				!FCString::Stristr(Message,TEXT("Virtual Shadow Map")))) return;
			if (FCString::Stristr(Message,TEXT("Marking Job Queue overflow"))) Flags.fetch_or(1);
			if (FCString::Stristr(Message,TEXT("Page Pool overflow"))) Flags.fetch_or(4);
		}

		void Sample(AActor* Owner,const SaddleScene::FWindow& Window)
		{
			const auto* PC=Owner->GetWorld()->GetFirstPlayerController();
			auto* Bike=PC ? Cast<AMotorcyclePawn>(PC->GetPawn()) : nullptr;
			if (!Bike || !PC->PlayerCameraManager) return;
			const double Now=FPlatformTime::Seconds();
			const auto& V=PC->PlayerCameraManager->GetCameraCacheView();
			const auto& R=Bike->TestRide();
			const auto P=Bike->GetActorLocation()*.01;
			// The navigation identity is invalid during a slide. Use the baked
			// triangle instead, with -1 for a point beyond the road surface.
			FireTowerData::Hit Hit{};
			const auto& Map=FireTower::Data();
			const double S=Map.Query(P.X,P.Y,Hit) && Hit.S>=MinStation() && Hit.S<=MaxStation() ? Hit.S : -1.;
			const auto K=Map.At(FMath::Max(S,MinStation()));
			const auto F=Bike->GetActorForwardVector();
			const bool Changed=ForestFrame==GFrameCounter;
			const int32 Warning=Flags.exchange(0);
			FShadowSample A{GFrameCounter,Now-Start,1000.*(Now-Previous),S,P,V.Location*.01,Window.LastSun,
				V.Rotation,V.FOV,R.GetSignedSpeedKmh()/3.6f,R.GetLeanDegrees(),S<0. ? 0 : (K.TX*F.X+K.TY*F.Y>=0. ? 1:-1),
				Window.Current,Window.LiveChunks,Window.LiveRelief,ResidentBlocks,ForestLive,Changed ? ForestAdded:0,
				Changed ? ForestRemoved:0,int32(MirrorFrame==GFrameCounter),int32(R.IsCrashed()),Bike->GetResetCount(),
				int32(R.Clock.DroppedSteps()),Warning};
			Previous=Now;
			if (bSweep) Rows.Add(A);
			else { Rows[Next]=A; Next=(Next+1)%Rows.Num(); }
			if (!Warning) return;
			TArray<FShadowSample> Recent;
			for (int32 I=FMath::Min(Rows.Num(),2048);I>0;--I)
			{
				const auto& Row=Rows[(Next+Rows.Num()-I)%Rows.Num()];
				if (Row.Time>0.) Recent.Add(Row);
			}
			const FString File=FPaths::ProjectSavedDir()/TEXT("SaddleVSM")/
				FString::Printf(TEXT("%s-%llu.csv"),*FDateTime::UtcNow().ToString(),A.Frame);
			UE_LOG(LogTemp,Display,TEXT("Saddle shadow evidence flags=%d frame=%llu station=%.2f file=%s"),Warning,A.Frame,S,*File);
			Async(EAsyncExecution::ThreadPool,[Path=File,Data=MoveTemp(Recent)] {
				if (!WriteSamples(Data,Path)) UE_LOG(LogTemp,Error,TEXT("Could not save %s"),*Path);
			});
		}
	};
	static TSharedPtr<FWatch> Watch;
	bool SaveSweep()
	{
		return Watch && Watch->bSweep && !Watch->Rows.IsEmpty() &&
			WriteSamples(Watch->Rows,FPaths::ProjectSavedDir()/TEXT("SaddleSweep.csv"));
	}
	static void WatchShadows(AActor* Owner,TSharedRef<SaddleScene::FWindow> Window)
	{
		if (Watch || !FApp::IsGame() || GIsEditor) return;
		Watch=MakeShared<FWatch>();
		Watch->bSweep=FParse::Param(FCommandLine::Get(),TEXT("SaddleSweep")) &&
			FParse::Param(FCommandLine::Get(),TEXT("CountyTest"));
		if (Watch->bSweep) Watch->Rows.Reserve(120000);
		else Watch->Rows.SetNumZeroed(2048);
		GLog->AddOutputDevice(Watch.Get());
		Watch->Tick=FCoreDelegates::OnEndFrame.AddWeakLambda(Owner,[Owner,Window] {
			if (Watch) Watch->Sample(Owner,Window.Get());
		});
		FWorldDelegates::OnWorldCleanup.AddLambda([Scene=Owner->GetWorld()](UWorld* World,bool,bool) {
			if (World!=Scene || !Watch) return;
			FCoreDelegates::OnEndFrame.Remove(Watch->Tick);
			GLog->RemoveOutputDevice(Watch.Get());
			Watch.Reset();
		});
	}
}
