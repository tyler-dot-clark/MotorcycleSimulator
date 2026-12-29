// Roadside 01. One crown per source stem, including the skyline and
// mirrors. The comparison's short-range sprays and angular inner cores
// must never draw underneath these trees. Keep the original brush volumes.
#include "TreeLedger06.inl"
void Stamp06(FFlintScene& S,FVector P,double Spread);
struct FRoadsideTrees
{
	FVergePilot Pilot;
	TArray<FVector2D> LaneSamples;
	bool bCrownReview=false;
	UStaticMesh* Source=nullptr;
	enum { Open, Stand, Broad, Column, Taper, Forms };
	UInstancedStaticMeshComponent* Groups[Forms][2]={};
	TArray<FTransform> Poses[Forms][2];
	int32 RemovedStones=0;
    // A small spatial index used only during vegetation construction. Preserve
    // the authored stem, species, collision registration and source data.
    TMap<FIntPoint,TArray<int32>> UtilityCells;
    int32 Pruned=0;
    static FIntPoint UtilityCell(const FVector& P)
    {
        return FIntPoint(FMath::FloorToInt32(P.X/32.),FMath::FloorToInt32(P.Y/32.));
    }
    void IndexUtilities()
    {
        const auto& Grid=Saddle::LivingPower();
        const FVector Margin(16.,16.,0.);
        for (int32 I=0;I<Grid.Spans.Num();++I)
        {
            const auto& Span=Grid.Spans[I];
            const FVector A=Grid.Nodes[Span.A].P,B=Grid.Nodes[Span.B].P;
            const FIntPoint Low=UtilityCell(A.ComponentMin(B)-Margin);
            const FIntPoint High=UtilityCell(A.ComponentMax(B)+Margin);
            for (int32 X=Low.X;X<=High.X;++X)
                for (int32 Y=Low.Y;Y<=High.Y;++Y)
                    UtilityCells.FindOrAdd(FIntPoint(X,Y)).Add(I);
        }
    }
    double ClearRadius(const FVector& Root,double Height,double Radius)
    {
        if (UtilityCells.IsEmpty() || Height<3.5) return Radius;
        const auto* Cells=UtilityCells.Find(UtilityCell(Root));
        if (!Cells) return Radius;
        const auto& Grid=Saddle::LivingPower();
        double Safe=Radius;
        for (int32 I:*Cells)
        {
            const auto& Span=Grid.Spans[I];
            const auto& A=Grid.Nodes[Span.A];
            const auto& B=Grid.Nodes[Span.B];
            // Lower bound for the whole curve, including a half metre buffer.
            if (Root.Z+Height+.5<FMath::Min(A.P.Z+(Span.bDrop ? 8.3:A.H),B.P.Z+B.H)-Span.Sag) continue;
            const FVector D=B.P-A.P;
            const double T=FMath::Clamp(((Root.X-A.P.X)*D.X+(Root.Y-A.P.Y)*D.Y)/D.SizeSquared2D(),0.,1.);
            const double Gap=FVector::Dist2D(Root,A.P+D*T)-(Span.bDrop ? .30:.76);
            Safe=FMath::Min(Safe,FMath::Max(.8,Gap));
        }
        if (Safe<Radius) ++Pruned;
        return Safe;
    }

	FPlant Hearts[3]={FPlant(TEXT("CountyCanopyRoadsideOak"),307),
		FPlant(TEXT("CountyCanopyRoadsideFork"),308),FPlant(TEXT("CountyCanopyRoadsidePine"),309)};

