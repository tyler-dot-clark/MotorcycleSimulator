// Private to SaddleScene, after MapCPlaces. The caller owns the address,
// terrain sample and access. Negative local X faces the entrance.
namespace LivingHomes
{
    using MapCPlaces::FSite;
    static constexpr auto Timber=ECountyLayer::Wood, Masonry=ECountyLayer::Brick, Tin=ECountyLayer::Metal;

    // Four pitched faces and a capped ridge. Shorten the hips on narrow lots.
    static void Hip(const FSite& B,double D,double W,double H,double Rise,FLinearColor Roof,FLinearColor Trim)
    {
        TGuardValue<ECountyLayer> Paint(B.S.Layer,Tin);
        TGuardValue<bool> Cast(B.S.bCastLandscapeShadows,true);
        const double X=D+.38,Y=W+.38,Z=H-.08,Peak=H+Rise;
        const double Ridge=FMath::Max(W-D,W*.26);
        for (double Side:{-1.,1.})
        {
            const FVector End=B.At(0.,Side*Ridge,Peak);
            B.S.Quad(B.At(Side*X,-Side*Y,Z),B.At(Side*X,Side*Y,Z),End,B.At(0.,-Side*Ridge,Peak),Roof);
            B.S.Tri(B.At(Side*X,Side*Y,Z),B.At(-Side*X,Side*Y,Z),End,Roof);
            for (double Corner:{-X,X})
                B.S.Beam(B.At(Corner,Side*Y,Z),End,.145,.076,Roof);
            B.Box(Side*(X-.05),0.,Z-.065,{.12,2.*Y,.17},Trim,Timber);
            B.Box(0.,Side*(Y-.05),Z-.065,{2.*X-.23,.12,.17},Trim,Timber);
        }
        B.Box(0.,0.,Peak,{.19,2.*Ridge,.105},Roof,Tin);
    }

