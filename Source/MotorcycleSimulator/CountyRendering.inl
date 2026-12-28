// Included inside CountyGraphics. Keep the control launcher and v1 profile untouched.
// Diagnostics are read only in instrumented tests and never written into a personal profile.
static void StudyQuality(FSettings& S)
{
#if WITH_DEV_AUTOMATION_TESTS
	if (!Graphics01() || !Flag(TEXT("CountyTest"))) return;
	for (const auto& F:Fields())
	{
		if (F.Member==&FSettings::Resolution || F.Member==&FSettings::WindowMode) continue;
		const FString Option=FString(TEXT("Study_"))+F.Key+TEXT("=");
		int32 Value;
		if (FParse::Value(FCommandLine::Get(),*Option,Value)) S.*F.Member=Value;
	}
#endif
}

static void ApplyQuality(const FSettings& S)
{
	auto Scalar=[](const TCHAR* Key,float Value)
	{
		if (auto* Var=IConsoleManager::Get().FindConsoleVariable(Key)) Var->Set(Value,ECVF_SetByConsole);
		else UE_LOG(LogTemp,Warning,TEXT("G01 unavailable %s"),Key);
	};
	const int32 Q=S.AAQuality;
	SetOption(TEXT("r.TemporalAA.Upsampling"),1);
	SetOption(TEXT("r.TemporalAA.Quality"),Q);
	SetOption(TEXT("r.TemporalAASamples"),Q==0 ? 4 : 8);
	SetOption(TEXT("r.TSR.History.UpdateQuality"),Q);
	SetOption(TEXT("r.TSR.History.ScreenPercentage"),Q==3 ? 200 : 100);
	SetOption(TEXT("r.TSR.ShadingRejection.Flickering"),Q ? 1 : 0);
	SetOption(TEXT("r.FXAA.Quality"),Q==3 ? 5 : Q+1);
	Scalar(TEXT("r.Tonemapper.Sharpen"),S.Sharpen*.01f);
	SetOption(TEXT("r.MaxAnisotropy"),S.AF);
	// Resident mip preference only. Streaming remains active within the same pool.
	constexpr float Bias[]={1.5f,.5f,0.f,0.f};
	Scalar(TEXT("r.Streaming.MipBias"),Bias[S.Textures]);
	Scalar(TEXT("r.MipMapLODBias"),S.Textures==3 ? -.35f : 0.f);
	constexpr float LOD[]={1.4f,1.15f,1.f,.8f};
	Scalar(TEXT("r.StaticMeshLODDistanceScale"),LOD[S.Detail]);
	// Fog integrates the original time-dependent density and scattering.
	// Change sample resolution, never weather, visibility or the clock.
	constexpr int32 PixelSize[]={16,12,8,6}, Slices[]={48,64,128,144};
	SetOption(TEXT("r.VolumetricFog.GridPixelSize"),PixelSize[S.Atmosphere]);
	SetOption(TEXT("r.VolumetricFog.GridSizeZ"),Slices[S.Atmosphere]);
	SetOption(TEXT("r.MotionBlurQuality"),S.MotionBlur ? 3 : 0);
	SetOption(TEXT("r.BloomQuality"),S.Bloom ? 5 : 0);
	SetOption(TEXT("r.SSR.Quality"),S.Reflections ? S.Reflections+1 : 0);
	SetOption(TEXT("r.AmbientOcclusionLevels"),S.AO ? -1 : 0);
	if (auto* Grade=Scene.Grade.Get())
	{
		auto& P=Grade->Settings;
		P.MotionBlurAmount=S.MotionBlur*.005f;
		P.bOverride_AmbientOcclusionQuality=true;
		constexpr float AOQuality[]={0.f,35.f,60.f,100.f};
		P.AmbientOcclusionQuality=AOQuality[S.AO];
		P.AmbientOcclusionIntensity=S.AO ? .92f : 0.f;
		constexpr float SSRQuality[]={0.f,45.f,78.f,100.f};
		P.ScreenSpaceReflectionQuality=SSRQuality[S.Reflections];
		P.ScreenSpaceReflectionIntensity=S.Reflections ? 95.f : 0.f;
		Grade->MarkRenderStateDirty();
	}
	if (auto* Owner=Scene.Owner.Get())
		if (auto* Fog=Owner->FindComponentByClass<UExponentialHeightFogComponent>())
			Fog->SetVolumetricFog(S.Atmosphere!=0);
	if (auto* Owner=Scene.Owner.Get())
		if (auto* Sun=Owner->FindComponentByClass<UDirectionalLightComponent>())
		{
			constexpr float Metres[]={256.f,384.f,512.f,600.f};
			Sun->SetDynamicShadowDistanceMovableLight(100.f*Metres[S.ShadowDistance]);
		}
	SizeRear(S);
	SetOption(TEXT("r.VSync"),S.VSync);
	Scalar(TEXT("t.MaxFPS"),float(S.FrameLimit));
#if WITH_DEV_AUTOMATION_TESTS
	if (Flag(TEXT("CountyTest")))
	{
		int32 History;
		if (FParse::Value(FCommandLine::Get(),TEXT("StudyHistory="),History))
			SetOption(TEXT("r.TemporalAA.HistoryScreenPercentage"),FMath::Clamp(History,100,200));
		if (Flag(TEXT("StudySSGI")) && Scene.Grade.IsValid())
		{
			auto& P=Scene.Grade->Settings;
			P.bOverride_DynamicGlobalIlluminationMethod=true;
			P.DynamicGlobalIlluminationMethod=EDynamicGlobalIlluminationMethod::ScreenSpace;
			SetOption(TEXT("r.SSGI.Quality"),2);
		}
		if (Flag(TEXT("StudyQueue"))) SetOption(TEXT("r.OneFrameThreadLag"),0);
	}
#endif
	UE_LOG(LogTemp,Display,TEXT("G01 preset=%d aa=%d quality=%d scale=%d textures=%d detail=%d AO=%d SSR=%d rear=%d shadows=%d reach=%d atmosphere=%d bloom=%d blur=%d"),
		S.Preset,S.AA,Q,S.Scale,S.Textures,S.Detail,S.AO,S.Reflections,S.MirrorQuality,S.Shadows,S.ShadowDistance,S.Atmosphere,S.Bloom,S.MotionBlur);
	for (const TCHAR* Name:{TEXT("r.AntiAliasingMethod"),TEXT("r.ScreenPercentage"),TEXT("r.TemporalAA.Quality"),
		TEXT("r.TemporalAA.HistoryScreenPercentage"),TEXT("r.TSR.History.ScreenPercentage"),TEXT("r.TSR.History.UpdateQuality"),TEXT("r.Tonemapper.Sharpen"),
		TEXT("r.MaxAnisotropy"),TEXT("r.MipMapLODBias"),TEXT("r.Streaming.PoolSize"),TEXT("r.Streaming.MipBias"),
		TEXT("r.StaticMeshLODDistanceScale"),TEXT("r.AmbientOcclusionLevels"),TEXT("r.SSR.Quality"),TEXT("r.BloomQuality"),
		TEXT("r.Shadow.MaxCSMResolution"),TEXT("r.VolumetricFog"),TEXT("r.VolumetricFog.GridPixelSize"),
		TEXT("r.OneFrameThreadLag"),TEXT("r.VSync"),TEXT("t.MaxFPS")})
		if (const auto* V=IConsoleManager::Get().FindConsoleVariable(Name))
			{ UE_LOG(LogTemp,Display,TEXT("G01 %s=%s"),Name,*V->GetString()); }
		else UE_LOG(LogTemp,Warning,TEXT("G01 unavailable %s"),Name);
}
