// Included by LivingCounty.inl for the private Development editor game only.
// Site frame +X runs away from the road. All numbers are metres until component registration.
namespace Ranch01
{
    struct FDelivery
    {
        const TCHAR* Site;
        uint32 Seed;
        const TCHAR* Asset;
        const TCHAR* Revision;
    };
    // The staging catalog is not a placement list. Only this reviewed pilot can opt in.
    static constexpr FDelivery Allowed[]={
        {TEXT("r2:OP2-1"),3663616,TEXT("FC-HO-007"),TEXT("r03")},
        {TEXT("r2:OP2-2"),4045718,TEXT("FC-HO-002"),TEXT("r01")},
        {TEXT("parish:-4520.0000:11347.0000"),4630689,TEXT("FC-HO-005"),TEXT("r01")}
    };

    struct FCore { FVector Center,Size; };
    struct FHome
    {
        const FDelivery* Delivery=nullptr;
        FTransform Frame;
        FVector Service;
        double Sag=0.;
        FBox Bounds{ForceInit};
        TArray<FCore> Cores,Skirt;
        TArray<FVector> Gravel;
        UStaticMesh* Mesh=nullptr;
    };
    using FPlan=TMap<uint32,FHome>;
    using FValues=TArray<TSharedPtr<FJsonValue>>;

    static bool Point(const FValues& Row,FVector& P,int32 Offset=0)
    {
        return Row.Num()>=Offset+3 && Row[Offset]->TryGetNumber(P.X) && Row[Offset+1]->TryGetNumber(P.Y)
            && Row[Offset+2]->TryGetNumber(P.Z) && !P.ContainsNaN() && P.GetAbsMax()<16000.;
    }

    static bool Boxes(const FJsonObject& Site,const TCHAR* Key,TArray<FCore>& Result)
    {
        const FValues* Rows;
        if (!Site.TryGetArrayField(Key,Rows) || Rows->Num()>192) return false;
        for (const auto& Value:*Rows)
        {
            const FValues* Row;
            FCore Core;
            if (!Value->TryGetArray(Row) || Row->Num()!=6 || !Point(*Row,Core.Center)
                || !Point(*Row,Core.Size,3) || Core.Center.GetAbsMax()>20. || Core.Size.GetMin()<=0.
                || Core.Size.GetMax()>30.) return false;
            Result.Add(Core);
        }
        return true;
    }

    static bool LoadMesh(FHome& Home,const FString& ExpectedPath,int32 Slots,int32 Triangles)
    {
        const FString Stem=FString(Home.Delivery->Asset).Replace(TEXT("-"),TEXT("_"));
        const FString Folder=TEXT("/Game/Ranch01/")+Stem+TEXT("_")+Home.Delivery->Revision+TEXT("/");
        const FString Name=TEXT("SM_")+Stem;
        const FString Path=Folder+Name+TEXT(".")+Name;
        if (ExpectedPath!=Path || !FPackageName::DoesPackageExist(Folder+Name)) return false;
        static constexpr const TCHAR* Maps[]={TEXT("T_Brick_BaseColor"),TEXT("T_Brick_Normal"),
            TEXT("T_Slate_BaseColor"),TEXT("T_Slate_Normal"),TEXT("T_Concrete_BaseColor")};
        for (const TCHAR* Map:Maps)
            if (!FPackageName::DoesPackageExist(Folder+Map)) return false;
        UStaticMesh* Model=LoadObject<UStaticMesh>(nullptr,*Path);
        if (!Model || Model->GetPathName()!=Path || Slots!=12 || Model->GetStaticMaterials().Num()!=Slots ||
            !Model->GetNumLODs() || Triangles<=0 || FMath::Abs(Model->GetNumTriangles(0)-Triangles)>Triangles*.01) return false;
        const auto Imported=Model->GetBoundingBox();
        if (!Imported.Min.Equals(Home.Bounds.Min*100.,4.) || !Imported.Max.Equals(Home.Bounds.Max*100.,4.))
        {
            UE_LOG(LogTemp,Warning,TEXT("Ranch01 bounds mismatch %s gotCm=%s"),*Path,*Imported.ToString());
            return false;
        }
        for (int32 I=0;I<Slots;++I)
        {
            const auto* Material=Model->GetMaterial(I);
            const FString Binding=TEXT("M_")+Model->GetStaticMaterials()[I].MaterialSlotName.ToString();
            if (!Material || Material->GetPathName()!=Folder+Binding+TEXT(".")+Binding) return false;
        }
        // Check loaded dependencies, not just files on disk. Do not wait for shaders.
        for (const TCHAR* Texture:Maps)
        {
            if (!FindObject<UTexture2D>(nullptr,*(Folder+Texture+TEXT(".")+Texture)))
            {
                UE_LOG(LogTemp,Warning,TEXT("Ranch01 missing dependency %s%s"),*Folder,Texture);
                return false;
            }
        }
        Home.Mesh=Model;
        return true;
    }

