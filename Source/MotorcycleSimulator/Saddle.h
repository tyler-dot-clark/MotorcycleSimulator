#pragma once
#include "CoreMinimal.h"

namespace FireTowerData { class Mesh; }

// Opt-in Development ride. All coordinates in east/south/up metres until the UE boundary.
namespace Saddle
{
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
