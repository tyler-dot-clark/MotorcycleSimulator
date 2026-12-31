#include "CountyShade.h"

#include "GlobalShader.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Modules/ModuleManager.h"
#include "PixelShaderUtils.h"
#include "PostProcess/PostProcessMaterialInputs.h"
#include "RenderGraphBuilder.h"
#include "SceneUtils.h"
#include "SceneViewExtension.h"
#include "ShaderCore.h"
#include "ShaderCompilerCore.h"
#include "ShaderParameterStruct.h"

#include "RenderGraphUtils.h"
#include "Stages.inl"

class FCountyRevealCS final : public FGlobalShader
{
	DECLARE_GLOBAL_SHADER(FCountyRevealCS);
	SHADER_USE_PARAMETER_STRUCT(FCountyRevealCS,FGlobalShader);
public:
	BEGIN_SHADER_PARAMETER_STRUCT(FParameters,)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, LiveImage)
		SHADER_PARAMETER_RDG_TEXTURE_UAV(RWTexture2D<float4>, ResolvedImage)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, SceneZ)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, HistoryZ)
		SHADER_PARAMETER_SAMPLER(SamplerState, LinearClamp)
		SHADER_PARAMETER(FMatrix44f, ClipHistory)
		SHADER_PARAMETER(FVector4f, ImageMetrics)
		SHADER_PARAMETER(FVector2f, RawInvExtent)
		SHADER_PARAMETER(FVector4f, Jitter)
		SHADER_PARAMETER(FVector4f, Thresholds)
	END_SHADER_PARAMETER_STRUCT()
	static void ModifyCompilationEnvironment(const FGlobalShaderPermutationParameters& Parameters,
		FShaderCompilerEnvironment& Environment)
	{
		FGlobalShader::ModifyCompilationEnvironment(Parameters,Environment);
		Environment.CompilerFlags.Add(CFLAG_AllowTypedUAVLoads);
	}
	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform,ERHIFeatureLevel::SM5);
	}
};
IMPLEMENT_GLOBAL_SHADER(FCountyRevealCS,"/CountyShade/Reveal.usf","MainCS",SF_Compute);

class FCountyShadeModule final : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		AddShaderSourceDirectoryMapping(TEXT("/CountyShade"), FPaths::ProjectDir() / TEXT("Shaders/CountyShade"));
	}
};
IMPLEMENT_MODULE(FCountyShadeModule, CountyShade)

class FCountyShadePS final : public FGlobalShader
{
	DECLARE_GLOBAL_SHADER(FCountyShadePS);
	SHADER_USE_PARAMETER_STRUCT(FCountyShadePS, FGlobalShader);
public:
	class FTravel : SHADER_PERMUTATION_BOOL("COUNTY_TRAVEL");
	class FReconstructed : SHADER_PERMUTATION_BOOL("COUNTY_RECONSTRUCTED");
	using FPermutationDomain = TShaderPermutationDomain<FTravel, FReconstructed>;
	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, CurrentImage)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, PreviousShade)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, WorldDepth)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, PreviousDepth)
		SHADER_PARAMETER_SAMPLER(SamplerState, HistorySampler)
		SHADER_PARAMETER(FMatrix44f, ToPreviousClip)
		SHADER_PARAMETER(FVector2f, ImageSize)
		SHADER_PARAMETER(FVector4f, DisplayToDepth)
		SHADER_PARAMETER(FVector2f, DepthSize)
		SHADER_PARAMETER(uint32, Moving)
		SHADER_PARAMETER(float, NearLimit)
		SHADER_PARAMETER(float, FrameSeconds)
		RENDER_TARGET_BINDING_SLOTS()
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return IsFeatureLevelSupported(Parameters.Platform, ERHIFeatureLevel::SM5);
	}
};
IMPLEMENT_GLOBAL_SHADER(FCountyShadePS, "/CountyShade/Parked.usf", "MainPS", SF_Pixel);

namespace CountyShade
{
	// All history belongs to one standalone rider view, on the render thread.
	class FParkedView final : public FSceneViewExtensionBase
	{
		const FSceneInterface* Scene;
		TRefCountPtr<IPooledRenderTarget> History;
		TRefCountPtr<IPooledRenderTarget> DepthHistory;
		const bool bTravel = FParse::Param(FCommandLine::Get(), TEXT("Travel021"));
		const bool bLowLight = FParse::Param(FCommandLine::Get(), TEXT("Dusk021"));
		bool bMoving = false;
		bool bReportedMotion = false;
		FMatrix44f Reprojection = FMatrix44f::Identity;
		FMatrix LastView = FMatrix::Identity;
		FMatrix LastProjection = FMatrix::Identity;
		FIntPoint LastDepthSize = FIntPoint::ZeroValue;
		EAntiAliasingMethod LastAA = AAM_None;
		uint32 LastFrame = 0;
		bool bBypassed = false;
		bool bReported = false;
		bool bReportedRelease = false;

