#include "CountyImagery.h"
#include "CountyDestinations.h"
#include "Async/Async.h"
#include "Engine/Canvas.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Misc/FileHelper.h"

namespace CountyImages
{
	constexpr double World=12288., Tile=768., Guard=2.;
	constexpr int32 LastLevel=6;
	FString Root(){ return FPaths::ProjectContentDir()/TEXT("Atlas/v1"); }
}

int32 FCountyImagery::TextureBudget()
{
	return TileBudget+1+CountyDestinations().Num();
}

FCountyImagery::FCountyImagery()
{
	Images=&FModuleManager::LoadModuleChecked<IImageWrapperModule>(TEXT("ImageWrapper"));
	TArray<FString> Names;
	if(!FFileHelper::LoadFileToStringArray(Names,*(CountyImages::Root()/TEXT("catalog.txt"))))
	{
		UE_LOG(LogTemp,Warning,TEXT("Missing county atlas catalog"));
	}
	Present.Append(Names);
	Need(TEXT("overview"));
}

UTexture2D* FCountyImagery::Need(const FString& Key)
{
	if(auto* Entry=Cache.Find(Key))
	{
		++Metrics.Hits;
		Entry->Used=Serial;
		return Entry->Image.Get();
	}
	if(!Present.Contains(Key)) return nullptr;
	++Metrics.Misses;
	if(Loads.Num()<4 && !Loads.Contains(Key))
	{
		++Metrics.Requests;
		Loads.Add(Key,Async(EAsyncExecution::ThreadPool,[Module=Images,File=CountyImages::Root()/(Key+TEXT(".jpg"))]
		{
			FDecoded Pixels;
			TArray<uint8> Jpeg;
			auto Wrapper=Module->CreateImageWrapper(EImageFormat::JPEG);
			if(FFileHelper::LoadFileToArray(Jpeg,*File) && Wrapper && Wrapper->SetCompressed(Jpeg.GetData(),Jpeg.Num())
				&& Wrapper->GetWidth()<=2048 && Wrapper->GetHeight()<=2048 && Wrapper->GetRaw(ERGBFormat::BGRA,8,Pixels.BGRA))
			{
				Pixels.W=Wrapper->GetWidth();
				Pixels.H=Wrapper->GetHeight();
			}
			return Pixels;
		}));
		Metrics.Pending=Loads.Num();
	}
	return nullptr;
}

void FCountyImagery::Poll()
{
	++Serial;
	int32 Upload=2;
	for(auto It=Loads.CreateIterator();It && Upload; ++It)
	{
		if(!It.Value().IsReady()) continue;
		auto P=It.Value().Get();
		if(P.W>0)
		{
			++Metrics.Decodes;
			// Reuse the LRU texture in place so a fast pan cannot accumulate
			// discarded texture allocations between garbage collections.
			TStrongObjectPtr<UTexture2D> Slot;
			if(Cache.Num()>=TextureBudget())
			{
				uint64 Oldest=MAX_uint64;
				FString Drop;
				for(auto& Item:Cache)
					if(Item.Value.Used<Oldest && Item.Key.StartsWith(TEXT("t_"))) {Drop=Item.Key;Oldest=Item.Value.Used;}
				if(!Drop.IsEmpty())
				{
					Slot=MoveTemp(Cache.FindChecked(Drop).Image);
					Metrics.Bytes-=uint64(Slot->GetSizeX())*Slot->GetSizeY()*4;
					++Metrics.Evictions;
					Cache.Remove(Drop);
				}
			}
			if(Slot && Slot->GetSizeX()==P.W && Slot->GetSizeY()==P.H)
			{
				auto* Region=new FUpdateTextureRegion2D(0,0,0,0,P.W,P.H);
				auto Bytes=MakeShared<TArray64<uint8>>(MoveTemp(P.BGRA));
				Slot->UpdateTextureRegions(0,1,Region,P.W*4,4,Bytes->GetData(),
					[Bytes](uint8*,const FUpdateTextureRegion2D* Copy){delete Copy;});
			}
			else
			{
				Slot.Reset(UTexture2D::CreateTransient(P.W,P.H,PF_B8G8R8A8,NAME_None,P.BGRA));
				Slot->AddressX=TA_Clamp; Slot->AddressY=TA_Clamp;
				Slot->Filter=TF_Bilinear;
				Slot->SRGB=true;
				Slot->NeverStream=true;
				Slot->UpdateResource();
			}
			auto& Entry=Cache.Add(It.Key());
			Entry.Image=MoveTemp(Slot);
			Entry.Used=Serial;
			Metrics.Bytes+=uint64(P.W)*P.H*4;
			++Metrics.Uploads;
			--Upload;
		}
		else
		{
			UE_LOG(LogTemp,Error,TEXT("Atlas decode failed %s"),*It.Key());
			Present.Remove(It.Key());
		}
		It.RemoveCurrent();
	}
	Metrics.Pending=Loads.Num();
	for(const auto& D:CountyDestinations()) Need(D.Id);
}

