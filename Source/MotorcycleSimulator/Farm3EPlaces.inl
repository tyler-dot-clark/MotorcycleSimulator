// Development Editor only. Included in MapCPlaces. Local metres relative to
// FarmSites.txt. Keep the same small set of colours to reuse the ISM batches.
namespace Farm3EPlaces
{
	static const TCHAR* Role(int32 Type)
	{
		switch (Type)
		{
		case 1: return TEXT("porch");
		case 2: return TEXT("ranch");
		case 3: return TEXT("hay-barn");
		case 4: return TEXT("gravel-sign");
		case 5: return TEXT("turn-sign");
		case 6: case 7: return TEXT("mailbox");
		case 8: return TEXT("open-leaf");
		case 9: return TEXT("keeper");
		case 10: case 11: return TEXT("retain-carry-bearing");
		default: return TEXT("unknown");
		}
	}

	struct FTrim
	{
		const FSite& Site;
		int32 Count=0;

		void Board(double X,double Y,double Z,FVector Size,FLinearColor Paint)
		{
			Site.Box(X,Y,Z,Size,Paint,ECountyLayer::Wood);
			++Count;
		}
		void Plate(double X,double Y,double Z,FVector Size,FLinearColor Paint)
		{
			Site.Box(X,Y,Z,Size,Paint,ECountyLayer::Metal);
			++Count;
		}
		void Round(FVector A,FVector B,double Radius,FLinearColor Paint)
		{
			TGuardValue<ECountyLayer> Metal(Site.S.Layer,ECountyLayer::Metal);
			Site.S.Rod(Site.At(A.X,A.Y,A.Z),Site.At(B.X,B.Y,B.Z),Radius,Paint);
			++Count;
		}
	};

	static void Gate(FTrim& D,bool Leaf)
	{
		const double Side=Leaf ? 1. : -1.;
		// End grain, scuffed top rail and carriage bolts. The wing faces away
		// from the swept corridor. Nothing spans the 7.6 m centre opening.
		D.Board(0.,Side*2.76,1.44,{.185,.185,.038},Pine*.78f);
		D.Board(0.,Side*1.42,1.144,{.099,2.5,.018},Pine*1.18f);
		for (double Z : {.54,1.06})
		{
			D.Round({-.084,Side*2.76,Z},{-.105,Side*2.76,Z},.022,Zinc);
			D.Round({-.114,0.,Z},{-.135,0.,Z},.022,Zinc);
		}
		if (!Leaf)
		{
			D.Plate(-.12,0.,.91,{.024,.149,.19},Slate);
			for (double Y : {-.048,.048})
				D.Plate(-.16,Y,.91,{.085,.024,.065},Zinc);
			D.Round({-.194,-.054,.91},{-.194,.054,.91},.013,Zinc);
			return;
		}

		// Replace just FarmMarker's oxide boxes. Preserve every query proxy,
		// its order, dimensions and crash contact material exactly.
		const FSite& B=D.Site;
		for (double Z : {.4,.71,1.02,1.33})
			B.S.Obstacle(B.At(1.48,.12,Z),{2.96,.083,.078},B.T.Rotation().Yaw,ECountyLayer::Metal);
		B.S.Obstacle(B.At(2.94,.12,.871),{.08,.08,1.04},B.T.Rotation().Yaw,ECountyLayer::Metal);

		// Two horizontal diameters, weathered lower edge and dark steel ferrules.
		// Colour rides on the county's world-aligned oxidised metal scan.
		const FLinearColor Dull(.32f,.33f,.305f),Bright(.62f,.655f,.649f);
		for (double Z : {.4,.71,1.02,1.33})
		{
			const double R=(Z==.4 || Z==1.33) ? .024 : .019;
			D.Round({.15,.12,Z},{2.94,.12,Z},R,Z==.4 ? Dull : Bright);
		}
		for (double X : {.15,1.54,2.94})
			D.Round({X,.12,.372},{X,.12,1.359},X==1.54 ? .021 : .027,Zinc);
		for (double Z : {.4,1.33})
		{
			D.Plate(.097,.058,Z,{.11,.164,.064},Slate);
			D.Round({.15,.12,Z-.06},{.15,.12,Z+.06},.034,Dull);
			D.Round({.15,.12,Z+.06},{.15,.12,Z+.088},.016,Bright);
		}
		D.Plate(2.923,.092,.91,{.112,.027,.131},Slate);
		D.Round({2.76,.069,.916},{2.974,.069,.916},.014,Bright);
		D.Round({2.77,.069,.916},{2.77,.069,.996},.014,Bright);
	}

