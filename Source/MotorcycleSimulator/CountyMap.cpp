#include "CountyMap.h"
#include "AssistedRide.h"
#include "County.h"
#include "CountyDestinations.h"
#include "CountyImagery.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GlobalRenderResources.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/ScopeExit.h"
#include "MotorcyclePawn.h"
#include "PlayerExperience.h"
#include "RiderController.h"
#include "Styling/CoreStyle.h"
#include "TextureResource.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace CountyCartography
{
	using V=FVector2D;
	using C=FLinearColor;
	const C Ink(.003f,.011f,.013f),White(.96f,.99f,1.f),Mint(.024f,.94f,.62f),Pale(.63f,.77f,.78f);
	C Alpha(C Color,double Opacity) { Color.A=float(Opacity); return Color; }

	// Keep the original junction points and resolve curvature to subpixel accuracy
	// at each scale. Build once per rider, independently of the imagery pyramid.
	constexpr double Tolerance[]={2.,1.,.5,.25,.1};
	void Reduce(const TArray<V>& Src,TArray<V>& Dest,int32 First,int32 Last,double LimitSq)
	{
		const V A=Src[First], D=Src[Last]-A;
		const double Factor=1./FMath::Max(1.e-10,D.SizeSquared());
		const double ToleranceSq=LimitSq;
		int32 Split=INDEX_NONE;
		for (int32 I=First+1;I<Last;++I)
		{
			const V P=Src[I]-A;
			const double ErrorSq=(P-D*FMath::Clamp((P|D)*Factor,0.,1.)).SizeSquared();
			if (ErrorSq>LimitSq) { LimitSq=ErrorSq; Split=I; }
		}
		if (Split==INDEX_NONE) { Dest.Add(Src[Last]); return; }
		// Each child must use the original tolerance, not its parent's deviation.
		Reduce(Src,Dest,First,Split,ToleranceSq);
		Reduce(Src,Dest,Split,Last,ToleranceSq);
	}
}

FCountyMap::FCountyMap()
{
	const auto& Map = FCounty::Get();
	const bool bTest = FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) ||
		FParse::Param(FCommandLine::Get(),TEXT("ManualTest")) || FApp::IsUnattended();
	bool bTravelSave=false;
#if WITH_DEV_AUTOMATION_TESTS
	// The travel verifier uses a unique UserDir shared by two processes.
	bTravelSave=FParse::Param(FCommandLine::Get(),TEXT("CountyTest")) &&
		FParse::Param(FCommandLine::Get(),TEXT("TravelTest")) && FParse::Param(FCommandLine::Get(),TEXT("TravelSave"));
#endif
	static const FString TestId=bTravelSave ? FString(TEXT("TravelTest")) : FGuid::NewGuid().ToString();
	const FString Folder = bTest ? FPaths::ProjectSavedDir() / TEXT("Automation/County") / TestId
		: FPaths::ProjectSavedDir() / TEXT("County");
	File = Folder / TEXT("Visited-v1.txt");
	TArray<FString> Visited;
	if (IFileManager::Get().FileExists(*File)) FFileHelper::LoadFileToStringArray(Visited,*File);
	for (const auto& E : Map.Edges)
	{
		auto& Line = Roads.AddDefaulted_GetRef();
		Line.bVisited = Visited.Contains(E.Id);
		if (Line.bVisited) ++Discovered;
		for (const auto& Sample:E.Samples)
		{
			const FVector2D P(Sample.P);
			Line.Points.Add(P);
			Line.Range+=P;
			Bounds+=P;
		}
		for (int32 I=0;I<UE_ARRAY_COUNT(CountyCartography::Tolerance);++I)
		{
			Line.Lods[I].Add(Line.Points[0]);
			CountyCartography::Reduce(Line.Points,Line.Lods[I],0,Line.Points.Num()-1,FMath::Square(CountyCartography::Tolerance[I]));
		}
	}
}

FCountyMap::~FCountyMap()
{
	// The rider may exit from a menu before another ride tick.
	if (DiscoveryRetryAt>0. && !WriteDiscovery())
		UE_LOG(LogTemp,Warning,TEXT("County map closed with unsaved road discovery"));
}

void FCountyMap::Track(const AMotorcyclePawn& Bike)
{
	// Retry even on a known road or in a parking bay. Coalesce any further
	// discoveries during a storage outage instead of writing every frame.
	if (DiscoveryRetryAt>0. && FPlatformTime::Seconds()>=DiscoveryRetryAt) SaveDiscovery();
	const auto& P = Bike.CountyPosition();
	const auto& Ride = Bike.GetRide();
	if (!P.bValid || P.bLot || P.Node != INDEX_NONE || !Roads.IsValidIndex(P.Edge) ||
		Roads[P.Edge].bVisited || Bike.OffRoute() || (Ride.UsesCoupled() && !Ride.CanCredit()))
	{
		LastRoad = INDEX_NONE;
		return;
	}
	// Require 25 m of net movement on this road. No credit for sampling a
	// junction mouth or jumping to a different spawn on the same road.
	// A brief flight or excursion can start and finish between two rendered frames.
	if (P.Edge != LastRoad || Bike.GetResetCount()!=LastReset || FMath::Abs(P.D-LastD)>10. ||
		Ride.MotionEpoch != LastMotionEpoch)
	{
		LastRoad = P.Edge;
		LastReset = Bike.GetResetCount();
		LastMotionEpoch = Ride.MotionEpoch;
		EntryD = P.D;
	}
	LastD = P.D;
	if (FMath::Abs(P.D-EntryD) < 25.) return;
	Roads[P.Edge].bVisited = true;
	++Discovered;
	if (DiscoveryRetryAt==0.) SaveDiscovery();
}

