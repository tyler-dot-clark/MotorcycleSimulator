#include "PracticeGameMode.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineModel.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

void APracticeHUD::DrawEngineBench(const FEngineSample& Sample, bool bAwaitingNeutral, int32 DroppedSteps)
{
	const float Scale = FMath::Clamp(FMath::Min(Canvas->SizeX / 1440.f, Canvas->SizeY / 810.f), .75f, 2.f);
	const FLinearColor Dark(.008f, .017f, .028f, .94f);
	const FLinearColor Track(.065f, .105f, .135f);
	const FLinearColor Muted(.53f, .68f, .76f);
	const FLinearColor Mint(.10f, .95f, .72f);
	const FLinearColor Amber(1.f, .57f, .11f);
	const FLinearColor White(.94f, .97f, 1.f);
	auto Box = [&](float X, float Y, float W, float H, FLinearColor Color)
	{
		DrawRect(Color, X*Scale, Y*Scale, W*Scale, H*Scale);
	};
	auto Label = [&](float X, float Y, const FString& Text, FLinearColor Color, float Size = 1.f)
	{
		DrawText(Text, Color, X*Scale, Y*Scale, GEngine->GetMediumFont(), Size*Scale);
	};

	Box(24, 24, 356, 248, Dark);
	Box(24, 24, 4, 248, Sample.bLimiter ? Amber : Mint);
	Label(44, 37, TEXT("2019 MT-07  /  US"), White, 1.05f);
	Label(224, 37, TEXT("NEUTRAL"), Mint);
	Label(319, 37, TEXT("0 mph"), Muted);
	Box(44, 66, 316, 1, Track);

	DrawText(FString::FromInt(FMath::RoundToInt(Sample.Rpm)), Sample.bLimiter ? Amber : White,
		44*Scale, 73*Scale, GEngine->GetLargeFont(), 2.4f*Scale);
	Label(164, 91, TEXT("RPM"), Muted);
	Label(248, 89, Sample.bLimiter ? TEXT("LIMITER CUT") : TEXT("LIMITER READY"),
		Sample.bLimiter ? Amber : Muted);

	// Each segment represents 500 RPM on the fixed neutral bench.
	for (int32 Index = 0; Index < 20; ++Index)
	{
		const float Fraction = FMath::Clamp(float(Sample.Rpm / 500.) - Index, 0.f, 1.f);
		const float X = 44.f + 15.9f * Index;
		Box(X, 124, 13, 15, Track);
		if (Fraction > 0.f) Box(X, 124, 13 * Fraction, 15, Index >= 18 ? Amber : Mint);
	}
	Label(44, 143, TEXT("0"), Muted, .9f);
	Label(134, 143, TEXT("3k"), Muted, .9f);
	Label(228, 143, TEXT("6k"), Muted, .9f);
	Label(339, 143, TEXT("10k"), Amber, .9f);

	constexpr double PoundFeetPerNm = .737562149;
	Label(44, 172, TEXT("THROTTLE"), Muted, .9f);
	Label(44, 191, FString::Printf(TEXT("%.0f%%"), Sample.Throttle * 100.), White, 1.1f);
	Label(143, 172, TEXT("TEST LOAD"), Muted, .9f);
	Label(143, 191, FString::Printf(TEXT("%.2f lb-ft"), Sample.LoadNm * PoundFeetPerNm),
		Sample.LoadNm > 0. ? Amber : White, 1.1f);
	Label(255, 172, TEXT("STEPS LOST"), Muted, .9f);
	Label(255, 191, FString::FromInt(DroppedSteps), DroppedSteps ? Amber : White, 1.1f);

	Box(44, 225, 316, 1, Track);
	if (bAwaitingNeutral)
	{
		Label(44, 237, TEXT("Release controls, tap I if locked. F4 inputs"), Amber);
	}
	else
	{
		Label(44, 237, TEXT("W  Throttle     S  Load     R  Reset     Alt+F4  Exit"), Mint, .95f);
	}
}

#endif
