// Dimensions and addresses from Settlements, local X into the lot.
// This is a distant navigation cue from both roads, not a navigation pin.
namespace ExpansionParish
{
    using namespace MapCPlaces;
    static void Sanctuary(const FSite& B,double D,double W)
    {
        const auto Brick=ECountyLayer::Brick,Wood=ECountyLayer::Wood,Metal=ECountyLayer::Metal;
        const FLinearColor Paint(.86f,.835f,.75f),Red(.33f,.095f,.055f),Bronze(.14f,.098f,.07f);
        const double E=5.35,H=E+.54*W;
        B.Box(0,0,2.14,{2*D,2*W,6.4},Red,Brick,true);
        B.Box(0,0,.38,{2*D+.16,2*W+.16,.18},Zinc);
        for (double Sign:{-1.,1.})
        {
            const double Y=Sign*W;
            TGuardValue<ECountyLayer> Finish(B.S.Layer,Metal);
            B.S.Beam(B.At(0,0,H),B.At(0,Y+Sign*.55,E-.3),2*D+1.2,.17,Slate);
            B.Box(0,Y+.48*Sign,E-.38,{2*D+1.25,.18,.25},Paint,Wood);
            B.Box(Sign*D,0,E-.1,{.27,2*W+.74,.27},Paint,Wood);
            for (int I=-24;I<=24;++I)
            {
                const double Z=.54*W*(1.-FMath::Abs(I)/24.6);
                B.Box(Sign*D,W*I/24.6,E+Z*.5,{.18,2*W/49.+.01,Z},Paint,Wood);
            }
            for (int I=-3;I<=3;++I)
            {
                const double X=I*D/3.78;
                B.Box(X,Y+Sign*.05,2.87,{1.39,.18,3.45},Paint,Wood);
                B.Box(X,Y+Sign*.15,2.87,{1.14,.09,3.13},Glass);
                B.Box(X,Y+Sign*.208,2.87,{.065,.048,3.15},Cream);
                for (double Z:{2.31,3.39}) B.Box(X,Y+Sign*.208,Z,{1.14,.048,.07},Cream);
                B.Box(X,Y+Sign*.115,1.15,{1.52,.29,.115},Zinc);
            }
            for (double End:{-1.,1.})
                B.Box(End*(D-.27),Y+Sign*.09,2.47,{.105,.19,5.},Slate,Metal);
        }
        // Arriving from the creek the rider sees the chancel end first.
        // Pick up the side window proportions and set a dark timber cross
        // between two narrow lights against the brick.
        B.Box(D+.095,0,2.94,{.19,.25,3.72},Bronze,Wood);
        B.Box(D+.105,0,3.65,{.21,2.08,.24},Bronze,Wood);
        B.Box(D+.103,0,E+1.16,{.14,1.42,1.32},Paint,Wood);
        B.Box(D+.19,0,E+1.16,{.07,1.2,1.1},Slate,Metal);
        for (int I=-3; I<=3; ++I)
            B.Box(D+.245,0,E+1.16+.144*I,{.09,1.24,.064},Paint,Wood);
        for (double Side:{-1.,1.})
        {
            const double Y=W*.572*Side;
            B.Box(D+.058,Y,2.84,{.19,1.28,3.46},Paint,Wood);
            B.Box(D+.172,Y,2.84,{.07,1.06,3.19},Glass);
            B.Box(D+.23,Y,2.84,{.06,.068,3.19},Paint,Wood);
            for (double Z:{2.27,3.41}) B.Box(D+.23,Y,Z,{.06,1.08,.072},Paint,Wood);
            B.Box(D+.137,Y,1.1,{.35,1.47,.14},Zinc);
            B.Box(D+.08,W*.93*Side,2.82,{.17,.5,4.92},Red,Brick);
        }
        if (Saddle::LivingCounty())
        {
            // Pointed timber window heads beneath the eaves and a later
            // mechanical retrofit tucked against the chancel's brickwork.
            for (double Side:{-1.,1.})
            {
                for (int J=-3;J<=3;++J)
                {
                    const double X=J*D/3.78;
                    const FVector Peak=B.At(X,Side*(W+.16),4.99);
                    for (double End:{-1.,1.})
                    {
                        const FVector Foot=B.At(X+End*.68,Side*(W+.16),4.50);
                        TGuardValue<ECountyLayer> Trim(B.S.Layer,Wood);
                        B.S.Tri(Foot,Peak,B.At(X,Side*(W+.16),4.50),Glass);
                        B.S.Beam(Foot,Peak,.10,.117,Paint);
                    }
                }
                const double Y=Side*W*.765;
                B.Box(D+.123,Y,1.29,{.19,.38,1.64},Zinc,Metal);
                B.Box(D+.149,Y,1.95,{.22,.58,.53},Slate,Metal);
                for(int J=0;J<5;++J)
                    B.Box(D+.284,Y,1.765+J*.09,{.068,.55,.036},Zinc,Metal);
            }
        }
        // Recess the paired doors under a white colonnade.
        B.Box(-D-.19,0,1.78,{.42,3.72,3.5},Paint,Wood);
        B.Box(-D-1.72,0,.07,{3.5,10.,.8},Zinc,ECountyLayer::Concrete,true);
        for (int I=0;I<3;++I)
            B.Box(-D-3.64-.35*I,0,.18-.15*I,{.38,5.,.3},Zinc,ECountyLayer::Concrete,true);
        for (double Side:{-1.,1.})
        {
            B.Box(-D-.43,Side*.74,1.77,{.13,1.4,2.68},Bronze,Wood);
            B.Box(-D-.51,Side*.74,2.15,{.05,1.1,1.36},Glass);
            B.Box(-D-.55,Side*.28,1.63,{.06,.06,.38},Zinc,Metal);
            for (double Y:{2.3,4.37})
            {
                B.Box(-D-3.,Y*Side,2.59,{.38,.38,4.32},Paint,Wood,true);
                for (double Z:{.68,4.46}) B.Box(-D-3.,Y*Side,Z,{.53,.53,.41},Cream,Wood);
            }
        }
        B.Box(-D-1.79,0,4.8,{3.86,10.38,.36},Slate,Metal);
        B.Box(-D-3.68,0,4.61,{.18,10.31,.59},Paint,Wood);
        B.Letter(-D-3.79,0,4.61,.315,TEXT("MILL CREEK FIRST BAPTIST"),Fir);
        const double X=-D+3.8;
        B.Box(X,0,H+.6,{3.4,3.4,3.8},Paint,Wood);
        for (double Z:{H+.36,H+2.44}) B.Box(X,0,Z,{3.72,3.72,.23},Paint,Wood);
        for (int I=0;I<4;++I)
        {
            const FVector Out=B.T.RotateAngleAxis(90.*I,FVector::UpVector);
            const FVector A=B.At(X,0,H+2.59)+Out*1.89;
            const FVector R=Out.RotateAngleAxis(90.,FVector::UpVector);
            TGuardValue<ECountyLayer> Tin(B.S.Layer,Metal);
            B.S.Tri(A-R*1.89,A+R*1.89,B.At(X,0,H+9.6),Slate);
            B.S.Box(B.At(X,0,H+1.36)+Out*1.71,{.07,1.65,1.57},Slate,Out.Rotation().Yaw);
            for (int J=0;J<7;++J)
                B.S.Box(B.At(X,0,H+.71+.21*J)+Out*1.77,{.1,1.71,.073},Zinc,Out.Rotation().Yaw);
        }
        B.Box(X,0,H+9.98,{.108,.108,1.96},Paint,Metal);
        B.Box(X,0,H+10.4,{.108,1.13,.105},Paint,Metal);
    }

