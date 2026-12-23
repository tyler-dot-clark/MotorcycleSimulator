// Development proxies for the isolated TR-07 bake. Local +X points into the house.
// Half extents and cottage recess checked against Trial polygons by hymnal_places.
namespace HymnalArt
{
	constexpr auto Wood=ECountyLayer::Wood, Brick=ECountyLayer::Brick, Tin=ECountyLayer::Metal;
	static const FLinearColor Clay(.385f,.135f,.075f), Sage(.188f,.273f,.177f), White(.85f,.82f,.74f);

	static void Homes(const FSite& B,int32 Model)
	{
		const bool Cottage=Model==1, Craftsman=Model==2, Ranch=Model==3;
		const double X=Cottage ? 5.280 : Craftsman ? 5.153 : Ranch ? 4.318 : 4.502;
		const double Y=Cottage ? 6.276 : Craftsman ? 5.699 : Ranch ? 8.212 : 9.350;
		const double H=Cottage ? 3.69 : Craftsman ? 3.48 : Ranch ? 2.98 : 3.28;
		const double Face=Cottage ? -X+2.60 : -X;
		const auto Wall=Cottage ? Cream : Craftsman ? Sage : Ranch ? Clay : FLinearColor(.353f,.439f,.486f);
		const auto Trim=Cottage ? Fir : Craftsman ? Cream : White;
		const auto Roof=Cottage ? Fir : Craftsman ? FLinearColor(.14f,.085f,.052f) : Slate;
		auto Shell=[&](double CX,double CY,double DX,double DY)
		{
			B.Box(CX,CY,H*.5,{DX,DY,H},Wall,Ranch ? Brick : Wood,true);
			const double Base=Craftsman ? 1.03 : Cottage ? .61 : Ranch ? .24 : .84;
			B.Box(CX,CY,Base*.5-.24,{DX+.063,DY+.063,Base+.48},Ranch ? Zinc : Clay,
				Ranch ? ECountyLayer::Concrete : Brick,true);
		};
		auto Gable=[&](double CX,double CY,double HX,double HY,double Eave,double Rise)
		{
			FarmRoof(FSite{B.S,B.At(CX,CY,0.),B.R,-B.T},HY,HX,Eave,Rise,Roof,Wall);
			for (double Side:{-1.,1.})
			{
				TGuardValue<ECountyLayer> Finish(B.S.Layer,Wood);
				B.S.Beam(B.At(CX-HX-.34,CY,Eave+Rise),B.At(CX-HX-.34,CY+Side*HY,Eave),.11,.18,White);
			}
		};
		auto Window=[&](double Front,double Lateral,double Width,bool Shutters)
		{
			B.Box(Front-.052,Lateral,1.91,{.12,Width,1.63},White,Wood);
			B.Box(Front-.14,Lateral,1.91,{.05,Width-.19,1.44},Glass);
			B.Box(Front-.18,Lateral,1.91,{.042,.063,1.44},White);
			B.Box(Front-.18,Lateral,2.07,{.042,Width-.16,.066},White);
			if (Shutters)
				for (double Side:{-1.,1.})
					B.Box(Front-.094,Lateral+Side*(Width*.5+.21),1.91,{.11,.36,1.63},Trim,Wood);
		};
		Shell((X+Face)*.5,0.,X-Face,Y*2.);
		if (Craftsman) Gable(0.,0.,X,Y,H,2.41);
		else FarmRoof(FSite{B.S,B.At((X+Face)*.5,0.,0.),B.T,B.R},(X-Face)*.5,Y,H,
			Cottage ? 2.45 : Ranch ? 1.12 : 1.99,Roof,Wall);
		// Side elevations read in reverse order on the way home.
		for (double Side:{-1.,1.})
			for (double U:{-.82,2.53})
			{
				B.Box(U,Side*(Y+.052),1.87,{1.53,.11,1.58},White,Wood);
				B.Box(U,Side*(Y+.136),1.87,{1.33,.058,1.38},Glass);
				B.Box(U,Side*(Y+.18),2.03,{1.37,.05,.064},White);
			}
		const double Door=Cottage ? 2.46 : Ranch ? 1.92 : .0;
		B.Box(Face-.07,Door,1.59,{.16,1.39,2.45},White,Wood);
		B.Box(Face-.16,Door,1.56,{.075,1.17,2.31},Craftsman ? Pine : Fir,Wood);
		B.Box(Face-.209,Door,2.05,{.044,.83,.79},Glass);
		B.Box(Face-.26,Door+.41,1.38,{.072,.065,.21},Zinc,Tin);
		if (Cottage || Craftsman)
		{
			const double Deck=Cottage ? 2.43 : 1.71, Center=Cottage ? 2.46 : 0.;
			B.Box(Face-.5*Deck,Center,.092,{Deck,7.22,.67},Pine,Wood,true);
			for (double Lateral:{-3.42,-1.21,1.21,3.42})
			{
				const double Post=Face-Deck+.13;
				B.Box(Post,Center+Lateral,1.78,{.21,.21,2.77},White,Wood,true);
				if (Craftsman)
					B.Box(Post,Center+Lateral,.91,{.54,.54,1.05},Clay,Brick,true);
			}
			B.Box(.54,-Y+.46,2.99,{1.07,.94,6.26},Clay,Brick,true);
			B.Box(.54,-Y+.46,6.1,{1.23,1.12,.19},Slate);
			if (Cottage)
			{
				// Projecting front wing, inset veranda and chimney beside the oak.
				Shell(-3.98,-3.8285,2.60,4.895);
				Gable(-1.99,-3.8285,3.29,2.4475,H,2.03);
				Window(-X,-3.8285,1.94,true);
				Window(Face,.13,1.32,true);
				Window(Face,4.8,1.32,true);
				for (double Z:{.65,1.25})
					for (double Side:{-1.,1.})
						B.Box(Face-Deck+.13,Center+Side*2.31,Z,{.14,2.23,.094},White,Wood);
				TGuardValue<ECountyLayer> Finish(B.S.Layer,Tin);
				B.S.Beam(B.At(Face,Center,3.46),B.At(Face-Deck-.26,Center,3.04),7.56,.16,Fir);
			}
			else
			{
				Gable(Face-.82,0.,.96,3.65,3.09,1.13);
				for (double Side:{-1.,1.}) Window(Face,Side*3.02,2.29,false);
			}
		}
		else if (Ranch)
		{
			Window(Face,-5.82,1.94,false);
			Window(Face,-1.81,3.42,false);
			Window(Face,5.69,2.14,false);
			B.Box(Face-.65,Door,2.88,{1.44,3.71,.17},Cream,Tin);
			B.Box(Face-.57,Door,.083,{1.18,3.34,.52},Zinc,ECountyLayer::Concrete,true);
		}
		else
		{
			// Sectional garage and newer front gable at the end of the longest drive.
			Gable(Face+.99,-5.57,1.13,3.46,3.18,1.81);
			B.Box(Face-.075,-5.57,1.44,{.16,5.66,2.95},Slate);
			for (int32 I=0;I<6;++I) B.Box(Face-.165,-5.57,.26+.465*I,{.05,5.43,.441},White,Tin);
			for (int32 I=-2;I<=2;++I) B.Box(Face-.2,-5.57+I,2.12,{.042,.78,.23},Glass);
			Window(Face,3.14,1.75,false);
			Window(Face,6.67,1.75,false);
		}
	}

