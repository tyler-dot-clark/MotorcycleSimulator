// Included in MapCPlaces after the sign and light adapters. Metres from the
// ROOF anchor on the finished porch. X increases into the shop, Y to the west.
// Keep the seasonal set dressing independent of the building's impact cores.
struct FPaddlesStore
{
	const FSite& B;
	bool Closed;
	const FPaddlesFrame& Anchors;
	static constexpr ECountyLayer Wood=ECountyLayer::Wood;
	static constexpr ECountyLayer Tin=ECountyLayer::Metal;
	static constexpr ECountyLayer Plain=ECountyLayer::Base;
	static constexpr ECountyLayer Stone=ECountyLayer::Concrete;

	// Restrict pigments to a small palette. Every material/color pair is an
	// instance group. The county wood, concrete and iron scans use world UVs.
	const FLinearColor Board[4]={{.22f,.104f,.052f},{.291f,.148f,.078f},
		{.177f,.084f,.044f},{.244f,.127f,.073f}};
	const FLinearColor BeamWood{.142f,.076f,.041f}, GreyOak{.363f,.259f,.173f};
	const FLinearColor Green{.041f,.171f,.107f}, Red{.477f,.086f,.043f};
	const FLinearColor Black{.010f,.013f,.013f}, Yellow{.932f,.485f,.036f};
	const FLinearColor PoolBlue{.052f,.169f,.236f}, Brass{.550f,.316f,.083f};
	const FLinearColor Stucco{.436f,.386f,.312f}, Paper{.759f,.733f,.627f};

	FPaddlesStore(const FSite& Site,bool AfterHours,const FPaddlesFrame& Frame)
		:B(Site),Closed(AfterHours),Anchors(Frame) {}

	void Bar(FVector A,FVector End,double W,double H,FLinearColor Tint,ECountyLayer Layer=Wood) const
	{
		TGuardValue<ECountyLayer> Finish(B.S.Layer,Layer);
		B.S.Beam(B.At(A.X,A.Y,A.Z),B.At(End.X,End.Y,End.Z),W,H,Tint);
	}
	void Tube(FVector A,FVector End,double Radius,FLinearColor Tint,ECountyLayer Layer=Plain) const
	{
		TGuardValue<ECountyLayer> Finish(B.S.Layer,Layer);
		B.S.Rod(B.At(A.X,A.Y,A.Z),B.At(End.X,End.Y,End.Z),Radius,Tint);
	}
	void Drum(double X,double Y,double Z,double R,double Height,FLinearColor Tint,ECountyLayer Layer=Tin) const
	{
		TGuardValue<ECountyLayer> Finish(B.S.Layer,Layer);
		B.S.Cylinder(B.At(X,Y,Z),R,Height,Tint);
	}

	void Sign(int32 Id,double X,double Y,double Z,double W,double H) const
	{
		const bool Tag=Id==7;
		const double D=Tag ? .016 : W>3. ? .144 : .045;
		const double Edge=Tag ? .006 : W>3. ? .078 : .023;
		B.Box(X+.5*D,Y,Z,{D,W+Edge,H+Edge},BeamWood,Wood);
		PaddlesSign(B,Id,X-.005,Y,Z,W,H);
	}

