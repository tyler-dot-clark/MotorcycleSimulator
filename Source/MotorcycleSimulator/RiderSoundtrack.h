#pragma once

#include "AudioDevice.h"
#include "AudioDeviceManager.h"
#include "Engine/World.h"
#include "FlintTap.h"

// Development only. Re-run the film controls on the mixer clock. Offline
// screenshot readbacks can take much longer than the frame they represent.
struct FRiderSoundtrack
{
	TSharedRef<FFlintTap,ESPMode::ThreadSafe> Tap=MakeShared<FFlintTap,ESPMode::ThreadSafe>();
	FString Marks;
	int32 SceneStart=0,Frames=0,MaxLate=0;
	bool Active=false;
	bool Ready(UWorld& World,int32 Frame,const TCHAR* Name)
	{
		if (!Active)
		{
			auto Device=World.GetAudioDevice();
			if (!Device) return false;
			Device->RegisterSubmixBufferListener(Tap,Device->GetMainSubmixObject());
			Active=true;
		}
		const int32 N=Tap->Count.load(std::memory_order_acquire)/2,Hz=Tap->Rate.load();
		if (!Hz || N<Hz/2) return false;
		if (!Frame)
		{
			// Keep a short tail between scenes for queued audio. Include the
			// final End sentinel so the last frame also has time to render.
			if (N<SceneStart+Frames*Hz/30+Hz/5) return false;
			SceneStart=N;
			Marks+=FString::Printf(TEXT("%d\t%s\n"),N,Name);
			UE_LOG(LogTemp,Display,TEXT("RiderSoundtrack %s at %d"),Name,N);
		}
		const int32 Late=N-SceneStart-Frame*Hz/30;
		if (Late<0) return false;
		MaxLate=FMath::Max(MaxLate,Late);
		Frames=Frame+1;
		return true;
	}
	bool Finish(UWorld& World)
	{
		auto Device=World.GetAudioDevice();
		if (Active && Device) Device->UnregisterSubmixBufferListener(Tap,Device->GetMainSubmixObject());
		const int32 N=Tap->Count.load(std::memory_order_acquire),Hz=Tap->Rate.load();
		double Peak=0.;
		for (int32 I=0;I<N;++I)
		{
			if (!FMath::IsFinite(Tap->Audio[I])) return false;
			Peak=FMath::Max(Peak,FMath::Abs(double(Tap->Audio[I])));
		}
		UE_LOG(LogTemp,Display,TEXT("RiderSoundtrack Hz=%d samples=%d peak=%.6f maxLateMs=%.2f"),
			Hz,N,Peak,1000.*MaxLate/FMath::Max(1,Hz));
		return Hz>0 && Peak>.001 && Peak<1. && N<Tap->Audio.Num() && Tap->Save(N,Hz,Marks);
	}
};
