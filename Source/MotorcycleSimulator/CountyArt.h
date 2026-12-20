#pragma once
#include "CoreMinimal.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GlobalRenderResources.h"
#include "Styling/CoreStyle.h"
#include "TextureResource.h"

namespace CountyCartography
{
	using V=FVector2D;
	using C=FLinearColor;
	inline const C Ink(.003f,.011f,.013f),White(.96f,.99f,1.f),Mint(.024f,.94f,.62f),Pale(.63f,.77f,.78f);
	inline C Alpha(C Color,double Opacity) { Color.A=float(Opacity); return Color; }

	// Batched geometry in physical pixel coordinates for the atlas and riding HUD.
	struct FArt
	{
		UCanvas& Canvas;
		const double S;
		FCanvasTriangleItem Mesh{V::ZeroVector,V::ZeroVector,V::ZeroVector,GWhiteTexture};

		FArt(UCanvas& InCanvas,double Scale):Canvas(InCanvas),S(Scale)
		{
			Mesh.BlendMode=SE_BLEND_Translucent;
			Mesh.TriangleList.Reset();
		}
		~FArt(){ Flush(); }

		void Flush(const FTexture* Surface=GWhiteTexture)
		{
			if (!Mesh.TriangleList.Num()) return;
			Mesh.Texture=Surface;
			Canvas.DrawItem(Mesh);
			Mesh.TriangleList.Reset();
		}
		FCanvasUVTri& Tri(V A,V B,V D,C Ca,C Cb,C Cd)
		{
			auto& T=Mesh.TriangleList.AddDefaulted_GetRef();
			T.V0_Pos=A; T.V1_Pos=B; T.V2_Pos=D;
			T.V0_Color=Ca; T.V1_Color=Cb; T.V2_Color=Cd;
			T.V0_UV=T.V1_UV=T.V2_UV=V::ZeroVector;
			return T;
		}
		void Quad(V A,V B,V D,V E,C Top,C Bottom)
		{
			Tri(A,B,D,Top,Top,Bottom);
			Tri(D,E,A,Bottom,Bottom,Top);
		}
		void Gradient(V P,V Size,C Top,C Bottom)
		{
			Quad(P,P+V(Size.X,0),P+Size,P+V(0,Size.Y),Top,Bottom);
		}
		void Box(V P,V Size,C Color) { Gradient(P,Size,Color,Color); }

		// One pixel feather works at any viewport density.
		void Line(V A,V B,double Width,C Color)
		{
			const V D=(B-A).GetSafeNormal();
			const V N(-D.Y,D.X),I=N*FMath::Max(.08,(Width-1.)*.5),O=I+N;
			A-=D*.37; B+=D*.37;
			Quad(A-I,B-I,B+I,A+I,Color,Color);
			const C Fade=Alpha(Color,0.);
			Quad(A-O,B-O,B-I,A-I,Fade,Color);
			Quad(A+I,B+I,B+O,A+O,Color,Fade);
		}
		static V Polar(double Turns)
		{
			double Sin,Cos;
			FMath::SinCos(&Sin,&Cos,Turns*UE_DOUBLE_TWO_PI);
			return {Cos,Sin};
		}
		void Disc(V P,double Radius,C Color,double Hole=0.,int32 Steps=36)
		{
			const C Clear=Alpha(Color,0.);
			V A(1.,0.);
			const double Outer=FMath::Max(.1,Radius-.5);
			const double Inner=FMath::Min(Hole+.5,Outer);
			for (int32 I=1;I<=Steps;++I)
			{
				const V B=Polar(double(I)/Steps);
				if (Hole<=0.) Tri(P,P+A*Outer,P+B*Outer,Color,Color,Color);
				else
				{
					Quad(P+A*(Inner-1.),P+B*(Inner-1.),P+B*Inner,P+A*Inner,Clear,Color);
					Quad(P+A*Inner,P+B*Inner,P+B*Outer,P+A*Outer,Color,Color);
				}
				Quad(P+A*Outer,P+B*Outer,P+B*(Outer+1.),P+A*(Outer+1.),Color,Clear);
				A=B;
			}
		}
		void Panel(V P,V Size,double Radius,C Color,UTexture2D* Photo=nullptr)
		{
			if (Photo && !Photo->GetResource()) return;
			if (Photo) Flush();
			const V Mid=P+Size*.5;
			const V Corners[]={ P+Size-V(Radius,Radius),P+V(Radius,Size.Y-Radius),
				P+V(Radius,Radius),P+V(Size.X-Radius,Radius) };
			V A=P+V(Size.X,Radius);
			for (int32 I=0;I<4;++I)
				for (int32 J=0;J<=8;++J)
				{
					const V B=Corners[I]+Polar((I+J*.125)*.25)*Radius;
					auto& T=Tri(Mid,A,B,Color,Color,Color);
					if (Photo)
					{
						T.V0_UV={.5,.5}; T.V1_UV=(A-P)/Size; T.V2_UV=(B-P)/Size;
					}
					A=B;
				}
			if (Photo) Flush(Photo->GetResource());
		}
		FSlateFontInfo Font(double Pt,const TCHAR* Style) const
		{
			return FCoreStyle::GetDefaultFontStyle(Style,FMath::Max(6,FMath::RoundToInt(Pt*S)));
		}
		V Measure(const FString& Text,double Pt,const TCHAR* Style=TEXT("Bold")) const
		{
			return V(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text,Font(Pt,Style)));
		}
		// Y always denotes the optical center. Anchor 0 = left, .5 = middle, 1 = right.
		void Label(const FString& Text,V P,double Pt,C Color,double Anchor=0.,
			const TCHAR* Style=TEXT("Bold"),bool bHalo=false)
		{
			Flush();
			const V Size=Measure(Text,Pt,Style);
			P-=V(Size.X*Anchor,Size.Y*.5);
			FCanvasTextItem Item(V(FMath::RoundToDouble(P.X),FMath::RoundToDouble(P.Y)),FText::FromString(Text),Font(Pt,Style),Color);
			Item.Font=GEngine->GetMediumFont();
			if (bHalo)
			{
				Item.bOutlined=true;
				Item.OutlineColor=Ink;
				Item.EnableShadow(Ink,{0.,2.});
			}
			Canvas.DrawItem(Item);
		}
	};
}
