// Included once by SaddleScene. Local X points out of the road, Y to the
// approaching rider's right. All origins come from the selected region.
namespace MapCPlaces
{
	static const FLinearColor Fir(.013f,.083f,.071f), Cream(.86f,.78f,.55f), Ember(.91f,.177f,.026f),
		Slate(.072f,.095f,.101f), Pine(.275f,.156f,.074f), Zinc(.39f,.43f,.405f), Glass(.034f,.073f,.087f);

	struct FSite
	{
		FFlintScene& S;
		FVector P,T,R;
		FVector At(double X,double Y,double Z) const { return P+T*X+R*Y+FVector(0.,0.,Z); }
		void Box(double X,double Y,double Z,FVector Size,FLinearColor Color,ECountyLayer Layer=ECountyLayer::Base,
			bool Solid=false) const
		{
			TGuardValue<ECountyLayer> Paint(S.Layer,Layer);
			S.Box(At(X,Y,Z),Size,Color,T.Rotation().Yaw);
			// Match the visible piece. A scenery proxy must never become a floor.
			if (Solid) S.Obstacle(At(X,Y,Z),Size,T.Rotation().Yaw,Layer);
		}
		void Letter(double X,double Y,double Z,double Height,const TCHAR* Copy,FLinearColor Color) const
		{
			S.Text(At(X,Y,Z),(-T).Rotation().Yaw,Height,Copy,Color);
		}
	};

	static void Workshop(const FSite& Site,double Radius)
	{
		// Full pad stays free. Seat the footing at the surveyed edge of the yard.
		auto& S=Site.S;
		FVector P=Site.At(Radius+.35,0.,0.);
		FireTowerData::Hit H;
		if (!FireTower::Data().Query(P.X,P.Y,H)) return;
		P.Z=H.Z;
		const FSite B{S,P,Site.T,Site.R};
		const auto Tin=ECountyLayer::Metal;
		B.Box(5.,0.,1.94,{10.,14.,5.1},Zinc,Tin,true);
		B.Box(5.,0.,.23,{10.07,14.08,1.32},Fir,Tin);
		for (double Side : {-1.,1.})
		{
			B.Box(5.,Side*7.04,2.64,{10.1,.075,.085},Fir,Tin);
			for (int32 I=0;I<=16;++I)
				B.Box(.02+I*.62,Side*7.02,2.655,{.046,.06,3.49},Zinc,Tin);
			// A shallow pitched standing-seam roof with a deep front overhang.
			TGuardValue<ECountyLayer> Paint(S.Layer,Tin);
			S.Beam(B.At(4.73,0.,5.84),B.At(4.73,7.54*Side,4.44),11.4,.15,Slate);
			for (int32 I=0;I<=20;++I)
				S.Beam(B.At(-.85+I*.56,0.,5.92),B.At(-.85+I*.56,7.53*Side,4.52),.039,.045,Zinc);
			B.Box(4.73,Side*7.51,4.35,{11.44,.15,.24},Fir,Tin);
		}
		for (double End : {0.,10.})
		{
			// Fill the roof ends with actual cladding rather than a flat decal.
			for (int32 I=-14;I<=14;++I)
			{
				const double Rise=1.33-.089*FMath::Abs(I);
				B.Box(End,.48*I,4.455+Rise*.5,{.13,.493,Rise+.05},Fir,Tin);
			}
		}
		for (double Y : {-4.26,.16})
		{
			B.Box(-.07,Y,1.72,{.12,3.99,3.54},Slate,Tin);
			for (int32 J=0;J<8;++J)
				B.Box(-.14,Y,.208+J*.426,{.055,3.77,.405},Cream,Tin);
			for (double V : {-1.35,-.45,.45,1.35})
				B.Box(-.176,Y+V,2.338,{.03,.78,.29},Glass);
			for (double V : {-1.99,1.99})
				B.Box(-.135,Y+V,1.72,{.205,.14,3.61},Fir,Tin);
			B.Box(-.18,Y,1.03,{.069,.43,.047},Slate,Tin);
		}
		B.Box(-.11,3.42,1.18,{.18,1.22,2.44},Fir,Tin);
		B.Box(-.21,3.42,1.62,{.04,.9,1.15},Glass);
		B.Box(-.25,3.84,.94,{.07,.16,.046},Cream);
		B.Box(-.085,5.42,1.65,{.095,2.11,1.57},Glass);
		for (double Y : {4.34,5.06,5.78,6.5})
			B.Box(-.147,Y,1.65,{.062,.069,1.64},Cream);
		B.Box(-.158,5.42,1.65,{.065,2.2,.078},Cream);
		B.Box(-.145,0.,4.01,{.25,13.5,.95},Fir,Tin);
		B.Box(-.28,0.,3.59,{.038,13.47,.063},Ember);
		B.Letter(-.31,0.,4.06,.69,TEXT("FLINT COUNTY   /   MOTOR WORKS"),Cream);
		B.Letter(-.113,0.,4.88,.288,TEXT("SERVICE   +   REPAIR"),Cream);
        if (Saddle::LivingCounty())
        {
            // Retired paint on the original corrugated skin. Keep the entire
            // yard clear and let the newer fascia remain the strongest sign.
            for (double Side:{-1.,1.})
            {
                const FSite Wall{S,B.At(5.,Side*7.077,0.),-Side*B.R,Side*B.T};
                Wall.Box(0.,0.,2.91,{.032,8.72,1.87},{.32f,.303f,.265f},Tin);
                Wall.Letter(-.035,0.,3.19,.612,TEXT("FARM EQUIPMENT"),{.51f,.457f,.329f});
                Wall.Letter(-.035,0.,2.49,.324,TEXT("PARTS   /   SERVICE   /   REPAIRS"),{.45f,.415f,.324f});
                for(int32 J=-6;J<=6;++J)
                    Wall.Box(-.048,J*.62,2.91,{.033,.039,1.88},Zinc,Tin);
            }
        }
		for (double Y : {-6.53,2.38,6.72})
			B.Box(-.18,Y,1.73,{.15,.124,3.64},Fir,Tin);
	}

