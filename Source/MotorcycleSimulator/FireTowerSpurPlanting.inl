#pragma once
#include "FireTowerM6Flora.inl"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
// M5 planting pass. The original RNG and nursery indices drive species
// selection on the rest of the mountain. Trim before creating any render,
// canopy, brush or trunk instances so a removed tree leaves no collider.
namespace FireTowerBridge
{
    inline double OriginalPlanting(double X,double Y,const FireTowerData::Hit& H)
    {
        if (H.Road!=FireTowerData::WO) return FireTower::PlantingUp(H);
        // Discarded plan triangles store only a planting weight in Z.
        // They never participate in elevation queries or support.
        const auto& Faces=FireTower::PlantFaces();
        for (int32 I=0;I+2<Faces.Num();I+=3)
        {
            const FVector& A=Faces[I];
            const FVector& B=Faces[I+1];
            const FVector& C=Faces[I+2];
            const double U=(B.X-A.X)*(Y-A.Y)-(B.Y-A.Y)*(X-A.X);
            const double V=(C.X-B.X)*(Y-B.Y)-(C.Y-B.Y)*(X-B.X);
            const double W=(A.X-C.X)*(Y-C.Y)-(A.Y-C.Y)*(X-C.X);
            if ((U>=0. && V>=0. && W>=0.) || (U<=0. && V<=0. && W<=0.)) return A.Z;
        }
        return 0.;
    }

