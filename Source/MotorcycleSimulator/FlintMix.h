#pragma once

#include <array>

namespace FlintMix
{
	enum class ELayer : int { Wind, Pavement, Slip, Grass, Gravel, Birds, Water, Foliage, Impacts, Count };
	using FLevels=std::array<float,static_cast<int>(ELayer::Count)>;

	constexpr FLevels Defaults()
	{
		FLevels Result{};
		for (float& Value:Result) Value=1.f;
		return Result;
	}

	constexpr float Level(const FLevels& Values,ELayer Layer)
	{
		return Values[static_cast<int>(Layer)];
	}
}
