// Included by SaddleScene, once the compatible Roads 01 layers have been validated.
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "LivingHomes.inl"
#include "LivingOutbuildings.inl"
#include "LivingRows.inl"
#endif

namespace LivingCountyArt
{
    static void Tint(FVector A,FLinearColor& Color,double Variation)
    {
        const uint8 Kind=Saddle::LivingUse(A.X,A.Y);
        if (!Kind) return;
        const FLinearColor Tints[]={{0,0,0},{.084f,.158f,.032f},{.072f,.142f,.031f},{.30f,.182f,.074f},
            {.264f,.228f,.075f},{.14f,.202f,.056f},{.21f,.125f,.062f},{.165f,.193f,.066f},{.195f,.158f,.089f}};
        Color=FMath::Lerp(Color,Tints[Kind]*float(.78+.39*Variation),.72f);
    }

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    static void Service(const MapCPlaces::FSite& B,double Span)
    {
        using namespace MapCPlaces;
        const FVector Tap=B.At(-Span,0.,0.);
        FireTowerData::Hit Ground;
        if (!FireTower::Data().Query(Tap.X,Tap.Y,Ground)) return;
        const FVector End(Tap.X,Tap.Y,Ground.Z+4.85);
        const FLinearColor Wire(.038f,.035f,.031f),FirPole(.181f,.118f,.071f);
        TGuardValue<ECountyLayer> Finish(B.S.Layer,ECountyLayer::Wood);
        B.S.Cylinder(B.At(0.,0.,4.48),.145,9.48,FirPole,true);
        B.Box(0.,0.,8.94,{.17,1.18,.15},FirPole);
        B.S.Layer=ECountyLayer::Metal;
        for (double Side:{-1.,1.})
            B.S.Cylinder(B.At(0.,Side*.46,9.11),.078,.23,Glass);
        B.S.Cylinder(B.At(-.43,0.,7.45),.303,.96,Zinc);
        for (double Z:{7.02,7.88})
        {
            B.S.Cylinder(B.At(-.43,0.,Z),.336,.062,Slate);
            B.Box(-.2,0.,Z,{.41,.146,.09},Slate);
        }
        B.S.Rod(B.At(-.43,0.,7.97),B.At(0.,.46,9.19),.026,Wire);
        B.S.Rod(End-FVector(0,0,3.67),End,.045,Zinc);
        B.S.Box(End-FVector(0,0,3.32),{.27,.23,.49},Slate,B.T.Rotation().Yaw);
        const FVector Start=B.At(0.,0.,8.3);
        FVector A=Start;
        for (int32 I=1;I<=8;++I)
        {
            const double U=I/8.;
            const FVector Next=FMath::Lerp(Start,End,U)-FVector(0,0,.069*Span*U*(1.-U));
            B.S.Rod(A,Next,.019,Wire);
            A=Next;
        }
    }

    static void Gate(const MapCPlaces::FSite& B,uint32 Seed)
    {
        using namespace MapCPlaces;
        for (const double Side:{-1.,1.})
        {
            FVector Prior;
            for (int32 I=0;I<((Seed&2u) ? 5:3);++I)
            {
                FVector At=B.At(.35*I,Side*(3.85+I*2.45),0.);
                FireTowerData::Hit G;
                if (!FireTower::Data().Query(At.X,At.Y,G) || G.Kind || Saddle::OnPrivateDrive(At.X,At.Y)) break;
                At.Z=G.Z;
                const auto Wood=ECountyLayer::Wood;
                TGuardValue<ECountyLayer> Layer(B.S.Layer,Wood);
                const double W=I ? .115:.19;
                B.S.Box(At+FVector(0,0,.59),{W,W,1.44},Pine,B.T.Rotation().Yaw,true,Wood);
                if (I)
                {
                    for (double H:{.37,.73,1.07})
                        B.S.Beam(At+FVector(0,0,H),Prior+FVector(0,0,H),.06,.118,
                            (Seed&4u) ? FLinearColor(.33f,.268f,.186f):Pine,true,Wood);
                }
                else B.S.Box(At+FVector(0,0,1.29),{.202,.202,.054},Zinc,B.T.Rotation().Yaw);
                Prior=At;
            }
        }
    }
#endif

