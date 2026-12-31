// Access is along +X. All widths include fascias. Retain the actual yard
// underneath the open bays. Only physical walls, piers and fittings block.
namespace LivingWorks
{
    using MapCPlaces::FSite;
    static constexpr auto Wood=ECountyLayer::Wood,Metal=ECountyLayer::Metal,Pad=ECountyLayer::Concrete;
    static const FLinearColor Red(.326f,.061f,.032f),White(.73f,.699f,.58f),Dark(.069f,.068f,.053f);

    // Earlier timber frame with an open truss front, vented back and one
    // later sheet-metal extension. Keep the centre aisle clear to the rear.
    static void PoleBay(const FSite& B,uint32 Seed)
    {
        using namespace MapCPlaces;
        const double Hand=(Seed&32u) ? 1.:-1.;
        const double Eave=(Seed&1u) ? 4.70:4.94;
        const double Rise=(Seed&8u) ? 1.59:1.84;
        const double Apex=Eave+Rise;
        TGuardValue<ECountyLayer> Finish(B.S.Layer,Wood);
        for (double Side:{-1.,1.})
        {
            const double Wall=Side*5.66;
            // Main roof planes and individual patched sheets.
            {
                TGuardValue<ECountyLayer> Clad(B.S.Layer,Metal);
                for (int32 I=-6;I<=6;++I)
                {
                    const double X=I*.90;
                    const auto Panel=I==3 || I==-2 ? Zinc:Zinc*.73f;
                    B.S.Beam(B.At(X,0.,Apex),B.At(X,Side*6.02,Eave-.09),.90,.136,Panel);
                    B.S.Beam(B.At(X+.45,0.,Apex+.069),B.At(X+.45,Side*6.02,Eave-.021),.043,.043,Zinc);
                }
            }
            B.Box(0.,Wall,Eave-.168,{11.63,.24,.314},Pine,Wood);
            for (double X:{-5.44,0.,5.44})
            {
                B.Box(X,Wall,(Eave-.85)*.5,{.252,.252,Eave+.85},Pine,Wood,true);
                B.S.Beam(B.At(X,Wall,Eave-1.16),B.At(X,Side*4.35,Eave-.19),.156,.173,Pine);
                B.S.Beam(B.At(X,Wall,Eave-.04),B.At(X,0.,Apex-.117),.20,.225,Pine);
                B.S.Beam(B.At(X,Side*2.52,Eave-.22),B.At(X,0.,Apex-.164),.147,.145,Dark);
            }
            if (Side==Hand)
            {
                TGuardValue<ECountyLayer> Clad(B.S.Layer,Metal);
                B.S.Beam(B.At(0.,Wall,Eave-.30),B.At(0.,Side*8.91,3.15),11.56,.153,Slate);
                B.Box(0.,Side*8.68,3.04,{11.56,.19,.25},Pine,Wood);
                for(double X:{-5.44,0.,5.44})
                    B.Box(X,Side*8.68,1.19,{.22,.22,3.87},Pine,Wood,true);
            }
            else
            {
                // Sheltered end on the weather side, open at the approach.
                B.Box(2.72,Wall,(Eave-.85)*.5,{5.44,.133,Eave+.85},Pine,Wood,true);
                for (int32 J=1;J<10;++J)
                    B.Box(J*.534,Wall+Side*.081,Eave*.5,{.081,.058,Eave},Pine*.73f,Wood);
            }
        }
        B.Box(0.,0.,Apex+.072,{11.81,.30,.111},Slate,Metal);
        for(double X:{-5.44,0.,5.44})
        {
            B.Box(X,0.,Eave-.174,{.235,11.54,.317},Pine,Wood);
            B.Box(X,0.,Eave+Rise*.5,{.182,.176,Rise},Pine,Wood);
        }
        B.Box(5.45,0.,(Eave-.89)*.5,{.148,11.34,Eave+.81},Pine,Wood,true);
        for (int32 J=0;J<4;++J)
            B.Box(5.45,0.,Eave+.115+.216*J,{.135,(1.-(.20+.216*J)/Rise)*11.2,.149},Pine,Wood);
        for (int32 J=-9;J<=9;++J)
            B.Box(5.543,J*.586,Eave*.5,{.080,.092,Eave},Pine*.73f,Wood);

        // Stickered lumber on cribbing, opposite the equipment bay.
        for(int32 I=0;I<2;++I)
        {
            const double Y=-Hand*(3.53+I*1.08);
            const int32 Courses=I==0 ? 3:5;
            for (double X:{1.16,4.58})
                B.Box(X,Y,-.075,{.33,1.015,.55},Dark,Wood,true);
            for(int32 J=0;J<Courses;++J)
            {
                B.Box(2.85,Y,.336+.285*J,{4.24-.066*(J%3),.941,.224},J%2 ? Pine:Cream*.48f,Wood,true);
                for(double X:{1.16,4.58})
                    B.Box(X,Y,.193+.285*J,{.088,1.01,.066},Pine,Wood);
            }
        }
    }

