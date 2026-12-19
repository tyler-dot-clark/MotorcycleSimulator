#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"

class UCanvas;
class IImageWrapperModule;

// A single pinned overview and six postcards. Refinements are retained in a
// bounded LRU, with at most four reads and two texture uploads per draw.
class FCountyImagery
{
public:
	FCountyImagery();
	void Draw(UCanvas& Canvas,FVector2D TopLeftMetres,double PixelsPerMetre);
	void DrawMini(UCanvas& Canvas,FVector2D TopLeftMetres,double PixelsPerMetre,FVector2D PanelTopLeftPx,FVector2D PanelSizePx);
	UTexture2D* Photo(const FString& Id);
	int32 Resident() const { return Cache.Num(); }
	int32 Pending() const { return Loads.Num(); }
private:
	struct FDecoded { int32 W=0,H=0; TArray64<uint8> BGRA; };
	struct FTile { TStrongObjectPtr<UTexture2D> Image; uint64 Used=0; };
	TMap<FString,FTile> Cache;
	TMap<FString,TFuture<FDecoded>> Loads;
	TSet<FString> Present;
	IImageWrapperModule* Images;
	uint64 Serial=0;
	void Poll();
	UTexture2D* Need(const FString& Key);
	void Paint(UCanvas&,FVector2D,double,FVector2D,FVector2D,bool);
};