void FCountyMap::SaveDiscovery()
{
	if (WriteDiscovery())
	{
		if (DiscoveryRetryAt>0.) UE_LOG(LogTemp,Display,TEXT("County map saved pending road discovery"));
		DiscoveryRetryAt=0.;
		return;
	}
	if (DiscoveryRetryAt==0.) UE_LOG(LogTemp,Warning,TEXT("County map could not save visited roads, retrying"));
	DiscoveryRetryAt=FPlatformTime::Seconds()+1.;
}

bool FCountyMap::WriteDiscovery() const
{
	// Preserve earlier credits even if their file was unreadable on startup.
	IFileManager& Files=IFileManager::Get();
	const bool bReplace=Files.FileExists(*File);
	TArray<FString> Visited;
	if (bReplace && !FFileHelper::LoadFileToStringArray(Visited,*File)) return false;
	const auto& Map = FCounty::Get();
	for (int32 I=0; I<Roads.Num(); ++I)
		if (Roads[I].bVisited) Visited.AddUnique(Map.Edges[I].Id);

	// Publish the complete snapshot in one same-directory replacement. A
	// failed write or sharing violation must leave the last good save intact.
	const FString Folder=FPaths::GetPath(File);
	if (!Files.MakeDirectory(*Folder,true)) return false;
	const FString Temp=FPaths::CreateTempFilename(*Folder,TEXT("Visited-"));
	ON_SCOPE_EXIT { if (Files.FileExists(*Temp)) Files.Delete(*Temp); };
	if (!FFileHelper::SaveStringArrayToFile(Visited,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
		&Files,FILEWRITE_NoReplaceExisting)) return false;
#if PLATFORM_WINDOWS
	const FString From=Files.ConvertToAbsolutePathForExternalAppForWrite(*Temp);
	const FString To=Files.ConvertToAbsolutePathForExternalAppForWrite(*File);
	return ::MoveFileExW(*From,*To,bReplace ? MOVEFILE_REPLACE_EXISTING : 0)!=0;
#else
	return Files.Move(*File,*Temp,bReplace,false,false,true);
#endif
}

FString FCountyMap::Location(const FCountyPosition& P) const
{
	if (!P.bValid) return TEXT("Off pavement");
	const auto& Map = FCounty::Get();
	if (Map.Nodes.IsValidIndex(P.Node)) return Map.Nodes[P.Node].Name;
	if (!Map.Edges.IsValidIndex(P.Edge)) return TEXT("Flint County");
	const auto& E = Map.Edges[P.Edge];
	return P.bLot ? Map.Nodes[E.A].Name + TEXT("  /  Parking") : E.Name;
}


namespace CountyCartography
{
	// Triangle batches let the ink, circular pin edges, soft gradients and
	// rounded photograph use the same physical pixel coordinates as the atlas.
	struct FArt
	{
		UCanvas& Canvas;
		const double S;
		FCanvasTriangleItem Mesh{V::ZeroVector,V::ZeroVector,V::ZeroVector,GWhiteTexture};

		FArt(UCanvas& InCanvas,double Scale):Canvas(InCanvas),S(Scale)
		{
			Mesh.BlendMode=SE_BLEND_Translucent;
			Mesh.TriangleList.Reset();
		}
		~FArt(){ Flush(); }

		void Flush(const FTexture* Surface=GWhiteTexture)
		{
			if (!Mesh.TriangleList.Num()) return;
			Mesh.Texture=Surface;
			Canvas.DrawItem(Mesh);
			Mesh.TriangleList.Reset();
		}
		FCanvasUVTri& Tri(V A,V B,V D,C Ca,C Cb,C Cd)
		{
			auto& T=Mesh.TriangleList.AddDefaulted_GetRef();
			T.V0_Pos=A; T.V1_Pos=B; T.V2_Pos=D;
			T.V0_Color=Ca; T.V1_Color=Cb; T.V2_Color=Cd;
			T.V0_UV=T.V1_UV=T.V2_UV=V::ZeroVector;
			return T;
		}
		void Quad(V A,V B,V D,V E,C Top,C Bottom)
		{
			Tri(A,B,D,Top,Top,Bottom);
			Tri(D,E,A,Bottom,Bottom,Top);
		}
		void Gradient(V P,V Size,C Top,C Bottom)
		{
			Quad(P,P+V(Size.X,0),P+Size,P+V(0,Size.Y),Top,Bottom);
		}
		void Box(V P,V Size,C Color) { Gradient(P,Size,Color,Color); }

