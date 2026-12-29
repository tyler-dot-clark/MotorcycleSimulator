// Private to SaddleScene. GIS authoring clips each stripe to the real terrain faces.
// The signed contact pages already own pavement and gravel. Paint never carries tyres.
namespace RoadsLot
{
    static void ParkingSign(const MapCPlaces::FSite& Site, bool Van)
    {
        const FLinearColor White(.90f,.91f,.88f), Blue(.012f,.068f,.30f);
        const auto Metal=ECountyLayer::Metal;
        Site.Box(0,0,1.16,{.065,.064,2.38},MapCPlaces::Zinc,Metal,true);
        TGuardValue<bool> Sheet(Site.S.Impl.bSignSheet,true);
        Site.Box(-.056,0,2.04,{.033,.52,.65},White,Metal);
        Site.Box(-.076,0,2.04,{.01,.483,.614},Blue);
        Site.Letter(-.092,0,2.275,.056,TEXT("RESERVED"),White);
        Site.Letter(-.092,0,1.803,.062,TEXT("PARKING"),White);
        if (Van)
        {
            Site.Box(-.055,0,1.61,{.036,.61,.147},White,Metal);
            Site.Letter(-.084,0,1.61,.055,TEXT("VAN ACCESSIBLE"),Blue);
        }
        // White wheelchair symbol on blue. Build in the sign plane for both beams.
        auto Dot=[&](double Y,double Z){return Site.At(-.086,Y,2.04+Z);};
        auto Stroke=[&](double Y,double Z,double U,double V,double Width)
        {
            const double Scale=Width*.5/FMath::Sqrt(FMath::Square(U-Y)+FMath::Square(V-Z));
            const auto D=Site.R*((V-Z)*Scale)-FVector::UpVector*((U-Y)*Scale);
            Site.S.Quad(Dot(Y,Z)-D,Dot(Y,Z)+D,Dot(U,V)+D,Dot(U,V)-D,White);
        };
        for (int32 I=0;I<16;++I)
        {
            const double A=I*UE_DOUBLE_PI/8.,B=(I+1)*UE_DOUBLE_PI/8.;
            Site.S.Tri(Dot(-.067,.151),Dot(-.067+.035*FMath::Cos(A),.151+.035*FMath::Sin(A)),
                Dot(-.067+.035*FMath::Cos(B),.151+.035*FMath::Sin(B)),White);
            if (I>=5)
                Stroke(-.066+.105*FMath::Cos(A),-.059+.105*FMath::Sin(A),
                       -.066+.105*FMath::Cos(B),-.059+.105*FMath::Sin(B),.025);
        }
        Stroke(-.064,.106,-.038,-.021,.034);
        Stroke(-.054,.059,.054,.059,.024);
        Stroke(-.051,-.018,.065,-.018,.032);
        Stroke(.051,-.009,.115,-.137,.03);
        Stroke(.102,-.134,.172,-.112,.022);
    }

    static void Build(FFlintScene& S)
    {
        TArray<FString> Lines;
        if (!FFileHelper::LoadFileToStringArray(Lines,*(Saddle::Directory()/TEXT("RoadsLot.txt"))) || Lines.IsEmpty())
        {
            UE_LOG(LogTemp,Error,TEXT("Roads01 missing parking layout"));
            return;
        }
        TGuardValue<ECountyLayer> Paint(S.Layer,ECountyLayer::Base);
        TGuardValue<bool> Shadows(S.bCastLandscapeShadows,false);
        int32 Signs=0,Markings=0,Walk=0;
        for (const auto& Line:Lines)
        {
            TArray<FString> Parts;
            const int32 Count=Line.ParseIntoArrayWS(Parts);
            auto N=[&](int32 J){return FCString::Atod(*Parts[J]);};
            if (Count==10 && (Parts[0]==TEXT("P") || Parts[0]==TEXT("W")))
            {
                const bool Foot=Parts[0]==TEXT("W");
                const auto At=[&](int32 J){return FVector(N(J),N(J+1),N(J+2)+(Foot?.008:.005));};
                const FVector A=At(1),B=At(4),C=At(7);
                const float Wear=float(.91+.07*FMath::Sin(A.X*1.12+A.Y*.7));
                S.Tri(A,B,C,(Foot ? FLinearColor(.32f,.307f,.28f):FLinearColor(.78f,.761f,.689f))*Wear);
                if (Foot) ++Walk;
                else ++Markings;
            }
            else if (Count==6 && (Parts[0]==TEXT("A") || Parts[0]==TEXT("V")))
            {
                const FVector Into(N(4),N(5),0.);
                ParkingSign({S,FVector(N(1),N(2),N(3)),Into,FVector::CrossProduct(FVector::UpVector,Into)},Parts[0]==TEXT("V"));
                ++Signs;
            }
            else
            {
                UE_LOG(LogTemp,Error,TEXT("Roads01 malformed parking layout"));
                return;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Roads01 lot paint=%d walk=%d signs=%d"),Markings,Walk,Signs);
    }
}
