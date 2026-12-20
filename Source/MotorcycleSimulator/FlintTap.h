#pragma once

#include "CoreMinimal.h"
#include "HAL/FileManager.h"
#include "ISubmixBufferListener.h"
#include "Misc/FileHelper.h"
#include <atomic>

// Capture the game only. The mixer owns the write head. The game thread reads
// just the published prefix and never touches the remainder until teardown.
class FFlintTap final : public ISubmixBufferListener
{
public:
	TArray<float> Audio;
	std::atomic<int32> Count{0},Rate{0};
	FFlintTap() { Audio.SetNumUninitialized(2*96000*60); }
	bool IsRenderingAudio() const override { return true; }
	void OnNewSubmixBuffer(const USoundSubmix*,float* In,int32 N,int32 Channels,int32 Hz,double) override
	{
		if (Channels<2 || Hz<8000) return;
		const int32 Start=Count.load(std::memory_order_relaxed);
		if (Start && Hz!=Rate.load(std::memory_order_relaxed)) return;
		Rate.store(Hz,std::memory_order_relaxed);
		int32 End=Start;
		for (int32 I=0;I+Channels<=N && End+2<=Audio.Num();I+=Channels)
		{
			Audio[End++]=In[I];
			Audio[End++]=In[I+1];
		}
		Count.store(End,std::memory_order_release);
	}
	bool Save(int32 N,int32 Hz,const FString& Marks) const
	{
		const FString Root=FPaths::ProjectSavedDir()/TEXT("AudioReview");
		IFileManager::Get().MakeDirectory(*Root,true);
		const auto Bytes=MakeArrayView(reinterpret_cast<const uint8*>(Audio.GetData()),N*int32(sizeof(float)));
		return FFileHelper::SaveArrayToFile(Bytes,*(Root/TEXT("Main.f32")),&IFileManager::Get(),FILEWRITE_NoReplaceExisting) &&
			FFileHelper::SaveStringToFile(FString::FromInt(Hz)+TEXT("\n")+Marks,*(Root/TEXT("Marks.txt")),
				FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_NoReplaceExisting);
	}
};
