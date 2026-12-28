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
#include "ShaderParameterStruct.h"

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

	public:
		FParkedView(const FAutoRegister& Token, const FSceneInterface* InScene)
			: FSceneViewExtensionBase(Token), Scene(InScene) {}

		virtual void SubscribeToPostProcessingPass(EPostProcessingPass Pass, const FSceneView& View,
			FPostProcessingPassDelegateArray& Callbacks, bool bEnabled) override
		{
			if (Pass != EPostProcessingPass::Tonemap || !bEnabled || View.bIsSceneCapture ||
				!View.bIsGameView || View.Family->Scene != Scene || View.Family->Views.Num() != 1 ||
				View.GetFeatureLevel() < ERHIFeatureLevel::SM5) return;

			const auto& Matrices = View.ViewMatrices;
			const FMatrix& Projection = Matrices.GetViewToClipNoAA();
			const FMatrix& WorldToView = Matrices.GetWorldToView();
			bMoving = !WorldToView.Equals(LastView, 1.e-7) || !Projection.Equals(LastProjection, 1.e-7);
			const bool bContinuous = !View.bCameraCut && View.Family->FrameNumber == LastFrame + 1 &&
				View.Family->Time.GetDeltaRealTimeSeconds() < .08f;
			if (bTravel && bMoving && bContinuous)
			{
				// Compose before narrowing to float. The world origin can be kilometres away.
				Reprojection = FMatrix44f((WorldToView * Projection).Inverse() * (LastView * LastProjection));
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
