// Field and headland edges. Split only the boundary triangles, never lift or
// overlap another skin. Reuse M_Bed with grass in its first sampler at the lip.
static bool Feather(UProceduralMeshComponent* Part,FProcMeshSection& Source,
    const FBatch& Batch,int32 OriginalIndices,bool Headland)
{
    auto& Points=Source.ProcVertexBuffer;
    auto& Ids=Source.ProcIndexBuffer;
    auto Key=[](const FVector& P)
    {
        return FIntPoint(FMath::RoundToInt32(P.X*10.),FMath::RoundToInt32(P.Y*10.));
    };
    TMap<FIntPoint,int32> Nodes;
    TSet<FIntPoint> Edges;
    for (int32 I=0;I<OriginalIndices;I+=3)
    {
        int32 N[3];
        for (int32 J=0;J<3;++J)
        {
            const int32 Size=Nodes.Num();
            N[J]=Nodes.FindOrAdd(Key(Points[Ids[I+J]].Position),Size);
        }
        for(int32 J=0;J<3;++J)
        {
            const int32 A=N[J],B=N[(J+1)%3];
            const FIntPoint E(FMath::Min(A,B),FMath::Max(A,B));
            if (!Edges.Remove(E)) Edges.Add(E);
        }
    }
    TBitArray<> Outside(false,Nodes.Num());
    for (const auto& E:Edges) {Outside[E.X]=true;Outside[E.Y]=true;}
    auto IsEdge=[&](const FVector& P){return bool(Outside[Nodes.FindChecked(Key(P))]);};
    TArray<FIntPoint> Positions;
    Positions.SetNumUninitialized(Nodes.Num());
    for (const auto& Pair:Nodes) Positions[Pair.Value]=Pair.Key;
    TMultiMap<FIntPoint,FVector2D> Verge;
    auto Block=[](FVector2D P){return FIntPoint(FMath::FloorToInt32(P.X/180.),FMath::FloorToInt32(P.Y/180.));};
    for(const auto& E:Edges)
    {
        const FVector2D Start(Positions[E.X].X*.1,Positions[E.X].Y*.1),Stop(Positions[E.Y].X*.1,Positions[E.Y].Y*.1);
        const int32 Count=1+FMath::FloorToInt32((Start-Stop).Size()/30.);
        for (int32 J=0;J<Count;++J)
        {
            const FVector2D Q=Start+(Stop-Start)*(double(J)/Count);
            Verge.Add(Block(Q),Q);
        }
        Verge.Add(Block(Stop),Stop);
    }
    auto* Master=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Valley02/Field/M_Bed.M_Bed"));
    auto* Turf=LoadObject<UTexture2D>(nullptr,TEXT("/Game/County/Scans/leafy_grass_diff_1k.leafy_grass_diff_1k"));
    const FString Name=FString::Printf(TEXT("T_CR%03u_2"),Batch.Asset);
    auto* Inner=LoadObject<UTexture2D>(nullptr,Headland ? TEXT("/Game/Miltown/Surface/T06_Fines_Base.T06_Fines_Base"):
        *(TEXT("/Game/Valley02/Field/")+Name+TEXT(".")+Name));
    if (!Master || !Turf || !Inner) return false;
    auto* Shade=UMaterialInstanceDynamic::Create(Master,Part);
    if (!Shade) return false;
    Shade->SetTextureParameterValue(TEXT("Residue"),Turf);
    Shade->SetTextureParameterValue(TEXT("Cover"),Inner);
    FProcMeshSection Rim;
    auto& Buffer=Rim.ProcVertexBuffer;
    TArray<uint32> Keep;
    Keep.Reserve(Ids.Num());
    TBitArray<> Join(false,Nodes.Num());
    for(int32 I=0;I<OriginalIndices;I+=3)
    {
        const auto& A=Points[Ids[I]];
        const auto& B=Points[Ids[I+1]];
        const auto& C=Points[Ids[I+2]];
        const bool EA=IsEdge(A.Position),EB=IsEdge(B.Position),EC=IsEdge(C.Position);
        if (!EA && !EB && !EC) {Keep.Append(Ids.GetData()+I,3);continue;}
        // Distances run from the outer vertices to the first inner ring. The
        // width varies with direction and the fitted terrain's edge lengths.
        if (!EA) Join[Nodes.FindChecked(Key(A.Position))]=true;
        if (!EB) Join[Nodes.FindChecked(Key(B.Position))]=true;
        if (!EC) Join[Nodes.FindChecked(Key(C.Position))]=true;
        const double AB=(A.Position-B.Position).Size(),AC=(A.Position-C.Position).Size(),BC=(B.Position-C.Position).Size();
        const int32 Steps=FMath::Clamp(FMath::CeilToInt32(FMath::Max3(AB,AC,BC)/130.),1,4);
        for(int32 J=0;J<=Steps;++J)
        {
            for(int32 L=0;L<=Steps-J;++L)
            {
                const double U=double(J)/Steps,W=double(L)/Steps,T=1.-U-W;
                const uint32 Index=Buffer.Num();
                Buffer.Add(A);
                auto& D=Buffer.Last();
                D.Position=A.Position*T+B.Position*U+C.Position*W;
                D.UV0=A.UV0*T+B.UV0*U+C.UV0*W;
                const double X=Batch.X+D.Position.X*.01,Y=Batch.Y+D.Position.Y*.01;
                const double Shake=.21*FMath::Sin(3.1*X+Y)+.17*FMath::Cos(2.*Y-1.4*X);
                const double Alpha=T*int32(!EA)+U*int32(!EB)+W*int32(!EC);
                const FVector2D At(D.Position);
                const auto Base=Block(At);
                double Nearest=180.*180.;
                for(int32 Row=-1;Row<=1;++Row) for(int32 Col=-1;Col<=1;++Col)
                    for(auto It=Verge.CreateConstKeyIterator(Base+FIntPoint(Col,Row));It;++It)
                        Nearest=FMath::Min(Nearest,(At-It.Value()).SizeSquared());
                const double Width=(Headland ? 102.:133.)+Shake*85.;
                const double MixWeight=FMath::SmoothStep(0.,1.,FMath::Max(Alpha,FMath::Sqrt(Nearest)/Width));
                const double Tone=Headland ? 179.:A.Color.G*T+B.Color.G*U+C.Color.G*W;
                D.Color=FColor(uint8(MixWeight*255.),uint8(FMath::Lerp(144.+Shake*34.,Tone,MixWeight)),255,255);
                Rim.SectionLocalBox+=D.Position;
                if(L+J<Steps)
                {
                    const uint32 Next=Index+Steps-J+1;
                    Rim.ProcIndexBuffer.Append({Index,Next,Index+1});
                    if (L+J+1<Steps) Rim.ProcIndexBuffer.Append({Index+1,Next,Next+1});
                }
            }
        }
    }
    if (!Rim.ProcIndexBuffer.Num()) return true;
    if (!Headland)
        for(int32 I=0;I<OriginalIndices;++I)
        {
            auto& D=Points[Ids[I]];
            if(Join[Nodes.FindChecked(Key(D.Position))]) D.Color.R=255;
        }
    Keep.Append(Ids.GetData()+OriginalIndices,Ids.Num()-OriginalIndices);
    Ids=MoveTemp(Keep);
    Part->SetMaterial(1,Shade);
    Part->SetProcMeshSection(1,Rim);
    return true;
}
