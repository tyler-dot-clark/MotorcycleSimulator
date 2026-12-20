#pragma once

#include "CoreMinimal.h"

class UCanvas;
struct FWheelEnd;

namespace WheelIndicators
{
	enum class EEvent : uint8 { None, Lock, Spin, Lift };
	EEvent Read(const FWheelEnd& End, bool bCoupled);

	// A new physical event always replaces a fading cue. This clock is purely
	// presentational and never feeds simulated wheel state or the F3 readings.
	struct FIndicator
	{
		EEvent Event=EEvent::None;
		double LastActive=0.;

		float Update(EEvent Active,double Now)
		{
			if (Active!=EEvent::None)
			{
				LastActive=Now;
				Event=Active;
			}
			if (Event==EEvent::None) return 0.f;
			const float Alpha=1.f-FMath::SmoothStep(.20f,.38f,float(Now-LastActive));
			if (Alpha<=0.f) Event=EEvent::None;
			return Alpha;
		}
	};

	// Same 100 x 60 point silhouette in the Controls key and on the road.
	void Draw(UCanvas& Canvas,float X,float Y,float S,bool bFront,EEvent Event,float Alpha=1.f);
}