    static bool ReadHome(const FJsonObject& Record,FHome& Home)
    {
        FString Id,Asset,Revision,MeshPath;
        uint32 Seed;
        int32 Slots,Triangles;
        if (!Record.TryGetStringField(TEXT("id"),Id) || !Record.TryGetStringField(TEXT("asset"),Asset) ||
            !Record.TryGetStringField(TEXT("revision"),Revision) || !Record.TryGetNumberField(TEXT("seed"),Seed) ||
            !Record.TryGetStringField(TEXT("mesh"),MeshPath) || !Record.TryGetNumberField(TEXT("slots"),Slots) ||
            !Record.TryGetNumberField(TEXT("triangles"),Triangles)) return false;
        for (const auto& D:Allowed)
            if (Id==D.Site && Seed==D.Seed && Asset==D.Asset && Revision==D.Revision) Home.Delivery=&D;
        if (!Home.Delivery) return false;
        const auto* Part=Saddle::LivingParts().FindByPredicate([Seed](const auto& V){return V.Kind==0 && uint32(V.Seed)==Seed;});
        const FValues *Origin,*Axis,*Center,*Service,*Bounds,*Low,*High,*Gravel;
        FVector P;
        double X,Y,TX,TY;
        if (!Part || !Record.TryGetArrayField(TEXT("origin"),Origin) || Origin->Num()!=2 ||
            !(*Origin)[0]->TryGetNumber(X) || !(*Origin)[1]->TryGetNumber(Y) ||
            !FMath::IsNearlyEqual(X,double(Part->X),.01) || !FMath::IsNearlyEqual(Y,double(Part->Y),.01) ||
            !Record.TryGetArrayField(TEXT("forward"),Axis) || Axis->Num()!=2 ||
            !(*Axis)[0]->TryGetNumber(TX) || !(*Axis)[1]->TryGetNumber(TY) ||
            !FVector(TX,TY,0.).Equals(FVector(-Part->DX,-Part->DY,0.).GetSafeNormal(),1.e-5) ||
            !Record.TryGetArrayField(TEXT("center"),Center) || !Point(*Center,P) || FVector::Dist2D(P,{X,Y,0.})>10. ||
            !Record.TryGetArrayField(TEXT("service"),Service) || !Point(*Service,Home.Service) ||
            FVector::Dist2D(P,Home.Service)>18. || !(Home.Service.Z>P.Z+2. && Home.Service.Z<P.Z+9.) ||
            !Record.TryGetArrayField(TEXT("bounds"),Bounds) || Bounds->Num()!=2 || !(*Bounds)[0]->TryGetArray(Low) ||
            !(*Bounds)[1]->TryGetArray(High) || !Point(*Low,Home.Bounds.Min) || !Point(*High,Home.Bounds.Max) ||
            !Boxes(Record,TEXT("boxes"),Home.Cores) || Home.Cores.IsEmpty() ||
            !Boxes(Record,TEXT("skirt"),Home.Skirt) || !Record.TryGetArrayField(TEXT("gravel"),Gravel) ||
            Gravel->Num()>4096) return false;
        if (Record.HasField(TEXT("sag")) && (!Record.TryGetNumberField(TEXT("sag"),Home.Sag) ||
            !(Home.Sag>0. && Home.Sag<2.))) return false;
        if (!Saddle::LivingPower().Nodes.ContainsByPredicate([Seed](const auto& Node)
            {return Node.Kind==3 && Node.Seed==Seed;})) return false;
        Home.Bounds=FBox(Home.Bounds.Min,Home.Bounds.Max);
        FireTowerData::Hit Ground;
        if (!FireTower::Data().Query(P.X,P.Y,Ground) || Ground.Kind || FMath::Abs(P.Z-Ground.Z)>.65) return false;
        Home.Frame=FTransform(FVector(-Part->DX,-Part->DY,0.).Rotation(),P);
        for (const auto& Item:*Gravel)
        {
            const FValues* Row;
            FVector Tri[3];
            if (!Item->TryGetArray(Row) || Row->Num()!=9) return false;
            for (int32 K=0;K<3;++K)
                if (!Point(*Row,Tri[K],3*K) || FVector::Dist(Tri[K],P)>30.) return false;
            if (FVector::CrossProduct(Tri[1]-Tri[0],Tri[2]-Tri[0]).Z<=0.) return false;
            const FVector M=(Tri[0]+Tri[1]+Tri[2])/3.;
            if (!FireTower::Data().Query(M.X,M.Y,Ground) || Ground.Kind || FMath::Abs(M.Z-Ground.Z)>.025) return false;
            Home.Gravel.Append(Tri,3);
        }
        return LoadMesh(Home,MeshPath,Slots,Triangles);
    }

