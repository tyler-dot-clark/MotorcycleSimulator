#include "ExpansionBridge.h"
#include "FireTowerMesh.h"
#include "Saddle.h"
#include "Misc/FileHelper.h"

namespace ExpansionBridge
{
	static TArray<FSpan> Survey;
	const TArray<FSpan>& Spans() { return Survey; }

#include "ExpansionCulvert.inl"

	bool WaterHeight(FVector P,double& Height)
	{
		// Only submerged contact probes need this query. The skin is neither
		// a Chaos blocker nor a face in the rideable contact index.
		for (const auto& Span:Survey)
		{
			if (!Span.WetBounds.IsInsideOrOnXY(P)) continue;
			for (const auto& T:Span.Water)
			{
				const FVector U=T.B-T.A,V=T.C-T.A,D=P-T.A;
				const double Area=U.X*V.Y-U.Y*V.X;
				const double B=D.X*V.Y-D.Y*V.X,C=U.X*D.Y-U.Y*D.X;
				if (B<0. || C<0. || B+C>Area) continue;
				Height=T.A.Z+(U.Z*B+V.Z*C)/Area;
				return true;
			}
		}
		return false;
	}

	bool Load(FireTowerData::Mesh& Data)
	{
		Survey.Reset();
		const bool Circuit=Saddle::ByRoad(78)!=nullptr;
		TArray<FString> Rows,Fields;
		if (!FFileHelper::LoadFileToStringArray(Rows,*(Saddle::Directory()/TEXT("Bridges.txt"))))
			return !Circuit && !Saddle::ByRoad(69) && !Saddle::ByRoad(5);
		int32 Cursor=0;
		auto Row=[&](int32 Count)
		{
			return Rows.IsValidIndex(Cursor) && Rows[Cursor++].ParseIntoArrayWS(Fields)==Count;
		};
		auto Point=[&](int32 I,FVector& P)
		{
			return LexTryParseString(P.X,*Fields[I]) && LexTryParseString(P.Y,*Fields[I+1]) &&
				LexTryParseString(P.Z,*Fields[I+2]) && P.GetAbsMax()<20000. && !P.ContainsNaN();
		};
		TArray<FSpan> Parsed;
		// The ordered file is part of this yard, not a general bridge permit.
		struct FExpected { uint32 Road; const TCHAR* Key; double Start,Stop,Width; };
		static constexpr FExpected Schedule[]={
			{69,TEXT("W14"),867.,890.,8.76}, {5,TEXT("W04"),2487.,2517.,11.06},
			{4,TEXT("W02"),676.,716.,11.06}, {78,TEXT("W18"),1955.,2010.,11.06},
			{7,TEXT("W05"),516.,569.,11.06}};
		for (const auto& Site:Schedule)
		{
			if (!Circuit && Site.Road==4) break;
			if (Site.Road==7 && !Saddle::ByRoad(7)) break;
			const uint32 Road=Site.Road;
			const auto* R=Saddle::ByRoad(Road);
			if (!R || !Row(10)) return false;
			FSpan& S=Parsed.AddDefaulted_GetRef();
			S.Key=Fields[0];
			if (S.Key!=Site.Key || !LexTryParseString(S.Road,*Fields[1]) ||
				S.Road!=Road || !LexTryParseString(S.Start,*Fields[2]) || !LexTryParseString(S.Stop,*Fields[3]) ||
				S.Start!=Site.Start || S.Stop!=Site.Stop || S.Stop>=R->Length-5.) return false;
			int32 Count[6]{};
			for (int32 I=0;I<6;++I)
				if (!LexTryParseString(Count[I],*Fields[4+I]) || Count[I]<2 || Count[I]>100000) return false;
			for (int32 I=0;I<Count[0];++I)
			{
				auto& Pair=S.Sections.AddDefaulted_GetRef();
				if (!Row(6) || !Point(0,Pair.Right) || !Point(3,Pair.Left)) return false;
				const double Width=FVector::Dist2D(Pair.Right,Pair.Left);
				const double ExpectedWidth=R->bFourLane ? 2.*(R->HalfWidth+1.55+.43) : Site.Width;
				if (!(Width>R->HalfWidth*2. && FMath::Abs(Width-ExpectedWidth)<.01)) return false;
				if (!I || I==Count[0]-1)
				{
					const auto K=Data.At(R->Begin+(I ? S.Stop : S.Start));
					const FVector Mid=(Pair.Right+Pair.Left)*.5;
					if (FVector::Dist2D(Mid,FVector(K.X,K.Y,K.Z))>.05 || FMath::Abs(Mid.Z-K.Z)>.35) return false;
				}
			}
			int32 Group=0;
			for (auto* Batch:{&S.Water,&S.Fascia,&S.Soffit,&S.Protection,&S.Seats})
			{
				const int32 N=Count[++Group];
				Batch->Reserve(N);
				for (int32 I=0;I<N;++I)
				{
					auto& T=Batch->AddDefaulted_GetRef();
					if (!Row(9) || !Point(0,T.A) || !Point(3,T.B) || !Point(6,T.C)) return false;
					const auto Normal=FVector::CrossProduct(T.B-T.A,T.C-T.A);
					if (Normal.SizeSquared()<1.e-18 || (Group==1 && Normal.Z<=0.)) return false;
					if (Group==1) { S.WetBounds+=T.A; S.WetBounds+=T.B; S.WetBounds+=T.C; }
				}
			}
			int32 Lanes=0,Shoulders=0;
			const FBox Channel=S.WetBounds.ExpandBy(5.);
			for (uint32 I=0;I<Data.Faces.size();++I)
			{
				auto& Tag=Data.Tags[I];
				const auto& Face=Data.Faces[I];
				if (Tag.Role==FireTowerData::Ground)
				{
					const auto& A=Data.Vertices[Face.A];
					if (Channel.IsInsideOrOnXY(FVector(A.X,A.Y,A.Z)))
					{
						Tag.Reserved|=FireTowerData::ChannelBed;
						S.BedFaces.Add(I);
					}
					continue;
				}
				if (Tag.Road!=Road || (Tag.Role!=FireTowerData::Lane && Tag.Role!=FireTowerData::Shoulder)) continue;
				// Cross-road vertices can carry the intersecting segment's
				// fallback station. A junction verge is never an elevated span.
				if (Saddle::FaceInfo(I).Junction) continue;
				const double A=Data.Stations[Face.A],B=Data.Stations[Face.B],C=Data.Stations[Face.C];
				if (FMath::Max3(A,B,C)<R->Begin+S.Start || FMath::Min3(A,B,C)>R->Begin+S.Stop) continue;
				Tag.Reserved|=FireTowerData::ElevatedDeck;
				if (Tag.Role==FireTowerData::Lane) ++Lanes;
				else ++Shoulders;
			}
			UE_LOG(LogTemp,Display,TEXT("ExpansionBridge %s FC-%04u joints=%.3f/%.3f lane=%d margins=%d bed=%d water=%d rail=%d"),
				*S.Key,Road,S.Start,S.Stop,Lanes,Shoulders,S.BedFaces.Num(),S.Water.Num(),S.Protection.Num());
			if (!Lanes || !Shoulders || S.BedFaces.IsEmpty()) return false;
		}
		if (Cursor!=Rows.Num() || !ReadCulverts(Data,Parsed,Circuit)) return false;
		Survey=MoveTemp(Parsed);
		return true;
	}
}
