// Included inside MapCPlaces. Local X runs into each building from its drive.
// All support heights are sampled from the variant's final contact surface.
static void FarmRoof(const FSite& B,double HalfX,double HalfY,double Eave,double Rise,FLinearColor Roof,FLinearColor End)
{
	TGuardValue<ECountyLayer> Metal(B.S.Layer,ECountyLayer::Metal);
	for (double Side : {-1.,1.})
	{
		const double Y=Side*HalfY;
		B.S.Tri(B.At(Side*HalfX,Y,Eave),B.At(-Side*HalfX,Y,Eave),B.At(0.,Y,Eave+Rise),End);
		B.S.Beam(B.At(0.,0.,Eave+Rise),B.At((HalfX+.34)*Side,0.,Eave-.34*Rise/HalfX),
			2.*HalfY+.65,.16,Roof);
		B.Box((HalfX+.29)*Side,0.,Eave-.34*Rise/HalfX-.06,{.13,2.*HalfY+.71,.18},End);
	}
	B.Box(0.,0.,Eave+Rise+.04,{.28,2.*HalfY+.72,.13},Roof);
}

static void FarmHome(const FSite& B,bool Older)
{
	const auto Timber=ECountyLayer::Wood;
	const auto Brick=ECountyLayer::Brick;
	const auto Tin=ECountyLayer::Metal;
	const FLinearColor Clay(.38f,.134f,.066f),Blue(.16f,.265f,.282f);
	const double W=Older ? 7.9 : 10., X=Older ? 4.35 : 5.42;
	const FLinearColor Siding=Older ? Cream : Blue;
	B.Box(0.,0.,1.67,{X*2.,W*2.,3.4},Siding,Timber,true);
	B.Box(0.,0.,-.056,{X*2.+.08,W*2.+.08,1.04},Older ? Clay : Zinc,Older ? Brick : ECountyLayer::Concrete,true);
	FarmRoof(B,X,W,3.36,Older ? 2.34 : 1.4,Older ? Fir : Slate,Siding);
	auto Window=[&](double Y)
	{
		B.Box(-X-.04,Y,1.91,{.12,1.56,1.69},Cream,Timber);
		B.Box(-X-.12,Y,1.91,{.05,1.35,1.49},Glass);
		B.Box(-X-.16,Y,1.91,{.05,.052,1.49},Cream);
		B.Box(-X-.16,Y,1.91,{.05,1.35,.058},Cream);
		if (Older)
			for (double I:{-1.,1.}) B.Box(-X-.116,Y+I,1.91,{.07,.406,1.69},Fir,Timber);
	};
	for (double Side:{-1.,1.})
	{
		Window(2.82*Side);
		if (Older || Side<0.) Window(6.2*Side);
		for (double I:{-2.27,1.7})
		{
			B.Box(I,Side*(W+.05),1.92,{1.62,.11,1.62},Cream);
			B.Box(I,Side*(W+.12),1.92,{1.42,.05,1.42},Glass);
		}
	}
	B.Box(-X-.09,0.,1.53,{.23,1.45,2.4},Older ? Fir : Pine,Timber);
	B.Box(-X-.22,0.,2.03,{.05,1.12,.99},Glass);
	B.Box(-X-.252,-.52,1.36,{.068,.074,.23},Zinc,Tin);
	if (Older)
	{
		B.Box(-5.54,0.,.094,{2.4,12.48,.69},Pine,Timber,true);
		for (double Y:{-6.,-3.84,-1.64,1.64,3.84,6.})
			B.Box(-6.44,Y,1.66,{.196,.196,2.66},Cream,Timber,true);
		for (double Z:{.57,1.26})
			for (double Side:{-1.,1.}) B.Box(-6.44,3.8*Side,Z,{.15,4.32,.098},Cream,Timber);
		TGuardValue<ECountyLayer> Metal(B.S.Layer,Tin);
		B.S.Beam(B.At(-4.3,0.,3.32),B.At(-6.94,0.,2.93),12.79,.14,Fir);
		B.Box(1.,-7.68,2.91,{1.22,.89,5.94},Clay,Brick,true);
		B.Box(1.,-7.68,5.88,{1.36,1.06,.18},Slate);
	}
	else
	{
		// A newer, lower ranch with a broad sectional garage door.
		B.Box(-5.5,6.66,1.38,{.13,5.29,2.96},Slate);
		for (int32 I=0;I<6;++I) B.Box(-5.62,6.66,.236+.454*I,{.15,5.09,.43},Zinc,Tin);
		for (int32 I=0;I<5;++I) B.Box(-5.71,4.66+I,2.045,{.045,.796,.232},Glass);
	}
}