    static void Shed(const FSite& B,int32 Kind,uint32 Seed)
    {
        using namespace MapCPlaces;
        const bool Barn=Kind==1,Shop=Kind==2;
        if (Barn && !(Seed&4u)) { PoleBay(B,Seed); return; }
        const bool Service=Shop && (Seed&64u);
        const bool Open=Kind==3 && (Seed&1u);
        const double X=Kind==3 ? 2.59:5.54,Y=Barn ? 5.59:Shop ? 8.56:3.04;
        const double H=Barn ? 5.02:Service ? 5.51:Shop ? 4.95:2.87;
        const double Peak=Barn ? 2.57:Service ? 1.04:Shop ? 1.37:1.16;
        const auto Finish=Barn ? Wood:Metal;
        const auto Wall=Barn ? Red:((Seed&8u) ? Zinc:White);
        const auto Roof=(Seed&2u) ? Slate:Zinc;
        const auto Trim=Barn ? Cream:Service ? Red:Fir;
        const double Hand=(Seed&32u) ? 1.:-1.;
        TGuardValue<ECountyLayer> Sheet(B.S.Layer,Metal);
        FarmRoof(FSite{B.S,B.P,B.R,-B.T},Y,X,H,Peak,Roof,Wall);
        B.Box(X-.087,0.,H*.5-.36,{.174,Y*2.,H+.72},Wall,Finish,true);
        B.Box(-X+.1,0.,H-.19,{.22,2.*Y,.38},Trim,Finish,true);
        for (double Side:{-1.,1.})
        {
            const double Edge=Side*(Y-.10);
            if (!Open)
                B.Box(0.,Edge,H*.5-.35,{2.*X-.04,.2,H+.70},Wall,Finish,true);
            for (double P:{-X+.114,0.,X-.114})
                B.Box(P,Edge,H*.5-.38,{.22,.212,H+.76},Pine,Wood,true);
            B.Box(0.,Edge,H-.16,{2.*X,.27,.29},Trim,Finish);
            B.S.Beam(B.At(-X-.28,0.,H+Peak),B.At(-X-.28,Side*(Y+.3),H-.3*Peak/Y),.1,.17,Trim);
            for (int32 J=-6;J<=6;++J)
            {
                const double U=J*X/6.;
                B.S.Beam(B.At(U,0.,H+Peak+.077),B.At(U,Side*(Y+.3),H-.3*Peak/Y+.077),.041,.044,Roof);
                if (!Open)
                    B.Box(U,Side*Y,H*.5,{.062,.065,H},Wall*.74f,Finish);
                if (Barn && Side>0.)
                    B.Box(X+.024,J*Y/6.,H*.5,{.062,.086,H},Wall*.78f,Wood);
            }
            if (Kind==3) continue;
            const double Bay=2.67;
            B.Box(-X+.09,Side*(Y+Bay)*.5,H*.5-.3,{.18,Y-Bay,H+.6},Wall,Finish,true);
            B.Box(-X-.052,Side*Bay,Shop ? H*.5-.46:2.1,{.138,.148,Shop ? H+.38:4.56},Trim,Wood,true);
            if (Barn)
            {
                // Paired doors slid against the wall, exposed trolley rail.
                const double C=Side*4.11;
                B.Box(-X-.076,C,2.18,{.146,2.76,4.28},Wall*.75f,Wood);
                for (int32 J=-4;J<=4;++J)
                    B.Box(-X-.158,C+.30*J,2.18,{.066,.269,4.26},J%3 ? Wall:Wall*.83f,Wood);
                for (double End:{-1.,1.})
                {
                    B.Box(-X-.23,C+End*1.28,2.18,{.083,.15,4.28},Trim,Wood);
                    B.Box(-X-.23,C,2.18+End*2.045,{.083,2.71,.154},Trim,Wood);
                    B.S.Beam(B.At(-X-.243,C-End*1.24,.19),B.At(-X-.243,C+End*1.24,4.19),.086,.126,Trim);
                }
                // A lower roof extends over the side equipment bay.
                B.S.Beam(B.At(0.,Side*5.4,4.51),B.At(0.,Side*8.92,3.42),11.63,.144,Roof);
                B.Box(0.,Side*8.66,3.32,{11.41,.20,.275},Pine,Wood);
                for(double P:{-5.46,0.,5.46})
                    B.Box(P,Side*8.66,1.22,{.24,.24,4.25},Pine,Wood,true);
            }
            else
            {
                // Contrasting lower kick line, high side lights and downpipes.
                B.Box(0.,Side*(Y+.038),.354,{10.96,.068,1.27},Trim,Metal);
                B.Box(0.,Side*(Y+.075),.986,{10.98,.057,.06},Zinc,Metal);
                B.Box(-5.22,Side*(Y+.122),H*.49,{.11,.123,H*.98},Zinc,Metal);
                if(Service)
                {
                    B.Box(0.,Side*(Y+.065),H-1.16,{8.34,.104,1.01},Slate,Metal);
                    for(int32 J=-3;J<=3;++J)
                        B.Box(1.16*J,Side*(Y+.13),H-1.16,{1.084,.057,.858},Glass);
                }
                B.Box(X+.049,Side*4.8,3.35,{.105,3.2,.9},Slate,Metal);
                for (int32 J=-1;J<=1;++J)
                    B.Box(X+.117,Side*4.8+J,3.35,{.06,.93,.74},Glass);
                if (Side==Hand)
                {
                    B.Box(-X-.07,Side*5.54,1.93,{.15,4.49,4.18},Slate,Metal);
                    for(int32 J=0;J<10;++J)
                        B.Box(-X-.154,Side*5.54,.201+.392*J,{.061,4.21,.366},Service ? White:Zinc,Metal);
                    if (Service) for(int32 J=-1;J<=1;++J)
                        B.Box(-X-.192,Side*5.54+1.19*J,2.161,{.047,1.062,.256},Glass);
                }
                else
                {
                    B.Box(-X-.065,Side*3.77,1.09,{.146,1.14,2.26},Fir,Metal);
                    B.Box(-X-.054,Side*6.28,1.68,{.134,3.39,1.81},Glass);
                    for (int32 J=-2;J<=2;++J)
                        B.Box(-X-.14,Side*6.28+J*.834,1.68,{.063,.071,1.84},Trim);
                    B.Box(-X-.204,Side*5.68,2.87,{.45,5.66,.29},Trim,Metal);
                    B.Box(-X-.11,Side*6.28,.78,{.24,3.41,.11},Trim,Metal);
                    if(CountyFixtures::Enabled())
                    {
                        const CountyFixtures::FCircuit Room(B.S,{.147f,.093f,.041f},.17f);
                        Room.Panel(B.At(-X-.129,Side*6.28,1.68),{.009,3.31,1.67},B.T.Rotation().Yaw);
                    }
                }
            }
        }
        if (Barn)
        {
            B.Box(-X-.12,0.,4.46,{.27,2.*Y,.18},Dark,Metal);
            B.Box(-X-.055,0.,H+.82,{.119,1.47,1.24},Dark,Wood);
            for (int32 I=0;I<6;++I) B.Box(-X-.153,0.,H+.36+I*.179,{.126,1.45,.11},Trim,Wood);
        }
        if (Service)
        {
            // Screened extract stack set just behind the ridge.
            B.S.Cylinder(B.At(3.93,Hand*2.44,H+Peak),.312,1.96,Slate);
            B.S.Cylinder(B.At(3.93,Hand*2.44,H+Peak+.96),.424,.178,Zinc);
        }
        if (Kind!=3)
        {
            B.Box(X+.06,0.,1.1,{.137,1.24,2.27},Trim,Wood);
            B.Box(X+.149,0.,1.5,{.083,.84,.83},Glass);
        }
    }