	static void Canoe(const FSite& B,double Level,FLinearColor Hull)
	{
		// Gunwales rest on the rails. Taper the hull to two raised stems.
		auto& S=B.S;
		S.Obstacle(B.At(0.,0.,Level+.142),{3.3,.612,.243},B.T.Rotation().Yaw,ECountyLayer::Wood);
		FVector Prior[5]{};
		for (int32 I=0;I<=16;++I)
		{
			const double U=(I-8)*.125;
			const double X=U*2.42;
			const double Width=.455*(1.-U*U)+.017;
			const double Z=Level+.145*U*U*U*U;
			FVector Rib[5]={B.At(X,-Width,Z),B.At(X,-Width*.8,Z+.182),
				B.At(X,0.,Z+.32),B.At(X,Width*.8,Z+.182),B.At(X,Width,Z)};
			if (I)
			{
				for (int32 J=0;J<4;++J)
					S.Quad(Prior[J],Rib[J],Rib[J+1],Prior[J+1],Hull);
				S.Quad(Prior[4],Rib[4],Rib[0],Prior[0],Slate);
				for (int32 J : {0,4}) S.Beam(Prior[J],Rib[J],.033,.052,Cream);
			}
			for (int32 J=0;J<5;++J) Prior[J]=Rib[J];
		}
	}

	#include "PaddlesPlace.inl"

