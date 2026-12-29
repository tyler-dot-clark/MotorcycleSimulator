// Standalone development ride only. The pawn remains the only clock writer.
// Read the final viewport, not a second camera. All file I/O is outside scored rides.
#include "Components/DirectionalLightComponent.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "UnrealClient.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialRelevance.h"
#include "RHIGPUReadback.h"
#include "RenderingThread.h"
#include "Misc/FileHelper.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"

namespace P021Park
{
struct FRecorder : TSharedFromThis<FRecorder,ESPMode::ThreadSafe>
{
	static constexpr int32 Capacity=12, Width=960, Height=360;
	struct FSlot
	{
		TUniquePtr<FRHIGPUTextureReadback> Copy;
		bool TenBit=false;
		FString Row;
	};
	FSlot Slots[Capacity];
	int32 Head=0,Pending=0,Written=0;
	TUniquePtr<FArchive> File;
	FString Index=TEXT("sample,frame,wall,hour,yaw,pitch,x,y,z,camYaw,camPitch,roll\n");
	int32 Frames=0,Count=600,Top=220,Left=480;
	bool Fixed=false,Lock=false;
	// Optional CountyTest reduction. Two luma frames in RAM, no image output.
	struct FShadeStats
	{
		TArray<float> Previous,Delta;
		double Squares=0.;
		float Peak=0.f;
		int32 Events=0;
		void Add(int32 Index,float Value,int32 Frame)
		{
			const float D=Value-Previous[Index];
			if (Frame>=2 && D*Delta[Index]<0.f)
			{
				const float Pulse=FMath::Min(FMath::Abs(D),FMath::Abs(Delta[Index]));
				Squares+=Pulse*Pulse;
				Peak=FMath::Max(Peak,Pulse);
				Events+=Pulse>6.f;
			}
			Previous[Index]=Value;
			Delta[Index]=D;
		}
		void Init(int32 N) { Previous.SetNumZeroed(N); Delta.SetNumZeroed(N); }
		double RMS(int32 Frames) const { return FMath::Sqrt(Squares/(Previous.Num()*FMath::Max(1,Frames-2))); }
	};
	bool bShadeCheck=false;
	FShadeStats Pixels,Blocks;
	float Column[Width/8]{};
	void Reduce(const FColor* Line,int32 Y)
	{
		for (int32 X=0;X<Width;++X)
		{
			const auto C=Line[X];
			const float L=.21f*C.R+.72f*C.G+.07f*C.B;
			Pixels.Add(Y*Width+X,L,Written);
			Column[X/8]+=L;
			if (Y%8==7 && X%8==7)
			{
				Blocks.Add(Y/8*(Width/8)+X/8,Column[X/8]/64.f,Written);
				Column[X/8]=0.f;
			}
		}
	}
	FTransform Pose;
	FDelegateHandle Draw;
	TWeakObjectPtr<UDirectionalLightComponent> Sun;

