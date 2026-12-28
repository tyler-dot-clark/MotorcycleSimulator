#include "CountyDisplay.h"

#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/ScopeExit.h"
#include "UnrealClient.h"

namespace CountyGraphics::Video
{
	// Store dimensions, never the position in a monitor-dependent list.
	static int32 Encode(FIntPoint Size) { return Size.X*10000+Size.Y; }
	static FIntPoint Decode(int32 Value) { return {Value/10000,Value%10000}; }
	struct FMode
	{
		FIntPoint Size;
		int32 Type;
		bool operator==(const FMode&) const = default;
	};
	static FMode Previous{};
	static double Expires=0.;
	static uint32 Trial=0;
#if WITH_DEV_AUTOMATION_TESTS
	// Substitute only the monitor I/O during rollback checks. The draft,
	// transaction, timeout and commit decisions are the real menu path.
	static TOptional<FMode> TestViewport;
#endif

	bool Available()
	{
#if WITH_DEV_AUTOMATION_TESTS
		if (TestViewport) return true;
#endif
		return Graphics01() && !GIsEditor && FApp::CanEverRender() && !FPlatformProperties::HasFixedResolution() &&
			GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport && GEngine->GetGameUserSettings();
	}
	static FMode Actual()
	{
#if WITH_DEV_AUTOMATION_TESTS
		if (TestViewport) return TestViewport.GetValue();
#endif
		const auto* V=GEngine->GameViewport->Viewport;
		return {V->GetSizeXY(),int32(V->GetWindowMode())};
	}
	static FMode Requested(const FSettings& S) { return {Decode(S.Resolution),S.WindowMode}; }
	static void Request(const FMode& Mode)
	{
#if WITH_DEV_AUTOMATION_TESTS
		if (TestViewport) { TestViewport=Mode; return; }
#endif
		// This sets only the game's viewport. Do not edit GameUserSettings.ini,
		// OS display configuration or another launcher's saved preferences.
		UGameUserSettings::RequestResolutionChange(Mode.Size.X,Mode.Size.Y,EWindowMode::Type(Mode.Type),false);
	}
	void Initialize(FSettings& S)
	{
		if (!Available()) return;
		const auto Mode=Actual();
		S.WindowMode=Mode.Type;
		S.Resolution=Encode(Mode.Size);
	}
	static FIntPoint Desktop()
	{
#if WITH_DEV_AUTOMATION_TESTS
		if (TestViewport) return FIntPoint(1920,1080);
#endif
		return GEngine->GetGameUserSettings()->GetDesktopResolution();
	}
	static TArray<int32> Sizes()
	{
		TArray<int32> Values;
		const FIntPoint Max=Desktop();
		for (const FIntPoint Size : {FIntPoint(960,540),FIntPoint(1280,720),FIntPoint(1600,900),FIntPoint(1920,1080),
			FIntPoint(2560,1440),FIntPoint(3200,1800),FIntPoint(3840,2160)})
			if (Size.X+16<=Max.X && Size.Y+64<=Max.Y) Values.Add(Encode(Size));
		return Values;
	}
	FString SizeLabel(const FSettings& S)
	{
		const auto Size=Decode(S.Resolution);
		return S.Resolution ? FString::Printf(TEXT("%d x %d"),Size.X,Size.Y) : FString(TEXT("Automatic"));
	}
	bool Step(FSettings& S,bool bMode,int32 Direction)
	{
		if (!Available()) return false;
		const auto Choices=Sizes();
		if (Choices.IsEmpty()) return false;
		if (bMode)
		{
			// Borderless stays at desktop size. Exclusive is reported only if
			// the original launcher already requested it.
			S.WindowMode=S.WindowMode==EWindowMode::Windowed ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed;
			S.Resolution=S.WindowMode==EWindowMode::Windowed ? Choices.Last() : Encode(Desktop());
			const auto Active=Current();
			if (Active.WindowMode==S.WindowMode) S.Resolution=Active.Resolution;
			return true;
		}
		if (S.WindowMode!=EWindowMode::Windowed) return false;
		const int32 I=Choices.IndexOfByKey(S.Resolution);
		const int32 Next=I==INDEX_NONE ? Choices.Last() : Choices[(I+Choices.Num()+(Direction>0 ? 1 : -1))%Choices.Num()];
		if (Next==S.Resolution) return false;
		S.Resolution=Next;
		return true;
	}
	bool Changed(const FSettings& S)
	{
		return Graphics01() && Requested(S)!=Requested(Current());
	}
	static bool Supported(const FSettings& S)
	{
		return Available() && (Requested(S)==Actual() ||
			(S.WindowMode==EWindowMode::WindowedFullscreen && S.Resolution==Encode(Desktop())) ||
			(S.WindowMode==EWindowMode::Windowed && Sizes().Contains(S.Resolution)));
	}
	static void RollBack()
	{
		if (Expires && Available()) Request(Previous);
		Expires=0.;
	}
	static bool Poll(uint32 Id)
	{
		if (Id!=Trial || !Expires) return false;
		if (Seconds()>0) return true;
		RollBack();
		return false;
	}
	bool Preview(const FSettings& S)
	{
		if (Expires || !Supported(S)) return false;
		Previous=Actual();
		Expires=FPlatformTime::Seconds()+15.;
		Request(Requested(S));
		// The player experience intentionally stops ticking when unfocused.
		// Protect the display even if that happens or the menu is torn down.
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Id=++Trial](float)
		{
			return Poll(Id);
		}));
		return true;
	}
	int32 Seconds()
	{
		return Expires ? FMath::Max(0,FMath::CeilToInt(Expires-FPlatformTime::Seconds())) : 0;
	}
	void Revert(FSettings& Draft)
	{
		RollBack();
		const auto Active=Current();
		Draft.WindowMode=Active.WindowMode;
		Draft.Resolution=Active.Resolution;
	}
	bool Commit(FSettings& Draft)
	{
		if (Seconds()>0 && Available() && Actual()==Requested(Draft) && Apply(Draft))
		{
			Expires=0.;
			return true;
		}
		Revert(Draft);
		return false;
	}