	static void Barn(FTrim& D)
	{
		// The GIS shell remains solid. Build up the two sliding leaves in
		// front of the dark centre rather than implying a rideable interior.
		const FLinearColor Board[]={{.253f,.038f,.02f},{.328f,.056f,.033f},{.391f,.078f,.041f}};
		const FLinearColor Worn(.155f,.041f,.022f);
		for (double Side : {-1.,1.})
		{
			for (int32 I=0;I<20;++I)
			{
				const double X=.492*(I-9.5);
				D.Board(X,Side*10.321,2.72,{.431,.053,5.36},Board[(I*I+I/3+(Side>0. ? 1 : 0))%3]);
			}
			for (int32 I=0;I<10;++I)
			{
				const double Y=Side*(6.793+.347*I);
				D.Board(-5.012,Y,2.74,{.04,.338,5.39},Board[(I+I/2)%3]);
			}
			for (int32 I=0;I<12;++I)
			{
				const double Y=Side*(2.396+.366*I);
				D.Board(-5.182,Y,2.152,{.036,.358,4.127},Board[(I*I+I/5)%3]);
			}
			D.Board(-5.25,Side*2.195,2.14,{.193,.154,4.276},Worn);
			D.Board(-5.239,Side*6.578,2.16,{.086,.105,4.27},Cream);
			for (double Y : {2.59,6.235})
			{
				D.Plate(-5.305,Side*Y,4.252,{.039,.114,.443},Slate);
				D.Round({-5.335,Side*Y,4.482},{-5.386,Side*Y,4.482},.068,Zinc);
			}
			D.Plate(-5.328,Side*2.54,1.358,{.067,.051,.376},Slate);
			for (double Z : {1.198,1.518})
				D.Plate(-5.266,Side*2.54,Z,{.144,.065,.056},Slate);
			D.Board(0.,Side*10.381,.137,{9.972,.065,.24},Worn);
			D.Board(-5.082,Side*8.357,.138,{.083,3.436,.235},Worn);
			// Boards terminate under the rake trim, with a dark louver in the peak.
			const double End=Side*10.34;
			D.Plate(0.,End,7.03,{1.166,.102,1.209},Slate);
			for (int32 I=0;I<5;++I)
				D.Board(0.,End+Side*.056,6.53+.225*I,{1.12,.088,.088},Cream);
			D.Board(0.,End,5.462,{10.014,.119,.156},Cream);
			for (double S : {-1.,1.})
			{
				D.Board(S*.61,End,7.038,{.11,.141,1.32},Cream);
				TGuardValue<ECountyLayer> Timber(D.Site.S.Layer,ECountyLayer::Wood);
				D.Site.S.Beam(D.Site.At(0.,End,8.78),D.Site.At(S*5.12,End,5.278),.149,.141,Cream);
				++D.Count;
			}
		}
		D.Board(-5.246,0.,4.345,{.245,4.341,.11},Worn);
		D.Plate(-5.353,0.,4.645,{.16,13.955,.056},Zinc);
		// The original opening is a solid wall. Give the recessed infill
		// its own closed sectional shutter, sill, runners and grab handle.
		const FLinearColor Door(.085f,.097f,.086f);
		for (int32 I=0;I<12;++I)
		{
			const double Z=.198+.342*I;
			D.Plate(-5.197,0.,Z,{.029,4.202,.332},Door*(.74f+.12f*((I+1)%3)));
			D.Plate(-5.214,0.,Z+.143,{.017,4.188,.031},Door*1.45f);
		}
		for (double Side : {-1.,1.})
		{
			D.Plate(-5.235,Side*2.083,2.108,{.084,.085,4.22},Slate);
			D.Plate(-5.231,Side*.187,1.024,{.07,.053,.112},Zinc);
		}
		D.Round({-5.27,-.194,1.024},{-5.27,.194,1.024},.021,Zinc);
		D.Plate(-5.231,0.,.052,{.092,4.152,.103},Slate);
	}

	static void Home(FTrim& D,bool Older)
	{
		// Different ages of construction, with inset sash trim for the porch
		// house and a lighter rake and plinth on the newer garage wing.
		const double W=Older ? 7.9 : 10., X=Older ? 4.35 : 5.42;
		auto Sash=[&](double Y)
		{
			D.Board(-X-.114,Y,1.042,{.235,1.746,.091},Cream);
			D.Board(-X-.088,Y,2.77,{.171,1.843,.104},Cream);
		};
		for (double Side : {-1.,1.})
		{
			Sash(2.82*Side);
			if (Older || Side<0.) Sash(6.2*Side);
			D.Board(-X-.037,Side*(W-.061),1.884,{.12,.154,2.916},Cream);
			D.Board(-X-.042,Side*(W*.5+1.05),.49,{.126,W-2.06,.109},Older ? Pine : Cream);
			D.Board(0.,Side*(W+.052),3.287,{2.*X+.087,.141,.138},Cream);
			D.Board(-X-.157,Side*.752,1.589,{.186,.131,2.485},Cream);
		}
		D.Board(-X-.173,0.,2.838,{.225,1.741,.159},Cream);
		if (Older)
		{
			D.Board(-6.905,0.,2.897,{.168,12.819,.16},Cream);
			for (double Y : {-6.,-3.84,-1.64,1.64,3.84,6.})
				D.Board(-6.44,Y,.621,{.293,.293,.368},Cream);
		}
		else
		{
			D.Board(-5.598,6.66,2.961,{.212,5.701,.182},Cream);
			for (double Y : {3.967,9.353})
				D.Board(-5.598,Y,1.681,{.189,.155,2.463},Cream);
		}
	}

	static int32 Dress(const FSite& Site,int32 Type)
	{
		FTrim D{Site};
		if (Type==1 || Type==2) Home(D,Type==1);
		else if (Type==3) Barn(D);
		else if (Type==4 || Type==5)
		{
			// Shield the top edge. Keep the lettering and contrast untouched.
			D.Plate(0.,0.,1.97,{.168,2.299,.052},Zinc);
			for (double Side : {-1.,1.})
			{
				D.Board(.119,Side*.75,1.526,{.138,.136,.818},Pine);
				D.Round({.179,Side*.75,1.79},{.216,Side*.75,1.79},.027,Zinc);
			}
		}
		else if (Type==6 || Type==7)
		{
			D.Board(0.,0.,1.062,{.622,.37,.063},Pine);
			D.Plate(-.306,0.,1.236,{.032,.354,.332},Type==6 ? Fir : Slate);
			D.Plate(-.344,0.,1.367,{.089,.11,.032},Zinc);
			D.Round({.065,.168,1.324},{.065,.199,1.324},.031,Zinc);
		}
		else if (Type==8 || Type==9) Gate(D,Type==8);
		return D.Count;
	}
}