	// Boards stop at jambs. The rear wall of the shallow display cavity is
	// well behind each opening so the merchandise shifts against the muntins.
	void Shell() const
	{
		B.Box(7.52,0.,-.235,{15.,25.,.47},Stucco,Stone);
		B.Box(-1.48,0.,-.193,{3.,24.6,.386},Stucco,Stone);
		for (double Y : {-9.,-5.,-1.,3.,7.,11.})
			B.Box(-1.48,Y,.001,{2.99,.013,.004},Slate);
		B.Box(8.17,0.,1.79,{13.54,24.83,3.6},Black);
		B.S.Obstacle(B.At(7.52,0.,1.72),{15.,25.,3.68},B.T.Rotation().Yaw,Wood);
		B.S.Obstacle(B.At(-1.48,0.,-.11),{3.,24.6,.22},B.T.Rotation().Yaw,Stone);

		// Project wall-mounted points onto the finished face. Their GIS Z is
		// the pad beneath the slab. Heights here are measured from the floor.
		struct FCut { double Y,Half,Sill,Head; };
		const FCut Bays[]={
			{-10.25,1.23,.85,2.55},{Anchors.Pin(TEXT("WINDOW")).Y,1.26,.85,2.55},
			{Anchors.Pin(TEXT("DOOR")).Y,.66,0.,2.38},{-.28,.95,1.02,2.55},
			{Anchors.Pin(TEXT("HATCH")).Y,1.47,1.02,2.38}
		};
		for (int32 I=0;I<21;++I)
		{
			const double Z=(I+.5)*.17;
			double Edge=-12.46;
			auto Lap=[&](double To,int32 K)
			{
				const double W=To-Edge;
				if (W>.01)
					B.Box(.058-.006*((I+K)%3),(To+Edge)*.5,Z,{.1,W,.173},Board[(I*I+K*3+I/3)%4],Wood);
			};
			int32 K=0;
			for (const FCut& Cut:Bays)
			{
				if (Z<Cut.Sill || Z>Cut.Head) continue;
				Lap(Cut.Y-Cut.Half,K++);
				Edge=Cut.Y+Cut.Half;
			}
			Lap(12.46,K);
			B.Box(14.974,0.,Z,{.105,24.96,.172},Board[(I*3+I/4)%4],Wood);
			for (double Side:{-1.,1.})
				B.Box(7.52,Side*(12.445+.005*(I%3)),Z,{15.,.1,.173},Board[(I+I/3)%4],Wood);
		}
		for (double Side:{-1.,1.})
		{
			for (double X:{.06,14.98}) B.Box(X,Side*12.45,1.795,{.198,.205,3.59},BeamWood,Wood);
			// Gable boards and a louver under each peak.
			for (int32 I=0;I<13;++I)
				B.Box(7.52,12.43*Side,3.57+.17*(I+.5),{15.-1.15*I,.128,.173},Board[(I+I/2)%4],Wood);
			B.Box(7.52,12.515*Side,4.34,{1.46,.08,.91},Black);
			for (int32 I=0;I<7;++I)
				B.Box(7.52,12.59*Side,3.98+.122*I,{1.49,.112,.071},GreyOak,Wood);
			for (double X:{6.74,8.3}) B.Box(X,12.555*Side,4.34,{.085,.205,.96},BeamWood,Wood);
		}
	}