static void HayBarn(const FSite& B)
{
	const auto Timber=ECountyLayer::Wood;
	const auto Tin=ECountyLayer::Metal;
	const FLinearColor Oxide(.32f,.049f,.028f),Shadow(.082f,.032f,.013f);
	B.Box(0.,0.,2.37,{10.,20.6,6.22},Oxide,Timber,true);
	FarmRoof(B,5.,10.3,5.46,3.42,Zinc,Oxide);
	for (double Side:{-1.,1.})
	{
		for (int32 I=-10;I<=10;++I)
			B.Box(.492*I,Side*10.344,2.76,{.067,.087,5.44},Oxide*.7f,Timber);
		B.Box(-5.06,Side*10.22,2.75,{.18,.2,5.51},Cream,Timber);
		B.Box(-5.08,Side*4.41,2.13,{.2,4.4,4.35},Oxide*.76f,Timber);
		for (double Z:{.18,4.13}) B.Box(-5.21,Side*4.41,Z,{.09,4.4,.18},Cream,Timber);
		TGuardValue<ECountyLayer> Wood(B.S.Layer,Timber);
		for (double Z:{.18,4.13})
			B.S.Beam(B.At(-5.23,Side*2.24,Z),B.At(-5.23,Side*6.58,4.31-Z),.098,.159,Cream);
	}
	B.Box(-5.14,0.,2.12,{.078,4.3,4.37},Shadow);
	B.Box(-5.23,0.,4.49,{.22,13.88,.19},Slate,Tin);
	B.Box(-5.24,0.,4.96,{.23,12.75,.28},Cream,Timber);
	B.Box(0.,0.,8.96,{1.86,2.04,1.87},Cream,Timber);
	for (int32 I=0;I<4;++I) B.Box(-.952,0.,8.98+.19*I,{.048,1.59,.105},Shadow);
	B.Box(0.,0.,9.94,{2.3,2.48,.23},Slate,Tin);
}

static void FarmMarker(const FSite& B,int32 Type,bool ZincLeaf=false)
{
	const auto Timber=ECountyLayer::Wood;
	const auto Tin=ECountyLayer::Metal;
	if (Type==4 || Type==5)
	{
		const bool End=Type==5;
		for (double Side:{-1.,1.}) B.Box(.1,.75*Side,.81,{.128,.128,2.23},Pine,Timber,true);
		B.Box(0.,0.,1.53,{.105,2.23,.84},End ? Fir : Slate,Timber,true);
		B.Box(-.068,0.,1.164,{.044,2.22,.054},End ? Ember : Cream);
		B.Letter(-.074,0.,1.686,.24,End ? TEXT("TURNAROUND") : TEXT("GRAVEL"),Cream);
		B.Letter(-.074,0.,1.378,.146,End ? TEXT("PRIVATE BEYOND") : TEXT("NO OUTLET"),Cream);
	}
	else if (Type==6 || Type==7)
	{
		B.Box(0.,0.,.47,{.14,.14,1.49},Type==6 ? Pine : Cream,Timber,true);
		B.Box(0.,0.,1.24,{.61,.34,.33},Type==6 ? Fir : Slate,Tin,true);
		B.Box(.076,.182,1.425,{.24,.045,.098},Ember);
	}
	else
	{
		const FLinearColor OxideGate(.426f,.068f,.03f);
		const double Sign=Type==8 ? 1. : -1.;
		B.Box(0.,0.,.55,{.23,.23,1.9},Pine,Timber,true);
		B.Box(0.,0.,1.37,{.242,.242,.09},Cream);
		B.Box(0.,Sign*2.76,.55,{.175,.175,1.77},Pine,Timber,true);
		for (double H:{.54,1.06})
			B.Box(0.,Sign*1.38,H,{.098,2.76,.154},Pine,Timber,true);
		// The steel leaf sits open parallel to the track.
		if (Sign>0. && !ZincLeaf)
		{
			for (double H:{.4,.71,1.02,1.33}) B.Box(1.48,.12,H,{2.96,.083,.078},OxideGate,Tin,true);
			B.Box(2.94,.12,.871,{.08,.08,1.04},OxideGate,Tin,true);
		}
	}
}

