// Private to SaddleScene::Surface. Continue the surveyed north and west rim
// with the same county height samples. Never register for wheel or crash queries.
if (FParse::Param(FCommandLine::Get(),TEXT("Miltown")))
{
    const auto LoadRelief=[&]() -> bool
    {
        TArray<uint8> RidgeData;
        if (!FFileHelper::LoadFileToArray(RidgeData,*(Saddle::Directory()/TEXT("MLRidge.bin"))) ||
            RidgeData.Num()<20 || FMemory::Memcmp(RidgeData.GetData(),"MLRIDGE2",8)) return false;
        uint32 RidgeHeader[3];
        FMemory::Memcpy(RidgeHeader,RidgeData.GetData()+8,12);
        const uint32 VCount=RidgeHeader[0],TCount=RidgeHeader[1];
        if (!VCount || !TCount || VCount>150000 || TCount>300000 ||
            20u+24u*VCount+12u*TCount!=uint32(RidgeData.Num()) ||
            FCrc::MemCrc32(RidgeData.GetData()+20,RidgeData.Num()-20)!=RidgeHeader[2]) return false;
        struct FRidgeBlock
        {
            FProcMeshSection Geometry;
            TMap<uint32,uint32> Lookup;
        };
        TMap<FIntPoint,FRidgeBlock> RidgeBlocks;
        for (uint32 TriangleIndex=0;TriangleIndex<TCount;++TriangleIndex)
        {
            uint32 Corners[3];
            FMemory::Memcpy(Corners,RidgeData.GetData()+20+24*VCount+12*TriangleIndex,12);
            for (uint32 VertexIndex:Corners) if (VertexIndex>=VCount) return false;
            float Sample[6];
            FMemory::Memcpy(Sample,RidgeData.GetData()+20+24*Corners[0],24);
            constexpr double SizeM=4000.;
            const FIntPoint Bin(FMath::FloorToInt(Sample[0]/SizeM),FMath::FloorToInt(Sample[1]/SizeM));
            auto& Block=RidgeBlocks.FindOrAdd(Bin);
            auto& Geometry=Block.Geometry;
            for (uint32 VertexIndex:Corners)
            {
                if (const uint32* Found=Block.Lookup.Find(VertexIndex))
                {
                    Geometry.ProcIndexBuffer.Add(*Found);
                    continue;
                }
                FMemory::Memcpy(Sample,RidgeData.GetData()+20+24*VertexIndex,24);
                const FVector Land(Sample[0],Sample[1],Sample[2]);
                const uint32 SlotIndex=Geometry.ProcVertexBuffer.Num();
                Block.Lookup.Add(VertexIndex,SlotIndex);
                Geometry.ProcIndexBuffer.Add(SlotIndex);
                auto& Node=Geometry.ProcVertexBuffer.AddDefaulted_GetRef();
                Node.Position=Land*100.;
                Geometry.SectionLocalBox+=Node.Position;
                Node.Normal=FVector(Sample[3],Sample[4],Sample[5]).GetSafeNormal();
                Node.Tangent=FProcMeshTangent(FVector::VectorPlaneProject(FVector::ForwardVector,Node.Normal).GetSafeNormal(),false);
                const double W=.5+.26*FMath::Sin(Land.X*.73+Land.Y*.19)+.24*FMath::Cos(Land.Y*.59-Land.X*.39);
                const double Grade=FMath::Clamp((1.-Node.Normal.Z)*3.8,0.,1.);
                const double Fold=FMath::SmoothStep(.028,.24,Grade);
                const double Hue=.5+.27*FMath::Sin(Land.X*.045+Land.Y*.009)+.23*FMath::Cos(Land.Y*.059);
                const FLinearColor Meadow=FMath::Lerp(FLinearColor(.126f,.202f,.067f),FLinearColor(.224f,.24f,.096f),float(Hue))*float(.78+.39*W);
                Node.Color=FMath::Lerp(Meadow,FLinearColor(.125f,.098f,.057f),float(Fold)).ToFColor(true);
                Node.UV0=FVector2D(Land.X,Land.Y);
                Node.UV1=FVector2D(.066+.2*W+.58*Fold,Grade);
            }
        }
        for (auto& Entry:RidgeBlocks)
        {
            auto* RidgePart=S.Impl.Part<UProceduralMeshComponent>();
            UMaterialInterface* RidgeMat=Art.Pasture;
            if (!RidgeMat) RidgeMat=S.Impl.Layers[int32(ECountyLayer::Ground)];
            RidgePart->SetMaterial(0,RidgeMat ? RidgeMat : S.Impl.Surface);
            RidgePart->SetCastShadow(false);
            RidgePart->SetVisibleInRayTracing(false);
            RidgePart->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            RidgePart->SetProcMeshSection(0,Entry.Value.Geometry);
            RidgePart->RegisterComponent();
        }
        UE_LOG(LogTemp,Display,TEXT("Miltown relief vertices=%u faces=%u blocks=%d"),VCount,TCount,RidgeBlocks.Num());
        return true;
    };
    if (!LoadRelief()) UE_LOG(LogTemp,Error,TEXT("Miltown relief payload missing or invalid"));
}