	void Roof() const
	{
		// Folded ridge, standing ribs, bargeboards and a lower independent
		// porch roof. The low edge has room for a gutter below the sheet.
		for (double Side:{-1.,1.})
		{
			const double E=7.52+7.94*Side;
			Bar({7.52,0.,5.80},{E,0.,3.47},25.98,.145,Green,Tin);
			for (int32 I=-29;I<=29;++I)
				Bar({7.52,.44*I,5.891},{E,.44*I,3.561},.038,.055,Fir,Tin);
			for (double Y:{-12.89,12.89})
				Bar({7.52,Y,5.73},{E,Y,3.40},.15,.24,BeamWood);
			B.Box(E,0.,3.396,{.114,26.04,.188},Fir,Tin);
			B.Box(E,0.,3.465,{.16,26.04,.045},Green,Tin);
		}
		B.Box(7.52,0.,5.895,{.38,26.07,.152},Fir,Tin);
		Bar({.16,0.,3.359},{-3.36,0.,2.602},25.01,.107,Red,Tin);
		for (int32 I=-31;I<=31;++I)
			Bar({.14,.40*I,3.424},{-3.354,.40*I,2.672},.043,.049,Red,Tin);
		for (int32 I=-12;I<=12;++I)
			Bar({.055,I*1.024,3.204},{-3.31,I*1.024,2.477},.092,.153,BeamWood);
		B.Box(-3.32,0.,2.521,{.106,25.08,.157},Red,Tin);
		B.Box(-2.80,0.,2.451,{.215,24.62,.208},BeamWood,Wood);
		B.Box(-3.408,0.,2.515,{.106,25.07,.085},Zinc,Tin);
		for (double Y:{-12.12,-8.48,-4.17,.88,5.99,8.13,12.12})
		{
			B.Box(-2.80,Y,1.229,{.179,.179,2.458},GreyOak,Wood,true);
			B.Box(-2.80,Y,.097,{.229,.229,.192},Slate,Tin);
			B.Box(-2.80,Y,2.302,{.208,.284,.126},BeamWood,Wood);
			for (double Dir:{-1.,1.})
				if (FMath::Abs(Y+Dir)<12.3)
					Bar({-2.80,Y,1.93},{-2.80,Y+Dir*.47,2.389},.114,.12,GreyOak);
			Bar({-2.80,Y,2.377},{0.,Y,2.986},.126,.157,GreyOak);
		}
		for (double Y:{-12.12,12.12})
		{
			Tube({-3.41,Y,2.512},{-2.97,Y,2.31},.048,Zinc,Tin);
			Tube({-2.97,Y,2.33},{-2.97,Y,.17},.048,Zinc,Tin);
			Tube({-2.97,Y,.18},{-3.29,Y,-.024},.048,Zinc,Tin);
		}
		// Frame sits just proud of the main eave. Recessed feet and braces
		// carry the lettering off the metal rather than onto its ridges.
		for (double Y:{-3.52,-1.15,1.15,3.52})
		{
			B.Box(-.178,Y,4.238,{.15,.129,1.696},BeamWood,Wood);
			Bar({-.178,Y,4.86},{2.91,Y,4.49},.085,.085,Slate,Tin);
		}
		Sign(1,-.39,0.,4.257,7.5,1.5);
		B.Box(-.286,0.,5.057,{.259,7.678,.062},Fir,Tin);
	}

	void Window(double Y,double W,int32 Kind) const
	{
		const double Sill=Kind==0 ? 1.02 : .85;
		const double H=2.55-Sill;
		B.Box(1.338,Y,Sill+H*.5,{.13,W,H},Glass);
		if (Kind==1 && Closed && FApp::CanEverRender())
		{
			// A pool of warm reflected light on the back of ONE display case.
			// The packets and shelves interrupt the glow from every approach.
			const CountyFixtures::FCircuit Shade(B.S,{.105f,.046f,.014f},-.53f);
			Shade.Panel(B.At(1.228,Y,1.726),{.026,W-.21,1.34},B.T.Rotation().Yaw);
			const FVector Pin=Anchors.Pin(TEXT("WINDOW"));
			CountyFixtures::Pool(B.S,B.At(Pin.X-.57,Y,2.40),B.At(.65,Y,1.32),
				{1.f,.60f,.27f},.86f,2.32f,37.f,71.f,-.45f,88.f);
		}
		for (double Edge:{-1.,1.})
		{
			B.Box(.649,Y+Edge*W*.5,Sill+H*.5,{1.42,.092,H+.10},BeamWood,Wood);
			B.Box(-.07,Y+Edge*W*.5,Sill+H*.5,{.115,.105,H+.17},GreyOak,Wood);
		}
		for (double Z:{Sill,2.55})
			B.Box(.597,Y,Z,{1.485,W+.27,.103},GreyOak,Wood);
		if (Kind==0)
		{
			// Half-open blinds above the bench.
			for (int32 I=0;I<9;++I)
				B.Box(.122,Y,2.45-I*.084,{.062,W-.04,.047},GreyOak,Wood);
		}
		else
		{
			const FLinearColor Labels[]={Cream,Green,Red,Zinc,Brass,PoolBlue};
			for (int32 Row=0;Row<3;++Row)
			{
				const double Z=Sill+.16+.415*Row;
				B.Box(.71,Y,Z,{.43,W-.12,.045},Pine,Wood);
				for (int32 I=0;I<10;++I)
				{
					const int32 Slot=I*7+Row*5+Kind;
					if (Slot%11==0 || Slot%9==1) continue;
					const double Offset=Y+.214*(I-4.5);
					const double Ht=.134+.058*(Slot%4);
					B.Box(.725,Offset,Z+.025+.5*Ht,{.182,.167,Ht},Labels[Slot%6]);
					B.Box(.631,Offset,Z+.075,{.012,.137,.039},Paper);
				}
			}
			if (Kind==2)
				for (int32 I=0;I<18;++I) B.Box(.11,Y-1.045,2.43-.08*I,{.071,.30,.044},Zinc);
		}
		for (double Off:{-.25,.0,.25}) B.Box(-.054,Y+W*Off,Sill+H*.5,{.066,.043,H},GreyOak,Wood);
		for (double Off:{.33,.69}) B.Box(-.053,Y,Sill+Off*H,{.058,W,.047},GreyOak,Wood);
	}

