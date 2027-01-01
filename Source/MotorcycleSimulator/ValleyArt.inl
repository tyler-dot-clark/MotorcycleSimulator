// Valley Life, private Development ride. transforms are UE metres, yaw degrees.
// The same persistent object IDs own the rendering, original suppression and collision.
namespace ValleyArt
{
    struct FPlace
    {
        FString Id,Path;
        GapArt::FFrame Frame;
        int32 Range=0;
        double Scale=1.;
        bool bMillWire=false;
        FVector Size() const { return bMillWire ? FVector(1.,Scale,1.) : FVector(Scale); }
    };
    struct FPlan
    {
        TSet<uint64> Omit;
        bool Replaced(uint32 Seed,int32 Role) const { return Omit.Contains((uint64(Seed)<<8)|uint64(Role)); }
    };
    static FPlan Build(FFlintScene& S)
    {
        FPlan Plan;
        ValleyLand::Farm=false;
        if (!ValleyLand::Enabled()) return Plan;
        TArray<FString> Rows;
        if (!FFileHelper::LoadFileToStringArray(Rows,*(Saddle::Directory()/TEXT("Valley.txt"))))
        {
            UE_LOG(LogTemp,Error,TEXT("ValleyLife missing schedule"));
            return {};
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("Miltown")))
        {
            TArray<FString> PostsToSeat;
            if (FFileHelper::LoadFileToStringArray(PostsToSeat,*(Saddle::Directory()/TEXT("MillPosts.txt"))))
            {
                TGuardValue<ECountyLayer> WoodLayer(S.Layer,ECountyLayer::Wood);
                for (const FString& Record:PostsToSeat)
                {
                    TArray<FString> Words;
                    if (Record.ParseIntoArrayWS(Words)!=5) continue;
                    const double Height=FCString::Atod(*Words[4]);
                    const FVector BasePost(FCString::Atod(*Words[0]),FCString::Atod(*Words[1]),FCString::Atod(*Words[2]));
                    S.Cylinder(BasePost+FVector(0,0,(Height-.2)*.5),FCString::Atod(*Words[3])*.5,Height+.2,
                        FLinearColor(.17f,.108f,.071f),true);
                }
            }
            for (const TCHAR* File : {TEXT("MillArt.txt"),TEXT("MillWoods.txt"),TEXT("TMArt.txt")})
            {
                if (FCString::Strcmp(File,TEXT("TMArt.txt"))==0 && !FParse::Param(FCommandLine::Get(),TEXT("TerraceMilk"))) continue;
                TArray<FString> Extra;
                if (!FFileHelper::LoadFileToStringArray(Extra,*(Saddle::Directory()/((FCString::Strcmp(File,TEXT("MillArt.txt"))==0 && FParse::Param(FCommandLine::Get(),TEXT("Circle02"))) ? (FParse::Param(FCommandLine::Get(),TEXT("Hemingway01")) ? (FParse::Param(FCommandLine::Get(),TEXT("Civic01")) ? (FParse::Param(FCommandLine::Get(),TEXT("Park01")) ? (FParse::Param(FCommandLine::Get(),TEXT("Town02")) ? TEXT("Town02/Art.txt") : TEXT("HR/ParkArt.txt")) : TEXT("HR/CivicArt.txt")) : TEXT("HR/Art.txt")) : TEXT("Circle02/MillArt.txt")) : File))))
                { UE_LOG(LogTemp,Warning,TEXT("Miltown missing schedule %s"),File); }
                else
                {
                    UE_LOG(LogTemp,Display,TEXT("Miltown %s rows=%d"),File,Extra.Num());
                    Rows.Append(MoveTemp(Extra));
                }
            }
        }
        TArray<FPlace> Places;
        TMap<FString,UStaticMesh*> Models;
        TMap<FString,TArray<TPair<FVector,FVector>>> Shapes;
        TSet<FString> Unique;
        bool Valid=true;
        for (const auto& Row:Rows)
        {
            TArray<FString> W;
            const int32 Count=Row.ParseIntoArrayWS(W);
            if (!Count) continue;
            auto Num=[&](int32 I){return FCString::Atod(*W[I]);};
            auto Vec=[&](int32 I){return FVector(Num(I),Num(I+1),Num(I+2));};
            if (Count==3 && W[0]==TEXT("replace"))
                Plan.Omit.Add((uint64(Num(1))<<8)|uint64(Num(2)));
            else if (Count==8 && W[0]==TEXT("box"))
                Shapes.FindOrAdd(W[1]).Emplace(Vec(2),Vec(5));
            else if (Count==9 && W[0]==TEXT("place") && W[2].StartsWith(TEXT("/Game/")) &&
                     !Unique.Contains(W[1]) && Num(8)>0 && Num(8)<2.)
            {
                Unique.Add(W[1]);
                auto& P=Places.AddDefaulted_GetRef();
                P.Id=W[1]; P.Path=W[2]; P.Frame={Vec(3),Num(6)}; P.Range=int32(Num(7)); P.Scale=Num(8);
                P.bMillWire=P.Id.Contains(TEXT("-edge-")) && P.Path.Contains(TEXT("/FC_FN_001_r01/"));
                if (Models.Contains(P.Path)) continue;
                auto* Model=LoadObject<UStaticMesh>(nullptr,*P.Path);
                if (!Model || !Model->GetMaterial(0) || Model->GetNumLODs()<1 || Model->GetNumTriangles(0)<1)
                {
                    UE_LOG(LogTemp,Error,TEXT("ValleyLife invalid %s"),*P.Path);
                    Valid=false;
                    continue;
                }
                Models.Add(P.Path,Model);
                for (int32 I=0;I<Model->GetStaticMaterials().Num();++I)
                    Valid=Valid && Model->GetMaterial(I)!=nullptr;
                UE_LOG(LogTemp,Display,TEXT("ValleyLife asset=%s triangles=%d lod=%d material=%s slots=%d"),
                    *P.Path,Model->GetNumTriangles(0),Model->GetNumLODs(),*GetPathNameSafe(Model->GetMaterial(0)),Model->GetStaticMaterials().Num());
            }
            else Valid=false;
        }
        if (!Valid || Places.Num()<80 || Plan.Omit.IsEmpty())
        {
            UE_LOG(LogTemp,Error,TEXT("ValleyLife rejected incomplete schedule"));
            return {};
        }
        TMap<FString,UInstancedStaticMeshComponent*> Groups;
        TMap<UMaterialInterface*,UMaterialInstanceDynamic*> Night;
        int32 Blocks=0,Posts=0;
        auto* Stock=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Valley02/Fence/M_Stock.M_Stock"));
        if (!Stock) { UE_LOG(LogTemp,Error,TEXT("Missing grade finish")); return {}; }
        const bool bC1Check=FParse::Param(FCommandLine::Get(),TEXT("Circle02"));
        const bool Audit=FParse::Param(FCommandLine::Get(),TEXT("GapChecks"));
        TArray<TPair<UInstancedStaticMeshComponent*,int32>> Ids;
        for (const auto& P:Places)
        {
            const FVector At=P.Frame.At;
            const bool Wire=P.Path.Contains(TEXT("/FC_FN_001_r01/"));
            const FString Bucket=FString::Printf(TEXT("%s_%d_%d_%d"),*P.Path,P.Range,FMath::FloorToInt32(At.X/300.),FMath::FloorToInt32(At.Y/300.));
            auto*& Group=Groups.FindOrAdd(Bucket);
            if (!Group)
            {
                Group=S.Impl.Part<UInstancedStaticMeshComponent>();
                Group->SetStaticMesh(Models.FindChecked(P.Path));
                if (Wire)
                {
                    Group->SetNumCustomDataFloats(5);
                    Group->SetMaterial(0,Stock);
                    Group->SetBoundsScale(1.45f);
                }
                if (P.Path.StartsWith(TEXT("/Game/Miltown/")))
                {
                    for (int32 Slot=0;Slot<Group->GetNumMaterials();++Slot)
                    {
                        auto* Base=Group->GetMaterial(Slot);
                        if (!Base || !Base->GetName().Contains(TEXT("Glow"))) continue;
                        auto*& Lamp=Night.FindOrAdd(Base);
                        if (!Lamp)
                        {
                            Lamp=UMaterialInstanceDynamic::Create(Base,Group);
                            FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Group,
                                [Lamp,Group,Last=-1](UWorld* World,ELevelTick,float) mutable
                            {
                                if (World!=Group->GetWorld()) return;
                                const int32 Shade=FMath::RoundToInt32(255.f*FMath::SmoothStep(.1f,.84f,CountyClock::Darkness(World)));
                                if (Last==Shade) return;
                                Last=Shade;
                                Lamp->SetScalarParameterValue(TEXT("MiltownDusk"),Shade/255.f);
                            });
                        }
                        Group->SetMaterial(Slot,Lamp);
                    }
                }
                Group->SetVisibleInRayTracing(false);
                Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                // The procedural control plate has no independent distance cutoff.
                const bool ControlBack=P.Id.StartsWith(TEXT("SIGN-8-"));
                Group->SetCullDistances(0,ControlBack ? 0 : P.Range*100);
                // Skip submitting distant districts to the per-instance pass.
                // Preserve each art range plus a complete 300 m cell diagonal,
                // including extra room for off-centre mill and rail origins.
                if (!ControlBack && FParse::Param(FCommandLine::Get(),TEXT("Miltown")))
                    Group->SetCullDistance((P.Range+560)*100.f);
                Group->SetCastShadow(P.Range>=95);
                Group->ComponentTags.Add(TEXT("ValleyLife"));
            }
            const int32 Instance=Group->AddInstance(FTransform(FRotator(0.,P.Frame.Yaw,0.).Quaternion(),At*100.,P.Size()));
            if (Audit || bC1Check) Ids.Emplace(Group,Instance);
            ++S.Impl.Instances;
            if (Wire)
            {
                // The original Little Cove model rises 8 cm/m toward -Y.
                // Independent world offsets seat its five posts and carry
                // every wire between them, without tipping any post.
                double Last=At.Z;
                for (int32 J=0;J<5;++J)
                {
                    const double Along=J*1.8*P.Scale;
                    const auto Site=P.Frame.P(0.,-Along,0.);
                    FireTowerData::Hit Soil;
                    if (!FireTower::Data().Query(Site.X,Site.Y,Soil) ||
                        !Group->SetCustomDataValue(Instance,J,float(100.*(Soil.Z-At.Z-.08*(P.bMillWire ? J*1.8 : Along))),false))
                    {
                        UE_LOG(LogTemp,Error,TEXT("Unseated post %s"),*P.Id);
                        continue;
                    }
                    if (J)
                    {
                        const double Mid=.5*(Soil.Z+Last)-At.Z;
                        GapArt::Block(S,P.Frame,0.,-Along+.9*P.Scale,Mid+.72*P.Size().Z,
                            {.16,1.8*P.Scale,1.56*P.Size().Z+FMath::Abs(Soil.Z-Last)});
                        ++Blocks;
                    }
                    Last=Soil.Z;
                    ++Posts;
                }
            }
            else if (auto* Boxes=Shapes.Find(P.Id))
                for (const auto& Pair:*Boxes)
                {
                    const FVector Q=Pair.Key*P.Scale;
                    GapArt::Block(S,P.Frame,Q.X,Q.Y,Q.Z,Pair.Value*P.Scale);
                    ++Blocks;
                }
        }
        UE_LOG(LogTemp,Display,TEXT("Valley02 seated posts=%d"),Posts);
        UE_LOG(LogTemp,Display,TEXT("Miltown dusk finishes=%d"),Night.Num());
        int32 Live=0;
        for (const auto& Pair:Groups)
        {
            Pair.Value->RegisterComponent();
            if (Pair.Value->IsRegistered()) Live+=Pair.Value->GetInstanceCount();
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("Circle02")))
        {
            int32 Beds[3]={};
            for (int32 I=0; I<Ids.Num(); ++I)
            {
                const auto& Id=Ids[I];
                if (!Id.Key->IsRegistered() || Id.Value<0 || Id.Value>=Id.Key->GetInstanceCount()) continue;
                const FString& Label=Places[I].Id;
                if (Label.StartsWith(TEXT("C1-L19-"))) ++Beds[0];
                if (Label.StartsWith(TEXT("C1-L20-"))) ++Beds[1];
                if (Label.StartsWith(TEXT("C1-L21-"))) ++Beds[2];
            }
            UE_LOG(LogTemp,Display,TEXT("C1 registered lilies=%d/%d/%d"),Beds[0],Beds[1],Beds[2]);
            if (Beds[0]!=270 || Beds[1]!=270 || Beds[2]!=270)
            {
                UE_LOG(LogTemp,Error,TEXT("C1 missing island instances"));
            }
        }
        if (Audit)
        {
            int32 Matched=0;
            for (int32 I=0;I<Ids.Num();++I)
            {
                const auto& P=Places[I];
                const auto& Id=Ids[I];
                auto* Model=Models.FindChecked(P.Path);
                FTransform Pose;
                bool OK=Id.Key->IsRegistered() && Id.Key->GetStaticMesh()==Model &&
                    Id.Key->GetCollisionEnabled()==ECollisionEnabled::NoCollision &&
                    Id.Key->GetInstanceTransform(Id.Value,Pose,true) &&
                    Pose.GetLocation().Equals(P.Frame.At*100.,.2) &&
                    Pose.GetScale3D().Equals(P.Size(),.0001) &&
                    Pose.GetRotation().Equals(FRotator(0.,P.Frame.Yaw,0.).Quaternion(),.0001);
                for (int32 Slot=0;Slot<Model->GetStaticMaterials().Num();++Slot)
                    OK=OK && Id.Key->GetMaterial(Slot)==(P.Path.Contains(TEXT("/FC_FN_001_r01/")) ? Stock:Night.Contains(Model->GetMaterial(Slot)) ? Night.FindChecked(Model->GetMaterial(Slot)):Model->GetMaterial(Slot));
                if (OK) ++Matched;
                else UE_LOG(LogTemp,Error,TEXT("ValleyLife placement mismatch %s"),*P.Id);
            }
            UE_LOG(LogTemp,Display,TEXT("ValleyLife verified world transforms and material sets=%d/%d"),Matched,Places.Num());
        }
        ValleyLand::Farm=Live==Places.Num();
        if (!ValleyLand::Farm) UE_LOG(LogTemp,Error,TEXT("ValleyLife registration failure"));
        UE_LOG(LogTemp,Display,TEXT("ValleyLife ready models=%d batches=%d live=%d planned=%d collision=%d replacements=%d"),
            Models.Num(),Groups.Num(),Live,Places.Num(),Blocks,Plan.Omit.Num());
        return Plan;
    }
}