	static void Landing(const FSite& Site,double Radius,bool Outfitter)
	{
		auto& S=Site.S;
		TGuardValue<bool> Shade(S.bCastLandscapeShadows,true);
		const auto Timber=ECountyLayer::Wood;
		for (int32 I=0;I<2;++I)
		{
			FVector P=Site.At(-4.25+I*5.76,Radius+1.,0.);
			FireTowerData::Hit H;
			if (!FireTower::Data().Query(P.X,P.Y,H)) continue;
			P.Z=H.Z;
			const FSite B{S,P,Site.T,Site.R};
			for (double X : {-1.42,1.42})
			{
				for (double Y : {-.54,.54})
					B.Box(X,Y,.955,{.122,.122,2.38},Pine,Timber,true);
				for (double Z : {.407,1.023,1.639})
					B.Box(X,0.,Z,{.134,1.32,.125},Pine,Timber,true);
			}
			B.Box(0.,.54,2.018,{3.02,.11,.184},Pine,Timber);
			Canoe(B,.47,I ? Fir : Ember);
			Canoe(B,1.086,I ? Ember : FLinearColor(.044f,.274f,.42f));
			Canoe(B,1.702,I ? FLinearColor(.94f,.55f,.045f) : Fir);
			if (Outfitter && I==1)
			{
				// A real tag hanging from the outside post, off the pickup track.
				const FSite Tag{S,B.At(1.42,.54,1.32),-B.R,B.T};
				Tag.Box(-.083,0.,0.,{.046,.205,.146},Pine,Timber);
				PaddlesSign(Tag,7,-.11,0.,0.,.18,.12);
			}
		}
		FVector Anchor=Site.At(5.7,-Radius-1.4,0.);
		FireTowerData::Hit H;
		if (!FireTower::Data().Query(Anchor.X,Anchor.Y,H)) return;
		Anchor.Z=H.Z;
		const FSite Board{S,Anchor,Site.T,Site.R};
		for (double Y : {-1.36,1.36})
			Board.Box(0.,Y,1.04,{.157,.157,2.58},Pine,Timber,true);
		Board.Box(-.13,0.,1.71,{.139,3.88,1.23},Fir,Timber,true);
		Board.Box(-.21,0.,1.13,{.04,3.85,.061},Ember);
		if (Outfitter) PaddlesSign(Board,0,-.214,0.,1.745,3.88,.776);
		else
		{
			Board.Letter(-.23,0.,1.96,.429,TEXT("CANOE LANDING"),Cream);
			Board.Letter(-.23,0.,1.512,.274,TEXT("RENTALS   /   FLINT RIVER"),Cream);
		}
	}

	static void Barricade(const FSite& B,double Width)
	{
		auto& S=B.S;
		const auto Timber=ECountyLayer::Wood;
		const int32 Spans=FMath::Max(2,FMath::CeilToInt(Width/2.3));
		const double Pitch=Width/Spans;
		for (int32 I=0;I<=Spans;++I)
		{
			const double Y=Pitch*I-Width*.5;
			const FVector P=B.At(0.,Y,0.);
			FireTowerData::Hit H;
			if (!FireTower::Data().Query(P.X,P.Y,H)) continue;
			const double Ground=H.Z-P.Z;
			B.Box(0.,Y,Ground+.053,{1.04,.21,.14},Pine,Timber,true);
			B.Box(0.,Y,(1.32+Ground)*.5,{.109,.153,1.32-Ground},Pine,Timber,true);
			if (I==0 || I==Spans)
				B.Box(0.,Y,1.413,{.14,.143,.196},Ember);
		}
		for (double Z : {.535,1.079})
		{
			B.Box(-.102,0.,Z,{.081,Width+.2,.278},Cream,Timber,true);
			const int32 Marks=FMath::FloorToInt(Width/.51);
			for (int32 I=0;I<Marks;++I)
			{
				const double Y=(I-(Marks-1)*.5)*.51;
				const double Lean=Y<0. ? -.104 : .104;
				S.Quad(B.At(-.148,Y-.123-Lean,Z-.136),B.At(-.148,Y-.123+Lean,Z+.136),
					B.At(-.148,Y+.123+Lean,Z+.136),B.At(-.148,Y+.123-Lean,Z-.136),Ember);
			}
		}
		B.Box(-.184,0.,1.076,{.056,2.22,.824},Slate,ECountyLayer::Metal,true);
		B.Box(-.224,0.,1.076,{.034,2.156,.763},Cream);
		B.Letter(-.261,0.,1.087,.327,TEXT("ROAD CLOSED"),Slate);
	}