	void Door() const
	{
		const double Y=Anchors.Pin(TEXT("DOOR")).Y;
		for (double Side:{-1.,1.})
		{
			B.Box(.08,Y+Side*.66,1.226,{.36,.133,2.455},BeamWood,Wood);
			B.Box(-.052,Y+Side*.545,1.154,{.095,.14,2.32},Green,Wood);
			B.Box(-.109,Y+Side*.676,1.21,{.046,.09,2.42},GreyOak,Wood);
		}
		B.Box(.115,Y,1.16,{.087,1.16,2.31},Glass);
		B.Box(-.041,Y,.35,{.122,1.13,.70},Green,Wood);
		B.Box(-.11,Y,.357,{.029,.88,.448},Fir,Wood);
		for (double Z:{.725,2.27}) B.Box(-.047,Y,Z,{.132,1.18,.124},Green,Wood);
		B.Box(-.038,Y,2.385,{.219,1.525,.145},BeamWood,Wood);
		for (double SignY:{-.167,.167}) B.Box(-.031,Y+SignY,1.49,{.059,.033,1.47},Green,Wood);
		for (double Z:{1.11,1.825}) B.Box(-.034,Y,Z,{.054,1.01,.033},Green,Wood);
		B.Box(-.101,Y+.548,1.087,{.041,.078,.32},Brass,Tin);
		Tube({-.114,Y+.548,1.094},{-.215,Y+.548,1.094},.038,Brass,Tin);
		for (double Side:{-1.,1.})
			Bar({-.111,Y,1.906},{-.125,Y+Side*.202,1.659},.009,.009,Brass,Plain);
		Sign(Closed ? 6 : 5,-.162,Y,1.552,.45,.20);
		B.Box(-.504,Y,.008,{.695,1.286,.015},Slate);
		for (int32 I=0;I<6;++I) B.Box(-.76+.1*I,Y,.019,{.016,1.252,.008},Black);
	}

