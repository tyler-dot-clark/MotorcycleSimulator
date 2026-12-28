// Opt-in delivery validation only, never part of a scored run. The two glass
// meshes reverse U, so the left pane samples the right side of the rear feed.
// Read the *shader texture* after drawing, including on frames without a new
// request. An unchanged image stays unchanged in the trace. No injected marks.
#include "Misc/CoreDelegates.h"
#include "Misc/Crc.h"
#include "RHIGPUReadback.h"
#include "RenderingThread.h"

struct FP2RearDelivery : TSharedFromThis<FP2RearDelivery,ESPMode::ThreadSafe>
{
	struct FStamp
	{
		uint64 Frame=0, Request=MAX_uint64;
		double Time=0., Submitted=0., Hz=0.;
		float Bars=0.f, Lean=0.f;
		int32 Bound=0;
	};
	FStamp Current;
	TWeakObjectPtr<USceneCaptureComponent2D> Camera;
	TWeakObjectPtr<UProceduralMeshComponent> Glass[2];

	FP2RearDelivery(USceneCaptureComponent2D* View,USceneComponent* Mount,UMaterialInstanceDynamic* Image)
		: Camera(View)
	{
		for (USceneComponent* Child:Mount->GetAttachChildren())
		{
			auto* Pane=Cast<UProceduralMeshComponent>(Child);
			if (!Pane || Pane->GetMaterial(0)!=Image) continue;
			const FProcMeshSection* Section=Pane->GetProcMeshSection(0);
			if (!Section || Section->ProcVertexBuffer.IsEmpty()) continue;
			// LiveGlass builds both meshes in steering space with opposite Y.
			const bool Left=Section->ProcVertexBuffer[0].Position.Y<0.;
			Glass[Left ? 0 : 1]=Pane;
			UE_LOG(LogTemp,Display,TEXT("P2Glass pane=%s mesh=%s material=%s target=%s"),
				Left ? TEXT("left") : TEXT("right"),*Pane->GetName(),*Image->GetPathName(),*View->TextureTarget->GetPathName());
		}
	}

	void EndFrame()
	{
		auto* View=Camera.Get();
		if (!View || !View->TextureTarget || Current.Request==MAX_uint64) return;
		auto* Target=View->TextureTarget.Get();
		auto* Resource=Target->GameThread_GetRenderTargetResource();
		if (!Resource) return;
		Current.Frame=GFrameCounter;
		Current.Time=FPlatformTime::Seconds();
		Current.Bound=0;
		for (int32 I=0; I<2; ++I)
		{
			auto* Pane=Glass[I].Get();
			auto* MID=Pane && Pane->IsRegistered() ? Cast<UMaterialInstanceDynamic>(Pane->GetMaterial(0)) : nullptr;
			if (MID && MID->K2_GetTextureParameterValue(TEXT("RearCamera"))==Target)
				Current.Bound|=1<<I;
		}
		ENQUEUE_RENDER_COMMAND(P2CheckMirrorTexture)(
			[Self=AsShared(),Resource,Stamp=Current](FRHICommandListImmediate& Cmd)
			{
				Self->Inspect(Cmd,Resource->GetTextureRHI().GetReference(),Stamp);
			});
	}

	// Render-thread FIFO. Retire only completed copies. Frame stamps refer to
	// game submission of the observed texture, never to CPU readback completion.
	struct FSlot
	{
		TUniquePtr<FRHIGPUTextureReadback> Copy;
		FStamp Stamp;
		int32 Width=0, Height=0;
	};
	static constexpr int32 Capacity=12;
	FSlot Slots[Capacity];
	int32 Head=0, Pending=0;

	static uint32 ImageId(const uint16* RGBA,int32 Pitch,int32 X,int32 Top)
	{
		// LiveGlass UV centers .705 and .295. Disjoint 112 x 64 interiors
		// exclude the overlapping central lane, invisible corners and alpha.
		uint32 Crc=0;
		for (int32 Y=Top; Y<Top+64; ++Y)
		{
			const uint16* Src=RGBA+4*(Y*Pitch+X);
			uint16 RGB[112*3];
			for (int32 I=0; I<112; ++I)
				for (int32 C=0; C<3; ++C)
					RGB[3*I+C]=Src[4*I+C];
			Crc=FCrc::MemCrc32(RGB,sizeof(RGB),Crc);
		}
		return Crc;
	}

	void Inspect(FRHICommandListImmediate& Cmd,FRHITexture* Texture,const FStamp& Sample)
	{
		while (Pending>0 && Slots[Head].Copy->IsReady())
		{
			auto& Slot=Slots[Head];
			int32 Pitch=0, Height=0;
			const auto* Pixels=static_cast<const uint16*>(Slot.Copy->Lock(Pitch,&Height));
			const auto& S=Slot.Stamp;
			if (Pixels && Pitch>=Slot.Width && Height>=Slot.Height)
			{
				const int32 Top=97*Slot.Height/176-32;
				const uint32 Left=ImageId(Pixels,Pitch,406*Slot.Width/576-56,Top);
				const uint32 Right=ImageId(Pixels,Pitch,170*Slot.Width/576-56,Top);
				UE_LOG(LogTemp,Display,TEXT("P2Delivery frame=%llu time=%.6f request=%llu submitted=%.6f hz=%.1f bound=%d left=%08x right=%08x bars=%.4f lean=%.4f"),
					S.Frame,S.Time,S.Request,S.Submitted,S.Hz,S.Bound,Left,Right,S.Bars,S.Lean);
			}
			else UE_LOG(LogTemp,Warning,TEXT("P2Delivery unreadable frame=%llu pitch=%d height=%d"),S.Frame,Pitch,Height);
			if (Pixels) Slot.Copy->Unlock();
			Head=(Head+1)%Capacity;
			--Pending;
		}
		if (!Texture || Texture->GetFormat()!=PF_FloatRGBA || Texture->GetSizeX()<576 ||
			Texture->GetSizeY()<176 || Texture->GetSizeX()*11!=Texture->GetSizeY()*36 || Pending==Capacity)
		{
			UE_LOG(LogTemp,Warning,TEXT("P2Delivery skipped frame=%llu pending=%d"),Sample.Frame,Pending);
			return;
		}
		auto& Slot=Slots[(Head+Pending)%Capacity];
		Slot.Stamp=Sample;
		Slot.Width=Texture->GetSizeX();
		Slot.Height=Texture->GetSizeY();
		if (!Slot.Copy) Slot.Copy=MakeUnique<FRHIGPUTextureReadback>(FName(TEXT("P2Delivery")));
		Cmd.Transition(FRHITransitionInfo(Texture,ERHIAccess::SRVMask,ERHIAccess::CopySrc));
		Slot.Copy->EnqueueCopy(Cmd,Texture);
		Cmd.Transition(FRHITransitionInfo(Texture,ERHIAccess::CopySrc,ERHIAccess::SRVMask));
		++Pending;
	}
};
