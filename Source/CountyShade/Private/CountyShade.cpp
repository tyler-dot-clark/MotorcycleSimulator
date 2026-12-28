#include "CountyShade.h"

#include "GlobalShader.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "PixelShaderUtils.h"
#include "PostProcess/PostProcessMaterialInputs.h"
#include "RenderGraphBuilder.h"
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
	BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, CurrentImage)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, PreviousShade)
		SHADER_PARAMETER_RDG_TEXTURE(Texture2D, WorldDepth)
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
		FMatrix LastView = FMatrix::Identity;
		FMatrix LastProjection = FMatrix::Identity;
		uint32 LastFrame = 0;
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
			const bool bStable = !View.bCameraCut && View.Family->FrameNumber == LastFrame + 1 &&
				Matrices.GetWorldToView().Equals(LastView, 1.e-7) &&
				Matrices.GetViewToClipNoAA().Equals(LastProjection, 1.e-7);
			LastFrame = View.Family->FrameNumber;
			LastView = Matrices.GetWorldToView();
			LastProjection = Matrices.GetViewToClipNoAA();
			if (!bStable)
			{
				if (History && !bReportedRelease)
				{
					bReportedRelease = true;
					UE_LOG(LogTemp, Display, TEXT("P021 stationary shade history released on view change"));
				}
				History.SafeRelease();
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
			// Never sample the wrong depth pixel at a different render scale.
			if (!Textures || !Textures->SceneDepthTexture || Rect.Min != FIntPoint::ZeroValue ||
				View.UnscaledViewRect != Rect || Textures->SceneDepthTexture->Desc.Extent.X < Extent.X ||
				Textures->SceneDepthTexture->Desc.Extent.Y < Extent.Y ||
				(Inputs.OverrideOutput.IsValid() && Inputs.OverrideOutput.ViewRect != Rect))
			{
				History.SafeRelease();
				return Inputs.ReturnUntouchedSceneColorForPostProcessing(Graph);
			}

			const FScreenPassTexture Source = FScreenPassTexture::CopyFromSlice(Graph, Input);
			auto Output = Inputs.OverrideOutput;
			if (!Output.IsValid())
			{
				Output = FScreenPassRenderTarget::CreateFromInput(Graph, Source, ERenderTargetLoadAction::ENoAction, TEXT("CountyShade.Color"));
			}
			const bool bReuse = History && History->GetDesc().Extent == Extent;
			auto* Next = Graph.CreateTexture(FRDGTextureDesc::Create2D(Extent, PF_FloatRGBA, FClearValueBinding::None,
				TexCreate_RenderTargetable | TexCreate_ShaderResource), TEXT("CountyShade.Next"));
			auto* Params = Graph.AllocParameters<FCountyShadePS::FParameters>();
			Params->CurrentImage = Source.Texture;
			Params->PreviousShade = bReuse ? Graph.RegisterExternalTexture(History) : Source.Texture;
			Params->WorldDepth = Textures->SceneDepthTexture;
			// Reversed-Z, ignore everything within 2.5 metres (including mirrors and dash).
			Params->NearLimit = float(LastProjection.M[2][2] + LastProjection.M[3][2] / 250.);
			Params->FrameSeconds = bReuse ? FMath::Clamp(View.Family->Time.GetDeltaRealTimeSeconds(), .001f, .1f) : 0.f;
			Params->RenderTargets[0] = Output.GetRenderTargetBinding();
			Params->RenderTargets[1] = FRenderTargetBinding(Next, ERenderTargetLoadAction::ENoAction);
			auto* Map = GetGlobalShaderMap(View.GetFeatureLevel());
			TShaderMapRef<FCountyShadePS> Shader(Map);
			FPixelShaderUtils::AddFullscreenPass(Graph, Map, RDG_EVENT_NAME("CountyParkedShade"), Shader, Params, Rect);
			Graph.QueueTextureExtraction(Next, &History);
			if (bReuse && !bReported)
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
