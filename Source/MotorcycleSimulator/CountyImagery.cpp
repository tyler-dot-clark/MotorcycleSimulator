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
	constexpr int32 LastLevel=6, Budget=54;
	FString Root(){ return FPaths::ProjectContentDir()/TEXT("Atlas/v1"); }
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
		Entry->Used=Serial;
		return Entry->Image.Get();
	}
	if(Loads.Num()<4 && Present.Contains(Key) && !Loads.Contains(Key))
	{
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
			// Reuse the LRU texture in place so a fast pan cannot accumulate
			// discarded texture allocations between garbage collections.
			TStrongObjectPtr<UTexture2D> Slot;
			if(Cache.Num()>=CountyImages::Budget)
			{
				uint64 Oldest=MAX_uint64;
				FString Drop;
				for(auto& Item:Cache)
					if(Item.Value.Used<Oldest && Item.Key.StartsWith(TEXT("t_"))) {Drop=Item.Key;Oldest=Item.Value.Used;}
				if(!Drop.IsEmpty())
				{
					Slot=MoveTemp(Cache.FindChecked(Drop).Image);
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
			--Upload;
		}
		else
		{
			UE_LOG(LogTemp,Error,TEXT("Atlas decode failed %s"),*It.Key());
			Present.Remove(It.Key());
		}
		It.RemoveCurrent();
	}
	for(const auto& D:CountyDestinations()) Need(D.Id);
}

UTexture2D* FCountyImagery::Photo(const FString& Id){return Need(Id);}

void FCountyImagery::Draw(UCanvas& Canvas,FVector2D Origin,double Scale)
{
	Paint(Canvas,Origin,Scale,FVector2D::ZeroVector,FVector2D(Canvas.SizeX,Canvas.SizeY),false);
}

void FCountyImagery::DrawMini(UCanvas& Canvas,FVector2D Origin,double Scale,FVector2D Corner,FVector2D Extent)
{
	// The minimap deliberately uses only the pinned aerial overview.
	Paint(Canvas,Origin,Scale,Corner,Extent,true);
}

void FCountyImagery::Paint(UCanvas& Canvas,FVector2D Origin,double Scale,FVector2D Corner,FVector2D Extent,bool Mini)
{
	using namespace CountyImages;
	Poll();
	if(Scale<=0.) return;
	const FVector2D Min=Origin+FVector2D(World*.5), Max=Min+Extent/Scale;
	const FColor Before=Canvas.DrawColor;
	Canvas.SetDrawColor(FColor::White);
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
	const int32 Level=Mini ? 1:FMath::Clamp(FMath::CeilToInt(FMath::Log2(Scale*World/Tile*.93)),2,LastLevel);
	// Always composite parents first. Request visible children before the one-tile border.
	for(int32 Border=0;Border<=1 && !Mini;++Border)
	for(int32 L=2;L<=Level;++L)
	{
		const int32 N=1<<L;
		const double Span=World/N;
		const int32 X0=FMath::FloorToInt(Min.X/Span), Y0=FMath::FloorToInt(Min.Y/Span);
		const int32 X1=FMath::FloorToInt(Max.X/Span), Y1=FMath::FloorToInt(Max.Y/Span);
		for(int32 Y=FMath::Max(0,Y0-Border);Y<=FMath::Min(N-1,Y1+Border);++Y)
		for(int32 X=FMath::Max(0,X0-Border);X<=FMath::Min(N-1,X1+Border);++X)
		{
			if(Border && (L!=Level || (X>=X0 && X<=X1 && Y>=Y0 && Y<=Y1))) continue;
			const FString Key=FString::Printf(TEXT("t_%d_%d_%d"),L,X,Y);
			auto* Image=Need(Key);
			if(!Border) DrawRegion(Image,X*Span,Y*Span,Span,Guard,Tile);
		}
	}
	Canvas.DrawColor=Before;
}