	void Counter() const
	{
		const double Y=Anchors.Pin(TEXT("HATCH")).Y;
		B.Box(1.333,Y,1.68,{.145,2.98,1.46},Black);
		for (double Dir:{-1.,1.})
			B.Box(.58,Y+Dir*1.46,1.717,{1.48,.128,1.494},GreyOak,Wood);
		B.Box(.58,Y,2.368,{1.53,3.12,.128},BeamWood,Wood);
		B.Box(.34,Y,1.019,{1.963,3.325,.126},Pine,Wood);
		B.Box(-.613,Y,.981,{.092,3.319,.146},BeamWood,Wood);
		for (double Off:{-1.1,0.,1.1})
			Bar({-.056,Y+Off,.354},{-.542,Y+Off,.955},.095,.093,GreyOak);
		for (double Dir:{-1.,1.})
			B.Box(-.054,Y+.791*Dir,2.658,{.15,.085,.285},BeamWood,Wood);
		Sign(4,-.155,Y,2.658,1.9,.38);
		if (Closed)
		{
			for (int32 I=0;I<11;++I)
				B.Box(-.036,Y,1.139+I*.115,{.107,2.825,.112},Board[(I*3+I/2)%4],Wood);
			for (double Off:{-1.2,1.2})
			{
				B.Box(-.116,Y+Off,2.26,{.066,.306,.12},Slate,Tin);
				B.Box(-.116,Y+Off,1.189,{.061,.097,.224},Slate,Tin);
			}
		}
		else
		{
			// Gear cubbies flank the open register. Keep the center clear.
			for (double H:{1.51,1.91})
			{
				B.Box(.98,Y,H,{.51,2.835,.055},Pine,Wood);
				for (int32 I=0;I<5;++I)
					B.Box(.94,Y-.887+.484*I,H+.095,{.29,.37,.128},
						I%2 ? PoolBlue : Brass);
			}
			B.Box(-.18,Y-.924,1.176,{.25,.41,.187},Slate);
			Bar({-.11,Y-.924,1.24},{.045,Y-.924,1.414},.367,.057,Black,Plain);
			B.Box(-.213,Y+.817,1.109,{.206,.318,.054},Paper);
			Bar({-.31,Y+.815,1.142},{-.254,Y+.633,1.142},.021,.021,Red,Plain);
		}
		// Only two tags remain. One empty hook is a boat already on the water.
		B.Box(-.061,Y+1.962,1.661,{.092,.845,.362},BeamWood,Wood);
		for (int32 I=0;I<3;++I)
		{
			const double AtY=Y+1.70+.262*I;
			Tube({-.109,AtY,1.765},{-.188,AtY,1.765},.018,Brass,Tin);
			Tube({-.188,AtY,1.756},{-.188,AtY,1.808},.015,Brass,Tin);
			if (I==1) continue;
			Bar({-.167,AtY,1.767},{-.167,AtY,1.697},.015,.016,Brass,Plain);
			if (I==0) Sign(7,-.185,AtY,1.64,.18,.12);
			else B.Box(-.168,AtY,1.64,{.021,.138,.116},Yellow);
		}
	}

	void BaitChest() const
	{
		const FVector Pin=Anchors.Pin(TEXT("ICE"));
		const double X=Pin.X,Y=Pin.Y;
		B.Box(X,Y,.475,{.83,2.09,.872},Paper,Tin,true);
		B.Box(X,Y,.939,{.898,2.142,.084},Paper,Tin);
		B.Box(X,Y,.079,{.862,2.102,.098},Slate,Tin);
		for (double Side:{-1.,1.})
		{
			B.Box(X-.431,Y+.818*Side,.866,{.051,.134,.211},Zinc,Tin);
			B.Box(X-.466,Y+.818*Side,.887,{.037,.085,.081},Slate,Tin);
		}
		for (int32 I=0;I<6;++I)
			B.Box(X-.02,Y-1.052,.205+.042*I,{.449,.016,.024},Slate);
		B.Letter(X-.429,Y,.495,.276,TEXT("B A I T"),Fir);
		// Oxide collects under the bottom seam where the old white paint chips.
		for (int32 I=0;I<16;++I)
			B.Box(X-.421,Y-1.+.145*I-.017*(I%4),.129+.011*(I%3),{.012,.038+.022*(I%4),.018+.013*(I%5)},BeamWood,Tin);
	}

	void Bench() const
	{
		const double Y=.018;
		for (double Offset:{-.913,.913})
		{
			for (double X:{-.216,-.688}) B.Box(X,Y+Offset,.209,{.089,.095,.418},BeamWood,Wood);
			B.Box(-.444,Y+Offset,.391,{.674,.108,.096},GreyOak,Wood);
			Bar({-.228,Y+Offset,.389},{-.092,Y+Offset,.994},.105,.081,GreyOak);
			B.Box(-.679,Y+Offset,.538,{.073,.063,.221},BeamWood,Wood);
			B.Box(-.427,Y+Offset,.663,{.661,.084,.068},GreyOak,Wood);
		}
		B.Box(-.429,Y,.227,{.084,1.825,.103},BeamWood,Wood);
		for (int32 I=0;I<5;++I)
			B.Box(-.69+.105*I,Y,.472,{.097,1.921,.061},I==2 ? Pine : GreyOak,Wood);
		for (int32 I=-7;I<=7;++I)
			Bar({-.244,Y+.114*I,.507},{-.157,Y+.114*I,.937},.08,.046,GreyOak);
		B.Box(-.139,Y,.958,{.073,1.919,.103},GreyOak,Wood);
	}