#if WITH_DEV_AUTOMATION_TESTS
	bool VerifyRollback()
	{
		if (Expires || !FParse::Param(FCommandLine::Get(),TEXT("CountyTest"))) return false;
		const auto Saved=Current();
		const FMode Full{FIntPoint(1920,1080),EWindowMode::WindowedFullscreen};
		TestViewport=Full;
		ON_SCOPE_EXIT { RollBack(); TestViewport.Reset(); };
		auto Draft=Saved;
		Draft.Sun=Saved.Sun==100 ? 95 : 100;
		Draft.WindowMode=EWindowMode::Windowed;
		Draft.Resolution=Encode(FIntPoint(8000,6000));
		if (Preview(Draft) || Actual()!=Full) return false;
		Draft.Resolution=Encode(FIntPoint(1280,720));
		const auto Target=Draft;
		if (!Preview(Draft) || Actual()!=Requested(Target) || !Seconds()) return false;
		const auto OldId=Trial;
		Revert(Draft);
		if (Actual()!=Full || Seconds() || Changed(Draft) || Draft.Sun!=Target.Sun) return false;
		Draft=Target;
		if (!Preview(Draft) || Poll(OldId) || Actual()!=Requested(Target)) return false;
		Expires=FPlatformTime::Seconds()-1.;
		if (Poll(Trial) || Actual()!=Full || Seconds() || Commit(Draft)) return false;
		Draft=Target;
		if (!Preview(Draft)) return false;
		TestViewport=Full; // rejected resize
		if (Commit(Draft) || Seconds() || Changed(Draft) || Actual()!=Full) return false;
		return Current()==Saved;
	}
#endif
}

void CountyGraphics::RestoreDisplay(FSettings& S)
{
	if (!Graphics01()) return;
	if (!Video::Supported(S)) Video::Initialize(S);
	else if (Video::Actual()!=Video::Requested(S)) Video::Request(Video::Requested(S));
}
