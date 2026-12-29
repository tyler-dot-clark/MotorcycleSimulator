#pragma once
#include "CoreMinimal.h"

class UGameViewportClient;
class SCountyLoading;

struct FCockpitLoading
{
	explicit FCockpitLoading(UGameViewportClient& Client);
	~FCockpitLoading();
	bool Finished(bool bSceneReady, bool bRearStarted);

private:
	// Unreal draws its debug canvas above even the topmost viewport widget.
	// Restore the prior display policy on reveal or early EndPlay. Logs stay live.
	TGuardValue<bool> HideStartupMessages{GAreScreenMessagesEnabled,false};
	TWeakObjectPtr<UGameViewportClient> Viewport;
	TSharedPtr<SCountyLoading> Cover;
	FDelegateHandle Draw;
	double Start=0., Last=0., Quiet=0., Fade=0., FirstDraw=0.;
	int32 Frames=0, Sampled=0, Stable=0;
	bool bRevealing=false;
};

// A shared, resolution-independent landscape for async map load and first scene frames.
// Only rectangles and type, so no world, scene textures or streamed assets are needed.
namespace CountyLoading
{
	inline constexpr TCHAR Wordmark[]=TEXT("F L I N T   C O U N T Y");
	inline constexpr TCHAR Status[]=TEXT("L O A D I N G");
	inline constexpr int32 WordmarkSize=26, StatusSize=12;

	template<class TBox,class TLabel>
	void Paint(float W,float H,TBox Box,TLabel Label)
	{
		const float S=FMath::Min(W/1600,H/900),X=W*.5f,Y=H*.5f;
		const FLinearColor Base(.004f,.012f,.023f), Mint(.16f,.87f,.72f);
		for (int32 I=0;I<96;++I)
		{
			const float T=float(I)/96.f;
			Box(0,T*H,W,H/96+1,FMath::Lerp(Base,FLinearColor(.062f,.206f,.24f),T*T));
		}
		for (int32 I=-60;I<=60;++I)
		{
			const float R=FMath::Sqrt(3600.f-I*I)*S;
			Box(X-R,Y+(I-74)*S,2*R,1+S,FLinearColor(1.f,.59f,.25f));
		}
		for (int32 Layer=0;Layer<4;++Layer)
		{
			const float Step=W/520;
			for (int32 I=0;I<520;++I)
			{
				const float U=(I*Step-X)/(S*130)+31*Layer;
				const float Z=Y+S*(-57+57*Layer+39*FMath::Sin(U)+20*FMath::Cos(U*2.15)+7*FMath::Sin(U*5)+4*FMath::Sin(U*13.6));
				Box(I*Step,Z,Step+1,H-Z,FMath::Lerp(FLinearColor(.034f,.119f,.149f),Base,Layer/3.f));
			}
		}
		Label(Wordmark,X,Y+166*S,WordmarkSize*S,FLinearColor::White);
		Label(Status,X,Y+256*S,StatusSize*S,Mint);
		const float Offset=FMath::Sin(FPlatformTime::Seconds()*2.6)*117.f;
		Box(X-144*S,Y+235*S,288*S,2*S,FLinearColor(.023f,.09f,.11f));
		Box(X+(Offset-27)*S,Y+234*S,54*S,4*S,Mint);
	}
}
