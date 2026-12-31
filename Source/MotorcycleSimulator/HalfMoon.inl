// Private Expansion 03 editor game. The road, markers and vegetation stay in
// the surveyed district. Only the two small H8 components remain resident.
namespace HalfMoon
{
    static void Place(FFlintScene& S)
    {
        const TCHAR* Args=FCommandLine::Get();
        if (!FApp::IsGame() || GIsEditor || !FParse::Param(Args,TEXT("Expansion03")) ||
            FParse::Param(Args,TEXT("NoHalfMoon"))) return;

        // Source E/N (5868,-4176) metres. UE south is positive Y. A02 already
        // reflects the mesh axes, so identity yaw puts the lit face west.
        constexpr double X=5868.,Y=4176.;
        FireTowerData::Hit Ground;
        if (!FireTower::Data().Query(X,Y,Ground) || !FMath::IsFinite(Ground.Z) ||
            FMath::Abs(Ground.Z-261.426)>.25)
        {
            UE_LOG(LogTemp,Warning,TEXT("HalfMoon H8 missing or changed grade"));
            return;
        }
        const bool Blade=!FParse::Param(Args,TEXT("NoHalfMoonBlade"));
        const FString Folder=TEXT("/Game/ASSET01/FC_SG_001_r01/A02/");
        for (const TCHAR* Name:{TEXT("T_Base"),TEXT("T_Normal"),TEXT("T_RME"),TEXT("M_Finish"),TEXT("SM_Sign"),TEXT("SM_Blade")})
        {
            if (!Blade && FCString::Strcmp(Name,TEXT("SM_Blade"))==0) continue;
            if (!FPackageName::DoesPackageExist(Folder+Name))
            {
                UE_LOG(LogTemp,Display,TEXT("HalfMoon H8 inactive, missing %s"),Name);
                return;
            }
        }
        auto Load=[&Folder](const FString& Name,int32 Triangles)->UStaticMesh*
        {
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,*(Folder+Name+TEXT(".")+Name));
            if (!Mesh || !Mesh->GetNumLODs() || Mesh->GetNumTriangles(0)!=Triangles ||
                Mesh->GetStaticMaterials().Num()!=1 ||
                GetPathNameSafe(Mesh->GetMaterial(0))!=Folder+TEXT("M_Finish.M_Finish")) return nullptr;
            return Mesh;
        };
        auto* Sign=Load(TEXT("SM_Sign"),6309);
        auto* Arm=Blade ? Load(TEXT("SM_Blade"),1096) : nullptr;
        if (!Sign || (Blade && !Arm))
        {
            UE_LOG(LogTemp,Warning,TEXT("HalfMoon H8 invalid A02 mesh or binding"));
            return;
        }
        const FVector Origin(X,Y,Ground.Z);
        auto Mount=[&](UStaticMesh* Mesh)
        {
            auto* Part=S.Impl.Part<UStaticMeshComponent>();
            Part->SetStaticMesh(Mesh);
            Part->SetRelativeLocation(Origin*100.);
            Part->SetCullDistance(85000.f);
            Part->ComponentTags.Add(TEXT("HalfMoonH8"));
            Part->RegisterComponent();
            UE_LOG(LogTemp,Display,TEXT("HalfMoon H8 mesh=%s atM=%s material=%s registered=%d"),
                *GetPathNameSafe(Mesh),*Origin.ToString(),*GetPathNameSafe(Part->GetMaterial(0)),int32(Part->IsRegistered()));
            return Part;
        };
        auto* Post=Mount(Sign);
        if (Arm) Mount(Arm);
        S.Owner().Tags.AddUnique(TEXT("HalfMoonH8"));
        // Only the post and footing are reachable. Keep the surrounding field
        // open and out of wheel queries, including below the optional blade.
        S.Obstacle(Origin+FVector(0.,0.,.07),FVector(.76,.76,.30),0.,ECountyLayer::Concrete);
        S.Obstacle(Origin+FVector(0.,0.,3.5),FVector(.26,.26,7.),0.,ECountyLayer::Metal);
        auto* Face=Post->CreateDynamicMaterialInstance(0);
        if (!Face) return;
        const bool Survey=FParse::Param(Args,TEXT("CountyTest"));
        FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Post,
            [Face,Post,Survey,Last=-1,Checked=false](UWorld* World,ELevelTick,float) mutable
        {
            if (World!=Post->GetWorld()) return;
            const int32 Level=FMath::RoundToInt(255.f*FMath::SmoothStep(.1f,1.f,CountyClock::Darkness(World)));
            if (Last!=Level)
            {
                Last=Level;
                Face->SetScalarParameterValue(TEXT("AmberStrength"),Level*(3.f/255.f));
                if (Survey) UE_LOG(LogTemp,Display,TEXT("HalfMoon H8 amber=%.3f"),Level*(3.f/255.f));
            }
            if (Survey && !Checked && World->GetFirstPlayerController())
            {
                Checked=true;
                const FVector P=Post->GetComponentLocation();
                auto Hit=[&](double Offset)
                {
                    const FVector Mid=P+FVector(0.,Offset,86.);
                    FHitResult Out;
                    return World->LineTraceSingleByChannel(Out,Mid-FVector(120.,0.,0.),Mid+FVector(120.,0.,0.),ECC_Pawn)
                        ? Out.Distance : -1.f;
                };
                UE_LOG(LogTemp,Display,TEXT("HalfMoon H8 postCm=%.2f besideCm=%.2f"),Hit(0.),Hit(-150.));
            }
        });
    }
}