		// Called only on the single native rider view. Keep all RDG resources within
		// their originating graph. CountyShade already retains previous primary depth.
		const bool bReveal = FParse::Param(FCommandLine::Get(),TEXT("Motion02"));
		bool bReportedReveal = false;
		FRDGBuilder* LiveGraph = nullptr;
		FRDGTextureRef LiveColor = nullptr;
		uint64 LiveFrame = 0;
		FVector2f LastJitter = FVector2f::ZeroVector;
		FVector2f OldJitter = FVector2f::ZeroVector;
		FVector LastEye = FVector::ZeroVector;
		float RevealAmount = 0.f;

		FScreenPassTexture KeepLive(FRDGBuilder& Graph,const FSceneView& View,const FPostProcessMaterialInputs& Inputs)
		{
			const auto Input=Inputs.GetInput(EPostProcessMaterialInput::SceneColor);
			LiveGraph=&Graph;
			LiveFrame=View.Family->FrameCounter;
			LiveColor=nullptr;
			if (Input.TextureSRV && Input.ViewRect==View.UnscaledViewRect && Input.ViewRect.Min==FIntPoint::ZeroValue)
			{
				auto* Texture=Input.TextureSRV->Desc.Texture;
				if (Texture && Texture->Desc.NumSamples==1 && Texture->Desc.ArraySize==1)
					LiveColor=Texture;
			}
			return Inputs.ReturnUntouchedSceneColorForPostProcessing(Graph);
		}

