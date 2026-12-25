#include "Waterfront.h"
#include "FireTower.h"
#include "FireTowerMesh.h"
#include "Saddle.h"
#include "Misc/FileHelper.h"

namespace Waterfront
{
	// Small immutable page bounds keep the sound and wake queries local.
	struct FPage
	{
		FBox2D Bounds{ForceInit};
		int32 Channel,First,Last;
	};
	static TArray<FPage> Pages;

	static bool Read(TArray<FReach>& Result)
	{
		const FString File=Saddle::Directory()/TEXT("Water.txt");
		if (!FPaths::FileExists(File)) return true;
		TArray<FString> Lines;
		if (!FFileHelper::LoadFileToStringArray(Lines,*File) || Lines.IsEmpty()) return false;
		for (const auto& Line:Lines)
		{
			TArray<FString> Fields;
			if (Line.ParseIntoArrayWS(Fields)!=7) return false;
			double A[7];
			for (int I=0;I<7;++I)
				if (!Fields[I].IsNumeric() || !LexTryParseString(A[I],*Fields[I]) || !FMath::IsFinite(A[I])) return false;
			if (A[0]<1 || A[0]>MAX_int32 || A[0]!=int32(A[0]) || A[5]<=0 || A[6]<=0) return false;
			if (Result.IsEmpty() || Result.Last().Id!=A[0]) Result.Add(FReach{int32(A[0]),{}});
			auto& Rows=Result.Last().Rows;
			const FVector Center(A[2],A[3],A[4]);
			if (Rows.Num() && (A[1]<=Rows.Last().Station || Center.Z>Rows.Last().Center.Z+.0001 ||
				FVector::Dist2D(Center,Rows.Last().Center)>3.)) return false;
			Rows.Add(FSection{Center,{},A[1],A[5]*.5});
		}
		for (int32 K=0;K<Result.Num();++K)
		{
			auto& Channel=Result[K];
			auto& Rows=Channel.Rows;
			if (Rows.Num()<2) return false;
			for (int32 I=0;I<Rows.Num();++I)
			{
				// GIS knots can be almost coincident. A fixed station window avoids
				// a sharp rotation of the outside bank at a short sample.
				auto At=[&](double Station)
				{
					int32 J=I;
					while (J>0 && Rows[J].Station>Station) --J;
					while (J+1<Rows.Num() && Rows[J+1].Station<Station) ++J;
					if (J+1>=Rows.Num()) return Rows.Last().Center;
					const double T=(Station-Rows[J].Station)/(Rows[J+1].Station-Rows[J].Station);
					return FMath::Lerp(Rows[J].Center,Rows[J+1].Center,FMath::Max(0.,T));
				};
				const auto D=At(Rows[I].Station+3.)-At(Rows[I].Station-3.);
				if (D.SizeSquared2D()<1.e-8) return false;
				Rows[I].Right=FVector(-D.Y,D.X,0.).GetSafeNormal();
			}
			for (int32 I=0;I<Rows.Num()-1;I+=48)
			{
				FPage Page{FBox2D(ForceInit),K,I,FMath::Min(I+48,Rows.Num()-1)};
				for (int32 J=I;J<=Page.Last;++J)
					Page.Bounds+=FVector2D(Rows[J].Center);
				Pages.Add(Page);
			}
			UE_LOG(LogTemp,Display,TEXT("Waterfront reach=%d stations=%d width=%.3f"),Channel.Id,Rows.Num(),Rows[0].HalfWidth*2.);
		}
		return true;
	}

	const TArray<FReach>& Channels()
	{
		static const TArray<FReach> Empty;
		if (!Saddle::IsPilot()) return Empty;
		static const TArray<FReach> Data=[]{
			TArray<FReach> Reaches;
			if (!Read(Reaches))
			{
				UE_LOG(LogTemp,Error,TEXT("Invalid Water.txt. Retaining legacy river."));
				Pages.Reset();
				Reaches.Reset();
			}
			return Reaches;
		}();
		return Data;
	}