	static void Shed(const FSite& B)
	{
		// Two open equipment bays. Only the walls, posts and lintel block motion.
		const FLinearColor Rust(.30f,.085f,.043f);
		constexpr double X=4.390,Y=11.092;
		FarmRoof(B,X,Y,4.85,1.64,Zinc,Rust);
		B.Box(X-.09,0.,2.17,{.18,2.*Y,5.42},Rust,Tin,true);
		for (double Side:{-1.,1.})
		{
			B.Box(0.,Side*(Y-.09),2.17,{2.*X,.18,5.42},Rust,Tin,true);
			for (int32 Rib=-7;Rib<=7;++Rib)
				B.Box(Rib*.57,Side*Y,2.36,{.064,.084,4.77},Pine,Tin);
			B.Box(0.,Side*(Y-.22),4.39,{2.*X,.143,.31},Pine,Wood);
		}
		for (double U:{-Y+.2,0.,Y-.2}) B.Box(-X+.14,U,2.18,{.28,.29,5.39},Pine,Wood,true);
		B.Box(-X+.13,0.,4.6,{.31,2.*Y,.48},Rust,Tin,true);
		B.Box(-X-.05,0.,4.77,{.09,2.*Y,.12},Cream,Tin);
	}

	static void Marker(const FSite& B,int32 Type)
	{
		if (Type==6 || Type==7)
		{
			const bool Turn=Type==7;
			B.Box(.078,0.,1.,{.113,.113,2.61},Zinc,Tin,true);
			B.Box(0.,0.,2.04,{.095,2.19,.49},Turn ? Slate : Fir,Tin,true);
			B.Letter(-.059,0.,2.04,.25,Turn ? TEXT("TURNAROUND") : TEXT("HYMNAL LN"),White);
			B.Box(0.,0.,1.55,{.095,1.78,.37},Turn ? Fir : Slate,Tin,true);
			B.Letter(-.059,0.,1.55,.21,Turn ? TEXT("AHEAD") : TEXT("NO OUTLET"),Cream);
		}
		else if (Type==8 || Type==9)
		{
			FarmMarker(B,Type);
			if (Type==8)
			{
				B.Box(-.08,1.34,.82,{.091,1.66,.69},Clay,Wood);
				B.Letter(-.14,1.34,.93,.205,TEXT("PRIVATE"),White);
				B.Letter(-.14,1.34,.674,.135,TEXT("FARM ACCESS"),White);
			}
		}
		else if (Type<14) FarmMarker(B,Type==10 || Type==12 ? 6 : 7);
		else
		{
			// Paired narrow stakes frame the actual grass openings without a fence.
			B.Box(0.,0.,.37,{.14,.14,1.57},Type==14 ? Pine : Zinc,Wood,true);
			B.Box(0.,0.,1.04,{.152,.152,.108},Cream);
		}
	}
}