	// Render thread. Oldest first, never wait for unfinished GPU work.
	void Read(FRHICommandListImmediate& Cmd,FViewport* View,FString Row)
	{
		while (Pending && Slots[Head].Copy->IsReady())
		{
			auto& Slot=Slots[Head];
			int32 Pitch=0,H=0;
			const FColor* Data=static_cast<const FColor*>(Slot.Copy->Lock(Pitch,&H));
			if (Data && Pitch>=Width && H>=Height)
			{
				FColor Line[Width];
				for (int32 Y=0;Y<Height;++Y)
				{
					if (Slot.TenBit)
					{
						const auto* Src=reinterpret_cast<const uint32*>(Data+Y*Pitch);
						for (int32 X=0;X<Width;++X)
						{
							const uint32 V=Src[X];
							Line[X]=FColor((V>>2)&255,(V>>12)&255,(V>>22)&255);
						}
					}
					else FMemory::Memcpy(Line,Data+Y*Pitch,sizeof(Line));
					if (bShadeCheck) Reduce(Line,Y);
					else File->Serialize(Line,sizeof(Line));
				}
				Index+=Slot.Row;
				++Written;
			}
			if (Data) Slot.Copy->Unlock();
			Head=(Head+1)%Capacity;
			--Pending;
		}
		if (Row.IsEmpty()) return;
		auto* Texture=View->GetShaderResourceTexture().GetReference();
		if (!Texture || Texture->GetSizeX()!=1920 || Texture->GetSizeY()!=1080 ||
			(Texture->GetFormat()!=PF_B8G8R8A8 && Texture->GetFormat()!=PF_A2B10G10R10) || Pending==Capacity)
		{
			UE_LOG(LogTemp,Warning,TEXT("P021 dropped format=%d pending=%d %s"),
				Texture ? int32(Texture->GetFormat()) : -1,Pending,*Row);
			return;
		}
		auto& Slot=Slots[(Head+Pending)%Capacity];
		Slot.TenBit=Texture->GetFormat()==PF_A2B10G10R10;
		Slot.Row=MoveTemp(Row);
		if (!Slot.Copy) Slot.Copy=MakeUnique<FRHIGPUTextureReadback>(FName(TEXT("ParkCrop")));
		Cmd.Transition(FRHITransitionInfo(Texture,ERHIAccess::Unknown,ERHIAccess::CopySrc));
		Slot.Copy->EnqueueCopy(Cmd,Texture,FIntVector(Left,Top,0),0,FIntVector(Width,Height,1));
		Cmd.Transition(FRHITransitionInfo(Texture,ERHIAccess::CopySrc,ERHIAccess::RTV));
		++Pending;
	}

