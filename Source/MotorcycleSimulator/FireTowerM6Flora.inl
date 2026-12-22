#pragma once
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT

// Editor-only handoff between the mountain planting and the existing county nursery.
// Use D's stable species keys even when a newly cut bank vacates a different set
// of tree slots. Physical instances and collision cores still use dense arrays.
namespace FireTowerFlora
{
    struct FPlan
    {
        TArray<int32> Species;
        TSet<FIntPoint> Detail;
        void Clear() { Species.Reset(); Detail.Reset(); }
    };

    inline FPlan& Nursery()
    {
        static FPlan Plan;
        return Plan;
    }

    inline FIntPoint DetailCell(double X,double Y)
    {
        return {FMath::FloorToInt32(X/45.),FMath::FloorToInt32(Y/45.)};
    }

    // Surface-independent placement recipe from the approved D pass.
    // No triangle, slope, height, material or collision is inherited from D.
    // A negative slot denotes one of the original 45 m species grid anchors.
    struct FRecipe
    {
        double Slot,X,Y,TX,TY,S,Lateral,Angle,Size;
    };
    static_assert(sizeof(FRecipe)==72);

    inline bool Read(TArray<FRecipe>& Recipes)
    {
        TArray<uint8> Bytes;
        if (!FireTower::ReadM6Seed(Bytes) || Bytes.IsEmpty() || Bytes.Num()%sizeof(FRecipe)) return false;
        Recipes.SetNumUninitialized(Bytes.Num()/sizeof(FRecipe));
        FMemory::Memcpy(Recipes.GetData(),Bytes.GetData(),Bytes.Num());
        bool bPlants=false;
        for (const FRecipe& R : Recipes)
        {
            if (!(FMath::Abs(R.X)<1.e6 && FMath::Abs(R.Y)<1.e6)) return false;
            if (R.Slot==-1.)
            {
                Nursery().Detail.Add(DetailCell(R.X,R.Y));
                continue;
            }
            if (!(R.Slot>=0. && R.Slot<1.e6 && R.Slot==int32(R.Slot) && R.S>0. && R.S<1.e6 &&
                FMath::Abs(R.TX*R.TX+R.TY*R.TY-1.)<1.e-5 && FMath::Abs(R.Lateral)<12. &&
                R.Angle>=0. && R.Angle<6.29 && R.Size>.3 && R.Size<3.)) return false;
            bPlants=true;
        }
        return bPlants && !Nursery().Detail.IsEmpty();
    }

    // Intersect the old transverse section with the new sketch. Unchanged
    // sections retain their exact world anchors even when stationing shifts.
    // A changed road still needs to pass the live bank and clearance tests.
    inline bool Anchor(const FireTowerData::Mesh& Spur,const FRecipe& R,double& X,double& Y)
    {
        auto At=Spur.At(R.S);
        if (At.X!=R.X || At.Y!=R.Y || At.TX!=R.TX || At.TY!=R.TY)
        {
            double Best=1.e12;
            const auto& Axis=Spur.Samples;
            for (size_t I=1;I<Axis.size();++I)
            {
                const auto& A=Axis[I-1];
                const auto& B=Axis[I];
                const double Along=(A.X-R.X)*R.TX+(A.Y-R.Y)*R.TY;
                const double Step=(B.X-A.X)*R.TX+(B.Y-A.Y)*R.TY;
                if (Step<=1.e-9 || Along>1.e-9 || Along+Step< -1.e-9) continue;
                const double T=FMath::Clamp(-Along/Step,0.,1.);
                const auto K=Spur.At(A.S+T*(B.S-A.S));
                const double Distance=FMath::Square(K.X-R.X)+FMath::Square(K.Y-R.Y);
                if (Distance<Best) { At=K; Best=Distance; }
            }
            if (Best==1.e12) return false;
            if (Best<1.e-10 && FMath::Abs(At.TX-R.TX)+FMath::Abs(At.TY-R.TY)<1.e-5)
            {
                At.X=R.X; At.Y=R.Y; At.TX=R.TX; At.TY=R.TY;
            }
        }
        X=At.X-At.TY*R.Lateral;
        Y=At.Y+At.TX*R.Lateral;
        return true;
    }
}
#endif