static void RaisedCarry(const FSite& B,double Run,double Width)
{
	// B.P is the finished walking plane. Fit the boards between the same
	// two bearing lines as the continuous contact rectangle.
	const auto Wood=ECountyLayer::Wood;
	const FLinearColor Heart(.145f,.077f,.039f), Sill(.25f,.231f,.192f);
	const double Pitch=Run/44.;
	for (int32 I=0;I<44;++I)
		B.Box((I+.5)*Pitch,0.,-.06,{Pitch,Width,.12},Pine*(.85f+.05f*((I*7)%5)),Wood);
	for (double Side:{-1.,1.})
	{
		// Set stringers on the stepped concrete seats, clear of the bed.
		const double End=Side<0. ? 0. : Run;
		B.Box(End-Side*.50,0.,-.53,{1.,Width+.18,.82},Sill,ECountyLayer::Concrete);
		B.Box(End-Side*1.20,0.,-.75,{.40,Width+.18,.44},Sill,ECountyLayer::Concrete);
		const double Y=Side*(Width*.5-.08);
		for (int32 I=0;I<=5;++I)
			B.Box(.10+(Run-.20)*I/5.,Y,.455,{.15,.15,1.46},Pine,Wood,true);
		for (double H:{.55,1.15}) B.Box(Run*.5,Y,H,{Run,.13,.12},Pine,Wood,true);
	}
	for (double Y:{-1.62,-.54,.54,1.62})
		B.Box(Run*.5,Y,-.325,{Run-2.,.24,.41},Heart,Wood);
}

static void CarryBridge(const FSite& B,double Run,double Rise)
{
	const auto& Mesh=FireTower::Data();
	FireTowerData::Hit H{};
	const FVector Mid=B.At(Run*.5,0.,0.);
	if (Mesh.Query(Mid.X,Mid.Y,H) && H.Role==FireTowerData::TimberCarry)
	{
		const auto& Face=Mesh.Faces[H.FaceIndex];
		const auto& A=Mesh.Vertices[Face.A];
		const auto& C=Mesh.Vertices[Face.B];
		const auto& D=Mesh.Vertices[Face.C];
		const double Width=FMath::Max3(A.Y,C.Y,D.Y)-FMath::Min3(A.Y,C.Y,D.Y);
		if (FMath::Abs(B.P.Z-H.Z)>.0001 || Rise!=0. || FMath::Abs(Width-3.7)>.001)
		{
			UE_LOG(LogTemp,Error,TEXT("Carry bearings disagree with support"));
			return;
		}
		RaisedCarry(B,Run,Width);
		return;
	}
	// Frozen R7 and Living Landscape 03 control.
	TGuardValue<ECountyLayer> Wood(B.S.Layer,ECountyLayer::Wood);
	const auto Deck=[&](double U,double Y,double H){ return B.At(U*Run,Y,H+U*Rise); };
	for (int32 I=0;I<44;++I)
		B.S.Beam(Deck(I/44.,0.,.086),Deck((I+.986)/44.,0.,.086),3.7,.145,Pine);
	for (double Side:{-1.,1.})
	{
		const double Y=1.78*Side;
		for (int32 I=0;I<=5;++I) B.S.Box(Deck(I*.2,Y,.5),{.156,.156,1.68},Pine);
		for (double Z:{.62,1.24}) B.S.Beam(Deck(0.,Y,Z),Deck(1.,Y,Z),.12,.14,Pine);
	}
}

#include "Farm3ECraft.inl"
#include "RiverPlaces.inl"
#include "BoathouseCrops.inl"
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Farm3EPlaces.inl"
#endif

