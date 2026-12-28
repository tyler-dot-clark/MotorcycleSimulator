#pragma once
#include "CountyGraphics.h"

// Both the pause menu and F5 own drafts. A video mode is persisted only
// after the viewport has reached the requested size and the rider accepts.
namespace CountyGraphics::Video
{
	void Initialize(FSettings& S);
	bool Available();
	FString SizeLabel(const FSettings& S);
	bool Step(FSettings& S, bool bMode, int32 Direction);
	bool Changed(const FSettings& S);
	bool Preview(const FSettings& S);
	int32 Seconds();
	void Revert(FSettings& Draft);
	bool Commit(FSettings& Draft);
#if WITH_DEV_AUTOMATION_TESTS
	bool VerifyRollback();
#endif
}