	void Flowers(double X,double Y,double BaseZ,bool Hung) const
	{
		const double H=Hung ? .19 : .362;
		const double Top=BaseZ+H;
		Drum(X,Y,BaseZ+H*.5,.188,H,Hung ? BeamWood : Zinc);
		Drum(X,Y,Top-.024,.205,.046,Hung ? BeamWood : Zinc);
		Drum(X,Y,Top,.177,.018,Black,Plain);
		if (Hung)
		{
			for (double Side:{-1.,1.})
				Tube({X,Y+.189*Side,Top},{X,Y,Top+.381},.007,Slate);
			Tube({X,Y,Top+.38},{X,Y,2.456},.008,Slate);
		}
		for (int32 I=0;I<12;++I)
		{
			const double A=I*2.40;
			const FVector D(FMath::Sin(A),FMath::Cos(A),0.);
			const FVector Root(X,Y,Top);
			const FVector Tip=Root+D*(.092+.057*(I%4))+FVector(0.,0.,.065+.043*(I%5));
			Bar(Root+D*.043,Tip,.067,.029,I%2 ? Green : Fir,Plain);
			Bar(Tip,Tip+D*.129-FVector(0.,0.,.049*(1+I%3)),.046,.022,Green,Plain);
			if (I%3==1) continue;
			Bar(Tip-D*.04,Tip+D*.045+FVector(0.,0.,.044),.047,.037,Hung ? Red : Yellow,Plain);
		}
	}

	void Paddle(double Y,double Dir,bool Junior) const
	{
		const double H=Junior ? 1.12 : 1.75;
		const double Tilt=Dir*(Junior ? .21 : .28);
		const double W=Junior ? .126 : .19;
		auto P=[&](double T){return FVector(-.72+.48*T,Y+Tilt*T,.018+T*H);};
		const FLinearColor Blade=Junior ? Yellow : Pine;
		Bar(P(.286),P(1.),.038,.044,GreyOak);
		Bar(P(.001),P(.045),W*.81,.048,Blade);
		Bar(P(.043),P(.219),W,.048,Blade);
		Bar(P(.216),P(.278),W*.78,.048,Blade);
		Bar(P(.276),P(.325),W*.492,.048,Blade);
		Bar(P(.941),P(.994),.096,.046,GreyOak);
		Bar(P(.984),P(1.),.134,.052,BeamWood);
	}

	void Vest(double X,double Y,double H,FLinearColor Dye) const
	{
		// Shallow angled shoulder straps gather over the rail. Dark inner
		// foam is visible through the V, below the neck and at the armholes.
		B.Box(X,Y,H-.347,{.087,.353,.446},Black);
		for (double Side:{-1.,1.})
		{
			const double Panel=Y+.124*Side;
			Bar({X,Panel,H-.204},{X-.012,Y+Side*.124,H+.049},.104,.112,Dye,Plain);
			Bar({X-.012,Y+Side*.124,H+.049},{X-.109,Panel,H-.237},.099,.109,Dye,Plain);
			Bar({X-.118,Panel,H-.18},{X-.14,Y+.136*Side,H-.59},.196,.116,Dye,Plain);
			B.Box(X-.138,Y+.179*Side,H-.14,{.035,.046,.106},Paper);
		}
		for (double Level:{.327,.489})
		{
			B.Box(X-.193,Y,H-Level,{.059,.497,.04},Black);
			B.Box(X-.232,Y,H-Level,{.029,.087,.052},Slate);
		}
		Bar({X-.208,Y+.18,H-.48},{X-.21,Y+.13,H-.66},.033,.016,Black,Plain);
	}