		FScreenPassTexture RejectHidden(FRDGBuilder& Graph,const FSceneView& View,const FPostProcessMaterialInputs& Inputs)
		{
			const auto Input=Inputs.GetInput(EPostProcessMaterialInput::SceneColor);
			const FIntRect Rect=Input.ViewRect;
			const FIntPoint Extent=Rect.Size();
			const auto* Textures=Inputs.SceneTextures.SceneTextures ? Inputs.SceneTextures.SceneTextures->GetContents() : nullptr;
			auto* Live=LiveColor;
			LiveColor=nullptr;
			if (!Live || LiveGraph!=&Graph || LiveFrame!=View.Family->FrameCounter ||
				!Input.TextureSRV || !Textures || !Textures->SceneDepthTexture ||
				RevealAmount<=0.f || !History || !DepthHistory || DepthHistory->GetDesc().Extent!=Extent ||
				LastDepthSize!=Extent || LastAA!=AAM_TemporalAA || Rect!=View.UnscaledViewRect ||
				Rect.Min!=FIntPoint::ZeroValue || Extent.X<=0 || Extent.Y<=0 ||
				Inputs.GetInput(EPostProcessMaterialInput::Velocity).ViewRect!=Rect || Inputs.OverrideOutput.IsValid())
				return Inputs.ReturnUntouchedSceneColorForPostProcessing(Graph);

			const FScreenPassTexture Temporal=FScreenPassTexture::CopyFromSlice(Graph,Input);
			if (Temporal.Texture==Live || Temporal.Texture->Desc.Format!=PF_FloatRGBA ||
				Temporal.Texture->Desc.ArraySize!=1 || Temporal.Texture->Desc.NumSamples!=1 ||
				!EnumHasAnyFlags(Temporal.Texture->Desc.Flags,TexCreate_UAV) ||
				!RHIIsTypedUAVLoadSupported(PF_FloatRGBA) || !RHIIsTypedUAVStoreSupported(PF_FloatRGBA))
				return Inputs.ReturnUntouchedSceneColorForPostProcessing(Graph);

			auto* Params=Graph.AllocParameters<FCountyRevealCS::FParameters>();
			Params->ResolvedImage=Graph.CreateUAV(Temporal.Texture);
			Params->LiveImage=Live;
			Params->SceneZ=Textures->SceneDepthTexture;
			Params->HistoryZ=Graph.RegisterExternalTexture(DepthHistory);
			Params->ClipHistory=Reprojection;
			Params->ImageMetrics=FVector4f(float(Extent.X),float(Extent.Y),1.f/Extent.X,1.f/Extent.Y);
			Params->RawInvExtent=FVector2f(1.f/Live->Desc.Extent.X,1.f/Live->Desc.Extent.Y);
			Params->LinearClamp=TStaticSamplerState<SF_Bilinear,AM_Clamp,AM_Clamp>::GetRHI();
			Params->Jitter=FVector4f(LastJitter.X,LastJitter.Y,OldJitter.X,OldJitter.Y);
			Params->Thresholds=FVector4f(float(LastProjection.M[3][2]/145.),float(LastProjection.M[3][2]/10000000.),RevealAmount,0.f);
			auto* Map=GetGlobalShaderMap(View.GetFeatureLevel());
			TShaderMapRef<FCountyRevealCS> Shader(Map);
			// Native TAA shares the returned image with the history for the next frame.
			// One thread owns each pixel. Read neighbors only from read-only inputs.
			FComputeShaderUtils::AddPass(Graph,RDG_EVENT_NAME("CountyReveal"),Shader,Params,
				FComputeShaderUtils::GetGroupCount(Extent,FIntPoint(8,8)));
			if (!bReportedReveal)
			{
				bReportedReveal=true;
				UE_LOG(LogTemp,Display,TEXT("CountyReveal visibility %dx%d source=%s live=%s amount=%.3f"),Extent.X,Extent.Y,
					Temporal.Texture->Name,Live->Name,RevealAmount);
			}
			return Temporal;
		}
	public:
		FParkedView(const FAutoRegister& Token, const FSceneInterface* InScene)
			: FSceneViewExtensionBase(Token), Scene(InScene) {}

#if WITH_DEV_AUTOMATION_TESTS
		virtual void SetupView(FSceneViewFamily& Fam,FSceneView& V) override
		{
			static bool Seen=false;
			if (!Seen && V.bIsSceneCapture && FParse::Param(FCommandLine::Get(),TEXT("CountyTest")))
			{
				Seen=true;
				UE_LOG(LogTemp,Display,TEXT("MotionRear actualAA=%d temporal=%d aaFlag=%d blur=%d size=%dx%d"),int32(V.AntiAliasingMethod),int32(Fam.EngineShowFlags.TemporalAA),int32(Fam.EngineShowFlags.AntiAliasing),int32(Fam.EngineShowFlags.MotionBlur),V.UnscaledViewRect.Width(),V.UnscaledViewRect.Height());
			}
		}
#endif
		virtual void SubscribeToPostProcessingPass(EPostProcessingPass Pass, const FSceneView& View,
			FPostProcessingPassDelegateArray& Callbacks, bool bEnabled) override
		{
			if (bReveal && bTravel && View.Family->Scene==Scene && View.Family->Views.Num()==1 &&
				!View.bIsSceneCapture && View.bIsGameView && !View.bCameraCut && !View.Family->bWorldIsPaused &&
				View.GetFeatureLevel()>=ERHIFeatureLevel::SM5 && View.AntiAliasingMethod==AAM_TemporalAA &&
				!View.Family->GetTemporalUpscalerInterface() && View.FinalPostProcessSettings.MotionBlurAmount<=0.f)
			{
				if (Pass==EPostProcessingPass::BeforeDOF)
					Callbacks.Add(FPostProcessingPassDelegate::CreateRaw(this,&FParkedView::KeepLive));
				else if (Pass==EPostProcessingPass::MotionBlur && !bEnabled)
					Callbacks.Add(FPostProcessingPassDelegate::CreateRaw(this,&FParkedView::RejectHidden));
			}
#if WITH_DEV_AUTOMATION_TESTS
			MotionStages::Subscribe(Pass,View,Callbacks);
#endif
			if (Pass != EPostProcessingPass::Tonemap || !bEnabled || View.bIsSceneCapture ||
				!View.bIsGameView || View.Family->Scene != Scene || View.Family->Views.Num() != 1 ||
				View.GetFeatureLevel() < ERHIFeatureLevel::SM5) return;

			const auto& Matrices = View.ViewMatrices;
			const FMatrix& Projection = Matrices.GetViewToClipNoAA();
			const FMatrix& WorldToView = Matrices.GetWorldToView();
			bMoving = !WorldToView.Equals(LastView, 1.e-7) || !Projection.Equals(LastProjection, 1.e-7);
			const bool bContinuous = !View.bCameraCut && View.Family->FrameNumber == LastFrame + 1 &&
				View.Family->Time.GetDeltaRealTimeSeconds() < .08f;
			if (bTravel && bContinuous && (bMoving || bReveal))
			{
				// Compose before narrowing to float. The world origin can be kilometres away.
				Reprojection = FMatrix44f((WorldToView * Projection).Inverse() * (LastView * LastProjection));
			}
			if (bReveal)
			{
				const auto J=Matrices.GetTemporalAAJitter();
				OldJitter=LastJitter;
				LastJitter=FVector2f(float(.5*J.X*View.UnscaledViewRect.Width()),float(-.5*J.Y*View.UnscaledViewRect.Height()));
				const double Seconds=View.Family->Time.GetDeltaWorldTimeSeconds();
				const double TravelCm=FVector::Dist(LastEye,Matrices.GetViewOrigin());
				LastEye=Matrices.GetViewOrigin();
				const float Speed=Seconds>0. ? float(.01*TravelCm/Seconds) : 0.f;
				// A visible surface can change even when the viewpoint is stationary.
                // Keep cuts, stalls and discontinuities out of the history test.
                RevealAmount=bContinuous && Seconds>0. && Seconds<=.080 && Speed<120.f ? 1.f : 0.f;
			}
			LastFrame = View.Family->FrameNumber;
			LastView = Matrices.GetWorldToView();
			LastProjection = Matrices.GetViewToClipNoAA();
			if (!bContinuous || (bMoving && !bTravel))
			{
				if (History && !bReportedRelease)
				{
					bReportedRelease = true;
					UE_LOG(LogTemp, Display, TEXT("P021 stationary shade history released on view change"));
				}
				History.SafeRelease();
				DepthHistory.SafeRelease();
				return;
			}
			Callbacks.Add(FPostProcessingPassDelegate::CreateRaw(this, &FParkedView::Resolve));
		}