    static void House(const FSite& B,double D,double W,uint32 Seed)
    {
        // Separate bits keep refinishing the trim independent of roof and lights.
        const bool Narrow=W<4.9;
        const uint32 Style=Narrow ? 1u : Seed%5;
        const bool Farm=Style==0, Bungalow=Style==1, Rambler=Style==2, Later=Style==3;
        const bool Old=Farm || Bungalow;
        const double Hand=(Seed&16u) ? 1.:-1.;
        const double Floor=Old ? .46 : Later ? .29:.22;
        const double Eave=Floor+(Old ? 3.06 : Later ? 3.12:2.76);
        const double Rise=FMath::Min(Old ? 2.58:1.94,(Bungalow ? W:D)*(Old ? .49:Later ? .44:.30));
        static const FLinearColor Siding[]={
            {.76f,.73f,.61f},{.42f,.49f,.45f},{.25f,.34f,.38f},{.67f,.56f,.38f},{.54f,.58f,.57f}};
        static const FLinearColor Brick[]={{.38f,.134f,.075f},{.34f,.195f,.13f},{.50f,.32f,.19f}};
        static const FLinearColor Accent[]={{.025f,.09f,.083f},{.08f,.116f,.151f},{.27f,.05f,.03f},{.12f,.082f,.053f}};
        const FLinearColor Clay=Brick[(Seed>>9)%3], Boards=Siding[(Seed>>5)%5], Door=Accent[(Seed>>12)%4];
        const FLinearColor Trim=(Seed&256u) ? FLinearColor(.79f,.76f,.655f):FLinearColor(.65f,.62f,.535f);
        const FLinearColor Roof=Farm ? ((Seed&2048u) ? MapCPlaces::Fir:MapCPlaces::Zinc) :
            ((Seed&32768u) ? FLinearColor(.12f,.091f,.074f):MapCPlaces::Slate);
        const bool BrickFace=Rambler || (Later && (Seed&16384u));
        const auto WallLayer=BrickFace ? Masonry:Timber;
        const auto Wall=BrickFace ? Clay:Boards;
        const FLinearColor Foundation=Old ? Clay:FLinearColor(.27f,.254f,.22f);
        const double Face=-D;
        B.Box(0.,0.,(Eave+Floor)*.5,{2.*D,2.*W,Eave-Floor},Wall,WallLayer,true);
        B.Box(0.,0.,Floor*.5-.65,{2.*D+.055,2.*W+.055,Floor+1.30},Foundation,
            Old ? Masonry:ECountyLayer::Concrete,true);
        if (Rambler) Hip(B,D,W,Eave,Rise,Roof,Trim);
        else if (Bungalow)
        {
            MapCPlaces::FarmRoof({B.S,B.P,B.R,-B.T},W,D,Eave,Rise,Roof,Boards);
            B.Box(Face-.06,0.,Eave,{.12,2.*W,.16},Trim,Timber);
        }
        else MapCPlaces::FarmRoof(B,D,W,Eave,Rise,Roof,Trim);

        // A shaded door and a back service door. Windows on the side walls
        // are framed as well so the house doesn't go blank on the return.
        const double Sill=Floor+.85, GlassZ=Sill+.705;
        const bool Lit=CountyFixtures::Enabled() && ((Seed>>17)%7)<3;
        auto Window=[&](const FSite& Frame,double Y,double Width,bool Shutters,bool Warm)
        {
            Frame.Box(-.043,Y,GlassZ,{.104,Width,1.53},Trim,Timber);
            Frame.Box(-.107,Y,GlassZ,{.037,Width-.16,1.37},MapCPlaces::Glass);
            if (Warm && Lit)
            {
                const CountyFixtures::FCircuit Room(B.S,{.166f,.078f,.029f},.077f+.036f*float((Seed>>21)%6));
                Room.Panel(Frame.At(-.133,Y,GlassZ),{.01,Width-.17,1.36},Frame.T.Rotation().Yaw);
            }
            Frame.Box(-.15,Y,GlassZ+.08,{.035,Width-.13,.064},Trim,Timber);
            for (double Side:{-1.,1.})
            {
                if (Width>1.70)
                    Frame.Box(-.147,Y+Side*Width*.212,GlassZ,{.048,.074,1.4},Trim,Timber);
                if (Shutters)
                    Frame.Box(-.067,Y+Side*(Width*.5+.194),GlassZ,{.11,.343,1.52},Door,Timber);
            }
        };
        const FSite Front{B.S,B.At(Face,0.,0.),B.T,B.R},Back{B.S,B.At(D,0.,0.),-B.T,-B.R};
        for (double Side:{-1.,1.})
        {
            const bool Wide=W>=6.3 && !Rambler;
            const bool Picture=Rambler && Side==Hand;
            Window(Front,Side*W*(Wide ? .35:.55),Picture ? 2.82 : Wide ? 1.24:1.66,
                !Picture && (Farm || Rambler),Side==Hand);
            if (Wide) Window(Front,Side*W*.768,1.28,Farm,false);
            Window(Back,Side*W*.57,Side==Hand ? 1.81:1.23,false,false);
            const FSite End{B.S,B.At(0.,W*Side,0.),-Side*B.R,Side*B.T};
            Window(End,-.49*D*Side,1.19,false,false);
            if (D>3.45) Window(End,.48*D*Side,1.32,false,false);
            for (double X:{Face,D})
                if (!BrickFace) B.Box(X,Side*W,(Floor+Eave)*.5,{.125,.125,Eave-Floor},Trim,Timber);
        }
        Back.Box(-.069,0.,Floor+1.064,{.16,1.03,2.128},Trim,Timber);
        Back.Box(-.162,0.,Floor+1.56,{.04,.76,.79},MapCPlaces::Glass);
        Front.Box(-.057,0.,Floor+1.16,{.14,1.29,2.32},Trim,Timber);
        Front.Box(-.14,0.,Floor+1.11,{.082,1.08,2.22},Door,Timber);
        Front.Box(-.193,0.,Floor+1.68,{.034,.84,Old ? .85:.47},MapCPlaces::Glass);
        Front.Box(-.217,.42,Floor+.99,{.047,.072,.176},MapCPlaces::Zinc,Tin);

        // Keep the central approach free. The porch and both treads together
        // fit the 2.20 m entrance reservation made by the access generator.
        const double Porch=Farm ? W-.39 : Bungalow ? W*.63:Later ? 1.77:1.39;
        const double Deck=Old ? 1.6 : Later ? 1.75:1.24;
        Front.Box(-Deck*.5,0.,Floor*.5-.22,{Deck,2.*Porch,Floor+.44},Foundation,
            Old ? Masonry:ECountyLayer::Concrete,true);
        Front.Box(-Deck*.5,0.,Floor-.022,{Deck+.06,2.*Porch+.04,.068},Old ? MapCPlaces::Pine:Trim);
        for (int32 J=0;J<(Old ? 2:1);++J)
        {
            const double Top=Floor-(J+1)*(Old ? .15:.13);
            Front.Box(-Deck-.16-.28*J,0.,Top-.23,{.28,1.77,.46},MapCPlaces::Zinc,ECountyLayer::Concrete,true);
        }
        const double Header=Floor+(Old ? 2.61:2.46);
        const double Post=-Deck+.157;
        for (double Side:{-1.,1.})
        {
            const double Y=Side*(Porch-.22);
            Front.Box(Post,Y,(Header+Floor)*.5,{.17,.17,Header-Floor},Trim,Timber,true);
            if (Bungalow || Later)
            {
                Front.Box(Post,Y,Floor+.43,{.46,.46,.86},Clay,Masonry,true);
                Front.Box(Post,Y,Floor+.897,{.51,.51,.075},Trim);
            }
            if (Farm)
            {
                Front.Box(Post,Side*1.25,(Header+Floor)*.5,{.146,.146,Header-Floor},Trim,Timber,true);
                for (double Z:{Floor+.19,Floor+.87})
                    Front.Box(Post,(Y+Side*1.25)*.5,Z,{.084,Porch-1.47,.094},Trim,Timber);
            }
        }
        if (Old)
        {
            // A pierced frieze and diagonal knees distinguish surviving porches.
            for (double End:{-1.,1.})
            {
                const double Edge=End*(Porch-.14);
                Front.S.Beam(Front.At(Post,Edge,Header-.73),Front.At(Post,Edge-End*.61,Header-.09),.084,.083,Trim);
                if (Farm)
                    for (int32 I=0;I<6;++I)
                        Front.Box(Post,Edge-End*(.18+.192*I),Header-.205,{.067,.064,.322},Trim,Timber);
            }
        }
        Front.Box(Post,0.,Header-.06,{.21,2.*Porch,.184},Trim,Timber);
        if (Bungalow || Later)
        {
            // The little projecting gable dies into the main roof.
            const FSite Canopy{B.S,Front.At(Post*.5+.25,0.,0.),B.R,-B.T};
            MapCPlaces::FarmRoof(Canopy,Porch,-Post*.5+.25,Header,Porch*(Later ? .58:.28),Roof,Trim);
            Front.Box(Post-.032,0.,Header+.27,{.087,.76,.33},Door,Timber);
        }
        else
        {
            TGuardValue<ECountyLayer> Finish(B.S.Layer,Tin);
            B.S.Beam(Front.At(.035,0.,Header+.32),Front.At(-Deck-.17,0.,Header-.016),Porch*2.+.32,.119,Roof);
        }
        if (Old && (Seed&65536u))
        {
            const double Top=Eave+Rise+.61;
            const double Y=Bungalow ? W*.59:W-.5;
            B.Box(.24,Hand*Y,(Top+Eave)*.5,{.91,.73,Top-Eave+.19},Clay,Masonry);
            B.Box(.24,Hand*Y,Top+.105,{1.06,.85,.14},MapCPlaces::Slate,Tin);
        }
    }
}