static void Hymnal(FFlintScene& S)
{
	TArray<TArray<double>> Sites,Rows;
	if (!Load(TEXT("HymnalSites.txt"),6,Sites) || Sites.Num()!=17 ||
		!Load(TEXT("HymnalRows.txt"),5,Rows) || Rows.IsEmpty())
	{
		UE_LOG(LogTemp,Error,TEXT("Hymnal malformed scenery files"));
		return;
	}
	TGuardValue<ECountyLayer> Layer(S.Layer,ECountyLayer::Base);
	TGuardValue<bool> Shadow(S.bCastLandscapeShadows,true);
	for (const auto& A:Sites)
	{
		const FVector T(A[4],A[5],0.);
		const FSite B{S,{A[1],A[2],A[3]},T,{-T.Y,T.X,0.}};
		const int32 Model=int32(A[0]);
		if (Model<=4) HymnalArt::Homes(B,Model);
		else if (Model==5) HymnalArt::Shed(B);
		else HymnalArt::Marker(B,Model);
	}
	// Low, irregular swaths of drying hay. Keep crop proxies nonblocking.
	S.bCastLandscapeShadows=false;
	FVector Prior[3]{};
	double Last=-1.;
	FVector Lateral=FVector::ZeroVector;
	for (int32 I=0;I<Rows.Num();++I)
	{
		const auto& A=Rows[I];
		const FVector P(A[1],A[2],A[3]);
		if (A[0]!=Last)
		{
			if (!Rows.IsValidIndex(I+1) || Rows[I+1][0]!=A[0]) continue;
			const auto& Next=Rows[I+1];
			Lateral=FVector(P.Y-Next[2],Next[1]-P.X,0.).GetSafeNormal2D()*.92;
		}
		const double V=.068*FMath::Sin(.56*P.X+.19*P.Y)+.035*FMath::Cos(.27*P.X-.11*P.Y);
		const FVector Rib[3]={P-Lateral-FVector(0.,0.,.09),P+FVector(0.,0.,.31+V),P+Lateral-FVector(0.,0.,.09)};
		if (A[0]==Last)
		{
			const auto Straw=FLinearColor(.405f,.296f,.105f)*float(1.+V);
			for (int32 J=0;J<2;++J) S.Quad(Prior[J],Rib[J],Rib[J+1],Prior[J+1],Straw);
		}
		for (int32 J=0;J<3;++J) Prior[J]=Rib[J];
		Last=A[0];
	}
	UE_LOG(LogTemp,Display,TEXT("Hymnal sites=%d hayVertices=%d"),Sites.Num(),Rows.Num());
}