		FScreenPassTexture Resolve(FRDGBuilder& Graph, const FSceneView& View, const FPostProcessMaterialInputs& Inputs)
		{
			const auto Input = Inputs.GetInput(EPostProcessMaterialInput::SceneColor);
			const auto Rect = Input.ViewRect;
			const auto Extent = Rect.Size();
			const auto* Textures = Inputs.SceneTextures.SceneTextures ? Inputs.SceneTextures.SceneTextures->GetContents() : nullptr;
			// UE 5.9 deferred PostProcessing.cpp supplies Velocity with the same PrimaryViewRect
			// as scene depth, even when SceneColor has been reconstructed to the display size.
			// Only use the rect. Texture allocations can include padding or a larger past view.
			const auto DepthRect = Inputs.GetInput(EPostProcessMaterialInput::Velocity).ViewRect;
			const auto DepthExtent = DepthRect.Size();
			if (!IsTemporalAccumulationBasedMethod(View.AntiAliasingMethod) || View.Family->GetTemporalUpscalerInterface() ||
				!Textures || !Textures->SceneDepthTexture || Rect.Min != FIntPoint::ZeroValue ||
				View.UnscaledViewRect != Rect || DepthRect.Min != FIntPoint::ZeroValue ||
				DepthExtent.X <= 0 || DepthExtent.Y <= 0 || Extent.X <= 0 || Extent.Y <= 0 ||
				DepthExtent.X > Textures->SceneDepthTexture->Desc.Extent.X ||
				DepthExtent.Y > Textures->SceneDepthTexture->Desc.Extent.Y ||
				(DepthRect != Rect && View.PrimaryScreenPercentageMethod != EPrimaryScreenPercentageMethod::TemporalUpscale) ||
				(Inputs.OverrideOutput.IsValid() && Inputs.OverrideOutput.ViewRect != Rect))
			{
				if (!bBypassed)
				{
					UE_LOG(LogTemp, Display, TEXT("CountyShade bypass AA=%d primary=%dx%d color=%dx%d"),
						int32(View.AntiAliasingMethod), DepthExtent.X, DepthExtent.Y, Extent.X, Extent.Y);
					bBypassed = true;
				}
				History.SafeRelease();
				DepthHistory.SafeRelease();
				return Inputs.ReturnUntouchedSceneColorForPostProcessing(Graph);
			}

			const FScreenPassTexture Source = FScreenPassTexture::CopyFromSlice(Graph, Input);
			auto Output = Inputs.OverrideOutput;
			if (!Output.IsValid())
			{
				Output = FScreenPassRenderTarget::CreateFromInput(Graph, Source, ERenderTargetLoadAction::ENoAction, TEXT("CountyShade.Color"));
			}
			// Keep history, motion thresholds and unjittered reprojection in display pixels.
			// A primary resolution or AA change can leave the display extent unchanged.
			const bool bReconstructed = DepthRect != Rect || View.AntiAliasingMethod == AAM_TSR;
			const bool bReuse = History && History->GetDesc().Extent == Extent &&
				LastDepthSize == DepthExtent && LastAA == View.AntiAliasingMethod &&
				(!bTravel || (DepthHistory && DepthHistory->GetDesc().Extent == Extent));
			if (!bReuse)
			{
				UE_LOG(LogTemp, Display, TEXT("CountyShade seed AA=%d primary=%dx%d color=%dx%d remap=%d"),
					int32(View.AntiAliasingMethod), DepthExtent.X, DepthExtent.Y, Extent.X, Extent.Y, int32(bReconstructed));
				bReportedMotion = bReported = bBypassed = false;
			}
			LastDepthSize = DepthExtent;
			LastAA = View.AntiAliasingMethod;
			auto* Next = Graph.CreateTexture(FRDGTextureDesc::Create2D(Extent, PF_FloatRGBA, FClearValueBinding::None,
				TexCreate_RenderTargetable | TexCreate_ShaderResource), TEXT("CountyShade.Next"));
			auto* Params = Graph.AllocParameters<FCountyShadePS::FParameters>();
			Params->CurrentImage = Source.Texture;
			Params->PreviousShade = bReuse ? Graph.RegisterExternalTexture(History) : Source.Texture;
			Params->WorldDepth = Textures->SceneDepthTexture;
			if (bReconstructed)
			{
				// Projection jitter is in clip units. Depth is jittered, resolved colour is not.
				const auto Jitter = View.ViewMatrices.GetTemporalAAJitter();
				Params->DepthSize = FVector2f(float(DepthExtent.X), float(DepthExtent.Y));
				Params->DisplayToDepth = FVector4f(float(DepthExtent.X) / Extent.X, float(DepthExtent.Y) / Extent.Y,
					float(.5 * Jitter.X * DepthExtent.X), float(-.5 * Jitter.Y * DepthExtent.Y));
			}
			FRDGTextureRef NextDepth = nullptr;
			if (bTravel)
			{
				NextDepth = Graph.CreateTexture(FRDGTextureDesc::Create2D(Extent, PF_R16F, FClearValueBinding::None,
					TexCreate_RenderTargetable | TexCreate_ShaderResource), TEXT("CountyShade.Depth"));
				Params->PreviousDepth = bReuse ? Graph.RegisterExternalTexture(DepthHistory) : Params->WorldDepth;
				Params->HistorySampler = TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp>::GetRHI();
				Params->ToPreviousClip = Reprojection;
				Params->ImageSize = FVector2f(float(Extent.X), float(Extent.Y));
				Params->Moving = bMoving ? (bLowLight ? 2u : 1u) : 0u;
				Params->RenderTargets[2] = FRenderTargetBinding(NextDepth, ERenderTargetLoadAction::ENoAction);
			}
			// Reversed-Z, ignore everything within 2.5 metres (including mirrors and dash).
			Params->NearLimit = float(LastProjection.M[2][2] + LastProjection.M[3][2] / 250.);
			Params->FrameSeconds = bReuse ? FMath::Clamp(View.Family->Time.GetDeltaRealTimeSeconds(), .001f, .1f) : 0.f;
			Params->RenderTargets[0] = Output.GetRenderTargetBinding();
			Params->RenderTargets[1] = FRenderTargetBinding(Next, ERenderTargetLoadAction::ENoAction);
			auto* Map = GetGlobalShaderMap(View.GetFeatureLevel());
			FCountyShadePS::FPermutationDomain Permutation;
			Permutation.Set<FCountyShadePS::FTravel>(bTravel);
			Permutation.Set<FCountyShadePS::FReconstructed>(bReconstructed);
			TShaderMapRef<FCountyShadePS> Shader(Map, Permutation);
			FPixelShaderUtils::AddFullscreenPass(Graph, Map, RDG_EVENT_NAME("CountyShade"), Shader, Params, Rect);
#if WITH_DEV_AUTOMATION_TESTS
			MotionStages::After(Graph,View,Output);
#endif
			Graph.QueueTextureExtraction(Next, &History);
			if (NextDepth) Graph.QueueTextureExtraction(NextDepth, &DepthHistory);
			if (bReuse && bMoving && !bReportedMotion)
			{
				bReportedMotion = true;
				UE_LOG(LogTemp, Display, TEXT("P021 moving shade reprojection active %dx%d dusk=%d"), Extent.X, Extent.Y, int32(bLowLight));
			}
			if (bReuse && !bMoving && !bReported)
			{
				bReported = true;
				UE_LOG(LogTemp, Display, TEXT("P021 stationary shade history active %dx%d"), Extent.X, Extent.Y);
			}
			return Output;
		}
	};

	TSharedPtr<ISceneViewExtension, ESPMode::ThreadSafe> Create(const FSceneInterface* Scene)
	{
		return FSceneViewExtensions::NewExtension<FParkedView>(Scene);
	}
}
