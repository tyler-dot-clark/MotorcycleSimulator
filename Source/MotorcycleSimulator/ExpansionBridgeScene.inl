// Private to FlintScene. Keep physical triangles identical to the engineering
// proof, including the open spaces between the low road's posts.
#include "ExpansionBridge.h"

namespace ExpansionBridge
{
	static void Build(FFlintScene& S)
	{
		const ECountyLayer Previous=S.Layer;
		for (const FSpan& Span:Spans())
		{
			const bool Open=Span.Key==TEXT("W14");
			const FVector Origin(Span.Sections[0].Left.X,Span.Sections[0].Left.Y,0.);
			auto Piece=[&](ECountyLayer Finish,bool Solid)
			{
				auto* Part=S.Impl.Part<UProceduralMeshComponent>();
				Part->SetRelativeLocation(Origin*100.);
				Part->SetCastShadow(Solid);
				auto* Surface=S.Impl.Layers[int32(Finish)];
				Part->SetMaterial(0,Surface ? Surface : S.Impl.Surface);
				if (Solid)
				{
					Part->bUseComplexAsSimpleCollision=true;
					Part->SetCollisionObjectType(ECC_WorldStatic);
					Part->SetCollisionResponseToAllChannels(ECR_Ignore);
					Part->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
					Part->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
					Part->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
					Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
				}
				Part->ComponentTags.Add(FName(*Span.Key));
				return Part;
			};
			auto Face=[&](FProcMeshSection& Out,const FTriangle& T,FLinearColor Color,bool Flip=false)
			{
				// Positive Z in ESU in the file. Unreal wants A,C,B. The
				// proof's soffit and outer fascia face the inside of the slab.
				const FVector N=FVector::CrossProduct(T.B-T.A,T.C-T.A).GetSafeNormal()*(Flip ? -1. : 1.);
				const FVector U=FVector::CrossProduct(FMath::Abs(N.Z)>.9 ? FVector::RightVector : FVector::UpVector,N).GetSafeNormal();
				const FVector V=FVector::CrossProduct(N,U);
				for (const FVector& P:{T.A,Flip ? T.B : T.C,Flip ? T.C : T.B})
				{
					Out.ProcIndexBuffer.Add(Out.ProcVertexBuffer.Num());
					auto& Vertex=Out.ProcVertexBuffer.AddDefaulted_GetRef();
					const FVector Q=P-Origin;
					Vertex.Position=100.*Q;
					Vertex.Normal=N;
					Vertex.Tangent=FProcMeshTangent(U,false);
					Vertex.UV0=FVector2D(U.Dot(Q),V.Dot(Q));
					const float Patina=float(.90+.06*FMath::Sin(Q.X*.78+Q.Y*.5)+.04*FMath::Cos(Q.X*2.31-Q.Y*1.7));
					Vertex.Color=(Color*Patina).ToFColor(true);
					Out.SectionLocalBox+=Vertex.Position;
				}
			};
			auto Commit=[](UProceduralMeshComponent* Part,FProcMeshSection& Out,bool Solid)
			{
				Out.bEnableCollision=Solid;
				Part->SetProcMeshSection(0,Out);
				Part->RegisterComponent();
			};
			FProcMeshSection Structure,Guard,Stream;
			for (const auto& T:Span.Fascia) Face(Structure,T,{.24f,.222f,.19f},true);
			for (const auto& T:Span.Soffit) Face(Structure,T,{.151f,.14f,.115f},true);
			for (const auto& T:Span.Seats) Face(Structure,T,{.185f,.167f,.14f});
			for (const auto& T:Span.Protection)
				Face(Guard,T,Open ? FLinearColor(.23f,.224f,.202f) : FLinearColor(.333f,.313f,.275f));
			for (const auto& T:Span.Water) Face(Stream,T,{.036f,.073f,.056f});
			auto* Slab=Piece(ECountyLayer::Concrete,true);
			auto* Rail=Piece(Open ? ECountyLayer::Metal : ECountyLayer::Concrete,true);
			Commit(Slab,Structure,true);
			Commit(Rail,Guard,true);
			Commit(Piece(ECountyLayer::Water,false),Stream,false);
			UE_LOG(LogTemp,Display,TEXT("ExpansionBridge components %s structure=%s guard=%s"),
				*Span.Key,*Slab->GetName(),*Rail->GetName());

			if (Span.DrainRoof>0.)
			{
				// Set stone facing into the sloping jambs. Each course
				// follows its own portal datum, never the road's center height.
				S.Layer=ECountyLayer::Rock;
				for (int32 End:{0,Span.Sections.Num()-1})
				{
					const auto& Pair=Span.Sections[End];
					const FVector Across=(Pair.Right-Pair.Left).GetSafeNormal2D();
					const FVector Out=FVector(Across.Y,-Across.X,0.)*(End ? 1. : -1.);
					for (int32 Side:{-1,1})
					for (int32 Course=0;Course<(Span.DrainRoof<1. ? 5 : 6);++Course)
					{
						const FVector Point=(Side<0 ? Pair.Left : Pair.Right)+Across*(.10*Side)+Out*.017;
						const double H=-.19+.18*Course;
						const float Value=.73f+.07f*((Course*7+Side+9)%5);
						S.Box(Point+FVector(0.,0.,H),{.084,.195,.172},FLinearColor(.22f,.18f,.14f)*Value,Out.Rotation().Yaw);
					}
				}
				continue;
			}
			// End marks read from either direction at headlight height. Tuck
			// the stripes against the guard face, outside the wheel margins.
			S.Layer=ECountyLayer::Metal;
			for (int32 End:{0,Span.Sections.Num()-1})
			{
				const auto& Pair=Span.Sections[End];
				const FVector Across=(Pair.Right-Pair.Left).GetSafeNormal2D();
				const FVector Out=FVector(Across.Y,-Across.X,0.)*(End ? 1. : -1.);
				for (int32 Side:{-1,1})
				{
					const FVector In=Across*double(-Side);
					const FVector Board=(Side<0 ? Pair.Left : Pair.Right)+In*.15+Out*.012+FVector(0,0,.53);
					S.Box(Board,{.027,.24,.69},{.024f,.022f,.018f},Out.Rotation().Yaw);
					for (double H:{-.20,0.,.20})
					{
						const FVector Center=Board+Out*.019+FVector(0,0,H);
						S.Beam(Center-In*.112+FVector(0,0,.088),Center+In*.112-FVector(0,0,.088),.011,.077,{.84f,.47f,.046f});
					}
				}
			}
		}
		S.Layer=Previous;
	}
}