		// One pixel feather works at any viewport density.
		void Line(V A,V B,double Width,C Color)
		{
			const V D=(B-A).GetSafeNormal();
			const V N(-D.Y,D.X),I=N*FMath::Max(.08,(Width-1.)*.5),O=I+N;
			A-=D*.37; B+=D*.37;
			Quad(A-I,B-I,B+I,A+I,Color,Color);
			const C Fade=Alpha(Color,0.);
			Quad(A-O,B-O,B-I,A-I,Fade,Color);
			Quad(A+I,B+I,B+O,A+O,Color,Fade);
		}
		static V Polar(double Turns)
		{
			double Sin,Cos;
			FMath::SinCos(&Sin,&Cos,Turns*UE_DOUBLE_TWO_PI);
			return {Cos,Sin};
		}
		void Disc(V P,double Radius,C Color,double Hole=0.,int32 Steps=36)
		{
			const C Clear=Alpha(Color,0.);
			V A(1.,0.);
			const double Outer=FMath::Max(.1,Radius-.5);
			const double Inner=FMath::Min(Hole+.5,Outer);
			for (int32 I=1;I<=Steps;++I)
			{
				const V B=Polar(double(I)/Steps);
				if (Hole<=0.) Tri(P,P+A*Outer,P+B*Outer,Color,Color,Color);
				else
				{
					Quad(P+A*(Inner-1.),P+B*(Inner-1.),P+B*Inner,P+A*Inner,Clear,Color);
					Quad(P+A*Inner,P+B*Inner,P+B*Outer,P+A*Outer,Color,Color);
				}
				Quad(P+A*Outer,P+B*Outer,P+B*(Outer+1.),P+A*(Outer+1.),Color,Clear);
				A=B;
			}
		}
		void Panel(V P,V Size,double Radius,C Color,UTexture2D* Photo=nullptr)
		{
			if (Photo && !Photo->GetResource()) return;
			if (Photo) Flush();
			const V Mid=P+Size*.5;
			const V Corners[]={ P+Size-V(Radius,Radius),P+V(Radius,Size.Y-Radius),
				P+V(Radius,Radius),P+V(Size.X-Radius,Radius) };
			V A=P+V(Size.X,Radius);
			for (int32 I=0;I<4;++I)
				for (int32 J=0;J<=8;++J)
				{
					const V B=Corners[I]+Polar((I+J*.125)*.25)*Radius;
					auto& T=Tri(Mid,A,B,Color,Color,Color);
					if (Photo)
					{
						T.V0_UV={.5,.5}; T.V1_UV=(A-P)/Size; T.V2_UV=(B-P)/Size;
					}
					A=B;
				}
			if (Photo) Flush(Photo->GetResource());
		}
		FSlateFontInfo Font(double Pt,const TCHAR* Style) const
		{
			return FCoreStyle::GetDefaultFontStyle(Style,FMath::Max(6,FMath::RoundToInt(Pt*S)));
		}
		V Measure(const FString& Text,double Pt,const TCHAR* Style=TEXT("Bold")) const
		{
			return V(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text,Font(Pt,Style)));
		}
		// Y always denotes the optical center. Anchor 0 = left, .5 = middle, 1 = right.
		void Label(const FString& Text,V P,double Pt,C Color,double Anchor=0.,
			const TCHAR* Style=TEXT("Bold"),bool bHalo=false)
		{
			Flush();
			const V Size=Measure(Text,Pt,Style);
			P-=V(Size.X*Anchor,Size.Y*.5);
			FCanvasTextItem Item(V(FMath::RoundToDouble(P.X),FMath::RoundToDouble(P.Y)),FText::FromString(Text),Font(Pt,Style),Color);
			Item.Font=GEngine->GetMediumFont();
			if (bHalo)
			{
				Item.bOutlined=true;
				Item.OutlineColor=Ink;
				Item.EnableShadow(Ink,{0.,2.});
			}
			Canvas.DrawItem(Item);
		}
	};


	// Draw in 32-unit glyph space. The same paths are used for pin hover,
	// focused, unselected and simplified mini-map pin states.
	void Pictogram(FArt& Art,const FString& Id,V P,double S,C Color)
	{
		const auto L=[&](V A,V B,double Width=2.2){ Art.Line(P+A*S,P+B*S,FMath::Max(1.,Width*S),Color); };
		const auto Waves=[&](double Y)
		{
			for (int32 I=-3;I<3;++I)
				L({I*4.,Y+(I%2 ? 1. : -1.)},{(I+1)*4.,Y+(I%2 ? -1. : 1.)});
		};
		if (Id==TEXT("valley-store"))
		{
			L({-13,-2},{-9,-10}); L({-9,-10},{9,-10}); L({9,-10},{13,-2});
			for (int32 I=-2;I<2;++I)
			{
				const V Base(I*6.,-2);
				L(Base,Base+V(3,2)); L(Base+V(3,2),Base+V(6,0));
			}
			L({-10,0},{-10,10}); L({10,0},{10,10}); L({-11,10},{11,10});
			L({-3,10},{-3,4}); L({-3,4},{3,4}); L({3,4},{3,10});
		}
		else if (Id==TEXT("fire-tower"))
		{
			L({-11,-8},{0,-13},2.8); L({0,-13},{11,-8},2.8);
			L({-8,-8},{8,-8});
			for (double X:{-7.,0.,7.}) L({X,-8},{X,-2});
			L({-10,-2},{10,-2},2.8);
			for (double Sign:{-1.,1.})
			{
				L({Sign*5,-2},{Sign*9,13});
				L({Sign*6,0},{-Sign*8,11},1.8);
			}
		}
		else if (Id==TEXT("canoe-landing"))
		{
			L({-13,-3},{-7,3}); L({-7,3},{7,3}); L({7,3},{13,-3});
			L({-13,-3},{13,-3});
			L({-4,-11},{5,2});
			Art.Disc(P+V(-5,-11)*S,2.4*S,Color,0.,12);
			Waves(8);
		}
		else if (Id==TEXT("old-mill"))
		{
			Art.Disc(P+V(0,-2)*S,10*S,Color,8*S,28);
			for (int32 I=0;I<8;++I) L({0,-2},V(0,-2)+FArt::Polar(I*.125)*12,1.85);
			Waves(11);
		}
		else if (Id==TEXT("milltown"))
		{
			L({-13,10},{13,10});
			for (int32 I=-1;I<=1;++I)
			{
				const double X=I*7.,Y=I==0 ? -12 : I<0 ? -5 : -2;
				L({X-3.5,10},{X-3.5,Y}); L({X-3.5,Y},{X+3.5,Y}); L({X+3.5,Y},{X+3.5,10});
				for (double H=Y+4;H<9;H+=5) L({X-.65,H},{X+.65,H},1.9);
			}
		}
		else
		{
			L({-13,-8},{13,-8},2.8);
			for (double X:{-10.,-4.,4.,10.}) L({X,-11},{X,2});
			Waves(5); Waves(11);
		}
	}

	void Pin(FArt& Art,const FString& Id,V P,double R,bool bFocus,bool bHot,double Phase)
	{
		const C Fill=bFocus ? Mint : C(.012f,.02f,.022f,.96f);
		if (bFocus)
		{
			const double Wave=.5+.5*FMath::Sin(Phase*3.8);
			Art.Disc(P,R*1.42,Alpha(Mint,.12));
			Art.Disc(P,R*1.28,Mint,R*1.28-1.65);
			const double Ring=R*(1.37+Wave*.17);
			Art.Disc(P,Ring,Alpha(Mint,.7-.4*Wave),Ring-1.4);
		}
		Art.Disc(P+V(0,1.5),R+2.,Alpha(Ink,.76));
		Art.Disc(P,R,bFocus ? Ink : bHot ? Mint : White);
		Art.Disc(P,R-FMath::Max(1.6,R*.084),Fill);
		Pictogram(Art,Id,P,R/23.,bFocus ? Ink : bHot ? Mint : White);
	}

	void Rider(FArt& Art,V Pos,V Dir,double Length,bool bNorth=false)
	{
		const V Side(-Dir.Y,Dir.X);
		const auto Arrow=[&](V At,double R,C Color)
		{
			const V Tip=At+Dir*R, Notch=At-Dir*R*.39;
			for (double Sign:{-1.,1.})
			{
				const V Wing=At-Dir*R*.75+Side*Sign*R*.68;
				Art.Tri(Tip,Wing,Notch,Color,Color,Color);
				Art.Line(Tip,Wing,1.2,Color);
				Art.Line(Notch,Wing,1.2,Color);
			}
		};
		Arrow(Pos,Length+2.4,Ink);
		Arrow(Pos,Length,bNorth ? White : Mint);
		if (!bNorth) Arrow(Pos,Length*.68,White);
	}

	void ScaleBar(FArt& Art,double Height,double Ppm)
	{
		const double S=Art.S,MaxMetres=174.*S/Ppm;
		const bool Miles=MaxMetres>=402.336;
		double Units=1.;
		if (Miles)
		{
			for (double M:{.25,.5,1.,2.,5.,10.}) if (M*1609.344<=MaxMetres) Units=M;
		}
		else for (double Ft:{25.,50.,100.,200.,300.,500.,1000.}) if (Ft*.3048<=MaxMetres) Units=Ft;
		const double Length=Ppm*Units*(Miles ? 1609.344 : .3048);
		const V A(42*S,Height-42*S), B=A+V(Length,0.);
		Art.Line(A,B,2.5*S,White);
		for (V End:{A,B}) Art.Line(End-V(0,7)*S,End+V(0,7)*S,2.5*S,White);
		const FString Unit=Miles ? Units==.25 ? TEXT("¼ mi") : Units==.5 ? TEXT("½ mi") :
			FString::Printf(TEXT("%.0f mi"),Units) : FString::Printf(TEXT("%.0f ft"),Units);
		Art.Label(Unit,B+V(14,0)*S,14,White);
	}

	void Chrome(FArt& Art,const FCountyMap& Atlas)
	{
		const double S=Art.S,W=Atlas.View.Size.X,H=Atlas.View.Size.Y;
		const C Clear=Alpha(Ink,0.);
		Art.Gradient({0,0},{W,125*S},Alpha(Ink,.80),Clear);
		// A local scrim keeps the mint subtitle legible over sunlit fields
		// without dulling the northern skyline across the entire map.
		Art.Gradient({0,0},{475*S,87*S},Alpha(Ink,.5),Alpha(Ink,.48));
		Art.Gradient({0,87*S},{475*S,87*S},Alpha(Ink,.48),Clear);
		Art.Quad({475*S,0},{475*S,87*S},{625*S,87*S},{625*S,0},Alpha(Ink,.49),Clear);
		Art.Tri(V(475,87)*S,V(625,87)*S,V(475,174)*S,Alpha(Ink,.48),Clear,Clear);
		Art.Gradient({0,H-135*S},{W,85*S},Clear,Alpha(Ink,.79));
		Art.Gradient({0,H-50*S},{W,50*S},Alpha(Ink,.79),Alpha(Ink,.97));
		Art.Label(TEXT("FLINT COUNTY"),V(44,43)*S,40,White,0.,TEXT("BlackItalic"));
		Art.Label(FString::Printf(TEXT("F R E E   R I D E      /      %02d  OF  %d  ROADS DISCOVERED"),Atlas.Count(),FCounty::Get().Edges.Num()),
			V(48,86)*S,11.5,Mint,0.,TEXT("Black"));
		Art.Label(TEXT("N"),V(W-48*S,28*S),16,White,.5,TEXT("BlackItalic"));
		Rider(Art,{W-48*S,60*S},{0,-1},15*S,true);
		ScaleBar(Art,H,Atlas.View.Scale);

		// Work inward from the right. Collapse secondary hints for narrow screens.
		double X=W-42*S;
		const double Y=H-42*S;
		const auto Hint=[&](const TCHAR* Key,const TCHAR* Name,bool bRound=false)
		{
			const double KeyW=bRound ? 31*S : FMath::Max(32*S,Art.Measure(Key,11).X+16*S);
			const double Word=Art.Measure(Name,14).X;
			if (X-Word-KeyW<310*S) return;
			Art.Label(Name,{X,Y},14,White,1.);
			X-=Word+11*S+KeyW;
			const double Radius=bRound ? KeyW*.5 : 6*S;
			Art.Panel({X,Y-15.5*S},{KeyW,31*S},Radius,White);
			Art.Panel({X+2*S,Y-13.5*S},{KeyW-4*S,27*S},Radius-2*S,Ink);
			Art.Label(Key,{X+KeyW*.5,Y},11,White,.5,TEXT("Black"));
			X-=33*S;
		};
		const bool Pad=Atlas.bPad;
		Hint(Pad ? TEXT("B") : TEXT("Esc"),TEXT("Back"),Pad);
		if (Atlas.bConfirm)
		{
			Hint(Pad ? TEXT("A") : TEXT("Enter"),TEXT("Choose"),Pad);
			Hint(Pad ? TEXT("D-pad") : TEXT("Arrows"),TEXT("Change"));
			return;
		}
		if (Atlas.Selected==INDEX_NONE) Hint(Pad ? TEXT("A") : TEXT("Enter"),TEXT("Nearest"),Pad);
		Hint(TEXT("Y"),TEXT("Recenter"),Pad);
		Hint(TEXT("X"),TEXT("Fit"),Pad);
		Hint(Pad ? TEXT("LB / RB") : TEXT("PgUp / PgDn"),TEXT("Places"));
		Hint(Pad ? TEXT("LT / RT") : TEXT("+ / -"),TEXT("Zoom"));
		Hint(Pad ? TEXT("LS") : TEXT("Arrows"),TEXT("Pan"),Pad);
	}


	FBox2D Footprint(V P,double Radius)
	{
		return FBox2D(P-V(Radius,Radius),P+V(Radius,Radius));
	}

	FBox2D CardLayout(const FCountyMap& Atlas,V RiderPos,double S)
	{
		// Leave both the actual point and the offset icon with breathing room.
		// Try a side change first and shrink only when neither side is clear.
		const V Frame=Atlas.View.Size;
		const V Selected=Atlas.Pins[Atlas.Selected];
		const V Anchor=Atlas.View.Project(V(CountyDestinations()[Atlas.Selected].Point));
		FBox2D Best(ForceInit);
		double BestCost=1.e9;
		for (double Ratio:{1.,.88,.76,.62})
			for (double Vertical:{.5,0.,1.})
				for (bool Left:{false,true})
				{
					const V Size=V(420,485)*(S*Ratio);
					const V P(Left ? 32*S : Frame.X-Size.X-32*S,120*S+(Frame.Y-Size.Y-228*S)*Vertical);
					const FBox2D Rect(P,P+Size);
					double Cost=(1.-Ratio)*1000.+FMath::Abs(Vertical-.5)*40.+(Left ? 1. : 0.);
					if (Rect.Intersect(Footprint(Selected,54*S)) || Rect.Intersect(Footprint(Anchor,16*S))) Cost+=100000.;
					if (Rect.Intersect(Footprint(RiderPos,25*S))) Cost+=10000.;
					for (V PinPos:Atlas.Pins) if (Rect.Intersect(Footprint(PinPos,26*S))) Cost+=4.;
					if (Cost<BestCost) { BestCost=Cost; Best=Rect; }
				}
		return Best;
	}

	void Postcard(FArt& Art,const FCountyMap& Atlas,UTexture2D* Photo)
	{
		const auto& Place=CountyDestinations()[Atlas.Selected];
		const V P=Atlas.Card.Min,Size=Atlas.Card.GetSize();
		const double S=Size.X/420.;
		FArt CardArt(Art.Canvas,S);
		Art.Flush();
		for (int32 I=8;I>=1;--I)
		{
			const V Edge=V(2,2)*(S*I);
			CardArt.Panel(P-Edge+V(0,4)*S,Size+Edge*2.,Edge.X+16*S,Alpha(Ink,.057));
		}
		CardArt.Panel(P,Size,16*S,Alpha(Pale,.45));
		CardArt.Panel(P+V(1,1),Size-V(2,2),16*S,Alpha(Ink,.98));
		if (Photo) CardArt.Panel(P+V(7,7)*S,V(406,228.375)*S,10*S,C::White,Photo);

		const auto Text=[&](const FString& Value,double Y,double Pt,C Color,const TCHAR* Style)
		{
			CardArt.Label(Value,P+V(22,Y)*S,Pt,Color,0.,Style);
		};
		if (Atlas.bConfirm)
		{
			Text(TEXT("FAST TRAVEL"),264,12,Mint,TEXT("Black"));
			const FString Question=TEXT("Ride from ")+Place.Name+TEXT("?");
			double Pt=20.;
			while (Pt>13. && CardArt.Measure(Question,Pt,TEXT("Black")).X>377*S) Pt-=.5;
			Text(Question,307,Pt,White,TEXT("Black"));
			Text(TEXT("Your bike will be parked in neutral."),354,13.,Pale,TEXT("Regular"));
			const V Button(182*S,56*S);
			for (bool Travel:{false,true})
			{
				const V At=P+V(Travel ? 216 : 22,408)*S;
				auto& Hit=Travel ? Atlas.Accept : Atlas.Cancel;
				Hit=FBox2D(At,At+Button);
				const bool Active=Travel==Atlas.bAccept;
				const bool Hot=!Atlas.bPad && Hit.IsInside(Atlas.Cursor);
				CardArt.Panel(At,Button,9*S,Active ? Mint : Hot ? C(.12f,.23f,.23f) : C(.04f,.09f,.09f));
				CardArt.Label(Travel ? TEXT("Ride") : TEXT("Cancel"),At+Button*.5,17,Active ? Ink : White,.5,TEXT("Black"));
			}
			return;
		}
		FString Spaced;
		for (TCHAR Letter:Place.Kind.ToUpper())
		{
			if (!Spaced.IsEmpty()) Spaced.AppendChar(' ');
			Spaced.AppendChar(Letter);
		}
		Text(Spaced,261,11,Mint,TEXT("Black"));
		Text(Place.Name,301,30,White,TEXT("Black"));
		Text(Place.Road,342,16,Pale,TEXT("Medium"));
		double FontSize=12.5;
		while (FontSize>9. && CardArt.Measure(Place.Caption,FontSize,TEXT("Regular")).X>377*S) FontSize-=.5;
		Text(Place.Caption,378,FontSize,White,TEXT("Regular"));

		const V At=P+V(20,407)*S,Button=V(380,58)*S;
		Atlas.Action=FBox2D(At,At+Button);
		const bool Hot=!Atlas.bPad && Atlas.Action.IsInside(Atlas.Cursor);
		CardArt.Panel(At,Button,10*S,Hot ? C(.26f,1.f,.77f) : Mint);
		const double Key=Atlas.bPad ? 31 : 66;
		CardArt.Panel(At+V(17,13.5)*S,V(Key,31)*S,(Atlas.bPad ? 15.5 : 6.)*S,Ink);
		CardArt.Label(Atlas.bPad ? TEXT("A") : TEXT("Enter"),At+V(17+Key*.5,29)*S,Atlas.bPad ? 15 : 12,Mint,.5,TEXT("Black"));
		CardArt.Label(TEXT("Ride from here"),At+V(Key+33,29)*S,18,Ink,0.,TEXT("Black"));
	}

	void Landmarks(FArt& Art,const FCountyMap& Atlas,V RiderPos,FCountyImagery& Images)
	{
		const auto& Places=CountyDestinations();
		const V Frame=Atlas.View.Size;
		const double S=Art.S;
		const bool Focus=Places.IsValidIndex(Atlas.Selected);
		const bool Wide=Atlas.View.Scale<Atlas.FitScale()*1.48;
		auto& Pins=Atlas.Pins;
		TArray<FBox2D,TInlineAllocator<32>> Taken;
		Taken.Add(Footprint(RiderPos,24*S));
		Taken.Emplace(V::ZeroVector,V(475,110)*S);
		Taken.Emplace(V(Frame.X-88*S,0.),V(Frame.X,90*S));
		const auto Free=[&](const FBox2D& Rect)
		{
			return Rect.Min.X>=8*S && Rect.Min.Y>=8*S && Rect.Max.X<Frame.X-8*S && Rect.Max.Y<Frame.Y-80*S &&
				!Taken.ContainsByPredicate([&](const FBox2D& Existing){return Rect.Intersect(Existing);});
		};
		// Focus first, then stable registry order. A short leader connects any
		// pin displaced by the rider, another pin, or the edge of the viewport.
		Pins.Init(V(-10000,-10000),Places.Num());
		const int32 Base=Focus ? Atlas.Selected : 0;
		const auto Radius=[&](int32 I) {return (I==Atlas.Selected ? 31. : Wide ? 20. : 24.)*S;};
		for (int32 J=0;J<Places.Num();++J)
		{
			const int32 I=(Base+J)%Places.Num();
			const V Point=Atlas.View.Project(V(Places[I].Point));
			if (Point.X<0. || Point.Y<0. || Point.X>Frame.X || Point.Y>Frame.Y) continue;
			const double R=Radius(I),Margin=R+(I==Atlas.Selected ? 10. : 3.)*S;
			V At=Point;
			// At building scale let the parking bay and its markings show.
			// Lead toward the driveway, on the road side of the bay.
			const double Lift=FMath::SmoothStep(1.3,3.5,Atlas.View.Scale/S);
			if (Lift>0.)
			{
				const auto& Frontage=FCounty::Get().Edges[Places[I].Edge];
				At-=V(Frontage.At(FCountyDestination::StationM).R)*Lift*65.*S;
			}
			for (int32 K=0;K<64 && !Free(Footprint(At,Margin));++K)
				At=Point+FArt::Polar(.5+K/12.)*(R+S*(29+20*(K/12)));
			if (!Free(Footprint(At,Margin))) continue;
			Pins[I]=At;
			Taken.Add(Footprint(At,Margin));
			if (!At.Equals(Point))
			{
				V Start=Point;
				if ((Point-RiderPos).Size()<20*S) Start=RiderPos+(At-RiderPos).GetSafeNormal()*17.*S;
				Art.Line(Start,At,3*S,Ink);
				Art.Line(Start,At,1.5*S,White);
				if (Lift>.75 && (Point-RiderPos).Size()>24*S)
				{
					Taken.Add(Footprint(Point,10*S));
					Art.Disc(Point,5*S,Ink);
					Art.Disc(Point,3*S,I==Atlas.Selected ? Mint : White);
				}
			}
		}
		if (Focus && Pins[Base].X>0.)
		{
			Atlas.Card=CardLayout(Atlas,RiderPos,S);
			Taken.Add(Atlas.Card);
		}
		const int32 Hover=Atlas.bPad ? INDEX_NONE : Atlas.Pick(Atlas.Cursor);
		for (int32 I=0;I<Pins.Num();++I)
		{
			if (Pins[I].X<0.) continue;
			const bool Active=I==Atlas.Selected;
			Pin(Art,Places[I].Id,Pins[I],Radius(I),Active,I==Hover,Atlas.bReduced ? 0. : Atlas.Clock);
		}
		const auto Name=[&](const FString& Value,V At,double R,bool Active,bool Secondary)
		{
			const double Pt=Secondary ? 13. : Active ? 17. : Wide ? 13. : 15.;
			const auto Style=Active ? TEXT("Black") : TEXT("Bold");
			const V Extent=Art.Measure(Value,Pt,Style)*.5+(Active ? V(10,4) : V(4,3))*S;
			const double Offset=R+(Active ? 18 : 6)*S;
			const V Right(Offset+Extent.X,0.),Down(0.,Offset+Extent.Y);
			for (V Delta:{Active ? Down : Right,Active ? Right : Down,-Right,-Down})
			{
				const V Center=At+Delta;
				const FBox2D Bounds(Center-Extent,Center+Extent);
				if (!Free(Bounds)) continue;
				Taken.Add(Bounds);
				if (Active) Art.Panel(Bounds.Min,Extent*2.,7*S,Alpha(Ink,.88));
				Art.Label(Value,Center,Pt,White,.5,Style,!Active);
				return;
			}
		};
		for (int32 J=0;J<Places.Num();++J)
		{
			const int32 I=(Base+J)%Places.Num();
			if (Pins[I].X<0.) continue;
			Name(Places[I].Name,Pins[I],Radius(I),Atlas.Selected==I,false);
		}
		if (Atlas.bOverlay && !Wide)
		{
			for (const auto& Node:FCounty::Get().Nodes)
			{
				if (Node.Id!=TEXT("D") && Node.Id!=TEXT("N")) continue;
				const V At=Atlas.View.Project(V(Node.P));
				const auto Zone=Footprint(At,11*S);
				if (!Free(Zone)) continue;
				Taken.Add(Zone);
				Art.Disc(At,7*S,Ink);
				Art.Disc(At,4*S,White);
				Name(Node.Name,At,8*S,false,true);
			}
		}
		if (Atlas.Card.bIsValid) Postcard(Art,Atlas,Images.Photo(Places[Base].Id));
	}
}