	static bool Load(const TCHAR* File,int32 Columns,TArray<TArray<double>>& Rows)
	{
		TArray<FString> Lines;
		Rows.Reset();
		if (!FFileHelper::LoadFileToStringArray(Lines,*(Saddle::Directory()/File))) return false;
		for (const auto& Line:Lines)
		{
			TArray<FString> Fields;
			if (Line.ParseIntoArrayWS(Fields)!=Columns) return false;
			auto& Row=Rows.AddDefaulted_GetRef();
			for (const FString& Field:Fields)
			{
				double Value;
				if (!LexTryParseString(Value,*Field) || !FMath::IsFinite(Value)) return false;
				Row.Add(Value);
			}
		}
		return true;
	}

	static void Water(FFlintScene& S,const TArray<TArray<double>>& Rows)
	{
		// Use the excavated terrain as the bank mask. Extra width tucks both
		// edges underground. Cross-sections resolve shallows for RiverLight.
		TGuardValue<ECountyLayer> Surface(S.Layer,ECountyLayer::Water);
		auto Point=[&](int32 I)
		{
			const auto& A=Rows[I];
			return FVector(A[0],A[1],A[2]);
		};
		constexpr int32 Count=8;
		FVector Prior[Count+1]{};
		for (int32 I=0;I<Rows.Num();++I)
		{
			const FVector Tangent=(Point(FMath::Min(I+3,Rows.Num()-1))-Point(FMath::Max(I-3,0))).GetSafeNormal2D();
			const FVector Right(-Tangent.Y,Tangent.X,0.);
			FVector Previous=FVector::ZeroVector;
			for (int32 J=0;J<=Count;++J)
			{
				const FVector Current=Point(I)+Right*((2.*J/Count-1.)*(Rows[I][3]+3.1));
				if (I && J) S.Quad(Prior[J-1],Previous,Current,Prior[J],FLinearColor::White);
				if (J) Prior[J-1]=Previous;
				Previous=Current;
			}
			Prior[Count]=Previous;
		}
	}

	#include "BoathousePlaces.inl"
	#include "WaterfrontScene.inl"
	#include "Riparian.inl"
	#include "HymnalPlaces.inl"

	static void Build(FFlintScene& S)
	{
		TArray<TArray<double>> Pads,Closures,River;
		if (!Load(TEXT("Closures.txt"),6,Closures) || (!Saddle::IsHymnal() &&
			(!Load(TEXT("Pads.txt"),7,Pads) || !Load(TEXT("River.txt"),4,River))))
		{
			UE_LOG(LogTemp,Error,TEXT("Map C missing or malformed site data"));
			return;
		}
		TGuardValue<ECountyLayer> Finish(S.Layer,ECountyLayer::Base);
		auto Site=[&S](const TArray<double>& A,int32 Start)
		{
			const FVector T(A[Start+3],A[Start+4],0.);
			return FSite{S,{A[Start],A[Start+1],A[Start+2]},T,{-T.Y,T.X,0.}};
		};
		for (const auto& A:Closures) Barricade(Site(A,0),A[5]);
		if (Saddle::IsHymnal())
		{
			if (Saddle::ByRoad(3)) Hymnal(S);
			UE_LOG(LogTemp,Display,TEXT("Bellflower closures=%d roads=%d"),Closures.Num(),Saddle::Roads().Num());
			return;
		}
		const bool Outfitter=Saddle::IsPilot() && PaddlesBuild(S);
		for (const auto& A:Pads)
		{
			if (A[0]==Saddle::PlaceRoad(TEXT("place:motor_works"))) Workshop(Site(A,1),A[6]);
			if (A[0]==Saddle::PlaceRoad(TEXT("place:canoe_landing"))) Landing(Site(A,1),A[6],Outfitter);
		}
		if (Waterfront::Channels().IsEmpty()) Water(S,River);
		else
		{
			Flow(S);
			Riparian(S);
			BankCradle(S);
		}
		if (Saddle::IsPilot()) Boathouse(S);
		UE_LOG(LogTemp,Display,TEXT("Map C sites pads=%d closures=%d river sections=%d"),Pads.Num(),Closures.Num(),River.Num());
	}
}