	// Reprofile the already reduced local branch geometry once per habit.
	// Carry bark, leaf masks and UVs through the same deformation at each
	// level. These are visual stand-ins, not species-specific needle scans.
	UStaticMesh* Profile(FFlintScene& S,bool bPine)
	{
		UStaticMesh* Form=NewObject<UStaticMesh>(&S.Owner(),NAME_None,RF_Transient);
		Form->GetStaticMaterials()=Source->GetStaticMaterials();
		FMeshDescription Meshes[3];
		for (int32 I=0;I<3;++I)
		{
			const auto& L=Source->GetRenderData()->LODResources[2+I];
			const auto& P=L.VertexBuffers.PositionVertexBuffer;
			const auto& A=L.VertexBuffers.StaticMeshVertexBuffer;
			const auto Indices=L.IndexBuffer.GetArrayView();
			if (!P.GetVertexData() || !A.GetTangentData() || !A.GetTexCoordData() || !A.GetNumTexCoords() ||
				!Indices.Num() || L.Sections.Num()!=2) return nullptr;
			auto& M=Meshes[I];
			FStaticMeshAttributes Attr(M);
			Attr.Register();
			auto UV=Attr.GetVertexInstanceUVs();
			UV.SetNumChannels(1);
			auto Pos=Attr.GetVertexPositions();
			auto Normals=Attr.GetVertexInstanceNormals();
			auto Tangents=Attr.GetVertexInstanceTangents();
			auto Signs=Attr.GetVertexInstanceBinormalSigns();
			for (const auto& Section:L.Sections)
			{
				const auto Slot=M.CreatePolygonGroup();
				Attr.GetPolygonGroupMaterialSlotNames()[Slot]=Form->GetStaticMaterials()[Section.MaterialIndex].MaterialSlotName;
				for (uint32 T=0;T<Section.NumTriangles;++T)
				{
					FVertexInstanceID Face[3];
					for (int32 J=0;J<3;++J)
					{
						const uint32 V=Indices[Section.FirstIndex+3*T+J];
						FVector3f Q=P.VertexPosition(V);
						const float H=FMath::Clamp(Q.Z/974.81f,0.f,1.f);
						const float Top=FMath::SmoothStep(.4f,1.f,H);
						const float Width=bPine ? 1.f-.78f*Top : .84f+.14f*Top;
						// A compact leader above a spreading lower crown or
						// a high fork with a recognisably open trunk below.
						Q.X=Width*Q.X+H*H*(bPine ? -17.f:36.f);
						Q.Y*=Width;
						if (!bPine) Q.Z+=460.f*H*(1.f-H);
						const auto Id=M.CreateVertex();
						Pos[Id]=Q;
						const auto Corner=M.CreateVertexInstance(Id);
						Face[J]=Corner;
						UV.Set(Corner,0,A.GetVertexUV(V,0));
						const auto N=A.VertexTangentZ(V),X=A.VertexTangentX(V);
						Normals[Corner]=FVector3f(N.X,N.Y,N.Z);
						Tangents[Corner]=FVector3f(X.X,X.Y,X.Z);
						Signs[Corner]=N.W;
					}
					M.CreateTriangle(Slot,Face);
				}
			}
		}
		UStaticMesh::FBuildMeshDescriptionsParams Params;
		Params.bFastBuild=true;
		Params.bCommitMeshDescription=false;
		if (!Form->BuildFromMeshDescriptions({&Meshes[0],&Meshes[1],&Meshes[2]},Params)) return nullptr;
		auto* Render=Form->GetRenderData();
		Render->ScreenSize[1].Default=.175f;
		Render->ScreenSize[2].Default=.076f;
		return Form;
	}

