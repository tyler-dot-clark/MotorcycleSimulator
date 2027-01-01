// C02 headland wear, clipped and draped against the same fitted road surface as Crops25.
// Include after Crops25.inl, inside the private Development editor section.
namespace MillMargin
{
    static bool Read(FFlintScene& S)
    {
        TArray<uint8> Data;
        if (!FFileHelper::LoadFileToArray(Data,*(Saddle::Directory()/TEXT("MillMargin.bin"))) ||
            Data.Num()<16 || FMemory::Memcmp(Data.GetData(),"MLHEAD01",8)!=0) return false;
        uint32 Header[2];
        FMemory::Memcpy(Header,Data.GetData()+8,8);
        const uint8* Cursor=Data.GetData()+16;
        const uint8* End=Data.GetData()+Data.Num();
        if (!Header[0] || Header[0]>120 || Header[1]!=FCrc::MemCrc32(Cursor,int32(End-Cursor))) return false;
        auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Miltown/C02/MI_Margin.MI_Margin"));
        if (!Material) return false;
        uint32 Faces=0;
        for (uint32 I=0; I<Header[0]; ++I)
        {
            Crops25::FBatch B;
            if (End-Cursor<int64(sizeof(B))) return false;
            FMemory::Memcpy(&B,Cursor,sizeof(B)); Cursor+=sizeof(B);
            if (B.Asset!=16 || B.Type!=2 || !B.Verts || B.Verts>600000 || !B.Indices || B.Indices>1800000 ||
                B.Indices%3 || uint64(End-Cursor)<sizeof(Crops25::FStation)*B.Verts+4*B.Indices) return false;
            FProcMeshSection Section;
            Section.ProcVertexBuffer.Reserve(B.Verts);
            for (uint32 J=0; J<B.Verts; ++J)
            {
                Crops25::FStation Stamp;
                FMemory::Memcpy(&Stamp,Cursor,sizeof(Stamp)); Cursor+=sizeof(Stamp);
                auto& V=Section.ProcVertexBuffer.AddDefaulted_GetRef();
                V.Position=FVector(Stamp.X,Stamp.Y,Stamp.Z)*100.;
                V.UV0=FVector2D(Stamp.U,Stamp.V);
                V.Normal=FVector(Stamp.NX/32767.,Stamp.NY/32767.,1.).GetSafeNormal();
                V.Tangent=FProcMeshTangent(FVector::VectorPlaneProject(FVector::ForwardVector,V.Normal).GetSafeNormal(),false);
                V.Color=FColor::White;
                Section.SectionLocalBox+=V.Position;
            }
            auto& Ids=Section.ProcIndexBuffer;
            Ids.SetNumUninitialized(B.Indices);
            FMemory::Memcpy(Ids.GetData(),Cursor,4*B.Indices); Cursor+=4*B.Indices;
            for (const uint32 J:Ids) if (J>=B.Verts) return false;
            auto* Piece=S.Impl.Part<UProceduralMeshComponent>();
            Piece->SetRelativeLocation(FVector(B.X,B.Y,0.)*100.);
            Piece->SetMaterial(0,Material);
            Piece->SetCastShadow(false);
            Piece->SetVisibleInRayTracing(false);
            Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Piece->SetCullDistance(36000.f);
            if (Crops25::Cover.Beds && !Crops25::Feather(Piece,Section,B,B.Indices,true)) return false;
            Piece->SetProcMeshSection(0,Section);
            Piece->RegisterComponent();
            if (!Piece->IsRegistered() || Piece->GetMaterial(0)!=Material) return false;
            Faces+=B.Indices/3;
        }
        UE_LOG(LogTemp,Display,TEXT("MillMargin C02 headlands=%u faces=%u crc=%u"),Header[0],Faces,Header[1]);
        return Cursor==End;
    }

    static void Build(FFlintScene& S)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("Miltown")) && !Read(S))
            UE_LOG(LogTemp,Warning,TEXT("MillMargin missing fitted C02 wear or material"));
    }
}