    static FPlan Read()
    {
        FPlan Plan;
        if (!FApp::IsGame() || GIsEditor || !FParse::Param(FCommandLine::Get(),TEXT("Ranch01"))) return Plan;
        const bool bCircuit=FParse::Param(FCommandLine::Get(),TEXT("Expansion03"));
        const FString Root=FPaths::ProjectDir()/(bCircuit ? TEXT("Saved/Expansion03/Ranch") : TEXT("Saved/Ranch01"));
        FString Check,Text;
        uint32 CRC;
        TArray<uint8> Bytes;
        TSharedPtr<FJsonObject> Document;
        const FValues* Sites=nullptr;
        if (Saddle::LivingPower().Nodes.IsEmpty() ||
            !FFileHelper::LoadFileToString(Check,*(Root/TEXT("Pilot.crc"))) || !LexTryParseString(CRC,*Check) ||
            !FFileHelper::LoadFileToArray(Bytes,*(Root/TEXT("Pilot.json"))) || Bytes.IsEmpty() ||
            Bytes.Num()>4*1024*1024 || FCrc::MemCrc32(Bytes.GetData(),Bytes.Num())!=CRC) return Plan;
        FFileHelper::BufferToString(Text,Bytes.GetData(),Bytes.Num());
        if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Document) || !Document ||
            !Document->TryGetArrayField(TEXT("sites"),Sites) || !Sites || Sites->Num()>int32(UE_ARRAY_COUNT(Allowed))) return Plan;
        for (const auto& Item:*Sites)
        {
            const TSharedPtr<FJsonObject>* Row;
            FHome Home;
            if (!Item->TryGetObject(Row) || !ReadHome(**Row,Home))
            {
                UE_LOG(LogTemp,Warning,TEXT("Ranch01 procedural fallback site=%s invalid data or dependencies"),
                    Home.Delivery ? Home.Delivery->Site:TEXT("unverified"));
                continue;
            }
            const uint32 Seed=Home.Delivery->Seed;
            if (Plan.Contains(Seed)) return {};
            Plan.Add(Seed,MoveTemp(Home));
        }
        return Plan;
    }

    // Existing Living County houses remain resident while the terrain window
    // and detail pages move. Observe the actual component after the return.
    static void Watch(UStaticMeshComponent* Component,const FDelivery* Delivery)
    {
        FWorldDelegates::OnWorldPostActorTick.AddWeakLambda(Component,
            [Component,Delivery,bNear=false,bAway=false,bDone=false](UWorld* World,ELevelTick,float) mutable
        {
            if (bDone || World!=Component->GetWorld() || !World->GetFirstPlayerController()) return;
            const APawn* Pawn=World->GetFirstPlayerController()->GetPawn();
            if (!Pawn) return;
            const double Range=FVector::Dist2D(Pawn->GetActorLocation(),Component->GetComponentLocation())*.01;
            if (bNear && Range>500.) bAway=true;
            if (Range>100. || (bNear && !bAway)) return;
            TSet<FString> Textures;
            int32 Bound=0;
            for (int32 I=0;I<Component->GetNumMaterials();++I)
            {
                auto* Mat=Component->GetMaterial(I);
                if (!Mat) continue;
                ++Bound;
                TArray<UTexture*> Used;
                Mat->GetUsedTextures(Used);
                for (auto* Texture:Used)
                    if (Texture && Texture->GetPathName().StartsWith(TEXT("/Game/Ranch01/")))
                        Textures.Add(Texture->GetPathName());
            }
            UE_LOG(LogTemp,Display,TEXT("Ranch01 %s site=%s asset=%s mesh=%s registered=%d slots=%d textures=%d rangeM=%.2f resident=1"),
                bAway ? TEXT("return"):TEXT("approach"),Delivery->Site,Delivery->Asset,
                *GetPathNameSafe(Component->GetStaticMesh()),int32(Component->IsRegistered()),Bound,Textures.Num(),Range);
            bNear=true;
            bDone=bAway;
        });
    }

    static void Place(FFlintScene& S,const FHome& Home)
    {
        auto* Component=S.Impl.Part<UStaticMeshComponent>();
        Component->SetStaticMesh(Home.Mesh);
        const FVector P=Home.Frame.GetTranslation();
        const double Yaw=Home.Frame.GetRotation().Rotator().Yaw;
        Component->SetRelativeTransform(FTransform(Home.Frame.GetRotation(),P*100.));
        // The mesh supplies visuals only. Match procedural homes' Pawn/Camera
        // channel proxies and crash classification without catching wheel probes.
        const int32 First=S.Impl.Obstacles ? S.Impl.Obstacles->GetInstanceCount():0;
        for (const auto& Box:Home.Cores)
            S.Obstacle(Home.Frame.TransformPosition(Box.Center),Box.Size,Yaw,ECountyLayer::Brick);
        {
            TGuardValue<ECountyLayer> Finish(S.Layer,ECountyLayer::Concrete);
            for (const auto& Box:Home.Skirt)
                S.Box(Home.Frame.TransformPosition(Box.Center),Box.Size,FLinearColor(.28f,.245f,.217f),Yaw);
        }
        const auto* D=Home.Delivery;
        Component->ComponentTags.Add(FName(TEXT("Ranch01")));
        Component->ComponentTags.Add(FName(D->Site));
        Component->ComponentTags.Add(FName(*FString::Printf(TEXT("Ranch01Hits_%d_%d"),First,First+Home.Cores.Num()-1)));
        Component->RegisterComponent();
        UE_LOG(LogTemp,Display,TEXT("Ranch01 placed site=%s seed=%u asset=%s revision=%s mesh=%s slots=%d lod0=%d posM=%s yaw=%.3f boxes=%d firstHit=%d gravel=%d"),
            D->Site,D->Seed,D->Asset,D->Revision,*GetPathNameSafe(Component->GetStaticMesh()),Component->GetNumMaterials(),
            Home.Mesh->GetNumTriangles(0),*P.ToString(),Yaw,Home.Cores.Num(),First,Home.Gravel.Num()/3);
        for (int32 I=0;I<Component->GetNumMaterials();++I)
            UE_LOG(LogTemp,Display,TEXT("Ranch01 binding site=%s slot=%d material=%s"),D->Site,I,*GetPathNameSafe(Component->GetMaterial(I)));
        Watch(Component,D);
    }
}
