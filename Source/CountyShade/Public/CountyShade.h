#pragma once

#include "Templates/SharedPointer.h"

class ISceneViewExtension;
class FSceneInterface;

namespace CountyShade
{
	COUNTYSHADE_API TSharedPtr<ISceneViewExtension, ESPMode::ThreadSafe> Create(const FSceneInterface* Scene);
}
