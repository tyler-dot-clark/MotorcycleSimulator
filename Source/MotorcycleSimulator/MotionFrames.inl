// CountyTest only. Copy the resolved viewport on consecutive draws, with no
// synchronous read or disk write until the camera segment has ended.
#include "RHIGPUReadback.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
namespace MotionStudy
{
    struct FRecorder : TSharedFromThis<FRecorder,ESPMode::ThreadSafe>
    {
        struct FSlot
        {
            TUniquePtr<FRHIGPUTextureReadback> Copy;
            int32 Id=-1;
            bool Ten=false;
        };
        static constexpr int32 Capacity=12;
        FSlot Slots[Capacity];
        TArray<FColor> Images[24];
        int32 Head=0,Pending=0,Next=-1;
        FDelegateHandle Handle;
        void Read(FRHICommandListImmediate& Cmd,FViewport* View,int32 Id)
        {
            while (Pending && Slots[Head].Copy->IsReady())
            {
                auto& Slot=Slots[Head];
                int32 Pitch=0,H=0;
                const auto* Data=static_cast<const FColor*>(Slot.Copy->Lock(Pitch,&H));
                if (Data && Pitch>=1920 && H>=1080)
                {
                    auto& Image=Images[Slot.Id];
                    Image.SetNumUninitialized(1920*1080);
                    for (int Y=0;Y<1080;++Y)
                    {
                        auto* Dst=Image.GetData()+1920*Y;
                        if (Slot.Ten)
                        {
                            const auto* Src=reinterpret_cast<const uint32*>(Data+Y*Pitch);
                            for (int X=0;X<1920;++X)
                            {
                                const uint32 V=Src[X];
                                Dst[X]=FColor((V>>2)&255,(V>>12)&255,(V>>22)&255);
                            }
                        }
                        else FMemory::Memcpy(Dst,Data+Y*Pitch,1920*sizeof(FColor));
                    }
                }
                if (Data) Slot.Copy->Unlock();
                Head=(Head+1)%Capacity;
                --Pending;
            }
            if (Id<0) return;
            auto* Texture=View->GetShaderResourceTexture().GetReference();
            if (!Texture || Texture->GetSizeX()!=1920 || Texture->GetSizeY()!=1080 || Pending==Capacity ||
                (Texture->GetFormat()!=PF_B8G8R8A8 && Texture->GetFormat()!=PF_A2B10G10R10))
            {
                UE_LOG(LogTemp,Error,TEXT("Motion viewport unavailable %d"),Id);
                return;
            }
            auto& Slot=Slots[(Head+Pending)%Capacity];
            Slot.Id=Id;
            Slot.Ten=Texture->GetFormat()==PF_A2B10G10R10;
            if (!Slot.Copy) Slot.Copy=MakeUnique<FRHIGPUTextureReadback>(FName(TEXT("MotionView")));
            Cmd.Transition(FRHITransitionInfo(Texture,ERHIAccess::Unknown,ERHIAccess::CopySrc));
            Slot.Copy->EnqueueCopy(Cmd,Texture,FIntVector(0,0,0),0,FIntVector(1920,1080,1));
            Cmd.Transition(FRHITransitionInfo(Texture,ERHIAccess::CopySrc,ERHIAccess::RTV));
            ++Pending;
        }
        void Begin(UGameViewportClient* Client)
        {
            Handle=Client->OnEndDraw().AddLambda([Self=AsShared(),Client]()
            {
                const int32 Id=Self->Next;
                Self->Next=-1;
                ENQUEUE_RENDER_COMMAND(MotionView)([Self,View=Client->Viewport,Id](FRHICommandListImmediate& Cmd){Self->Read(Cmd,View,Id);});
            });
        }
        bool Save(int32 Section)
        {
            FlushRenderingCommands();
            if (Pending) return false;
            for (int I=0;I<24;++I)
            {
                if (FParse::Param(FCommandLine::Get(),TEXT("MotionSlice")) && (I<5 || I>=13))
                {
                    Images[I].Reset();
                    continue;
                }
                const FString Path=FPaths::ProjectSavedDir()/FString::Printf(TEXT("M%02d_%03d.bgra"),Section,I);
                if (Images[I].Num()!=1920*1080 ||
                    !FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(Images[I].GetData()),Images[I].Num()*4),*Path)) return false;
                Images[I].Reset();
            }
            return true;
        }
    };
}
