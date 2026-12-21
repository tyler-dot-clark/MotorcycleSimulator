#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"

class UCanvas;
class IImageWrapperModule;

struct FCountyImageStats
{
	// Cumulative for this instance, including the overview and all photographs.
	uint64 Hits=0, Misses=0, Requests=0, Evictions=0, Decodes=0, Uploads=0;
	// Bytes of resident BGRA surfaces only. Excludes staging and driver overhead.
	uint64 Bytes=0;
	// Visible cells at the target grid, using the finest available parent for
	// off-road gaps in the sparse levels. Demand includes fallback and lead tiles.
	int32 Visible=0, Ready=0, Demand=0, Pending=0;
	bool bComplete=false;
};

// A single pinned overview and one postcard per destination. Refinements are retained in a
// bounded LRU, with at most four reads and two texture uploads per draw.
class FCountyImagery
{
public:
	static constexpr int32 TileBudget=47;
	static int32 TextureBudget();
	FCountyImagery();
	void Draw(UCanvas& Canvas,FVector2D TopLeftMetres,double PixelsPerMetre,FColor Tint);
	void DrawMini(UCanvas& Canvas,FVector2D TopLeftMetres,double PixelsPerMetre,FVector2D PanelTopLeftPx,FVector2D PanelSizePx,FColor Tint);
	UTexture2D* Photo(const FString& Id);
	int32 Resident() const { return Cache.Num(); }
	int32 Pending() const { return Loads.Num(); }
	const FCountyImageStats& Stats() const { return Metrics; }
	// Zero while any visible part of the inset still needs the overview.
	double MiniPixelsPerPixel() const { return MiniSampling; }
private:
	struct FDecoded { int32 W=0,H=0; TArray64<uint8> BGRA; };
	struct FTile { TStrongObjectPtr<UTexture2D> Image; uint64 Used=0; };
	TMap<FString,FTile> Cache;
	TMap<FString,TFuture<FDecoded>> Loads;
	TSet<FString> Present;
	IImageWrapperModule* Images;
	FCountyImageStats Metrics;
	uint64 Serial=0;
	double MiniSampling=0.;
	// Memoize grid names rather than formatting every visible tile every frame.
	TMap<FIntVector,FString> TileKeys;
	void Poll();
	UTexture2D* Need(const FString& Key);
	void Paint(UCanvas&,FVector2D,double,FVector2D,FVector2D,bool,FColor);
};