	void Begin(FFlintScene& S,const FOakStudy& Oaks)
	{
		IndexUtilities();
		Source=Oaks.Shade->GetStaticMesh();
		Pilot.Begin(S,Oaks);
		Ledger06.Begin();
		bCrownReview=FParse::Param(FCommandLine::Get(),TEXT("TreeStreakViews"));
		// C keeps its original two material windows. In V05 every retained
		// core uses the corrected material, independent of planting zones.
		if (!Detail05.bEnabled && Pilot.bEnabled && (FParse::Param(FCommandLine::Get(),TEXT("TreeStreakFix")) ||
			(bCrownReview && FParse::Param(FCommandLine::Get(),TEXT("TreeStreakFlip")))))
		{
			if (const auto* Lane=Saddle::ByRoad(202))
			{
				const auto& Land=FireTower::Data();
				for (double D=0.;D<Lane->Length+40.;D+=40.)
				{
					const auto Q=Land.At(Lane->Begin+FMath::Min(D,double(Lane->Length)));
					LaneSamples.Emplace(Q.X,Q.Y);
				}
			}
		}
		// The lowest scan LOD retains only 0.4% of the original triangles.
		// Nest porous clusters within its limbs so the leaf mass survives
		// reduction. Local dimensions match the metre-scale source oak.
		for (int32 Kind=0;Kind<3;++Kind)
		{
			FPlant& Core=Hearts[Kind];
			const FLinearColor Color=Kind==2 ? FLinearColor(.21f,.32f,.16f) :
				Kind==1 ? FLinearColor(.29f,.38f,.18f) : FLinearColor(.255f,.341f,.143f);
			Core.WoodColor=FLinearColor(.225f,.186f,.139f);
			const FVector Fork=Up*(Kind==1 ? 4.7:3.35);
			Core.Wood(-Up*.15,Fork,.23,.124,4);
			Core.Wood(Fork,Up*7.,.124,.064,3);
			for (auto& C:Core.Colors) C.A=0.f;
			for (int32 I=0;I<13;++I)
			{
				const double T=(I+.5)/13.;
				const double Size=Kind==2 ? 1.-.39*T : Kind==1 ? .91 : 1.;
				const double Reach=(1.-T*T*T)*Core.Range(1.99,3.5)*Size;
				const double Z=(Kind==1 ? 5.25+2.3*T : 4.01+3.69*T)+Core.Range(-.37,.36);
				const FVector Center=Horizontal(I*2.4+Kind)*Reach+Up*Z;
				const int32 First=Core.Colors.Num();
				Core.Crown(Center,Core.Range(1.96,2.66)*Size,Core.Range(1.23,1.87),
					Color*float(.84+.34*T+Core.Range(-.11,.13)),1);
				for (int32 N=First;N<Core.Colors.Num();++N)
					Core.Colors[N].A=.32f;
			}
		}
		const TCHAR* Key=TEXT("/Game/County/M_RoadsideLeaves");
		auto* Leaf=FPackageName::DoesPackageExist(Key) ?
			LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/County/M_RoadsideLeaves.M_RoadsideLeaves")) : nullptr;
		if (Pilot.bCounty && Leaf) Leaf=CountySky::RoadsideLeaves(S.Owner(),Leaf);
		for (int32 I=0;I<Forms;++I)
		{
			auto* Mesh=(I>=Column && Source->GetNumLODs()>=5) ? Profile(S,I==Taper) : nullptr;
			if (I>=Column && !Mesh)
				UE_LOG(LogTemp,Warning,TEXT("Roadside tree form %d using unmodified source branches"),I);
			for (int32 K=0;K<2;++K)
			{
				auto* Group=FOakStudy::Group(S,Mesh ? Mesh:Source,I==Open || Mesh!=nullptr,true);
				Groups[I][K]=Group;
				if (Leaf)
					for (int32 Slot=0;Slot<Source->GetStaticMaterials().Num();++Slot)
						if (Source->GetMaterial(Slot)->GetName()==TEXT("M_OakLeaf")) Group->SetMaterial(Slot,Leaf);
				if (!K) Group->SetCastShadow(false);
				if (!Mesh && I>=Broad) Group->MinLOD=2;
			}
		}
	}