	void WetReturn() const
	{
		const FVector Rail=Anchors.Pin(TEXT("RAIL"));
		const double X=Rail.X+.099,Y=Rail.Y;
		// The blue tub and coiled green hose live below the west drying rail.
		B.Box(X*.5-.0235,Y,2.214,{.038-X,3.71,.102},Pine,Wood);
		for (double Side:{-1.,1.}) Bar({-.079,Y+1.593*Side,1.811},{X,Y+1.593*Side,2.194},.085,.079,GreyOak);
		Tube({X,Y-1.655,2.054},{X,Y+1.655,2.054},.029,Zinc,Tin);
		for (double Side:{-1.,1.}) Tube({X,Y+1.656*Side,2.047},{X,Y+1.656*Side,2.187},.027,Zinc,Tin);
		for (int32 I=0;I<5;++I)
		{
			if (Closed && I!=2) continue;
			const double Off=.651*(I-2)+.031*(I%2);
			Vest(X-.015,Y+Off,2.05-(I%2)*.021,(I==0 || I==3) ? Yellow : Ember);
		}
		B.Box(-.032,Y,1.134,{.095,.753,.173},BeamWood,Wood);
		Sign(8,-.104,Y,1.134,.90,.30);
		// A pair of survey chalk dashes on the jamb and a forgotten sandal.
		B.Box(-.063,Y-2.053,1.16,{.121,.151,2.32},BeamWood,Wood);
		for (int32 I=0;I<7;++I) B.Box(-.129,Y-2.05,1.05+.098*I,{.008,.057+.016*(I%3),.013},Cream);
		B.Box(X+.015,Y-1.662,.023,{.264,.106,.041},Ember);
		B.Box(X+.053,Y-1.662,.059,{.047,.114,.045},Black);
		const double TubY=Y-.826;
		Drum(X-.131,TubY,.259,.385,.512,PoolBlue);
		Drum(X-.131,TubY,.508,.401,.052,Zinc);
		Drum(X-.131,TubY,.532,.364,.008,Glass,Plain);
		Drum(X-.131,TubY,.086,.39,.038,Slate);
		B.Box(X-.132,TubY,.009,{1.04,1.426,.015},Slate,Stone);
		const double Tap=Y+.949;
		Tube({.024,Tap,1.07},{-.302,Tap,1.07},.048,Brass,Tin);
		for (int32 I=0;I<36;++I)
		{
			auto Coil=[&](int32 K)
			{
				const double A=K*6.283185307/12.;
				return FVector(-.184-K*.0017,Tap+.266*FMath::Sin(A),.693+.361*FMath::Cos(A));
			};
			Bar(Coil(I),Coil(I+1),.031,.031,Green,Plain);
		}
		Bar({-.24,Tap,1.043},{-.559,Tap-.09,.078},.034,.034,Green,Plain);
		Bar({-.559,Tap-.09,.078},{-.82,Tap-.382,.038},.042,.042,Green,Plain);
		Bar({-.82,Tap-.382,.038},{-.847,Tap-.49,.038},.063,.05,Brass,Tin);
	}

	void Lamp(double X,double Y,double H,double Strength) const
	{
		Tube({X,Y,H+.069},{X,Y,3.074},.022,Slate,Tin);
		Drum(X,Y,H+.149,.071,.129,Slate);
		Drum(X,Y,H+.087,.143,.077,Slate);
		Drum(X,Y,H+.048,.199,.031,Fir);
		Drum(X,Y,H+.017,.146,.038,Closed ? Cream : Zinc,Plain);
		if (Closed) PaddlesLamp(B,X,Y,H-.036,Strength);
	}