    static void Grain(const FSite& B,uint32 Seed)
    {
        using namespace MapCPlaces;
        const double H=(Seed&1u) ? 6.35:7.71;
        B.S.Layer=Pad;
        B.S.Cylinder(B.P,2.44,.86,Slate,true);
        B.S.Layer=Metal;
        B.S.Cylinder(B.At(0.,0.,H*.5+.18),2.26,H-.36,Zinc,true);
        for (double Z=.64;Z<H;Z+=.63) B.S.Cylinder(B.At(0.,0.,Z),2.30,.062,White);
        auto Rim=[&](int32 I)
        {
            const double A=I*UE_DOUBLE_PI/12.;
            return B.At(2.46*FMath::Cos(A),2.46*FMath::Sin(A),H);
        };
        for(int32 I=0;I<24;++I)
            B.S.Tri(Rim(I),Rim(I+1),B.At(0.,0.,H+1.34),I%4 ? Zinc:White);
        B.S.Cylinder(B.At(0.,0.,H+1.31),.32,.32,Slate);
        for (double Y:{-.23,.23}) B.Box(-2.366,Y,H*.5,{.079,.044,H},Dark,Metal);
        for (double Z=.6;Z<H;Z+=.36) B.Box(-2.366,0.,Z,{.061,.49,.041},Dark,Metal);
    }