	void Place(FFlintScene& S,uint32 Index,const FSite& Row,const FVector& P,bool bOpen,FOakStudy& Oaks)
	{
		const double* Chosen=Oaks.Selected.Find(Index);
		const bool Pine=Row.Code==7 || Row.Code==8;
		const bool Tall=Row.Code==3 || Row.Code==4 || Row.Code==10;
		const int32 Form=Chosen ? (bOpen ? Open:Stand) : Pine ? Taper : Tall ? Column : Broad;
		const uint32 Seed=Farm3ECover::SeedAt(0x61637265u+Row.Code,Row.X,Row.Y);
		const double R=ClearRadius(P,Row.Height,Chosen ? *Chosen : Row.Radius);
		int32 Choice=INDEX_NONE;
		const bool InPilot=Ledger06.bRecord && (Pilot.Areas[0].Weight(P.X,P.Y)>0. || Pilot.Areas[1].Weight(P.X,P.Y)>0.);
		if (Pilot.Replace(Row,P,R,bOpen,Choice))
		{
			const auto& Cards=Pilot.Trees[Choice].Branches;
			Ledger06.Add(Row,P,Form,InPilot,true,Choice,Cards.Component,Cards.Poses.Num()-1);
			return;
		}
		const double Limit=Chosen ? (bOpen ? 1.78:2.12) :
			(Pine ? 3.01 : Tall ? 2.62 : 2.08)*(.85+.15*((Seed>>12)%157)/156.);
		const double H=FMath::Min(double(Row.Height),Limit*R);
		const double W=R/6.30;
		const double Narrow=Chosen ? 1. : .90+.10*(Seed%103)/102.;
		const FVector Scale(W,Narrow*W,H/9.7481);
		if (Form>=Broad && Pilot.Expand(Row,P,R,H,Choice))
		{
			const auto& Cards=Pilot.Trees[Choice].Branches;
			Ledger06.Add(Row,P,Form,InPilot,false,Choice,Cards.Component,Cards.Poses.Num()-1);
			// Preserve the contact-independent shade imprint of the old core.
			Stamp06(S,P-Up*.09,W);
			return;
		}
		const auto& Core=Hearts[Form==Taper ? 2 : Form==Column ? 1:0];
		FName Batch=NAME_None;
		if (Detail05.bEnabled || (!LaneSamples.IsEmpty() && (Pilot.Areas[1].Weight(P.X,P.Y)>0. ||
			LaneSamples.ContainsByPredicate([&](const FVector2D& Q) { return (Q-FVector2D(P.X,P.Y)).SizeSquared()<125.*125.; }))))
			Batch=FName(*(Core.Name.ToString()+TEXT("Study")));
		S.Plant(Core.Name,FTransform(FRotator(0.,Row.Yaw,0.),P-Up*.09,Scale),Core.Points,Core.Colors,Batch);
		if (Ledger06.bRecord)
		{
			auto* Heart=SaddlePlant(S,Batch);
			Ledger06.Add(Row,P,Form,InPilot,false,INDEX_NONE,Heart,Heart ? Heart->GetInstanceCount()-1:INDEX_NONE);
		}
		// Individual verification only, on the locked Woods.bin index from the
		// turnaround photo. Never use a row index to choose the material.
		if (bCrownReview && Index==24608)
		{
			const auto* Tips=Groups[Form][Row.Distance<=60. || bOpen ? 1:0];
			UE_LOG(LogTemp,Display,TEXT("Crown stem=%u root=%.3f,%.3f,%.3f h=%.2f batch=%s tips=%s leaf=%s minLOD=%d lods=%d"),
				Index,P.X,P.Y,P.Z,H,*(Batch.IsNone() ? Core.Name:Batch).ToString(),
				*Tips->GetStaticMesh()->GetName(),*GetPathNameSafe(Tips->GetMaterial(1)),int32(Tips->MinLOD),Tips->GetStaticMesh()->GetNumLODs());
		}
		Poses[Form][Row.Distance<=60. || bOpen ? 1:0].Emplace(FRotator(0.,Row.Yaw,0.),P*100.-Up*9.,Scale);
		if (Chosen)
		{
			if (bOpen) ++Oaks.OpenCount; else ++Oaks.StandCount;
			Oaks.Digest^=Farm3ECover::SeedAt(Farm3ECover::SeedAt(bOpen ? 17u:23u,Row.X,Row.Y),R,H);
			Oaks.Pages.Add(FIntVector(FMath::FloorToInt32(Row.X/CrownM),FMath::FloorToInt32(Row.Y/CrownM),CrownM));
		}
	}

	void Finish()
	{
		if (!Source) return;
		if (!UtilityCells.IsEmpty()) UE_LOG(LogTemp,Display,TEXT("Living012 adjusted crowns=%d"),Pruned);
		Pilot.Finish();
		Ledger06.Save();
		int32 Count=0;
		for (int32 I=0;I<Forms;++I)
		{
			for (int32 J=0;J<2;++J)
			{
				if (Poses[I][J].IsEmpty()) continue;
				if (Detail05.bEnabled)
				{
					Detail05.Queue(Groups[I][J],Poses[I][J],FVergeDetail::Tips,nullptr,0.,
						Detail05.ShadowLevel(Groups[I][J],TEXT("P2Oak"),TEXT("P2OakLOD="),3));
					Count+=Poses[I][J].Num();
					continue;
				}
				Groups[I][J]->AddInstances(Poses[I][J],false,false,false);
				Count+=Groups[I][J]->GetInstanceCount();
			}
			UE_LOG(LogTemp,Display,TEXT("Roadside tree form=%d skyline=%d casting=%d"),
				I,Poses[I][0].Num(),Poses[I][1].Num());
		}
		if (Detail05.bEnabled)
		{
			UE_LOG(LogTemp,Display,TEXT("Roadside trees authored=%d suppressedStone=%d"),Count,RemovedStones);
		}
		else
		{
			UE_LOG(LogTemp,Display,TEXT("Roadside trees submitted=%d suppressedStone=%d"),Count,RemovedStones);
		}
	}
};
