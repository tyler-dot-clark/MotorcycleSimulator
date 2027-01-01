// Private working-land overlay. Fitted to the same contact triangles as Saddle.
// No generated collision, asynchronous jobs, runtime file writes or physics changes.
namespace Crops25
{
    static bool Active=false;
    struct FStation
    {
        float X,Y,Z,U,V;
        uint8 Red,Green,Blue,Alpha;
        int16 NX,NY;
    };
    static_assert(sizeof(FStation)==28);
    struct FBatch
    {
        uint32 Asset,Type,Verts,Indices;
        float X,Y;
    };
    static_assert(sizeof(FBatch)==24);
    struct FRow
    {
        uint32 Asset,Range;
        float X,Y,Z,Yaw,Scale;
    };
    static_assert(sizeof(FRow)==28);
    #include "FieldCover.inl"
    #include "FieldMargin.inl"
    static bool Read(FFlintScene& S)
    {
        if (!ValleyLand::Enabled()) return false;
        TArray<uint8> Bytes;
        if (!FFileHelper::LoadFileToArray(Bytes,*(Saddle::Directory()/(FParse::Param(FCommandLine::Get(),TEXT("Access17")) ? TEXT("HR/AccessBeds.bin") : TEXT("Crops25.bin")))) ||
            Bytes.Num()<20 || FMemory::Memcmp(Bytes.GetData(),"CROPS025",8)) return false;
        const uint8* Cursor=Bytes.GetData()+8;
        const uint8* End=Bytes.GetData()+Bytes.Num();
        auto Word=[&](){uint32 I; FMemory::Memcpy(&I,Cursor,4); Cursor+=4; return I;};
        const uint32 Groups=Word(),Count=Word(),CRC=Word();
        if (!Groups || Groups>8000 || !Count || Count>500000 ||
            CRC!=FCrc::MemCrc32(Cursor,int32(End-Cursor))) return false;
        Cover=FWindow{};
        const bool Full=FParse::Param(FCommandLine::Get(),TEXT("FieldFit"));
        if (Full && End-Cursor>=int64(Count*sizeof(FRow)))
            for(uint32 J=1;J<=Count;++J)
            {
                FRow Bale;
                FMemory::Memcpy(&Bale,End-J*sizeof(FRow),sizeof(Bale));
                if (Bale.Asset==19 || Bale.Asset==20) Cover.Bales.Add(FVector2D(Bale.X,Bale.Y));
            }
        TMap<uint32,UMaterialInstanceDynamic*> Shades;
        uint32 Faces=0,Near=0,Skins=0,Stands=0,Replaced=0;
        for (uint32 I=0;I<Groups;++I)
        {
            if (End-Cursor<int64(sizeof(FBatch))) return false;
            FBatch B;
            FMemory::Memcpy(&B,Cursor,sizeof(B)); Cursor+=sizeof(B);
            if (B.Asset<1 || B.Asset>25 || B.Type>1 || !B.Verts || B.Verts>3000000 ||
                !B.Indices || B.Indices>9000000 || B.Indices%3 ||
                uint64(End-Cursor)<sizeof(FStation)*B.Verts+4*B.Indices) return false;
            auto*& Material=Shades.FindOrAdd(B.Type*100+B.Asset);
            if (!Material)
            {
                UMaterialInterface* Source=LoadObject<UMaterialInterface>(nullptr,B.Type ?
                    TEXT("/Game/Valley02/Field/M_Stand.M_Stand") : TEXT("/Game/Valley02/Field/M_Bed.M_Bed"));
                if (!Source) return false;
                Material=UMaterialInstanceDynamic::Create(Source,&S.Owner());
                if (!Material) return false;
                for (uint32 J=B.Type ? 3u:1u;J<=(B.Type ? 3u:2u);++J)
                {
                    const FString Label=FString::Printf(TEXT("T_CR%03u_%u"),B.Asset,J);
                    const FString Path=TEXT("/Game/Valley02/Field/")+Label+TEXT(".")+Label;
                    auto* Map=LoadObject<UTexture2D>(nullptr,*Path);
                    if (!Map) return false;
                    const FName Key(J==1 ? TEXT("Residue") : J==2 ? TEXT("Cover") : TEXT("Stand"));
                    Material->SetTextureParameterValue(Key,Map);
                    if (Material->K2_GetTextureParameterValue(Key)!=Map) return false;
                }
            }
            FProcMeshSection Section;
            Section.ProcVertexBuffer.Reserve(B.Verts);
            for (uint32 J=0;J<B.Verts;++J)
            {
                FStation P;
                FMemory::Memcpy(&P,Cursor,sizeof(P)); Cursor+=sizeof(P);
                auto& V=Section.ProcVertexBuffer.AddDefaulted_GetRef();
                V.Position=FVector(P.X,P.Y,P.Z)*100.;
                V.UV0=FVector2D(P.U,P.V);
                V.Normal=FVector(P.NX/32767.,P.NY/32767.,1.).GetSafeNormal();
                V.Tangent=FProcMeshTangent(FVector::VectorPlaneProject(FVector::ForwardVector,V.Normal).GetSafeNormal(),false);
                V.Color=FColor(P.Red,P.Green,P.Blue,P.Alpha);
                Section.SectionLocalBox+=V.Position;
            }
            auto& Ids=Section.ProcIndexBuffer;
            Ids.SetNumUninitialized(B.Indices);
            FMemory::Memcpy(Ids.GetData(),Cursor,4*B.Indices); Cursor+=4*B.Indices;
            for (const uint32 J:Ids) if (J>=B.Verts) return false;
            const int32 BedsBefore=Cover.Beds;
            if (Full && !B.Type && !Sow(Section,B,I)) return false;
            auto* Part=S.Impl.Part<UProceduralMeshComponent>();
            Part->SetRelativeLocation(FVector(B.X,B.Y,0.)*100.);
            Part->SetMaterial(0,Material);
            Part->SetCastShadow(false);
            Part->SetVisibleInRayTracing(false);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            if (B.Type) {Part->SetCullDistance(51000.f); ++Stands;}
            else ++Skins;
            if (Cover.Beds>BedsBefore && !Feather(Part,Section,B,B.Indices,false)) return false;
            Part->SetProcMeshSection(0,Section);
            Part->RegisterComponent();
            if (!Part->IsRegistered() || Part->GetMaterial(0)!=Material) return false;
            Faces+=B.Indices/3;
        }
        if (uint64(End-Cursor)!=sizeof(FRow)*Count) return false;
        TMap<uint32,UStaticMesh*> Assets;
        TMap<FIntVector,TArray<FTransform>> Poses;
        for (uint32 I=0;I<Count;++I)
        {
            FRow R;
            FMemory::Memcpy(&R,Cursor,sizeof(R)); Cursor+=sizeof(R);
            if (R.Asset<1 || R.Asset>25 || R.Range<40 || R.Range>500 || !(R.Scale>.4 && R.Scale<2.)) return false;
            auto*& Mesh=Assets.FindOrAdd(R.Asset);
            if (!Mesh)
            {
                const bool Old=R.Asset==1 || R.Asset==3 || R.Asset==5 || R.Asset==6 ||
                    R.Asset==16 || (R.Asset>=18 && R.Asset<=23);
                const FString Path=FString::Printf(TEXT("/Game/%s/FC_CR_%03u_r01/SM_Main.SM_Main"),
                    Old ? TEXT("ValleyLife") : TEXT("Valley02"),R.Asset);
                Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
                if (!Mesh || !Mesh->GetMaterial(0) || Mesh->GetNumLODs()<1 || Mesh->GetNumTriangles(0)<1) return false;
                for (int32 J=0;J<Mesh->GetStaticMaterials().Num();++J) if (!Mesh->GetMaterial(J)) return false;
                UE_LOG(LogTemp,Display,TEXT("Crops25 model=%s triangles=%d lods=%d"),*Path,Mesh->GetNumTriangles(0),Mesh->GetNumLODs());
            }
            if (Full && R.Asset!=19 && R.Asset!=20 &&
                !Cover.Plots.ContainsByPredicate([&](const FBox2D& Box){return Box.IsInside(FVector2D(R.X,R.Y));}))
            {
                ++Replaced; // Legacy bed sample accounted for by the fitted window.
                continue;
            }
            const FIntVector Bucket(R.Asset*1000+R.Range,FMath::FloorToInt32(R.X/320.),FMath::FloorToInt32(R.Y/320.));
            Poses.FindOrAdd(Bucket).Emplace(FRotator(0.,R.Yaw,0.).Quaternion(),FVector(R.X,R.Y,R.Z)*100.,FVector(R.Scale));
        }
        for (const auto& Pair:Poses)
        {
            auto* Mesh=Assets.FindChecked(Pair.Key.X/1000);
            auto* Group=S.Impl.Part<UInstancedStaticMeshComponent>();
            Group->SetStaticMesh(Mesh);
            Group->SetVisibleInRayTracing(false);
            Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Group->SetCullDistances(0,(Pair.Key.X%1000)*100);
            // One 320 m cell per model and range. Bound the whole batch
            // beyond its diagonal without shortening individual draw distances.
            if (FParse::Param(FCommandLine::Get(),TEXT("Miltown")))
                Group->SetCullDistance((Pair.Key.X%1000+500)*100.f);
            Group->SetCastShadow(Pair.Key.X%1000>=300);
            Group->AddInstances(Pair.Value,false,false,false);
            Group->RegisterComponent();
            if (!Group->IsRegistered() || Group->GetInstanceCount()!=Pair.Value.Num() ||
                Group->GetMaterial(0)!=Mesh->GetMaterial(0)) return false;
            Near+=Group->GetInstanceCount();
            S.Impl.Instances+=Group->GetInstanceCount();
        }
        UE_LOG(LogTemp,Display,TEXT("Crops25 beds=%u stands=%u faces=%u finishes=%d models=%d live=%u batches=%d crc=%u"),
            Skins,Stands,Faces,Shades.Num(),Assets.Num(),Near,Poses.Num(),CRC);
        if (Full) Cover.Load(S,Assets);
        return Near+Replaced==Count;
    }
    static void Build(FFlintScene& S)
    {
        Active=Read(S);
        if (ValleyLand::Enabled() && !Active) UE_LOG(LogTemp,Error,TEXT("Crops25 missing or invalid schedule or dependencies"));
    }
}