    static void Tank(const FSite& B)
    {
        using namespace MapCPlaces;
        B.S.Layer=Metal;
        B.S.Rod(B.At(0.,-1.,.81),B.At(0.,1.,.81),.47,White);
        B.S.Obstacle(B.At(0.,0.,.81),{.83,2.21,.79},B.T.Rotation().Yaw,Metal);
        for (double Side:{-1.,1.})
        {
            B.Box(0.,Side*.69,.035,{.67,.257,.89},Zinc,Pad,true);
            auto Cap=[&](int32 J,double T)
            {
                const double A=J*UE_DOUBLE_PI/8.;
                return B.At(.47*FMath::Sin(A)*FMath::Cos(T),Side*(1.+.36*FMath::Sin(T)),.81+.47*FMath::Cos(A)*FMath::Cos(T));
            };
            for(int32 J=0;J<16;++J)
            {
                const int32 A=Side>0. ? J:J+1,C=Side>0. ? J+1:J;
                B.S.Quad(Cap(A,0.),Cap(C,0.),Cap(C,.86),Cap(A,.86),White);
                B.S.Tri(Cap(A,.86),Cap(C,.86),B.At(0.,Side*1.36,.81),White);
            }
        }
        B.S.Cylinder(B.At(0.,0.,1.32),.186,.18,Zinc);
    }

    static void Mail(const FSite& B,uint32 Seed)
    {
        using namespace MapCPlaces;
        const auto Finish=(Seed&1u) ? Slate:White;
        B.Box(.225,0.,.316,{.135,.135,1.45},Pine,Wood,true);
        B.Box(-.024,0.,1.048,{.707,.157,.111},Pine,Wood);
        B.S.Layer=Wood;
        B.S.Beam(B.At(.205,0.,.619),B.At(-.251,0.,1.043),.087,.087,Pine);
        B.Box(-.063,0.,1.207,{.552,.306,.231},Finish,Metal,true);
        B.S.Layer=Metal;
        B.S.Rod(B.At(-.346,0.,1.32),B.At(.218,0.,1.32),.153,Finish);
        B.Box(-.36,0.,1.325,{.033,.073,.064},Zinc,Metal);
        B.Box(.043,.17,1.346,{.046,.03,.27},Red,Metal);
        B.Box(-.022,.17,1.477,{.174,.031,.092},Red,Metal);
    }

    static void Garden(const FSite& B,uint32 Seed)
    {
        using namespace MapCPlaces;
        B.S.Layer=Metal;
        for (double Side:{-1.,1.})
        {
            B.Box(.94,Side*2.52,.67,{.087,.087,2.43},Zinc,Metal,true);
            B.Box(.94,Side*2.52,1.81,{1.48,.067,.082},Zinc,Metal);
            const double X=.94+Side*.56;
            for (double Y:{-2.52,2.52})
                B.S.Rod(B.At(X,Y,1.81),B.At(X,0.,1.62),.011,Slate);
            if (Seed&1u) for (int32 J=0;J<3;++J)
            {
                const double Y=Side*(.4+.76*J),H=1.62+.19*FMath::Abs(Y)/2.52;
                B.S.Quad(B.At(X,Y-.30,H-Side*.022),B.At(X,Y+.30,H+Side*.022),
                    B.At(X+.12,Y+.30,H-.69),B.At(X+.08,Y-.30,H-.73),J==1 ? Fir:Cream);
            }
        }
        B.S.Layer=ECountyLayer::Base;
        if (ValleyLand::Crops) return; // keep the clothesline, replace vegetable proxies
        for (int32 I=0;I<14;++I)
        {
            const double Y=(I%7-3)*.71,X=I<7 ? -1.38:-.59,H=.48+.066*(I%4);
            for (int32 J=0;J<6;++J)
            {
                const double A=J*2.41+I;
                const FVector R(.39*FMath::Cos(A),.39*FMath::Sin(A),0.),V(-R.Y*.44,R.X*.44,0.);
                const FVector K=B.At(X,Y,H*.83)+R*.57;
                const FLinearColor Green(.101f,.186f,.037f);
                B.S.Tri(B.At(X,Y,-.15),K-V,K+V,Green);
                B.S.Tri(K-V,K+V,B.At(X,Y,H*.54)+R,Green*1.24f);
            }
            B.S.Rod(B.At(X,Y,-.12),B.At(X,Y,H),.017,Fir);
            B.S.Cylinder(B.At(X,Y,H),.091,.128,I%3 ? Ember:Cream);
        }
    }

    static void Build(const FSite& B,int32 Kind,uint32 Seed)
    {
        TGuardValue<ECountyLayer> Finish(B.S.Layer,ECountyLayer::Base);
        TGuardValue<bool> Shadow(B.S.bCastLandscapeShadows,true);
        if(Kind>=1 && Kind<=3) Shed(B,Kind,Seed);
        else if(Kind==4) Grain(B,Seed);
        else if(Kind==5) Tank(B);
        else if(Kind==6) Mail(B,Seed);
        else if(Kind==7) Garden(B,Seed);
    }
}