    inline void PlantSpur(FFlintScene& S,const FireTowerData::Mesh& Data)
    {
        const auto& Spur=FireTower::Spur();
        const auto& End=Spur.Samples.back();
        const auto& Start=Spur.Samples.front();
        const FVector Hub(End.X,End.Y,End.Z);
        const FVector Entry(Start.X,Start.Y,Start.Z);
        const auto* Clearing=FireTower::Features().FindByPredicate([](const FireTower::FFeature& F)
            { return F.Type==TEXT("clearing"); });
        auto Open=[&](FVector P,double Height)
        {
            if (FVector::DistSquared2D(P,Entry)<FMath::Square(Height>6. ? 22. : 13.)) return true;
            if (FVector::DistSquared2D(P,Hub)>150.*150.) return false;
            if (Clearing)
            {
                const auto& Ring=Clearing->Points;
                bool Inside=false;
                for (int32 I=0,J=Ring.Num()-1;I<Ring.Num();J=I++)
                {
                    const FVector& A=Ring[I]; const FVector& B=Ring[J];
                    if ((A.Y>P.Y)!=(B.Y>P.Y) && P.X<(B.X-A.X)*(P.Y-A.Y)/(B.Y-A.Y)+A.X)
                        Inside=!Inside;
                }
                if (Inside) return true;
            }
            // Leave lower canopy in the hollow. Frame the west-facing view
            // by selectively thinning taller crowns above the sightline.
            const FVector V=P-Hub;
            const double Ahead=End.TX*V.X+End.TY*V.Y;
            const double Across=End.TX*V.Y-End.TY*V.X;
            return Height>1. && Ahead>0. && FMath::Abs(Across-Ahead*.12)<10.+Ahead*.56 &&
                   V.Z+Height>1.-.052*Ahead;
        };

        TArray<int32> Vacated;
        FireTowerData::Hit H;
        int32 RemovedTrees=0;
        for (int32 I=0;I<S.Hedgerow.Num();++I)
        {
            const FVector P=S.Hedgerow[I].GetLocation();
            const double Height=S.Hedgerow[I].GetScale3D().Z;
            if (Open(P,Height) || !Data.Query(P.X,P.Y,H) || H.Road==FireTowerData::WO)
            {
                Vacated.Add(I);
                RemovedTrees+=Height>6.;
            }
        }
        // Reuse removed slots for new verge roots to keep the sequence
        // of plant variants on the unmodified mountain unchanged.
        const int32 Removed=Vacated.Num();
        int32 Added=0;
        const bool bEdit=FireTower::M6();
        const bool bRecord=!bEdit && FParse::Param(FCommandLine::Get(),TEXT("FireTowerM6Scenery")) &&
            FParse::Param(FCommandLine::Get(),TEXT("CountyTest"));
        TArray<FireTowerFlora::FRecipe> Recipes;
        auto& Plan=FireTowerFlora::Nursery();
        Plan.Clear();
        if (bEdit)
        {
            if (!FireTowerFlora::Read(Recipes))
            {
                UE_LOG(LogTemp,Error,TEXT("FireTowerM6 invalid planting recipe"));
                FPlatformMisc::RequestExit(false);
                return;
            }
            for (int32 I=0;I<S.Hedgerow.Num();++I) Plan.Species.Add(I);
        }
        auto Place=[&](const FTransform& Plant,int32 Key)
        {
            const int32 Slot=Vacated.IsEmpty() ? S.Hedgerow.Add(Plant) : Vacated.Pop(EAllowShrinking::No);
            S.Hedgerow[Slot]=Plant;
            if (bEdit)
            {
                if (Slot==Plan.Species.Num()) Plan.Species.Add(Key);
                else Plan.Species[Slot]=Key;
            }
            ++Added;
            return Slot;
        };
        if (bEdit)
        {
            // D drew size and angle only after surface acceptance. Replaying
            // the approved draws by physical section isolates a local edit
            // from both the rest of this side and the entire opposite side.
            for (const auto& R : Recipes)
            {
                double X,Y;
                if (R.Slot<0. || !FireTowerFlora::Anchor(Spur,R,X,Y) ||
                    !Data.Query(X,Y,H) || H.Kind!=0 || H.Role!=FireTowerData::Bank || H.NZ<.84) continue;
                const bool Shrub=R.Size>=1.;
                const FVector Root(X,Y,H.Z-(Shrub ? .14 : .045));
                if (Shrub && Open(Root,2.)) continue;
                const auto Rotation=FRotationMatrix::MakeFromZX(Shrub ? FVector::UpVector : FVector(H.NX,H.NY,H.NZ),
                    FVector(std::cos(R.Angle),std::sin(R.Angle),0.)).Rotator();
                Place(FTransform(Rotation,Root,FVector(R.Size)),int32(R.Slot));
            }
        }
        else
        {
            FRandomStream Seed(21871);
            for (int32 Side:{-1,1})
            for (double D=8.;D<End.S;D+=.73)
            {
                const auto P=Spur.At(D);
                const double Patch=.22*std::cos(.113*D+Side)+.12*std::cos(.51*D);
                for (int32 Band=0;Band<4;++Band)
                {
                    const bool Shrub=Band==3;
                    if (Seed.FRand()>(Shrub ? .29 : .66)+Patch) continue;
                    const double Lateral=Side*(5.21+1.41*Band+Seed.FRandRange(0.f,1.39f));
                    const double X=P.X-P.TY*Lateral,Y=P.Y+P.TX*Lateral;
                    if (!Data.Query(X,Y,H) || H.Kind!=0 || H.Role!=FireTowerData::Bank || H.NZ<.84) continue;
                    const FVector Root(X,Y,H.Z-(Shrub ? .14 : .045));
                    if (Shrub && Open(Root,2.)) continue;
                    const double Angle=Seed.FRandRange(0.f,6.283f);
                    const auto Rotation=FRotationMatrix::MakeFromZX(Shrub ? FVector::UpVector : FVector(H.NX,H.NY,H.NZ),
                        FVector(std::cos(Angle),std::sin(Angle),0.)).Rotator();
                    const double Size=Shrub ? Seed.FRandRange(1.36f,2.78f) : Seed.FRandRange(.38f,.91f);
                    const FTransform Plant(Rotation,Root,FVector(Size));
                    const int32 Slot=Place(Plant,INDEX_NONE);
                    if (bRecord) Recipes.Add(FireTowerFlora::FRecipe{double(Slot),P.X,P.Y,P.TX,P.TY,D,Lateral,Angle,Size});
                }
            }
            if (bRecord)
            {
                for (const auto& P : Spur.Samples)
                    Recipes.Add(FireTowerFlora::FRecipe{-1.,P.X,P.Y,0.,0.,0.,0.,0.,0.});
                const int32 Length=Recipes.Num()*int32(sizeof(FireTowerFlora::FRecipe));
                const auto* Bytes=reinterpret_cast<const uint8*>(Recipes.GetData());
                const FString Path=FPaths::ProjectSavedDir()/TEXT("TowerM6Seed.bin");
                if (!FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(Bytes,Length),*Path))
                    UE_LOG(LogTemp,Error,TEXT("FireTowerM6 cannot record D planting recipe"));
            }
        }
        for (int32 I=Vacated.Num()-1;I>=0;--I)
        {
            S.Hedgerow.RemoveAt(Vacated[I]);
            if (bEdit) Plan.Species.RemoveAt(Vacated[I]);
        }
        UE_LOG(LogTemp,Display,TEXT("FireTowerM5 forest trimmed=%d trees=%d newVerge=%d viewOpening=%d"),
            Removed,RemovedTrees,Added,int32(Clearing!=nullptr));
    }
}