static void Boathouse(FFlintScene& S)
{
	TArray<TArray<double>> Rows,Crops;
	if (!Load(TEXT("FarmSites.txt"),6,Rows) || Rows.Num()!=21 ||
		!Load(TEXT("FieldRows.txt"),5,Crops) || Crops.IsEmpty())
	{
		UE_LOG(LogTemp,Error,TEXT("Boathouse malformed proxy files"));
		return;
	}
	TGuardValue<ECountyLayer> BaseLayer(S.Layer,ECountyLayer::Base);
	TGuardValue<bool> Shadow(S.bCastLandscapeShadows,true);
	FarmCraft::FSet Finishes;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	if (Farm3EActive()) Finishes.Load();
	const bool FinishSites=Finishes.Ready;
	int32 Row=0,Applied=0,Parts=0;
#else
	constexpr bool FinishSites=false;
#endif
	for (const auto& A:Rows)
	{
		const FVector T(A[4],A[5],0.);
		const FSite B{S,{A[1],A[2],A[3]},T,{-T.Y,T.X,0.}};
		const int32 Type=int32(A[0]);
		if (ValleyLand::Farm && Type>=1 && Type<=3) continue;
		if (Type==1 || Type==2) FarmHome(B,Type==1);
		else if (Type==3 && !FinishSites) HayBarn(B);
		else if (Type==10 && Rows.Last()[0]==11.)
			CarryBridge(B,A[1]-Rows.Last()[1],Rows.Last()[3]-A[3]);
		else if (Type>=4 && Type<=(FinishSites ? 7 : 9)) FarmMarker(B,Type);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
		if (FinishSites)
		{
			const int32 Count=Farm3EPlaces::Dress(B,Type,Finishes);
			++Row;
			if (Count>0) ++Applied;
			Parts+=Count;
			UE_LOG(LogTemp,Display,TEXT("Farm3E site=%d type=%d parts=%d role=%s"),
				Row,Type,Count,Farm3EPlaces::Role(Type));
		}
#endif
	}
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	if (FinishSites)
		UE_LOG(LogTemp,Display,TEXT("Farm3E sites=%d applied=%d parts=%d retained=%d"),Rows.Num(),Applied,Parts,Rows.Num()-Applied);
#endif
	if (Saddle::HasLivingCover()) RiverDetails(S,Finishes);
	if (ValleyLand::Crops) return;
	// Grounded canopy strips, clustered into the same 160 m batches as terrain.
	// These stand for crop cover, never a wall or a traversable traffic lane.
	S.bCastLandscapeShadows=false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
	TBitArray<> Covered;
	CropTrial::Build(S,Crops,Covered);
#endif
	FVector Prior[3]{};
	double Last=-1.;
	FVector Lateral=FVector::ZeroVector;
	for (int32 I=0;I<Crops.Num();++I)
	{
		const auto& A=Crops[I];
		const FVector P(A[1],A[2],A[3]);
		const bool Corn=A[4]==2.;
		const double V=FMath::Sin(.72*P.X+.128*P.Y)*.08+FMath::Cos(.12*P.X-.17*P.Y)*.105;
		if (A[0]!=Last)
		{
			if (!Crops.IsValidIndex(I+1) || Crops[I+1][0]!=A[0]) continue;
			const auto& Next=Crops[I+1];
			Lateral=FVector(P.Y-Next[2],Next[1]-P.X,0.).GetSafeNormal2D()*(Corn ? 1.09 : 1.55);
		}
		FVector Rib[3]={P-Lateral-FVector(0.,0.,.18),P+FVector(0.,0.,(Corn ? 1.54 : .86)+V),P+Lateral-FVector(0.,0.,.18)};
		if (A[0]==Last
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
			&& (!Covered.Num() || !Covered[I])
#endif
		)
		{
			const auto Crop=(Corn ? FLinearColor(.193f,.282f,.056f) : FLinearColor(.126f,.186f,.061f))*float(1.+V);
			for (int32 J=0;J<2;++J) S.Quad(Prior[J],Rib[J],Rib[J+1],Prior[J+1],Crop);
		}
		for (int32 J=0;J<3;++J) Prior[J]=Rib[J];
		Last=A[0];
	}
	UE_LOG(LogTemp,Display,TEXT("Boathouse sites=%d cropVertices=%d"),Rows.Num(),Crops.Num());
}
