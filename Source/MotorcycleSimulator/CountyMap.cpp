#include "CountyMap.h"
#include "County.h"
#include "CountyClock.h"
#include "CountyDestinations.h"
#include "CountyImagery.h"
#include "CountyArt.h"
#include "Engine/Canvas.h"
#include "Framework/Application/SlateApplication.h"
#include "MotorcyclePawn.h"
#include "Saddle.h"

namespace CountyCartography
{
	// One grade for the whole photo, including any fallback tiles. Keep the
	// original day colors and combine the inset's existing scrim with the
	// shadow lift, so a dark road never gets two layers of attenuation.
	struct FPhotoGrade
	{
		FColor Tint=FColor::White;
		C Scrim=C::Transparent;
	};
	static FPhotoGrade PhotoGrade(const UWorld* World,bool Mini)
	{
		const float H=float(CountyClock::Hour(World));
		const float Dark=CountyClock::Darkness(World);
		const float Dawn=FMath::SmoothStep(4.6f,6.f,H)*(1.f-FMath::SmoothStep(6.f,9.f,H));
		const float Evening=FMath::SmoothStep(15.f,18.f,H)*(1.f-FMath::SmoothStep(18.f,20.7f,H));
		const float Night=Dark*(1.f-.78f*Dawn);
		C Tint=FMath::Lerp(C::White,C(.74f,.91f,1.f),Dawn);
		Tint=FMath::Lerp(Tint,C(1.f,.79f,.51f),Evening);
		Tint=FMath::Lerp(Tint,C(.20f,.27f,.72f),Night);
		C Scrim=Alpha(Ink,Mini ? .40 : 0.);
		Scrim=FMath::Lerp(Scrim,C(.16f,.30f,.42f,Mini ? .12f : .09f),Dawn);
		Scrim=FMath::Lerp(Scrim,C(.007f,.031f,.095f,Mini ? .22f : .17f),Night);
		return {Tint.ToFColorSRGB(),Scrim};
	}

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
	for (const auto& E : Map.Edges)
	{
		auto& Line = Roads.AddDefaulted_GetRef();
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


FString FCountyMap::Location(const FCountyPosition& P) const
{
	if (!P.bValid) return TEXT("Off pavement");
	if (P.bWorks) return TEXT("Flint River Motor Works");
	const auto& Map = FCounty::Get();
	if (Map.Nodes.IsValidIndex(P.Node)) return Map.Nodes[P.Node].Name;
	if (!Map.Edges.IsValidIndex(P.Edge)) return TEXT("Flint County");
	const auto& E = Map.Edges[P.Edge];
	return P.bLot ? Map.Nodes[E.A].Name + TEXT("  /  Parking") : E.Name;
}


namespace CountyCartography
{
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
		else if (Id==TEXT("flint-river-motor-works"))
		{
			// The gable and paired roll-up doors mirror the service building.
			L({-14,-5},{0,-13},2.7); L({0,-13},{14,-5},2.7);
			L({-11,-6},{-11,10}); L({11,-6},{11,10});
			L({-13,10},{13,10}); L({-11,-2},{11,-2});
			L({0,-2},{0,10}); L({-11,2},{11,2},1.7);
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

	void Chrome(FArt& Art,const FCountyMap& Atlas,V RiderPos)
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
		// Keep the rider visible as a destination pans beneath the title.
		const double Clearance=FMath::Max(FMath::Abs(RiderPos.Y/S-86.),FMath::Abs(RiderPos.X/S-103.)-55.);
		if (Clearance>30.)
			Art.Label(TEXT("F R E E   R I D E"),V(48,86)*S,11.5,Alpha(Mint,FMath::SmoothStep(30.,46.,Clearance)),0.,TEXT("Black"));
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
		double TitleSize=30.;
		while (TitleSize>16. && CardArt.Measure(Place.Name,TitleSize,TEXT("Black")).X>377*S) TitleSize-=.5;
		Text(Place.Name,301,TitleSize,White,TEXT("Black"));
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
		if (!Atlas.Error.IsEmpty())
		{
			const V P(Frame.X*.5,Frame.Y-120*S),Half=Art.Measure(Atlas.Error,14)*.5+V(26,18)*S;
			Taken.Emplace(P-Half,P+Half);
		}
		const auto Free=[&](const FBox2D& Rect)
		{
			return Rect.Min.X>=8*S && Rect.Min.Y>=8*S && Rect.Max.X<Frame.X-8*S && Rect.Max.Y<Frame.Y-80*S &&
				!Taken.ContainsByPredicate([&](const FBox2D& Existing){return Rect.Intersect(Existing);});
		};
		// The two KL buildings project only a few pixels apart at county fit.
		// Fan their pins to each side of the actual pair until the yard resolves.
		const auto* Shop=Places.FindByPredicate([](const auto& D){return D.bWorkshop;});
		const auto* Landing=Places.FindByPredicate([](const auto& D){return D.Id==TEXT("canoe-landing");});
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
			if (Shop && Landing && (&Places[I]==Shop || &Places[I]==Landing))
			{
				const V Gap=V(Landing->Point-Shop->Point)*Atlas.View.Scale;
				const double Space=FMath::Max(0.,72*S-Gap.X)*.5*(1.-FMath::SmoothStep(62*S,95*S,Gap.Y));
				At.X+=(&Places[I]==Shop ? -Space : Space);
			}
			// At building scale let the parking bay and its markings show.
			// Lead toward the driveway, on the road side of the bay.
			const double Lift=FMath::SmoothStep(1.3,3.5,Atlas.View.Scale/S);
			if (Lift>0.)
			{
				At+=V(Places[I].Forward)*Lift*65.*S;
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


#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
// F3 only. Map C has no legacy photography, destination list or discovery
// writes. The immutable trial graph is an addition to FCounty, not all of it.
void FCountyMap::DrawDistrict(UCanvas& Canvas,const AMotorcyclePawn& Bike)
{
	using namespace CountyCartography;
	if (!Saddle::Expansion02() || !FSlateApplication::IsInitialized()) return;
	struct FInsetLine
	{
		TArray<V> Path;
		FBox2D Area=FBox2D(ForceInit);
		bool OneWay=false;
	};
	static const TArray<FInsetLine> Lines=[]
	{
		TArray<FInsetLine> Result;
		const auto& Map=FCounty::Get();
		for (const auto& Piece:Saddle::Roads())
		{
			if (!Map.Edges.IsValidIndex(Piece.Edge)) continue;
			const auto& Samples=Map.Edges[Piece.Edge].Samples;
			if (Samples.Num()<2) continue;
			auto& Item=Result.AddDefaulted_GetRef();
			Item.OneWay=Piece.SegmentKey==TEXT("segment:FC-0171");
			TArray<V> Axis;
			for (const auto& K:Samples) { Axis.Add(V(K.P)); Item.Area+=Axis.Last(); }
			Item.Path.Add(Axis[0]);
			Reduce(Axis,Item.Path,0,Axis.Num()-1,1.);
		}
		UE_LOG(LogTemp,Display,TEXT("Expansion 02 F3 road inset axes=%d"),Result.Num());
		return Result;
	}();
	const double S=FMath::Min(Canvas.SizeX/1600.,Canvas.SizeY/900.);
	FCountyProjection Lens;
	Lens.Center=Lens.ToMetres(Bike.GetActorLocation());
	Lens.Size=V(280,155)*S;
	Lens.Scale=Lens.Size.X/770.;
	const V Origin(Canvas.SizeX-304*S,24*S);
	FArt Art(Canvas,S);
	Art.Box(Origin-V(2,2)*S,Lens.Size+V(4,4)*S,Alpha(Ink,.96));
	Art.Box(Origin,Lens.Size,C(.013f,.057f,.049f,.94f));
	const FBox2D Visible(Lens.Unproject(V::ZeroVector),Lens.Unproject(Lens.Size));
	for (const auto& Item:Lines)
	{
		if (!Item.Area.Intersect(Visible)) continue;
		const C Color=Item.OneWay ? C(1.f,.62f,.21f) : C(.96f,.9f,.76f);
		for (int32 I=1;I<Item.Path.Num();++I)
		{
			V A=Lens.Project(Item.Path[I-1]),B=Lens.Project(Item.Path[I]);
			if (!Lens.Clip(A,B)) continue;
			Art.Line(Origin+A,Origin+B,2.8*S,Color);
			if (Item.OneWay && (B-A).Size()>18.*S)
			{
				const V Mid=Origin+(A+B)*.5,F=(B-A).GetSafeNormal(),Side(-F.Y,F.X);
				for (double Sign:{-1.,1.}) Art.Line(Mid+F*(3.*S),Mid+(Side*Sign-F)*(4.*S),2.*S,Color);
			}
		}
	}
	Rider(Art,Origin+Lens.Size*.5,V(Bike.GetActorForwardVector()).GetSafeNormal(),13.*S);
	Art.Gradient(Origin,V(280,37)*S,Alpha(Ink,.93),Alpha(Ink,0.));
	Art.Label(TEXT("FLINT COUNTY"),Origin+V(14,17)*S,11,White,0.,TEXT("BlackItalic"));
	Art.Label(TEXT("N"),Origin+V(262,17)*S,10,White,.5,TEXT("BlackItalic"));
}
#endif

void FCountyMap::Draw(AHUD& HUD,UCanvas& Canvas,const AMotorcyclePawn& Bike,bool bExpanded) const
{
	using namespace CountyCartography;
	if (Canvas.SizeX<1 || Canvas.SizeY<1 || !FSlateApplication::IsInitialized()) return;
	const V Frame(Canvas.SizeX,Canvas.SizeY);
	const double S=FMath::Min(Frame.X/1600.,Frame.Y/900.);
	const V RiderMetres=View.ToMetres(Bike.GetActorLocation());
	const V Heading=V(Bike.GetActorForwardVector()).GetSafeNormal();
	const auto Grade=bExpanded && !bOverlay ? FPhotoGrade{} : PhotoGrade(Bike.GetWorld(),!bExpanded);
	FCountyProjection Lens=View;
	V Origin=V::ZeroVector;
	FArt Art(Canvas,S);

	if (!Imagery) Imagery=MakeShared<FCountyImagery>();
	if (bExpanded)
	{
		Card=Action=Accept=Cancel=FBox2D(ForceInit);
		// Hide the paused scene while imagery loads and beyond its extent on extra-wide displays.
		Art.Box(Origin,Frame,Ink);
		Art.Flush();
		Imagery->Draw(Canvas,Lens.Unproject(V::ZeroVector),Lens.Scale,Grade.Tint);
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
		Art.Box(Origin-V(2,2)*S,Lens.Size+V(4,4)*S,Alpha(Ink,.94));
		Art.Flush();
		Imagery->DrawMini(Canvas,Lens.Unproject(V::ZeroVector),Lens.Scale,Origin,Lens.Size,Grade.Tint);
	}
	if (Grade.Scrim.A>0.f) Art.Box(Origin,Lens.Size,Grade.Scrim);

	// Casing dissolves before it can obscure real paint or the bridge trusses.
	// On the riding inset, always draw road curves above the muted overview.
	const double FadeRoads=bExpanded ? 1.-FMath::SmoothStep(.24,.91,Lens.Scale/S) : 1.;
	if (FadeRoads>0.)
	{
		const FBox2D Visible(Lens.Unproject(V::ZeroVector),Lens.Unproject(Lens.Size));
		int32 Level=0;
		while (Level<UE_ARRAY_COUNT(Tolerance) && Tolerance[Level]*Lens.Scale>.43*S) ++Level;
		const double Width=S*(bExpanded ? 2.45 : 3.2);
		const C Paint(.97f,.91f,.76f);
		for (bool Casing:{true,false})
			for (const auto& Road:Roads)
			{
				if (!Road.Range.Intersect(Visible)) continue;
				const auto& Path=Level<UE_ARRAY_COUNT(Tolerance) ? Road.Lods[Level] : Road.Points;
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
		Chrome(Art,*this,Arrow);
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

	const V Extent=Lens.Size;
	TArray<V,TInlineAllocator<8>> Markers;
	for (const auto& Place:CountyDestinations())
	{
		const V P=Lens.Project(V(Place.Point));
		if (P.X<18*S || P.X>Extent.X-18*S || P.Y<44*S || P.Y>Extent.Y-18*S) continue;
		V Spot=P;
		auto Clear=[&](V At)
		{
			return At.X>=17*S && At.Y>=43*S && At.X<=Extent.X-17*S && At.Y<=Extent.Y-17*S &&
				(At-Extent*.5).Size()>=35*S && !Markers.ContainsByPredicate([&](V Other){return (Other-At).Size()<34*S;});
		};
		if (!Clear(P))
		{
			// At the two adjoining yards, displace the icon toward the nearest
			// free point without covering another pin, the pointer or the header.
			const double Side=Place.bWorkshop ? -1. : 1.;
			double Best=UE_DOUBLE_BIG_NUMBER;
			for (int32 Ring=1;Ring<=4;++Ring)
			{
				for (int32 I=0;I<16;++I)
				{
					const V Candidate=P+FArt::Polar(I/16.)*(10.*S*Side*Ring);
					if (!Clear(Candidate)) continue;
					const double Cost=FMath::Abs(Candidate.Y-P.Y)-Side*(Candidate.X-P.X)*.5;
					if (Cost<Best) {Best=Cost;Spot=Candidate;}
				}
				if (Best<UE_DOUBLE_BIG_NUMBER) break;
			}
			if (Best==UE_DOUBLE_BIG_NUMBER) continue;
			Art.Line(Origin+P,Origin+Spot,1.5*S,White);
		}
		Markers.Add(Spot);
		Pin(Art,Place.Id,Origin+Spot,14*S,false,false,0.);
	}
	Rider(Art,Arrow,Heading,14*S);
	Art.Gradient(Origin,V(Extent.X,46*S),Alpha(Ink,.93),Alpha(Ink,0.));
	Art.Label(TEXT("FLINT COUNTY"),Origin+V(14,18)*S,12,White,0.,TEXT("BlackItalic"));
	Art.Label(TEXT("N"),Origin+V(262,18)*S,10,White,.5,TEXT("BlackItalic"));
}