    static void Build(FFlintScene& S)
    {
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        using namespace MapCPlaces;
        const auto& Gravel=Saddle::LivingGravel();
        int32 Bad=0;
        {
            TGuardValue<ECountyLayer> Road(S.Layer,ECountyLayer::Gravel);
            TGuardValue<bool> Cast(S.bCastLandscapeShadows,false);
            const FVector Lift(0,0,.009);
            for (int32 I=0;I<Gravel.Num();I+=3)
            {
                const FVector* P=&Gravel[I];
                const FVector M=(P[0]+P[1]+P[2])/3.;
                if (!Saddle::OnPrivateDrive(M.X,M.Y)) ++Bad;
                const float Wear=float(.94+.055*FMath::Sin(.58*M.X+.31*M.Y));
                S.Tri(P[0]+Lift,P[1]+Lift,P[2]+Lift,FLinearColor(.214f,.166f,.116f)*Wear);
            }
        }
        int32 Count[13]{};
        UInstancedStaticMeshComponent* Hay=nullptr;
        UStaticMesh* Straw=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/ArtLab/Batch01/Meshes/SM_Bale.SM_Bale"));
        for (const auto& Part:Saddle::LivingParts())
        {
            FireTowerData::Hit Ground;
            if (!FireTower::Data().Query(Part.X,Part.Y,Ground)) {++Bad; continue;}
            const FVector T(-Part.DX,-Part.DY,0.);
            const FVector Side(-T.Y,T.X,0.);
            double Z=Ground.Z;
            if (Part.Kind==0)
            {
                for (double X:{-.46,.46})
                    for (double Y:{-.46,.46})
                    {
                        FireTowerData::Hit Corner;
                        FVector V=FVector(Part.X,Part.Y,Z)+T*(X*Part.D)+Side*(Y*Part.W);
                        if (FireTower::Data().Query(V.X,V.Y,Corner)) Z=FMath::Max(Z,double(Corner.Z)-.10);
                    }
            }
            const FSite B{S,FVector(Part.X,Part.Y,Z),T,Side};
            const int32 Kind=int32(Part.Kind);
            const uint32 Seed=uint32(Part.Seed);
            ++Count[Kind];
            if (!Kind) LivingHomes::House(B,.46*Part.D,.46*Part.W,Seed);
            else if (Kind==8)
            {
                const double H=1.42+.024*(Seed%9);
                if (!Straw || !Straw->GetMaterial(0)) {RiverBale(B,H); continue;}
                if (!Hay)
                {
                    Hay=S.Impl.Part<UInstancedStaticMeshComponent>();
                    Hay->SetStaticMesh(Straw);
                    Hay->SetCullDistances(27000,38000);
                }
                const FBox Bounds=Straw->GetBoundingBox();
                const FVector Scale=FVector(H*100.)/Bounds.GetSize();
                const FQuat Q=T.Rotation().Quaternion();
                const FVector Center=B.At(0,0,.461*H);
                Hay->AddInstance(FTransform(Q,Center*100.-Q.RotateVector(Bounds.GetCenter()*Scale),Scale));
                ++S.Impl.Instances;
                S.Obstacle(Center,{H,H*.90,H*.86},T.Rotation().Yaw,ECountyLayer::Wood);
            }
            else if (Kind==9) Gate(B,Seed);
            else if (Kind==10) Service(B,Part.W);
            else if (Kind!=11) LivingWorks::Build(B,Kind,Seed);
        }
        TArray<FVector4> Groups;
        Groups.Reserve(Saddle::LivingRowsData().Num());
        for (const auto& V:Saddle::LivingRowsData()) Groups.Emplace(V.X,V.Y,0.,V.Z);
        LivingRows::Build(S,Groups);
        UE_LOG(LogTemp,Display,TEXT("LivingCounty01 houses=%d barns=%d shops=%d garages=%d bins=%d tanks=%d mail=%d gardens=%d bales=%d gates=%d services=%d shelterTrees=%d bad=%d mesh=%s material=%s"),
            Count[0],Count[1],Count[2],Count[3],Count[4],Count[5],Count[6],Count[7],Count[8],Count[9],Count[10],Count[11],Bad,
            *GetPathNameSafe(Straw),*GetPathNameSafe(Hay ? Hay->GetMaterial(0):nullptr));
        if (Bad) UE_LOG(LogTemp,Error,TEXT("LivingCounty01 unresolved contact/placement"));
#endif
    }
}