    static void Build(FFlintScene& S)
    {
        if (!Saddle::Layer()) return;
        if (const auto* OneWay=Saddle::ByRoad(171))
        {
            // Marquee Lane, N138 to N139. Face incoming riders at each end.
            for (int32 End:{0,1})
            {
                const auto K=FireTower::Data().At(End ? OneWay->End-9. : OneWay->Begin+9.);
                const FVector Along=FVector(K.TX,K.TY,0.)*(End ? -1.:1.);
                const FVector Right(-Along.Y,Along.X,0.);
                FVector P=FVector(K.X,K.Y,K.Z)+Right*(OneWay->HalfWidth+1.7);
                FireTowerData::Hit Ground;
                if (!FireTower::Data().Query(P.X,P.Y,Ground)) continue;
                P.Z=Ground.Z;
                FSite Sign{S,P,Along,Right};
                Sign.Box(0,0,1.08,{.064,.068,2.16},Zinc,ECountyLayer::Metal);
                Sign.Box(-.06,0,1.92,{.07,1.67,.59},End ? FLinearColor(.49f,.013f,.012f):Slate,ECountyLayer::Metal);
                Sign.Letter(-.102,0,1.92,.128,End ? TEXT("DO NOT ENTER") : TEXT("ONE WAY"),Cream);
            }
        }
        TArray<FString> Rows;
        if (!FFileHelper::LoadFileToStringArray(Rows,*(Saddle::Directory()/TEXT("Parish.txt")))) return;
        int32 Homes=0;
        for (int32 I=0;I<Rows.Num();++I)
        {
            TArray<FString> Parts;
            if (Rows[I].ParseIntoArrayWS(Parts)!=7) { UE_LOG(LogTemp,Error,TEXT("Expansion parish malformed")); return; }
            auto N=[&](int32 J){return FCString::Atod(*Parts[J]);};
            const FVector Into=FVector(-N(3),-N(4),0.).GetSafeNormal();
            const FSite B{S,FVector(N(0),N(1),N(2)),Into,FVector::CrossProduct(FVector::UpVector,Into)};
            if (Into.IsNearlyZero() || N(5)<4 || N(6)<4 || N(5)>75 || N(6)>75) continue;
            if (!I) Sanctuary(B,N(6)*.47,N(5)*.47);
            else
            {
                if (Saddle::LivingCounty()) continue;
                ++Homes;
                const bool Older=N(5)<20. || N(6)<12.;
                if (N(5)>=15.8 && N(6)>=10.84) FarmHome(B,Older);
                else
                {
                    const double X=N(6)*.46,Y=N(5)*.46;
                    B.Box(0,0,1.,{2*X,2*Y,4.52},Homes%2 ? Cream:Zinc,ECountyLayer::Wood,true);
                    FarmRoof(B,X,Y,3.21,1.55,Slate,Cream);
                    B.Box(-X-.05,0,1.48,{.14,1.24,2.4},Fir,ECountyLayer::Wood);
                    for (double Side:{-1.,1.})
                    {
                        B.Box(-X-.08,Y*Side*.63,1.82,{.15,1.52,1.65},Cream);
                        B.Box(-X-.17,Y*Side*.63,1.82,{.06,1.3,1.43},Glass);
                        B.Box(-X-.21,Y*Side*.63,1.82,{.05,1.32,.06},Cream);
                        for (double Along:{-.44,.44})
                        {
                            const double U=X*Along,V=Side*Y;
                            B.Box(U,V+Side*.04,1.72,{1.26,.15,1.48},Cream);
                            B.Box(U,V+Side*.14,1.72,{1.09,.07,1.31},Glass);
                            B.Box(U,V+Side*.19,1.72,{1.09,.04,.068},Cream);
                            B.Box(U,V+Side*.145,1.,{1.32,.27,.09},Zinc);
                        }
                        B.Box(X+.062,Y*Side*.43,1.72,{.15,1.51,1.48},Cream);
                        B.Box(X+.164,Y*Side*.43,1.72,{.08,1.33,1.31},Glass);
                        B.Box(X+.216,Y*Side*.43,1.72,{.05,1.34,.068},Cream);
                    }
                }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("Expansion parish buildings=%d homes=%d"),Rows.Num(),Homes);
    }
}
