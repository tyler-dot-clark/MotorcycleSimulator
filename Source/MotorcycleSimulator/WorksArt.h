#pragma once

#include "FlintScene.h"

namespace CountyRoads
{
	// Opaque lettering from the public road signs. Right is screen-right
	// for a viewer facing the panel. Supports uppercase, digits and periods.
	void Label(FFlintScene& S,FVector Right,FVector Center,const FString& Text,double Height,double MaxWidth,FLinearColor Ink);
}

namespace Works
{
	void SignLight(FFlintScene& S,FVector Center,FVector Right,bool bWide);
	void BuildArt(FFlintScene& S,const FFlintPoint& Frontage);
}