	void Sample(UWorld* World,UGameViewportClient* Client)
	{
		const int32 I=Frames++-180;
		if (I<0) return;
		if (I==Count+32)
		{
			Client->OnEndDraw().Remove(Draw);
			FlushRenderingCommands();
			if (bShadeCheck)
				UE_LOG(LogTemp,Display,TEXT("ShadeCheck pixelRMS=%.5f blockRMS=%.5f peak=%.3f events=%d samples=%d"),
					Pixels.RMS(Written),Blocks.RMS(Written),Blocks.Peak,Blocks.Events,Written);
			const bool Saved=(bShadeCheck || File->Close()) && FFileHelper::SaveStringToFile(Index,
				*(FPaths::ProjectSavedDir()/TEXT("Park.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
			UE_LOG(LogTemp,Display,TEXT("P021 capture %s written=%d missing=%d"),
				Saved && Written==Count ? TEXT("complete"):TEXT("incomplete"),Written,Count-Written);
			FPlatformMisc::RequestExit(false);
			return;
		}
		FString Row;
		if (I<Count)
		{
			const auto* PC=World->GetFirstPlayerController();
			if (!PC || !PC->PlayerCameraManager || !Sun.IsValid()) return;
			const auto& Camera=PC->PlayerCameraManager->GetCameraCacheView();
			const auto L=Camera.Location;
			const auto R=Camera.Rotation;
			const auto Dir=Sun->GetComponentRotation();
			Row=FString::Printf(TEXT("%d,%llu,%.8f,%.12f,%.9f,%.9f,%.6f,%.6f,%.6f,%.8f,%.8f,%.8f\n"),
				I,GFrameCounter,FPlatformTime::Seconds(),CountyClock::Hour(World),Dir.Yaw,Dir.Pitch,
				L.X,L.Y,L.Z,R.Yaw,R.Pitch,R.Roll);
		}
		ENQUEUE_RENDER_COMMAND(P021Read)([Self=AsShared(),View=Client->Viewport,Row=MoveTemp(Row)]
			(FRHICommandListImmediate& Cmd) mutable {Self->Read(Cmd,View,MoveTemp(Row));});
	}
};

static void Setup(AMotorcyclePawn& Bike,UCameraComponent* Camera,FTransform& Initial)
{
	const TCHAR* Args=FCommandLine::Get();
	int32 Road=0;
	double Station=0.;
	if (!FParse::Value(Args,TEXT("P021Start="),Road) || Road<-9999 || Road>9999 || !Road ||
		!FParse::Value(Args,TEXT("P021At="),Station) || !FMath::IsFinite(Station)) return;
	const auto* Route=Saddle::ByRoad(FMath::Abs(Road));
	FTransform Spawn;
	if (!Route || Station<0. || Station>Route->Length ||
		!FireTower::SpawnOn(Route->Edge,Station,Road>0 ? 1:-1,Spawn)) return;
	Initial=Spawn;
	UE_LOG(LogTemp,Display,TEXT("P021 park road=%d station=%.3f pose=%s"),Road,Station,*Spawn.ToString());
	const bool bShadeCheck=FParse::Param(Args,TEXT("CountyTest")) && FParse::Param(Args,TEXT("P021ShadeCheck"));
	if (!bShadeCheck && !FParse::Param(Args,TEXT("P021Capture"))) return;
	auto* World=Bike.GetWorld();
	auto* Client=World->GetGameViewport();
	if (!Client) return;
	auto Recorder=MakeShared<FRecorder,ESPMode::ThreadSafe>();
	// Bound short surface studies without changing the original ten-second test.
	int32 Samples=0;
	if (FParse::Param(Args,TEXT("CountyTest")) && FParse::Value(Args,TEXT("P021Samples="),Samples))
		Recorder->Count=FMath::Clamp(Samples,1,Recorder->Count);
	// Use the same native crop size for foliage above the original pavement masks.
	FParse::Value(Args,TEXT("P021Top="),Recorder->Top);
	Recorder->Top=FMath::Clamp(Recorder->Top,0,1080-FRecorder::Height);
	FParse::Value(Args,TEXT("P021Left="),Recorder->Left);
	Recorder->Left=FMath::Clamp(Recorder->Left,0,1920-FRecorder::Width);
	UE_LOG(LogTemp,Display,TEXT("P021 crop x=%d y=%d"),Recorder->Left,Recorder->Top);
	Recorder->Lock=FParse::Param(Args,TEXT("P021Lock"));
	Recorder->Fixed=!FParse::Param(Args,TEXT("P021Live"));
	if (Recorder->Fixed)
	{
		FApp::SetFixedDeltaTime(1./60.);
		FApp::SetUseFixedTimeStep(true);
	}
	if (bShadeCheck)
	{
		Recorder->bShadeCheck=true;
		Recorder->Pixels.Init(FRecorder::Width*FRecorder::Height);
		Recorder->Blocks.Init(FRecorder::Width*FRecorder::Height/64);
	}
	else Recorder->File.Reset(IFileManager::Get().CreateFileWriter(*(FPaths::ProjectSavedDir()/TEXT("Park.bgra"))));
	if (!bShadeCheck && !Recorder->File) { FPlatformMisc::RequestExit(false); return; }
	FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(&Bike,[Recorder,Camera,World](UWorld* W,ELevelTick,float)
	{
		if (World!=W) return;
		if (Recorder->Frames==90)
		{
			Recorder->Pose=Camera->GetComponentTransform();
			for (TActorIterator<AActor> It(World);It;++It)
				if (auto* Light=It->FindComponentByClass<UDirectionalLightComponent>())
					if (Light->IsRegistered() && Light->IsVisible()) Recorder->Sun=Light;
			int32 Groups=0,Animated=0;
			const bool Still=FParse::Param(FCommandLine::Get(),TEXT("P021Still"));
			for (TObjectIterator<UInstancedStaticMeshComponent> It;It;++It)
			{
				if (It->GetWorld()!=World || !It->IsRegistered()) continue;
				++Groups;
				if (It->GetMaterialRelevance(GMaxRHIShaderPlatform).bUsesWorldPositionOffset)
				{
					++Animated;
					UE_LOG(LogTemp,Display,TEXT("P021 WPO group %s"),*GetNameSafe(It->GetStaticMesh()));
				}
				if (Still) It->SetEvaluateWorldPositionOffset(false);
			}
			UE_LOG(LogTemp,Display,TEXT("P021 groups=%d WPO=%d still=%d locked=%d fixedStep=%d"),
				Groups,Animated,Still,Recorder->Lock,Recorder->Fixed);
		}
		if (Recorder->Frames>=90 && Recorder->Lock) Camera->SetWorldTransform(Recorder->Pose);
	});
	Recorder->Draw=Client->OnEndDraw().AddWeakLambda(&Bike,[Recorder,World,Client](){Recorder->Sample(World,Client);});
}
}