	void Service() const
	{
		// East receiving bay aligned with the stock spur. Folded canopy,
		// two flush leaves and tire rub rails at the loading end only.
		const double X=Anchors.Pin(TEXT("STOCK")).X;
		for (double Side:{-1.,1.})
		{
			B.Box(X+Side*.724,-12.562,1.336,{1.426,.111,2.684},Green,Wood);
			B.Box(X+Side*.724,-12.636,1.881,{.728,.076,.556},Glass);
			B.Box(X+Side*.724,-12.686,1.881,{.046,.028,.558},GreyOak,Wood);
			B.Box(X+Side*.134,-12.663,1.167,{.056,.084,.291},Zinc,Tin);
			B.Box(X+Side*1.511,-12.614,1.363,{.149,.265,2.764},GreyOak,Wood);
			B.Box(X+Side*2.107,-12.633,.642,{.826,.254,.234},BeamWood,Wood);
			Bar({X+Side*1.51,-12.574,2.338},{X+Side*1.51,-13.345,2.893},.063,.085,Slate,Tin);
		}
		Bar({X,-12.50,3.11},{X,-13.444,2.883},3.764,.126,Red,Tin);
		// Utility and ventilated drying rooms at the back. Only the public
		// facade gets a brightly framed opening and evening lights.
		B.Box(15.075,2.316,1.161,{.148,1.27,2.318},Fir,Wood);
		B.Box(15.163,2.718,1.121,{.094,.07,.181},Zinc,Tin);
		B.Box(15.155,-2.27,1.284,{.359,.52,.889},Slate,Tin);
		Tube({15.155,-2.27,.26},{15.155,-2.27,3.44},.047,Zinc,Tin);
		for (double Offset:{6.108,9.94})
		{
			B.Box(15.04,Offset,2.019,{.086,2.41,1.217},Black);
			for (int32 I=0;I<9;++I)
				B.Box(15.092,Offset,1.48+.131*I,{.138,2.504,.071},GreyOak,Wood);
		}
		// Two tiers of dry spares on the westerly end, visible from the walk.
		for (double AtX:{2.41,6.84})
		{
			B.Box(AtX,12.606,1.478,{.144,.207,2.521},BeamWood,Wood);
			for (double H:{.68,1.384,2.079})
				B.Box(AtX,12.831,H,{.081,.679,.093},GreyOak,Wood);
		}
		for (int32 I=0;I<3;++I)
		{
			const double H=.809+.704*I;
			B.Box(4.476,12.94,H,{5.649,.314,.159},I==1 ? Pine : GreyOak,Wood);
			for (double End:{1.71,7.26}) B.Box(End,12.94,H+.083,{.06,.315,.12},Green,Wood);
		}
	}

	void Build() const
	{
		Shell();
		Roof();
		Service();
		Window(-10.25,2.46,2);
		Window(Anchors.Pin(TEXT("WINDOW")).Y,2.52,1);
		Window(-.28,1.9,0);
		Door();
		Counter();
		BaitChest();
		Bench();
		Flowers(-.57,Anchors.Pin(TEXT("DOOR")).Y-1.211,0.,false);
		Flowers(-2.77,-10.82,1.794,true);
		// A peg rail catches the leaning shafts, including the short blade.
		B.Box(-.178,7.178,.806,{.365,1.71,.081},GreyOak,Wood);
		for (double Y:{6.425,6.71,7.41,7.994})
			Tube({-.318,Y,.805},{-.567,Y,.827},.024,BeamWood,Wood);
		Paddle(6.663,-1.,false);
		Paddle(7.138,1.,false);
		Paddle(7.662,1.,true);
		WetReturn();
		const FVector Sill=Anchors.Pin(TEXT("SILL"));
		const FVector Task=Anchors.Pin(TEXT("TASK"));
		Lamp(Sill.X,Sill.Y,2.592,1.);
		Lamp(Task.X,Task.Y,2.576,.60);
		if (!Closed && FApp::CanEverRender())
		{
			// Soft reflected yard light inside the deep porch. Aim into the
			// recess from the eave, with no specular hotspot on the gravel.
			for (double Y:{Sill.Y-1.85,Task.Y-3.63})
				CountyFixtures::Pool(B.S,B.At(-3.10,Y,2.26),B.At(.12,Y,1.26),
					{1.f,.92f,.79f},2.7f,8.8f,49.f,73.f,-1.f,91.f);
		}
	}
};

static void PaddlesShop(const FSite& B,bool Closed,const FPaddlesFrame& Frame)
{
	FPaddlesStore(B,Closed,Frame).Build();
}
