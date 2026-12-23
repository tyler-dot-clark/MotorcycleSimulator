#pragma once
#include "CoreMinimal.h"

namespace FireTowerData { class Mesh; }

// Opt-in Development ride. All coordinates in east/south/up metres until the UE boundary.
namespace Saddle
{
#if WITH_DEV_AUTOMATION_TESTS
    // Hold the preceding frame's residency while the camera moves into place.
    inline bool HoldWindow=false;
    inline bool TraceChanges=false;
    // Single R07 game world, written on the game thread only.
    inline uint64 MirrorFrame=MAX_uint64, ForestFrame=MAX_uint64;
    inline int32 ForestLive=0, ForestAdded=0, ForestRemoved=0, ResidentBlocks=0;
    bool SaveSweep();
#endif
	bool Enabled();
	const FString& Directory();
	const FString& Id();
	const FString& Name();
	int32 Layer();
	bool OmitCaster(const TCHAR* Category);
	double MinStation();
	double MaxStation();
	double StartStation(int32 Direction);
	int32 Cell(FVector PositionM);
	bool Load(FireTowerData::Mesh& Data);
	bool SurveyActive();
	void EndSurvey();
}