void FCountyMap::Draw(AHUD& HUD,UCanvas& Canvas,const AMotorcyclePawn& Bike,bool bExpanded) const
{
	using namespace CountyCartography;
	if (Canvas.SizeX<1 || Canvas.SizeY<1 || !FSlateApplication::IsInitialized()) return;
	const V Frame(Canvas.SizeX,Canvas.SizeY);
	const double S=FMath::Min(Frame.X/1600.,Frame.Y/900.);
	const V RiderMetres=View.ToMetres(Bike.GetActorLocation());
	const V Heading=V(Bike.GetActorForwardVector()).GetSafeNormal();
	const auto& Position=Bike.CountyPosition();
	FCountyProjection Lens=View;
	V Origin=V::ZeroVector;
	FArt Art(Canvas,S);

	if (!Imagery) Imagery=MakeShared<FCountyImagery>();
	if (bExpanded)
	{
		Card=Action=Accept=Cancel=FBox2D(ForceInit);
		Imagery->Draw(Canvas,Lens.Unproject(V::ZeroVector),Lens.Scale);
		if (!bOverlay)
		{
			// Registration view is the unmarked photograph at exactly the
			// same transform. No invisible pins or buttons remain clickable.
			Pins.Reset();
			return;
		}
	}
	else
	{
		Lens.Center=RiderMetres;
		Lens.Size=V(280,155)*S;
		Lens.Scale=Lens.Size.X/770.;
		Origin=V(Frame.X-304*S,24*S);
		Art.Panel(Origin-V(2,2)*S,V(284,224)*S,9*S,Alpha(Ink,.94));
		Art.Flush();
		Imagery->DrawMini(Canvas,Lens.Unproject(V::ZeroVector),Lens.Scale,Origin,Lens.Size);
		Art.Box(Origin,Lens.Size,Alpha(Ink,.40));
	}

	// Casing dissolves before it can obscure real paint or the bridge trusses.
	// On the riding inset, always draw road curves above the muted overview.
	const double FadeRoads=bExpanded ? 1.-FMath::SmoothStep(.24,.91,Lens.Scale/S) : 1.;
	if (FadeRoads>0.)
	{
		const FBox2D Visible(Lens.Unproject(V::ZeroVector),Lens.Unproject(Lens.Size));
		int32 Level=0;
		while (Level<UE_ARRAY_COUNT(Tolerance) && Tolerance[Level]*Lens.Scale>.43*S) ++Level;
		for (bool Casing:{true,false})
			for (int32 I=0;I<Roads.Num();++I)
			{
				const auto& Road=Roads[I];
				if (!Road.Range.Intersect(Visible)) continue;
				const auto& Path=Level<UE_ARRAY_COUNT(Tolerance) ? Road.Lods[Level] : Road.Points;
				const bool Current=Position.bValid && I==Position.Edge && !bExpanded;
				const double Width=S*(bExpanded ? 2.45 : Current ? 4.25 : 3.2);
				const C Paint=Current ? Mint : Road.bVisited ? C(.53f,.97f,.82f) : C(.97f,.91f,.76f);
				const C Color=Casing ? Alpha(Ink,FadeRoads*.68) : Alpha(Paint,FadeRoads*(bExpanded ? .88 : 1.));
				for (int32 K=1;K<Path.Num();++K)
				{
					V A=Lens.Project(Path[K-1]),B=Lens.Project(Path[K]);
					if (Lens.Clip(A,B)) Art.Line(Origin+A,Origin+B,Width+(Casing ? 2.*S : 0.),Color);
				}
			}
	}

	const V Arrow=Lens.Project(RiderMetres)+Origin;
	if (bExpanded)
	{
		Chrome(Art,*this);
		Landmarks(Art,*this,Arrow,*Imagery);
		Rider(Art,Arrow,Heading,19*S);
		if (!Error.IsEmpty())
		{
			const V P(Frame.X*.5,Frame.Y-120*S);
			const V Half=Art.Measure(Error,14)*.5+V(20,12)*S;
			Art.Panel(P-Half,Half*2.,7*S,Ink);
			Art.Label(Error,P,14,C(1.f,.69f,.23f),.5);
		}
		return;
	}

	const auto& Network=FCounty::Get();
	const auto* Controller=Cast<ARiderController>(Bike.GetController());
	const bool Pad=Controller && Controller->Experience && Controller->Experience->IsPad();
	const V Extent=Lens.Size;
	const V Bottom=Origin+V(0,Extent.Y);
	for (const auto& Place:CountyDestinations())
	{
		const V P=Lens.Project(V(Place.Point));
		if (P.X<18*S || P.X>Extent.X-18*S || P.Y<44*S || P.Y>Extent.Y-18*S) continue;
		const V Delta=P-Extent*.5;
		V Spot=P;
		if (Delta.Size()<36*S)
		{
			V Out=Delta.Size()<3*S ? V(1,0) : Delta.GetSafeNormal();
			Out.Y=FMath::Max(-.82,Out.Y);
			Spot=Extent*.5+Out*39.*S;
			Art.Line(Arrow,Origin+Spot,1.5*S,White);
		}
		Pin(Art,Place.Id,Origin+Spot,14*S,false,false,0.);
	}
	Rider(Art,Arrow,Heading,14*S);
	Art.Gradient(Origin,V(Extent.X,46*S),Alpha(Ink,.93),Alpha(Ink,0.));
	Art.Gradient(Bottom-V(0,20)*S,V(Extent.X,20*S),Alpha(Ink,0.),Alpha(Ink,.85));
	Art.Label(TEXT("FLINT COUNTY"),Origin+V(14,18)*S,12,White,0.,TEXT("BlackItalic"));
	Art.Label(FString::Printf(TEXT("%d / %d"),Discovered,Network.Edges.Num()),Origin+V(241,18)*S,11,Mint,1.);
	Art.Label(TEXT("N"),Origin+V(262,18)*S,10,White,.5,TEXT("BlackItalic"));
	if (Position.bValid && Network.Edges.IsValidIndex(Position.Edge))
	{
		const auto& Edge=Network.Edges[Position.Edge];
		const bool Junction=Network.Nodes.IsValidIndex(Position.Node);
		const int32 TargetNode=Junction ? Position.Node : Position.Direction>0 ? Edge.B : Edge.A;
		const double Remaining=Position.Direction>0 ? Edge.Length-Position.D : Position.D;
		const FString Miles=FString::Printf(TEXT("%.2f mi"),Remaining/1609.344);
		Art.Label(Network.Nodes[TargetNode].Name,Bottom+V(13,17)*S,13,White);
		Art.Label(Junction ? FString(TEXT("Junction")) : Miles,Bottom+V(266,17)*S,12,Mint,1.);
	}
	else Art.Label(TEXT("Flint County"),Bottom+V(13,17)*S,13,White);
	Art.Label(Pad ? TEXT("BACK   Map      START   Pause") : TEXT("M   Map      N   Jump      Home   Start"),Bottom+V(13,44)*S,10,Pale);
}
