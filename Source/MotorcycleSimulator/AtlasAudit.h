#pragma once
#include "CountyImagery.h"
#include "CountyMap.h"
#include "CountyDestinations.h"
#include "RiderController.h"
#include "UnrealClient.h"
#include "HAL/PlatformMemory.h"

// Use an exact pose for timing. Keep screenshots outside the observation window.
struct FAtlasAudit
{
	using V=FVector2D;
	int32 Index=-1,Frames=0,Incomplete=0;
	double Start=0.,Complete=-1.,Observe=0.;
	bool bPassed=true;
	FString Name;
	FCountyImageStats Initial,Settled;

	bool Tick(ARiderController& PC)
	{
		auto& Map=*PC.GetCountyMap();
		if (!Map.Imagery) return false;
		const double Now=FPlatformTime::Seconds();
		const auto& Photos=CountyDestinations();
		const int32 Count=Photos.Num(),Overview=Count*3;
		if (Count!=7 || FCountyImagery::TextureBudget()!=55) { bPassed=false; return true; }
		const FCountyImageStats S=Map.Imagery->Stats();
		auto Tap=[&](FKey Key)
		{
			PC.InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Pressed,1.f));
			PC.InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Released,0.f));
		};
		if (Index<0)
		{
			Tap(EKeys::Gamepad_Special_Left);
			if (!PC.IsMapOpen()) { bPassed=false; return true; }
			Map.bReduced=true;
			Index=0;
		}
		if (Start>0.)
		{
			if (++Frames<2) return false;
			if (S.bComplete && Complete<0.) Complete=Now-Start;
			if (!Observe)
			{
				if ((Complete<0. || S.Pending || Now-Start<.65) && Now-Start<1.4) return false;
				Observe=Now;
				Settled=S;
				return false;
			}
			if (!S.bComplete) ++Incomplete;
			if (Now-Observe<1.) return false;
			const bool Good=S.bComplete && !Incomplete && !S.Pending && S.Uploads==Settled.Uploads &&
				S.Requests==Settled.Requests && S.Evictions==Settled.Evictions && Map.Imagery->Resident()<=55 &&
				S.Bytes<=125ull*1024*1024;
			bPassed &= Good;
			UE_LOG(LogTemp,Display,TEXT("AtlasAudit %s ok=%d demand=%d visible=%d ready=%d incomplete=%d pending=%d full_ms=%.2f hits=%llu misses=%llu requests=%llu evictions=%llu decodes=%llu uploads=%llu idleRequests=%llu idleEvictions=%llu idleDecodes=%llu idleUploads=%llu entries=%d textureMiB=%.2f workingMiB=%.2f"),
				*Name,Good,S.Demand,S.Visible,S.Ready,Incomplete,S.Pending,Complete*1000.,
				S.Hits-Initial.Hits,S.Misses-Initial.Misses,S.Requests-Initial.Requests,S.Evictions-Initial.Evictions,
				S.Decodes-Initial.Decodes,S.Uploads-Initial.Uploads,S.Requests-Settled.Requests,S.Evictions-Settled.Evictions,
				S.Decodes-Settled.Decodes,S.Uploads-Settled.Uploads,Map.Imagery->Resident(),S.Bytes/1048576.,
				FPlatformMemory::GetStats().UsedPhysical/1048576.);
			FScreenshotRequest::RequestScreenshot(TEXT("SurveyQA_")+Name+TEXT("_"),true,true);
			Start=0.; ++Index;
			return false;
		}
		Map.Selected=INDEX_NONE;
		Map.bConfirm=false;
		const double Fit=Map.FitScale();
		if (Index<Overview)
		{
			const int32 D=Index%Count;
			const auto& Site=Photos[D];
			if (Index<Count)
			{
				Map.SetTarget(Map.Bounds.GetCenter(),Fit);
				Map.Focus(D);
				Name=TEXT("Card_")+Site.Id;
			}
			else
			{
				Map.SetTarget(V(Site.Point),Index<2*Count ? Map.MaxScale() : Fit*2.2);
				Name=(Index<2*Count ? TEXT("Bay_") : TEXT("Area_"))+Site.Id;
			}
		}
		else if (Index==Overview)
		{
			Tap(EKeys::Gamepad_FaceButton_Left);
			Name=TEXT("Overview");
		}
		else if (Index<Overview+5)
		{
			int32 N=Overview+1;
			bool Found=false;
			for (const auto& Edge:FCounty::Get().Edges)
			{
				if (!Edge.bBridge || N++!=Index) continue;
				for (const auto& P:Edge.Samples)
					if (FMath::Abs(P.P.X)<2.)
					{
						Map.SetTarget(V(P.P),Map.MaxScale()*.72);
						Found=true;
						break;
					}
			}
			if (!Found) {bPassed=false; return true;}
			Name=FString::Printf(TEXT("Crossing_%d"),Index-Overview);
		}
		else if (Index==Overview+5)
		{
			Map.SetTarget(Map.Bounds.GetCenter(),Fit);
			Map.Focus(1);
			Tap(EKeys::Gamepad_FaceButton_Bottom);
			Name=TEXT("Confirm");
		}
		else return true;
		Start=Now; Observe=0.; Complete=-1.; Frames=Incomplete=0;
		Initial=S;
		return false;
	}
};