UTexture2D* FCountyImagery::Photo(const FString& Id){return Need(Id);}

void FCountyImagery::Draw(UCanvas& Canvas,FVector2D Origin,double Scale,FColor Tint)
{
	Paint(Canvas,Origin,Scale,FVector2D::ZeroVector,FVector2D(Canvas.SizeX,Canvas.SizeY),false,Tint);
}

void FCountyImagery::DrawMini(UCanvas& Canvas,FVector2D Origin,double Scale,FVector2D Corner,FVector2D Extent,FColor Tint)
{
	Paint(Canvas,Origin,Scale,Corner,Extent,true,Tint);
}

void FCountyImagery::Paint(UCanvas& Canvas,FVector2D Origin,double Scale,FVector2D Corner,FVector2D Extent,bool Mini,FColor Tint)
{
	using namespace CountyImages;
	Poll();
	Metrics.Ready=Metrics.Visible=Metrics.Demand=0;
	Metrics.bComplete=false;
	if(Scale<=0.) return;
	const FVector2D Min=Origin+FVector2D(World*.5), Max=Min+Extent/Scale;
	const FColor Before=Canvas.DrawColor;
	Canvas.SetDrawColor(Tint);
	auto DrawRegion=[&](UTexture2D* Image,double X,double Y,double Span,double GuardPx,double Core)
	{
		if(!Image || !Image->GetResource()) return;
		const double Left=FMath::Max(X,Min.X), Top=FMath::Max(Y,Min.Y);
		const double W=FMath::Min(Max.X,X+Span)-Left, H=FMath::Min(Max.Y,Y+Span)-Top;
		if(W<=0 || H<=0) return;
		Canvas.DrawTile(Image,Corner.X+(Left-Min.X)*Scale,Corner.Y+(Top-Min.Y)*Scale,W*Scale,H*Scale,
			GuardPx+(Left-X)*Core/Span,GuardPx+(Top-Y)*Core/Span,W*Core/Span,H*Core/Span,BLEND_Opaque);
	};
	DrawRegion(Need(TEXT("overview")),0,0,World,0,Tile*2);
	// Grid address is (level, column, row). References are consumed before
	// another address is looked up, since growing the table can move strings.
	auto KeyAt=[&](FIntVector Address)->const FString&
	{
		auto& Key=TileKeys.FindOrAdd(Address);
		if (Key.IsEmpty()) Key=FString::Printf(TEXT("t_%d_%d_%d"),Address.X,Address.Y,Address.Z);
		return Key;
	};
	if (Mini)
	{
		// Keep the overview as a fallback on jumps. Go straight to local detail
		// on the inset instead of streaming the full atlas parent chain.
		const int32 Level=Scale<=.5 ? 3 : 4;
		const int32 N=1<<Level;
		const double Span=World/N;
		constexpr double LeadM=128.;
		auto Index=[&](double M){return FMath::Clamp(FMath::FloorToInt(M/Span),0,N-1);};
		bool bComplete=true;
		for (bool bPrefetch : {false,true})
		{
			const double Margin=bPrefetch ? LeadM : 0.;
			for (int32 Y=Index(Min.Y-Margin);Y<=Index(Max.Y+Margin);++Y)
			for (int32 X=Index(Min.X-Margin);X<=Index(Max.X+Margin);++X)
			{
				const bool bVisible=X*Span<Max.X && (X+1)*Span>Min.X && Y*Span<Max.Y && (Y+1)*Span>Min.Y;
				if (bVisible==bPrefetch) continue;
				auto* Image=Need(KeyAt(FIntVector(Level,X,Y)));
				++Metrics.Demand;
				if (!bVisible) continue;
				++Metrics.Visible;
				if (Image && Image->GetResource()) ++Metrics.Ready;
				bComplete &= Image && Image->GetResource();
				DrawRegion(Image,X*Span,Y*Span,Span,Guard,Tile);
			}
		}
		MiniSampling=bComplete ? Tile/(Span*Scale) : 0.;
		Metrics.bComplete=Metrics.Visible>0 && bComplete;
		Canvas.DrawColor=Before;
		return;
	}
	auto VisitGrid=[&](int32 L,int32 Border,auto Visit)
	{
		const int32 N=1<<L;
		const double Span=World/N;
		const int32 X0=FMath::FloorToInt(Min.X/Span), Y0=FMath::FloorToInt(Min.Y/Span);
		const int32 X1=FMath::CeilToInt(Max.X/Span)-1, Y1=FMath::CeilToInt(Max.Y/Span)-1;
		for(int32 Y=FMath::Max(0,Y0-Border);Y<=FMath::Min(N-1,Y1+Border);++Y)
		for(int32 X=FMath::Max(0,X0-Border);X<=FMath::Min(N-1,X1+Border);++X)
		{
			if(Border && X>=X0 && X<=X1 && Y>=Y0 && Y<=Y1) continue;
			if(!Visit(FIntVector(L,X,Y))) return;
		}
	};

	// Each cell needs just its sharpest available tile. Flatten the sparse
	// levels into unique sources before admitting any work to the queue.
	constexpr int32 Capacity=TileBudget;
	struct FSource { FIntVector Address; int32 Cells; UTexture2D* Image; };
	TArray<FSource,TInlineAllocator<Capacity+1>> Sources;
	int32 Level=FMath::Clamp(FMath::CeilToInt(FMath::Log2(Scale*World/Tile*.93)),2,LastLevel);
	for (;;--Level)
	{
		Sources.Reset();
		VisitGrid(Level,0,[&](FIntVector Address)
		{
			while(Address.X>2 && !Present.Contains(KeyAt(Address)))
				Address=FIntVector(Address.X-1,Address.Y/2,Address.Z/2);
			auto* Found=Sources.FindByPredicate([&](const FSource& S){return S.Address==Address;});
			if(Found) ++Found->Cells;
			else Sources.Add(FSource{Address,1,nullptr});
			return Sources.Num()<=Capacity;
		});
		// Oversized displays can exceed the entire cache with visible tiles
		// alone. Use the next complete fit instead of cycling missing tiles.
		if(Sources.Num()<=Capacity || Level==2) break;
	}
	Metrics.Demand=Sources.Num();
	for(auto& Source:Sources)
	{
		Source.Image=Need(KeyAt(Source.Address));
		Metrics.Visible+=Source.Cells;
		if(Source.Image && Source.Image->GetResource()) Metrics.Ready+=Source.Cells;
	}
	Metrics.bComplete=Metrics.Visible>0 && Metrics.Ready==Metrics.Visible;
	auto DrawSource=[&](FIntVector Address,UTexture2D* Image)
	{
		const double Span=World/(1<<Address.X);
		DrawRegion(Image,Address.Y*Span,Address.Z*Span,Span,Guard,Tile);
	};
	for(int32 L=2;L<=Level;++L)
	{
		if(!Metrics.bComplete && L<Level)
		{
			// During transitions reuse resident parents, without refreshing
			// their LRU age or making them compete for a decode slot.
			VisitGrid(L,0,[&](FIntVector Address)
			{
				if(auto* Entry=Cache.Find(KeyAt(Address))) DrawSource(Address,Entry->Image.Get());
				return true;
			});
		}
		else for(const auto& Source:Sources)
			if(Source.Address.X==L) DrawSource(Source.Address,Source.Image);
	}
	// A stationary view has a deterministic working set. Do not even queue a
	// speculative decode until all visible cells have their intended source.
	if(Metrics.bComplete && Metrics.Demand<Capacity)
		VisitGrid(Level,1,[&](FIntVector Address)
		{
			const FString& Key=KeyAt(Address);
			if(Present.Contains(Key))
			{
				Need(Key);
				++Metrics.Demand;
			}
			return Metrics.Demand<Capacity;
		});
	Canvas.DrawColor=Before;
}