	bool Distances(const FVector& P,double& River,double& Creek,FVector2D* RiverOffset,FVector2D* CreekOffset)
	{
		const auto& Data=Channels();
		River=Creek=1.e6;
		if (RiverOffset) *RiverOffset=FVector2D::ZeroVector;
		if (CreekOffset) *CreekOffset=FVector2D::ZeroVector;
		if (Data.IsEmpty()) return false;
		const FVector2D XY(P);
		for (const auto& Page:Pages)
		{
			const auto& C=Data[Page.Channel];
			double& Best=C.Stream() ? Creek:River;
			if (Page.Bounds.ComputeSquaredDistanceToPoint(XY)>FMath::Square(FMath::Min(Best,260.)+32.)) continue;
			for (int32 I=Page.First;I<Page.Last;++I)
			{
				const auto& A=C.Rows[I];
				const auto& B=C.Rows[I+1];
				const FVector2D D(B.Center-A.Center),V(P-A.Center);
				const double T=FMath::Clamp((D|V)/D.SizeSquared(),0.,1.);
				const FVector2D Offset=D*T-V;
				const double Gap=Offset.Size()-FMath::Lerp(A.HalfWidth,B.HalfWidth,T);
				if (Gap>=Best) continue;
				Best=Gap;
				if (auto* Out=C.Stream() ? CreekOffset:RiverOffset) *Out=Offset;
			}
		}
		River=FMath::Max(0.,River);
		Creek=FMath::Max(0.,Creek);
		return true;
	}

	bool Sample(const FVector& P,FWater& Water)
	{
		Water={};
		const auto& Data=Channels();
		for (const auto& Page:Pages)
		{
			if (Page.Bounds.ComputeSquaredDistanceToPoint(FVector2D(P))>32.*32.) continue;
			const auto& C=Data[Page.Channel];
			for (int32 I=Page.First;I<Page.Last;++I)
			{
				const auto& A=C.Rows[I];
				const auto& B=C.Rows[I+1];
				// Interpolate between the two oriented cross-sections. A wheel
				// on the timber can query the column below without changing support.
				const double U=((P-A.Center)^A.Right).Z,V=((B.Center-P)^B.Right).Z;
				if (U<0 || V<0 || U+V<1.e-7) continue;
				const double T=U/(U+V);
				const FVector Mid=FMath::Lerp(A.Center,B.Center,T);
				if (FVector::Dist2D(P,Mid)>FMath::Lerp(C.Extent(I),C.Extent(I+1),T)) continue;
				FireTowerData::Hit H{};
				if (!FireTower::Data().Query(P.X,P.Y,H,Mid.Z) || H.Z>=Mid.Z) continue;
				Water={C.Id,Mid.Z,Mid.Z-H.Z};
				return true;
			}
		}
		return false;
	}

	bool ReviewPose(FTransform& Pose)
	{
		if (!Saddle::IsPilot()) return false;
		if (FParse::Param(FCommandLine::Get(),TEXT("PaddlesReturn")))
		{
			const auto* Lane=Saddle::ByRoad(63);
			if (!Lane || !FireTower::Spawn(Lane->Begin+113.,-1,Pose)) return false;
			UE_LOG(LogTemp,Display,TEXT("Paddles return preview FC-0063 station 113"));
			return true;
		}
		const bool Bridge=FParse::Param(FCommandLine::Get(),TEXT("CreekStart"));
		if (!Bridge && !FParse::Param(FCommandLine::Get(),TEXT("ShoreStart"))) return false;
		if (Channels().IsEmpty()) return false;
		const double X=Bridge ? -6962. : -6989.;
		FireTowerData::Hit H{};
		if (!FireTower::Data().Query(X,7425.,H)) return false;
		Pose=FTransform(FRotator(0.,180.,0.),FVector(X,7425.,H.Z+.96)*100.);
		UE_LOG(LogTemp,Display,TEXT("Waterfront preview E=%.2f S=7425 ground=%.3f"),X,H.Z);
		return true;
	}
}
