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
		FarmCraft::FBatch& Batch;
		int32 Count=0;

		void Board(double X,double Y,double Z,FVector Size,FLinearColor Paint)
		{
			Site.Box(X,Y,Z,Size,Paint,ECountyLayer::Wood);
			++Count;
		}
		void Plate(double X,double Y,double Z,FVector Size,FLinearColor Paint)
		{
			Batch.Box(Paint.R<.15f ? FarmCraft::Iron : FarmCraft::Tube,X,Y,Z,Size);
		}
		void Round(FVector A,FVector B,double Radius,FLinearColor Paint)
		{
			Batch.Rod(Paint.R<.15f ? FarmCraft::Iron : FarmCraft::Tube,A,B,Radius);
		}
	};

	static void Gate(FTrim& D,bool Leaf)
	{
		const double Side=Leaf ? 1. : -1.;
		auto& M=D.Batch;
		M.Box(FarmCraft::Timber,0.,0.,.55,{.23,.23,1.9},true);
		M.Box(FarmCraft::Timber,0.,0.,1.37,{.242,.242,.09});
		M.Box(FarmCraft::Timber,0.,Side*2.76,.55,{.175,.175,1.77},true);
		for (double H:{.54,1.06}) M.Box(FarmCraft::Timber,0.,Side*1.38,H,{.098,2.76,.154},true);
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
		for (double Z : {.4,.586,.772,.958,1.144,1.33})
		{
			const double R=(Z==.4 || Z==1.33) ? .02325 : .01875;
			D.Round({.15,.12,Z},{2.94,.12,Z},R,Z==.4 ? Dull : Bright);
		}
		for (double X : {.15,1.54,2.94})
			D.Round({X,.12,.372},{X,.12,1.359},X==1.54 ? .021 : .027,Zinc);
		for (double Z : {.4,1.33})
		{
			D.Plate(.097,.058,Z,{.11,.164,.064},Slate);
			D.Round({.15,.12,Z-.06},{.15,.12,Z+.06},.034,Slate);
			D.Round({.15,.12,Z+.06},{.15,.12,Z+.088},.016,Bright);
			for (double X:{.064,.117})
				D.Round({X,-.024,Z},{X,-.041,Z},.0095,Bright);
		}
		D.Plate(2.923,.092,.91,{.112,.027,.131},Slate);
		D.Round({2.76,.069,.916},{2.974,.069,.916},.014,Bright);
		D.Round({2.77,.069,.916},{2.77,.069,.996},.014,Bright);
	}

	static void Barn(FTrim& D)
	{
		using namespace FarmCraft;
		auto& M=D.Batch;
		// Preserve the solid shell, pitched roof, sliding doors and ventilator.
		// A dark closed shutter on the recessed face keeps the centre legible.
		M.Box(Oxide,0.,0.,2.37,{10.,20.6,6.22},true);
		for (double Sign:{-1.,1.})
		{
			const double End=Sign*10.32;
			for (int32 I=-19;I<=19;++I)
			{
				const double X=.25*I;
				const double Peak=8.848-.684*(FMath::Abs(X)+.122);
				M.Box(Oxide,X,End,(Peak-.13)*.5,{.244,.054,Peak+.13});
				if (I%2==0) M.Box(Oxide,X+.119,End+Sign*.036,(Peak-.13)*.5,{.043,.051,Peak+.13});
			}
			// Two slopes with raised folded seams, ridge flashing and fascia.
			M.Bar(Tin,{0.,0.,8.88},{5.34*Sign,0.,5.227},21.25,.154);
			for (int32 I=-17;I<=17;++I)
				M.Bar(Tin,{0.,.607*I,8.98},{5.34*Sign,.607*I,5.327},.036,.054);
			D.Board(5.298*Sign,0.,5.153,{.147,21.31,.216},Cream);
			for (double S:{-1.,1.})
			{
				D.Board(4.977*S,End,2.72,{.207,.184,5.57},Cream);
				TGuardValue<ECountyLayer> Paint(D.Site.S.Layer,ECountyLayer::Wood);
				D.Site.S.Beam(D.Site.At(0.,Sign*10.609,8.87),D.Site.At(S*5.35,Sign*10.609,5.207),.156,.218,Cream);
				++D.Count;
			}
			M.Box(Door,0.,End+Sign*.09,7.036,{1.406,.12,1.317});
			for (int32 I=0;I<6;++I)
				M.Box(Timber,0.,End+Sign*.176,6.488+I*.209,{1.44,.154,.089});
			for (int32 I=-40;I<=40;++I)
			{
				const double Y=.25*I;
				if (Sign<0. && FMath::Abs(Y)<6.67) continue;
				M.Box(Oxide,Sign*5.016,Y,2.62,{.046,.243,5.69});
				if (I%2==0) M.Box(Oxide,Sign*5.062,Y+.12,2.62,{.052,.048,5.69});
			}
			for (int32 I=0;I<17;++I)
				M.Box(Oxide,-5.035,Sign*(.196+I*.39),4.896,{.088,.384,1.134});
			M.Box(Oxide,-5.092,Sign*4.389,2.143,{.135,4.388,4.306});
			for (int32 I=0;I<18;++I)
				M.Box(Oxide,-5.181,Sign*(2.326+.243*I),2.135,{.046,.236,4.203});
			for (double Y:{2.217,6.562})
				M.Box(Timber,-5.244,Sign*Y,2.142,{.103,.109,4.273});
			M.Bar(Timber,{-5.227,Sign*2.249,.122},{-5.227,Sign*6.526,4.179},.133,.091);
			for (double Z:{.136,4.174})
				M.Box(Timber,-5.244,Sign*4.4,Z,{.104,4.382,.132});
			for (double Y:{2.58,6.25})
			{
				M.Box(Iron,-5.297,Sign*Y,4.266,{.048,.127,.491});
				M.Rod(Iron,{-5.234,Sign*Y,4.483},{-5.369,Sign*Y,4.483},.086);
				M.Rod(Tube,{-5.366,Sign*Y,4.483},{-5.388,Sign*Y,4.483},.025);
			}
			M.Box(Iron,-5.302,Sign*2.553,1.352,{.052,.048,.362});
			for (double Z:{1.187,1.514}) M.Box(Iron,-5.253,Sign*2.553,Z,{.114,.086,.047});
			D.Board(-5.08,Sign*2.124,2.171,{.159,.169,4.349},Cream);
			M.Box(Timber,-5.044,Sign*8.431,.111,{.123,3.369,.226});
			for (int32 I=0;I<11;++I) M.Box(Door,-5.023,Sign*(.095+.19*I),2.152,{.042,.185,4.3});
		}
		M.Box(Iron,-5.217,0.,4.484,{.16,13.87,.111});
		M.Box(Tin,-5.244,0.,4.60,{.333,14.09,.078});
		M.Box(Timber,-5.072,0.,.048,{.147,4.215,.113});
		M.Box(Iron,-5.113,0.,1.17,{.136,.152,.198});
		M.Box(Tin,0.,0.,8.978,{.334,21.4,.146});
		D.Board(0.,0.,8.96,{1.86,2.04,1.87},Cream);
		for (int32 I=0;I<4;++I)
			for (double Side:{-1.,1.}) M.Box(Iron,Side*.952,0.,8.98+.19*I,{.048,1.59,.105});
		M.Box(Tin,0.,0.,9.94,{2.3,2.48,.23});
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

	static int32 Dress(const FSite& Site,int32 Type,const FarmCraft::FSet& Set)
	{
		FarmCraft::FBatch Batch{Site,Set,Role(Type)};
		FTrim D{Site,Batch};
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
		Batch.FinishBatch();
		return D.Count+Batch.Count;
	}
}
