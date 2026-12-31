// Included at global scope, after CountyShade.cpp headers. No readback in scored tests.
#if WITH_DEV_AUTOMATION_TESTS
#include "Async/Async.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "PixelFormat.h"
#include "RenderGraphUtils.h"
#include "RHIGPUReadback.h"
#include "ScreenPass.h"

namespace MotionStages
{
    static TAutoConsoleVariable<int32> Grab(TEXT("r.MotionGrab"),0,
        TEXT("CountyTest only. 1 + global frame index during the motion survey."),ECVF_RenderThreadSafe);
    static bool Enabled()
    {
        static const bool Yes=FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
            FParse::Param(FCommandLine::Get(),TEXT("Stages"));
        return Yes;
    }
    struct FItem
    {
        TUniquePtr<FRHIGPUTextureReadback> Copy;
        FString Path;
        int32 Width=0, Height=0, Stride=0;
        uint32 SourceFrame=0;
    };
    static TArray<FItem> Pending;

    // Poll only on a later graph, one surface per frame. Strip row padding before saving.
    static void Drain(uint32 Frame)
    {
        if (!Pending.Num() || Frame-Pending[0].SourceFrame<5 || !Pending[0].Copy->IsReady()) return;
        FItem Job=MoveTemp(Pending[0]);
        Pending.RemoveAt(0,1,EAllowShrinking::No);
        int32 Pitch=0,H=0;
        const auto* Pixels=static_cast<const uint8*>(Job.Copy->Lock(Pitch,&H));
        if (!Pixels || Pitch<Job.Width || H<Job.Height)
        {
            if (Pixels) Job.Copy->Unlock();
            UE_LOG(LogTemp,Error,TEXT("MotionStage readback failed %s pitch=%d height=%d"),*Job.Path,Pitch,H);
            return;
        }
        TArray<uint8> Bytes;
        Bytes.SetNumUninitialized(Job.Stride*Job.Height);
        const int32 Step=Pitch*(Job.Stride/Job.Width);
        for (int32 Y=0;Y<Job.Height;++Y)
            FMemory::Memcpy(Bytes.GetData()+Y*Job.Stride,Pixels+Y*Step,Job.Stride);
        Job.Copy->Unlock();
        AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask,[Path=MoveTemp(Job.Path),Data=MoveTemp(Bytes)]()
        {
            if (!FFileHelper::SaveArrayToFile(Data,*Path))
                UE_LOG(LogTemp,Error,TEXT("MotionStage write failed %s"),*Path);
        });
    }
    static int32 Index()
    {
        const int32 K=Grab.GetValueOnRenderThread()-1;
        return K>=6 && K<=9 ? K : INDEX_NONE;
    }
    static void Queue(FRDGBuilder& Graph,const FSceneView& View,int32 K,const TCHAR* Label,
                      FRDGTextureRef Src,const FIntRect& Rect)
    {
        if (!Src || Src->Desc.NumSamples!=1 || Rect.Min!=FIntPoint::ZeroValue ||
            Rect.Width()!=1920 || Rect.Height()!=1080 ||
            Rect.Width()>Src->Desc.Extent.X || Rect.Height()>Src->Desc.Extent.Y || Pending.Num()>=24)
        {
            UE_LOG(LogTemp,Warning,TEXT("MotionStage unavailable index=%d stage=%s"),K,Label);
            return;
        }
        const EPixelFormat Format=Src->Desc.Format;
        const int32 BPP=GPixelFormats[Format].BlockBytes;
        if (BPP<=0 || BPP>16 || GPixelFormats[Format].BlockSizeX!=1 || GPixelFormats[Format].BlockSizeY!=1) return;
        const FString File=FString::Printf(TEXT("Stage_%02d_%s.bin"),K,Label);
        auto& Job=Pending.AddDefaulted_GetRef();
        Job.SourceFrame=View.Family->FrameNumber;
        Job.Copy=MakeUnique<FRHIGPUTextureReadback>(FName(TEXT("MotionStages")));
        Job.Path=FPaths::ProjectSavedDir()/File;
        Job.Width=Rect.Width();
        Job.Height=Rect.Height();
        Job.Stride=BPP*Job.Width;
        AddEnqueueCopyPass(Graph,Job.Copy.Get(),Src,FResolveRect(Rect));
        UE_LOG(LogTemp,Display,TEXT("MotionStage index=%d frame=%u stage=%s size=%dx%d format=%s bpp=%d srgb=%d file=%s"),
            K,Job.SourceFrame,Label,Job.Width,Job.Height,GetPixelFormatString(Format),BPP,
            int32(EnumHasAnyFlags(Src->Desc.Flags,TexCreate_SRGB)),*File);
    }

    using EPass=ISceneViewExtension::EPostProcessingPass;
    static void Subscribe(EPass Pass,const FSceneView& View,FPostProcessingPassDelegateArray& Callbacks)
    {
        if (!Enabled() || !View.Family) return;
        if (View.bIsSceneCapture)
        {
            static bool Seen=false;
            if (!Seen && View.UnscaledViewRect.Width()==576)
            {
                Seen=true;
                UE_LOG(LogTemp,Display,TEXT("MotionStage rear size=%dx%d actualAA=%d temporal=%d blur=%d"),
                    View.UnscaledViewRect.Width(),View.UnscaledViewRect.Height(),int32(View.AntiAliasingMethod),
                    int32(View.Family->EngineShowFlags.TemporalAA),int32(View.Family->EngineShowFlags.MotionBlur));
            }
            return;
        }
        if (!View.bIsGameView || View.Family->Views.Num()!=1) return;
        if (Pass==EPass::BeforeDOF) Drain(View.Family->FrameNumber);
        if (Pass!=EPass::BeforeDOF && Pass!=EPass::MotionBlur && Pass!=EPass::Tonemap) return;
        const int32 K=Index();
        if (K==INDEX_NONE || View.UnscaledViewRect.Size()!=FIntPoint(1920,1080)) return;
        Callbacks.Add(FPostProcessingPassDelegate::CreateLambda(
            [K,Pass](FRDGBuilder& Graph,const FSceneView& V,const FPostProcessMaterialInputs& Inputs)
        {
            const auto Color=Inputs.GetInput(EPostProcessMaterialInput::SceneColor);
            if (Color.TextureSRV)
                Queue(Graph,V,K,Pass==EPass::BeforeDOF ? TEXT("Before") :
                      (Pass==EPass::MotionBlur ? TEXT("Temporal") : TEXT("Tone")),
                      Color.TextureSRV->Desc.Texture,Color.ViewRect);
            if (Pass==EPass::BeforeDOF)
            {
                const auto J=V.ViewMatrices.GetTemporalAAJitter();
                const auto P=V.ViewMatrices.GetViewToClipNoAA();
                UE_LOG(LogTemp,Display,TEXT("MotionProjection index=%d frame=%u aa=%d cut=%d jitterX=%.8f jitterY=%.8f projX=%.8f projY=%.8f projZ=%.10f projW=%.8f blur=%.8f"),
                    K,V.Family->FrameNumber,int32(V.AntiAliasingMethod),int32(V.bCameraCut),
                    J.X*960.,-J.Y*540.,P.M[0][0],P.M[1][1],P.M[2][2],P.M[3][2],V.FinalPostProcessSettings.MotionBlurAmount);
                const FMatrix A=V.ViewMatrices.GetWorldToView()*P;
                for (int32 I=0;I<4;++I)
                    UE_LOG(LogTemp,Display,TEXT("MotionMatrix index=%d row=%d a=%.12g b=%.12g c=%.12g d=%.12g"),
                        K,I,A.M[I][0],A.M[I][1],A.M[I][2],A.M[I][3]);
                const auto Velocity=Inputs.GetInput(EPostProcessMaterialInput::Velocity);
                if (Velocity.TextureSRV)
                    Queue(Graph,V,K,TEXT("Velocity"),Velocity.TextureSRV->Desc.Texture,Velocity.ViewRect);
                const auto* Textures=Inputs.SceneTextures.SceneTextures ? Inputs.SceneTextures.SceneTextures->GetContents() : nullptr;
                const auto D=Textures ? Textures->SceneDepthTexture : nullptr;
                if (D && D->Desc.NumSamples==1 && D->Desc.Extent.X>=1920 && D->Desc.Extent.Y>=1080 &&
                    Color.ViewRect==FIntRect(0,0,1920,1080))
                {
                    auto* Depth=Graph.CreateTexture(FRDGTextureDesc::Create2D(FIntPoint(1920,1080),PF_R32_FLOAT,
                        FClearValueBinding::None,TexCreate_RenderTargetable|TexCreate_ShaderResource),TEXT("MotionStage.Depth"));
                    AddDrawTexturePass(Graph,FScreenPassViewInfo(V),D,Depth,FIntPoint::ZeroValue,FIntPoint::ZeroValue,
                        FIntPoint(1920,1080),TStaticSamplerState<SF_Point>::GetRHI());
                    Queue(Graph,V,K,TEXT("Depth"),Depth,Color.ViewRect);
                }
            }
            return Inputs.ReturnUntouchedSceneColorForPostProcessing(Graph);
        }));
    }
    static void After(FRDGBuilder& Graph,const FSceneView& View,const FScreenPassTexture& Output)
    {
        if (!Enabled() || View.bIsSceneCapture || !View.bIsGameView) return;
        const int32 K=Index();
        if (K!=INDEX_NONE) Queue(Graph,View,K,TEXT("Shade"),Output.Texture,Output.ViewRect);
    }
}
#endif
