#include "County.h"
#include "WorksArt.h"
#include <initializer_list>

namespace ValleyRoad
{
	void BridgeDeck(FFlintScene& S,FVector Center,bool bTruss,const TCHAR* Name);
}

namespace CountyRoads
{
	const FVector Up=FVector::UpVector;
	const FLinearColor White(.786f,.766f,.712f);
	const FLinearColor Gold(.873f,.499f,.036f);
	const FLinearColor Tar(.119f,.119f,.115f);
	const FLinearColor Black(.015f,.019f,.021f);
	const FLinearColor Green(.009f,.131f,.062f);
	const FLinearColor Blue(.009f,.072f,.169f);
	const FLinearColor Zinc(.285f,.302f,.324f);
	const FLinearColor Rim(.458f,.479f,.502f);

	// Cosmetic detail only. Coordinates are metres along the current span and
	// signed metres across it. Sample the same triangle diagonal as Strip so a
	// thin seal follows the surface even on a tight climbing bend.
	struct FSurfaceDetail
	{
		int32 Seals=0, Leaves=0, Stones=0;

		void Dress(FFlintScene& S,FRandomStream& Stream,const FFlintPoint& A,const FFlintPoint& B,
			double Edge,double Side,double Drop,bool bLocal)
		{
			const double Span=B.D-A.D;
			if (Span<.8) return;
			auto Point=[&](FVector2D UV,double Lift)
			{
				const double X=FMath::Abs(UV.Y);
				double L=.17,R=2.43,ZL=0.,ZR=0.;
				if (X>=Edge+.115) { L=Edge+.115; R=County::HalfWidth; ZR=Drop; }
				else if (X>=Edge) { L=Edge; R=Edge+.115; }
				else if (X>=2.86) { L=2.86; R=Edge; }
				else if (X>=2.43) { L=2.43; R=2.86; }
				if (Side<0.) { Swap(L,R); Swap(ZL,ZR); }
				L*=Side;
				R*=Side;
				const double U=UV.X/Span,V=(UV.Y-L)/(R-L);
				const FVector P=A.P+A.R*L;
				const FVector Q=B.P+B.R*R;
				const FVector Corner=U>V ? B.P+B.R*L : A.P+A.R*R;
				return P*(1.-FMath::Max(U,V))+Q*FMath::Min(U,V)+Corner*FMath::Abs(U-V)
					+Up*(Lift+FMath::Lerp(ZL,ZR,V));
			};
			// Vary the run length, direction and width. Less travelled lanes
			// carry more sealant and windblown litter than the main roads.
			if (Stream.FRand()<Span/(bLocal ? 74. : 149.))
			{
				TGuardValue<ECountyLayer> SealLayer(S.Layer,ECountyLayer::Asphalt);
				const bool bAcross=Stream.FRand()<.6f;
				const double X=Stream.FRandRange(.25f,.75f)*Span;
				const double Y=Stream.FRandRange(.69f,float(Edge-.66));
				const FVector2D Start=bAcross ? FVector2D(X,.43*Side) : FVector2D(.14,Y*Side);
				const FVector2D End=bAcross ? FVector2D(X+Span*Stream.FRandRange(-.16f,.16f),(Edge-.24)*Side)
					: FVector2D(Span-.14,(Y+Stream.FRandRange(-.36f,.36f))*Side);
				const FVector2D Axis=(End-Start).GetSafeNormal();
				const FVector2D Across(-Axis.Y,Axis.X);
				const FLinearColor Pitch=Black*Stream.FRandRange(1.3f,2.65f);
				FVector2D Prev=Start;
				double Width=.006;
				const int32 Steps=Stream.RandRange(9,16);
				const double Bow=Stream.FRandRange(-.13f,.13f);
				for (int32 I=1;I<=Steps;++I)
				{
					const double T=double(I)/Steps;
					const double Kink=Bow*4.*T*(1.-T)+Stream.FRandRange(-.065f,.065f);
					const FVector2D Next=FMath::Lerp(Start,End,T)+Across*Kink;
					const double W=I==Steps ? .005 : Stream.FRandRange(.014f,.033f);
					S.Quad(Point(Prev-Across*Width,.006),Point(Next-Across*W,.006),
						Point(Next+Across*W,.006),Point(Prev+Across*Width,.006),Pitch);
					Prev=Next;
					Width=W;
				}
				++Seals;
			}
			if (Drop==0. || Stream.FRand()>.055f*Span) return;
			TGuardValue<ECountyLayer> Litter(S.Layer,ECountyLayer::Base);
			const bool bLeaves=Stream.FRand()<(bLocal || A.P.Z>18. ? .65f : .27f);
			const bool bInset=bLeaves && Stream.FRand()<.28f;
			const double Center=Stream.FRandRange(.2f,.8f)*Span;
			const double Offset=bInset ? Edge-.34 : Edge+Stream.FRandRange(.32f,1.18f);
			const int32 Count=Stream.RandRange(2,6);
			for (int32 I=0;I<Count;++I)
			{
				const double U=FMath::Clamp(Center+Stream.FRandRange(-.52f,.52f),.11,Span-.11);
				const double V=Offset+Stream.FRandRange(-.20f,.20f);
				const FVector2D P(U,Side*V);
				const double Angle=Stream.FRandRange(0.f,6.2832f);
				const FVector2D Dir(FMath::Cos(Angle),FMath::Sin(Angle));
				const FVector2D Left(-Dir.Y,Dir.X);
				if (bLeaves)
				{
					const FVector2D Tip=Dir*Stream.FRandRange(.042f,.076f);
					const FVector2D Wing=Left*Stream.FRandRange(.016f,.036f);
					const FLinearColor Hue=FMath::Lerp(FLinearColor(.068f,.041f,.012f),
						FLinearColor(.353f,.205f,.038f),Stream.FRand());
					const FVector Stem=Point(P-Tip,.005), End=Point(P+Tip,.013);
					const FVector Rib=Point(P,.015);
					for (double Face : {-1.,1.})
					{
						const FVector A1=Point(P-Tip*.42+Wing*Face,.004);
						const FVector B1=Point(P+Tip*.27+Wing*(Face*.8),.005);
						const FLinearColor Color=Hue*float(1.+.18*Face);
						if (Face>0.) { S.Quad(Stem,Rib,B1,A1,Color); S.Tri(Rib,End,B1,Color); }
						else { S.Quad(Stem,A1,B1,Rib,Color); S.Tri(Rib,B1,End,Color); }
					}
					++Leaves;
				}
				else
				{
					const double R=Stream.FRandRange(.012f,.035f);
					const FVector P0=Point(P+Dir*R,.003);
					const FVector P1=Point(P+(Left*.74-Dir*.67)*R,.002);
					const FVector P2=Point(P-(Left*.81+Dir*.45)*R,.003);
					const FVector Peak=Point(P,R*.55+.003);
					const FLinearColor Rock=FLinearColor(.24f,.213f,.17f)*Stream.FRandRange(.42f,1.4f);
					S.Tri(P0,P1,Peak,Rock);
					S.Tri(P1,P2,Peak,Rock);
					S.Tri(P2,P0,Peak,Rock);
					++Stones;
				}
			}
		}
	};

	void Pave(FFlintScene& S,const FCountyEdge& Road,FSurfaceDetail& Detail)
	{
		TGuardValue<ECountyLayer> Pavement(S.Layer,ECountyLayer::Asphalt);
		FRandomStream Noise(7645+Road.Samples.Num());
		FRandomStream Wear(int32(GetTypeHash(Road.Id)));
		const bool bShowcase=County::Showcase();
		const bool bLocal=Road.Id==TEXT("WH") || Road.Id==TEXT("LG") || Road.Id==TEXT("BK");
		const bool bTown=Road.Id==TEXT("AW") || Road.Id==TEXT("WG");
		double NextReflector=32.;
		for (int32 I=1;I<Road.Samples.Num();++I)
		{
			const FFlintPoint& A=Road.Samples[I-1];
			const FFlintPoint& B=Road.Samples[I];
			if (A.D<County::Cut-.001 || B.D>Road.Length-County::Cut+.001) continue;
			const double D=.5*(A.D+B.D);
			const bool bDeck=Road.bBridge && FMath::Abs(A.P.X+B.P.X)<108.;
			const double Margin=FMath::Min(D,Road.Length-D)-County::Cut;
			const double Blend=FMath::SmoothStep(0.,45.,Margin);
			const float Fade=Noise.FRandRange(.857f,.997f);
			const FLinearColor Asphalt=bDeck ? FLinearColor(.254f,.242f,.214f) :
				bLocal ? FLinearColor(.159f,.152f,.131f) : A.P.Z>25. ? FLinearColor(.093f,.098f,.101f) : Tar;
			const FLinearColor Base=FMath::Lerp(Tar,Asphalt,float(Blend))*float(.985+.031*FMath::Sin(.051*D)+Noise.FRand()*.027);
			// Contiguous paint and tire tracks stay in the pavement plane, including on the grades.
			const double Edge=bLocal ? 3.36 : 3.81;
			auto Strip=[&](double L,double R,FLinearColor Color,double ZL=0.,double ZR=0.)
			{
				// Keep edge grit out of the paved strip beyond the white line on bridges and aprons.
				const bool bOuter=FMath::Min(FMath::Abs(L),FMath::Abs(R))>Edge+.1;
				S.Paving(A.P+L*A.R+Up*ZL,B.P+L*B.R+Up*ZL,B.P+R*B.R+Up*ZR,A.P+R*A.R+Up*ZR,
					Color,{L,R,bShowcase && bOuter && S.Layer!=ECountyLayer::Gravel ? 0. : Edge});
			};
			const bool bDashed=bLocal && !bDeck && Margin>33.;
			if (bDashed) Strip(-.17,.17,I%4==1 ? Gold*Fade : Base);
			else
			{
				Strip(-.17,-.055,Gold*Fade);
				Strip(-.055,.055,Base*.84f);
				Strip(.055,.17,Gold*Fade);
			}
			for (double Side : {-1.,1.})
			{
				const bool bApron=Road.bLot && Side>0. && D>36. && D<92.;
				auto Lane=[&](double L,double R,FLinearColor Color,double Drop=0.)
				{
					if (Side>0.) Strip(L,R,Color,0.,Drop);
					else Strip(-R,-L,Color,Drop,0.);
				};
				Lane(.17,2.43,Base);
				Lane(2.43,2.86,County::Enhanced() ? Base : Base*.887f);
				Lane(2.86,Edge,Base);
				Lane(Edge,Edge+.115,bApron || bDashed ? Base : White*Fade);
				const bool bPaved=bDeck || bTown || bApron;
				const double Drop=bPaved ? 0. : -.04*FMath::SmoothStep(0.,3.,Margin);
				TGuardValue<ECountyLayer> Shoulder(S.Layer,bPaved ? ECountyLayer::Asphalt : ECountyLayer::Gravel);
				Lane(Edge+.115,County::HalfWidth,bPaved ? Base*1.048f : FLinearColor(.221f,.19f,.151f)*Fade,Drop);
				if (!bDeck && !bApron)
				{
					// Feather the exposed base course into the sampled terrain.
					auto Toe=[&](const FFlintPoint& Site)
					{
						return County::RoadToe(Site,Side);
					};
					const FVector P=A.P+A.R*(Side*County::HalfWidth)+Up*Drop;
					const FVector Q=B.P+B.R*(Side*County::HalfWidth)+Up*Drop;
					const FLinearColor Gravel=FLinearColor(.153f,.127f,.082f)*Fade;
					S.Layer=ECountyLayer::Gravel;
					const FVector Profile(Side*County::HalfWidth,Side*6.33,Edge);
					if (bShowcase && Side>0.) S.Paving(P,Q,Toe(B),Toe(A),Gravel,Profile);
					else if (bShowcase) S.Paving(Q,P,Toe(A),Toe(B),Gravel,Profile);
					else if (Side>0.) S.Quad(P,Q,Toe(B),Toe(A),Gravel);
					else S.Quad(Q,P,Toe(A),Toe(B),Gravel);
					if (bShowcase && Margin>8.) Detail.Dress(S,Wear,A,B,Edge,Side,Drop,bLocal);
				}
			}
			if (D>=NextReflector && !bDashed && !bDeck)
			{
				S.Box(A.P+.012*Up,{.128,.082,.018},Black,A.T.Rotation().Yaw);
				S.Box(A.P+.021*Up,{.136,.067,.014},Gold,A.T.Rotation().Yaw);
				NextReflector=D+14.;
			}
		}
	}

	void Arrow(FFlintScene& S,FVector P,FVector Along,FVector Facing,FLinearColor Ink)
	{
		const FVector W=FVector::CrossProduct(Facing,Along);
		S.Quad(P-Along*.45-W*.097,P+Along*.05-W*.097,P+Along*.05+W*.097,P-Along*.45+W*.097,Ink);
		S.Tri(P-W*.327,P+Along*.46,P+W*.327,Ink);
	}

	void Stop(FFlintScene& S,const FFlintPoint& Out)
	{
		const FVector T=Out.T, R=Out.R;
		const FVector Bar=Out.P+Up*.009;
		S.Quad(Bar-R*3.77,Bar-R*3.77+T*.425,Bar-R*.21+T*.425,Bar-R*.21,White);
		const FVector P=Out.P-R*5.92+Up*2.06;
		S.Box(P-Up*1.03,{.078,.078,2.7},Zinc,0.,true,ECountyLayer::Metal);
		const double Yaw=T.Rotation().Yaw;
		for (int32 I=0;I<8;++I)
		{
			const double A=(I+.5)*.25*UE_DOUBLE_PI;
			const double B=A+.25*UE_DOUBLE_PI;
			const FVector U=R*FMath::Cos(A)+Up*FMath::Sin(A);
			const FVector V=R*FMath::Cos(B)+Up*FMath::Sin(B);
			const FVector Face=P+T*.067;
			const FVector Inner=Face+T*.009;
			S.Tri(Face,Face+U*.575,Face+V*.575,White);
			S.Tri(Inner,Inner+U*.534,Inner+V*.534,{.66f,.012f,.009f});
		}
		S.Text(P+T*.095,Yaw,.316,TEXT("STOP"),White);
		S.Reserve(P,1.1);
	}

	// At 90 m the old masked font's strokes projected to fractions of a pixel.
	// Draw opaque, condensed capitals directly into the same static sections
	// as the arrows. Distances stay tied to the graph, with no per-frame labels.
	struct FGuideFace
	{
		FFlintScene& Scene;
		FVector Right;

		// Widths in units of a 12-unit cap height, plus tracking between glyphs.
		static double Width(TCHAR C)
		{
			if (C=='I' || C=='.') return 2.3;
			if (C==' ') return 3.2;
			if (C=='W' || C=='M') return 10.;
			return 8.;
		}

		void Label(FVector Center,const FString& Text,double Height,double MaxWidth,FLinearColor Ink) const
		{
			constexpr double Tracking=2.3;
			double Units=-Tracking;
			for (TCHAR C : Text) Units+=Width(C)+Tracking;
			if (Units<=0.) return;
			const double ScaleX=FMath::Min(Height/12.,MaxWidth/Units);
			const double ScaleY=Height/12.;
			FVector Origin=Center-Right*(Units*.5*ScaleX)+Up*(6.*ScaleY);
			auto Point=[&](FVector2D V) { return Origin+Right*(ScaleX*V.X)-Up*(ScaleY*V.Y); };

			// Polyline centre strokes. Square caps meet flush at the baseline
			// and overlap within the ink at each joint. Keep all faces toward
			// the rider so the entire inscription receives the same lighting.
			auto Stroke=[&](std::initializer_list<FVector2D> Path)
			{
				FVector2D Previous=*Path.begin();
				for (const FVector2D* It=Path.begin()+1;It!=Path.end();++It)
				{
					const FVector2D D=(*It-Previous).GetSafeNormal();
					const FVector2D W(-D.Y*1.05,D.X*1.05);
					const FVector2D A=Previous-D*(It==Path.begin()+1 ? 1. : .43);
					const FVector2D B=*It+D*(It+1==Path.end() ? 1. : .43);
					Scene.Quad(Point(A-W),Point(B-W),Point(B+W),Point(A+W),Ink);
					Previous=*It;
				}
			};
			for (TCHAR C : Text)
			{
				switch (C)
				{
				case ' ': break;
				case 'A': Stroke({{1,11},{3.7,1},{4.3,1},{7,11}}); Stroke({{2.4,8},{5.6,8}}); break;
				case 'B': Stroke({{1,11},{1,1},{5.5,1},{7,2.4},{7,4.6},{5.5,6},{1,6}});
					Stroke({{5.5,6},{7,7.4},{7,9.6},{5.5,11},{1,11}}); break;
				case 'C': Stroke({{7,3},{7,2.5},{5.5,1},{2.5,1},{1,2.5},{1,9.5},{2.5,11},{5.5,11},{7,9.5},{7,9}}); break;
				case 'D': Stroke({{1,11},{1,1},{4.8,1},{7,3.2},{7,8.8},{4.8,11},{1,11}}); break;
				case 'E': Stroke({{7,1},{1,1},{1,11},{7,11}}); Stroke({{1,6},{5.8,6}}); break;
				case 'F': Stroke({{7,1},{1,1},{1,11}}); Stroke({{1,6},{5.8,6}}); break;
				case 'G': Stroke({{7,2.6},{5.4,1},{2.5,1},{1,2.5},{1,9.5},{2.5,11},{5.5,11},{7,9.5},{7,6},{5,6}}); break;
				case 'H': Stroke({{1,1},{1,11}}); Stroke({{1,6},{7,6}}); Stroke({{7,1},{7,11}}); break;
				case 'I': Stroke({{1.15,1},{1.15,11}}); break;
				case 'J': Stroke({{7,1},{7,9.5},{5.5,11},{2.5,11},{1,9.5},{1,8}}); break;
				case 'K': Stroke({{1,1},{1,11}}); Stroke({{1,7.6},{6.8,1.2}}); Stroke({{3.7,5.4},{7,10.8}}); break;
				case 'L': Stroke({{1,1},{1,11},{7,11}}); break;
				case 'M': Stroke({{1,11},{1,1},{5,8},{9,1},{9,11}}); break;
				case 'N': Stroke({{1,11},{1,1},{7,11},{7,1}}); break;
				case 'O': case '0': Stroke({{4,1},{2.5,1},{1,2.5},{1,9.5},{2.5,11},{5.5,11},{7,9.5},{7,2.5},{5.5,1},{4,1}}); break;
				case 'P': case 'R':
					Stroke({{1,11},{1,1},{5.5,1},{7,2.5},{7,4.8},{5.5,6.3},{1,6.3}});
					if (C=='R') Stroke({{4.3,6.3},{7,10.9}});
					break;
				case 'Q': Stroke({{4,1},{2.5,1},{1,2.5},{1,9},{2.5,10.5},{5.5,10.5},{7,9},{7,2.5},{5.5,1},{4,1}});
					Stroke({{4.7,8.3},{7,10.9}}); break;
				case 'S': Stroke({{6.8,2.4},{5.4,1},{2.4,1},{1,2.4},{1,4.1},{2.4,5.4},{5.6,6.6},{7,7.9},{7,9.6},{5.6,11},{2.4,11},{1,9.6}}); break;
				case 'T': Stroke({{1,1},{7,1}}); Stroke({{4,1},{4,11}}); break;
				case 'U': Stroke({{1,1},{1,9.5},{2.5,11},{5.5,11},{7,9.5},{7,1}}); break;
				case 'V': Stroke({{1,1},{3.7,11},{4.3,11},{7,1}}); break;
				case 'W': Stroke({{1,1},{2.2,11},{5,4},{7.8,11},{9,1}}); break;
				case 'X': Stroke({{1,1},{7,11}}); Stroke({{7,1},{1,11}}); break;
				case 'Y': Stroke({{1,1},{4,6},{7,1}}); Stroke({{4,6},{4,11}}); break;
				case 'Z': Stroke({{1,1},{7,1},{1,11},{7,11}}); break;
				case '1': Stroke({{2,3},{4.5,1},{4.5,11}}); Stroke({{2,11},{7,11}}); break;
				case '2': Stroke({{1,2.6},{2.6,1},{5.4,1},{7,2.6},{7,4.5},{1,10},{1,11},{7,11}}); break;
				case '3': Stroke({{1,2.3},{2.4,1},{5.5,1},{7,2.5},{7,4.6},{5.6,6},{4,6}});
					Stroke({{5.6,6},{7,7.4},{7,9.5},{5.5,11},{2.4,11},{1,9.7}}); break;
				case '4': Stroke({{6,11},{6,1},{1,7},{1,8},{7,8}}); break;
				case '5': Stroke({{7,1},{1,1},{1,5.6},{5.5,5.6},{7,7.1},{7,9.5},{5.5,11},{2.4,11},{1,9.6}}); break;
				case '6': Stroke({{6.6,2.1},{5.5,1},{2.5,1},{1,2.5},{1,9.5},{2.5,11},{5.5,11},{7,9.5},{7,7.4},{5.6,6},{1,6}}); break;
				case '7': Stroke({{1,1},{7,1},{7,2},{2.5,11}}); break;
				case '8': Stroke({{4,6},{2.4,6},{1,4.6},{1,2.4},{2.4,1},{5.6,1},{7,2.4},{7,4.6},{5.6,6},{4,6}});
					Stroke({{2.4,6},{1,7.4},{1,9.6},{2.4,11},{5.6,11},{7,9.6},{7,7.4},{5.6,6}}); break;
				case '9': Stroke({{1.4,9.9},{2.5,11},{5.5,11},{7,9.5},{7,2.5},{5.5,1},{2.5,1},{1,2.5},{1,4.6},{2.4,6},{7,6}}); break;
				case '.': Stroke({{1.15,10.7},{1.15,11}}); break;
				default: ensureMsgf(false,TEXT("Unsupported County sign glyph %c"),C); break;
				}
				Origin+=Right*(ScaleX*(Width(C)+Tracking));
			}
		}
	};

	void Label(FFlintScene& S,FVector Right,FVector Center,const FString& Text,double Height,double MaxWidth,FLinearColor Ink)
	{
		FGuideFace{S,Right}.Label(Center,Text,Height,MaxWidth,Ink);
	}

	// One roadside guide in advance of each decision, in both directions of travel.
	// Arrows use the actual angle at the mouth so a fork reads differently from a T.
	void Sign(FFlintScene& S,const FCounty& Map,int32 NodeIndex,int32 Inbound)
	{
		const auto& Node=Map.Nodes[NodeIndex];
		const auto& Approach=Map.Edges[Inbound];
		const auto At=Approach.Out(NodeIndex,50.);
		const FVector P=At.P-At.R*10.18;
		const FVector T=At.T;
		const FVector R=-At.R;
		const double Yaw=T.Rotation().Yaw;
		struct FExit
		{
			double Angle;
			int32 Node;
			double Miles;
		};
		TArray<FExit,TInlineAllocator<4>> Exits;
		for (int32 I : Node.Edges)
		{
			if (I==Inbound) continue;
			const auto& Edge=Map.Edges[I];
			const FVector Heading=Edge.Out(NodeIndex,County::Cut).T;
			const double Theta=FMath::Atan2(Heading.Dot(R),Heading.Dot(-T));
			Exits.Add(FExit{Theta,Edge.Other(NodeIndex),Edge.Length/1609.344});
		}
		Exits.Sort([](const FExit& A,const FExit& B) { return A.Angle<B.Angle; });
		// Leave the inner edge outside both shoulder and guardrail. This
		// panel is on the last level section before the junction. Move it
		// upstream so the rider can read the exits before the stop line.
		constexpr double PanelWidth=8.90, PostOffset=3.19;
		constexpr double HeaderHeight=1.10, RowHeight=1.17;
		const double Height=HeaderHeight+Exits.Num()*RowHeight;
		const FVector Center=P+Up*(1.76+Height*.5);
		for (double Y : {-PostOffset,PostOffset})
		{
			S.Box(Center+R*Y-T*.155-Up*1.13,{.18,.17,Height+2.09},Zinc,Yaw,true,ECountyLayer::Metal);
			S.Box(P+R*Y+Up*.059,{.36,.34,.54},Rim,Yaw,true,ECountyLayer::Metal);
		}
		S.Box(Center,{.145,PanelWidth+.19,Height+.19},White,Yaw,true,ECountyLayer::Metal);
		if (County::Enhanced())
		{
			TGuardValue<ECountyLayer> Hardware(S.Layer,ECountyLayer::Metal);
			S.Box(Center-T*.084,{.026,PanelWidth+.19,Height+.19},Rim,Yaw);
			for (double Z : {-.38,0.,.38})
			{
				const FVector Rib=Center-T*.124+Up*(Height*Z);
				S.Box(Rib,{.072,PanelWidth,.094},Zinc,Yaw);
				for (double Side : {-1.,1.})
					S.Box(Rib+R*(Side*PostOffset)-T*.135,{.049,.273,.196},Rim,Yaw);
			}
		}
		S.Box(Center+T*.079,{.035,PanelWidth,Height},Green,Yaw);
		const FVector Header=Center+Up*((Height-HeaderHeight)*.5);
		S.Box(Header+T*.105,{.028,PanelWidth,HeaderHeight},Blue,Yaw);

		const FGuideFace Face{S,R};
		const FLinearColor Letter=FLinearColor::White;
		const FVector Legend=Header+T*.141;
		Face.Label(Legend-R*.91,Node.Name.ToUpper(),.78,6.59,Letter);
		Face.Label(Legend+R*3.46,TEXT("MILES"),.51,1.63,Letter);
		for (int32 I=0;I<Exits.Num();++I)
		{
			const FExit& Exit=Exits[I];
			const FVector Row=Legend-Up*(HeaderHeight*.5+(I+.5)*RowHeight);
			Face.Label(Row-R*.37,Map.Nodes[Exit.Node].Name.ToUpper(),.84,5.64,Letter);
			Face.Label(Row+R*3.46,FString::Printf(TEXT("%.1f"),Exit.Miles),.71,1.51,Letter);
			Arrow(S,Row-R*3.83,R*FMath::Sin(Exit.Angle)+Up*FMath::Cos(Exit.Angle),T,Letter);
		}
		S.Reserve(P,PanelWidth*.5+.7);
	}

	void Intersection(FFlintScene& S,const FCounty& Map,int32 Index)
	{
		const auto& Node=Map.Nodes[Index];
		for (int32 I=0;I<Node.Polygon.Num();++I)
		{
			const FVector A=Node.Polygon[I];
			const FVector B=Node.Polygon[(I+1)%Node.Polygon.Num()];
			TGuardValue<ECountyLayer> Pavement(S.Layer,ECountyLayer::Asphalt);
			S.Tri(Node.P,A,B,Tar);
			// Exposed junction perimeter has a shallow asphalt fascia. At the
			// connected mouths this face stays under the lane surface.
			S.Quad(A,B,B-Up*.22,A-Up*.22,Tar*.72f);
		}
		// Leave the most nearly straight pair uninterrupted. Use an all-way stop
		// at a true Y, where no two arms form an obvious priority road.
		int32 MainA=INDEX_NONE, MainB=INDEX_NONE;
		double Best=-.63;
		for (int32 A : Node.Edges)
		{
			const FVector Forward=Map.Edges[A].Out(Index,County::Cut).T;
			for (int32 B : Node.Edges)
			{
				const double Alignment=Forward.Dot(Map.Edges[B].Out(Index,County::Cut).T);
				if (Alignment<Best)
				{
					Best=Alignment;
					MainA=A;
					MainB=B;
				}
			}
		}
		for (int32 I : Node.Edges)
		{
			const auto& Edge=Map.Edges[I];
			if (Node.Edges.Num()>2)
			{
				Sign(S,Map,Index,I);
				if (I!=MainA && I!=MainB) Stop(S,Edge.Out(Index,20.));
			}
			if (Node.Id!=TEXT("W")) continue;
			const auto Cross=Edge.Out(Index,County::Cut);
			for (int32 J=-5;J<=5;++J)
			{
				const FVector A=Cross.P-Cross.T*2.+Cross.R*(J*.68-.216)+Up*.008;
				const FVector B=A+Cross.T*1.85;
				S.Quad(A,B,B+Cross.R*.432,A+Cross.R*.432,White);
			}
		}
	}

	// Two faces on one post. The same outside hazard points right going
	// one way and left going the other.
	void Chevron(FFlintScene& S,const FFlintPoint& Site,double Side)
	{
		const FVector P=Site.P+Site.R*(Side*5.91)+Up*1.82;
		const double Yaw=Site.T.Rotation().Yaw;
		S.Box(P-Up*1.07,{.072,.084,2.35},Zinc,Yaw,true,ECountyLayer::Metal);
		S.Box(P,{.114,.782,.983},Black,Yaw,true,ECountyLayer::Metal);
		const FVector Out=Site.R*(Side*.295);
		for (double Face : {-1.,1.})
		{
			const FVector Panel=P+Site.T*(Face*.073);
			S.Box(Panel,{.047,.72,.912},Gold,Yaw);
			const FVector Tip=Panel-Out+Site.T*(Face*.031);
			for (double V : {-.437,.437})
			{
				const FVector Tail=Tip+Out+Up*V;
				S.Quad(Tip,Tail,Tail+Out,Tip+Out,Black);
			}
		}
		S.Reserve(P,.86);
	}

	// A folded galvanized skin on the road-facing side of the existing
	// blocking beam. Match the cross section exactly at every four metre join.
	void GuardFace(FFlintScene& S,FVector P,FVector Q,FVector OutP,FVector OutQ)
	{
		constexpr double Heights[]={-.14,-.11,-.052,-.012,.012,.052,.11,.134};
		constexpr double Depths[]={.096,.142,.142,.099,.099,.142,.142,.096};
		for (int32 I=1;I<UE_ARRAY_COUNT(Heights);++I)
		{
			const FVector A=P-OutP*Depths[I-1]+Up*Heights[I-1];
			const FVector B=Q-OutQ*Depths[I-1]+Up*Heights[I-1];
			const FVector C=Q-OutQ*Depths[I]+Up*Heights[I];
			const FVector D=P-OutP*Depths[I]+Up*Heights[I];
			const FLinearColor Metal=I==4 ? Zinc*.68f : Zinc;
			if ((Q-P).Cross(Up).Dot(OutP)<0.) S.Quad(A,B,C,D,Metal);
			else S.Quad(D,C,B,A,Metal);
		}
		// Pressed washers at the splice and a narrow vertical lap seam.
		const double Yaw=(Q-P).Rotation().Yaw;
		for (double Z : {-.079,.079})
		{
			const FVector Bolt=FMath::Lerp(P,Q,.041)-OutP*.145+Up*Z;
			S.Box(Bolt,{.048,.012,.044},Rim,Yaw);
			S.Box(Bolt-OutP*.009,{.024,.016,.024},Zinc*.57f,Yaw);
			S.Box(FMath::Lerp(P,Q,.024)-OutP*.144+Up*Z,{.009,.008,.06},Zinc*.61f,Yaw);
		}
	}

	void Roadside(FFlintScene& S,const FCountyEdge& Edge)
	{
		double LastChevron=-80.;
		for (double D=60.;D<Edge.Length-60.;D+=4.)
		{
			const auto A=Edge.At(D);
			if ((Edge.bBridge && FMath::Abs(A.P.X)<100.) || (Edge.bLot && D<=110.)) continue;
			const double Curve=Edge.At(D-27.).R.Dot(Edge.At(D+27.).T);
			const double Magnitude=FMath::Abs(Curve);
			if (Magnitude>.179 && (A.P.Z>15. || Magnitude>.335))
			{
				const double Side=Curve>0. ? -1. : 1.;
				const auto B=Edge.At(D+4.);
				const FVector P=A.P+A.R*(Side*5.08)+Up*.546;
				const FVector Q=B.P+B.R*(Side*5.08)+Up*.546;
				S.Beam(P,Q,.174,.284,Zinc,true,ECountyLayer::Metal);
				if (County::Showcase()) GuardFace(S,P,Q,A.R*Side,B.R*Side);
				if (County::Enhanced() && FMath::Fmod(D,16.)==0.) County::Reflector(S,P,Q);
				S.Beam(P+Up*.127,Q+Up*.127,.206,.054,Rim);
				S.Box(P+A.R*(Side*.136)-Up*.286,{.152,.144,.882},Zinc,A.T.Rotation().Yaw,true,ECountyLayer::Metal);
				if (Magnitude>.289 && D-LastChevron>=24.)
				{
					Chevron(S,A,Side);
					LastChevron=D;
				}
			}
			else if (FMath::Fmod(D,60.)==0. && A.P.X>0.)
			{
				for (double Side : {-1.,1.})
				{
					const FVector P=A.P+A.R*(Side*5.31);
					const double Yaw=A.T.Rotation().Yaw;
					S.Box(P+Up*.31,{.07,.093,.869},White,Yaw);
					S.Box(P+Up*.603,{.083,.109,.215},Black,Yaw);
					S.Box(P+Up*.602,{.093,.073,.088},White,Yaw);
				}
			}
		}
	}

	void Bridge(FFlintScene& S,const FCountyEdge& Edge)
	{
		// All four bridge centers are straight and level either side of X=0.
		const bool bMill=Edge.Id==TEXT("KL");
		const bool bDam=Edge.Id==TEXT("SF");
		const auto* Mid=Edge.Samples.FindByPredicate([](const FFlintPoint& A) { return FMath::Abs(A.P.X)<12.; });
		if (!Mid) return;
		const FVector Center(0.,Mid->P.Y,Mid->P.Z);
		ValleyRoad::BridgeDeck(S,Center,Edge.Id==TEXT("AB"),
			bMill ? TEXT("Mill Bridge") : bDam ? TEXT("Lookout Dam") : TEXT("Flint River"));
		for (double Side : {-1.,1.})
		{
			const FVector Rail=Center+FVector(0.,Side*4.64,0.);
			if (bMill)
			{
				const FLinearColor Iron(.047f,.126f,.122f);
				for (int32 I=-10;I<10;++I)
				{
					const FVector A=Rail+FVector(I*5.,0.,1.01);
					const FVector B=A+FVector(5.,0.,0.);
					const FVector Crown=(A+B)*.5+Up*1.84;
					S.Beam(A,Crown,.216,.166,Iron,true,ECountyLayer::Metal);
					S.Beam(Crown,B,.216,.166,Iron,true,ECountyLayer::Metal);
					S.Beam(A+Up*1.84,B+Up*1.84,.254,.217,Iron);
					S.Box(Crown,{.468,.286,.264},Iron);
				}
			}
			if (bDam)
			{
				for (int32 I=-2;I<=2;++I)
				{
					const FVector P=Rail+FVector(I*22.,0.,1.);
					const FVector Q=P+Up*5.71;
					const FVector Tip=Q+FVector(0.,-Side*1.43,.36);
					S.Cylinder(P+Up*2.85,.085,5.74,Zinc);
					S.Rod(Q,Tip,.057,Zinc);
					S.Box(Tip,{.36,.74,.188},Black);
					S.Box(Tip-Up*.102,{.323,.637,.063},White);
				}
			}
		}
	}
}

FVector County::RoadToe(const FFlintPoint& Site,double Side)
{
	FVector P=Site.P+Site.R*(Side*(6.33+.12*FMath::Cos(Site.D*.281)));
	P.Z=FCounty::Get().Ground(P)-.046;
	return P;
}

// The asphalt is raised 14 cm above the subgrade. Use the same sloping gravel
// faces for contact and rendering, including junctions and the back of each lot.
const TArray<County::FFillet>& County::Fillets()
{
	static const TArray<FFillet> Quads=[]
	{
		TArray<FFillet> Result;
		const auto& Map=FCounty::Get();
		auto Foot=[&](FVector P)
		{
			P.Z=Map.Ground(P)-.02;
			return P;
		};
		for (const auto& E : Map.Edges)
		{
			if (!E.bLot) continue;
			const auto A=E.At(36.), B=E.At(92.);
			const FVector T=A.P+A.R*33., R=B.P+B.R*33.;
			const FVector L=Foot(T+(-A.T+A.R)*.76), H=Foot(R+(A.T+A.R)*.76);
			Result.Add(FFillet{T,R,H,L});
			for (double Sign : {-1.,1.})
			{
				FVector V=(Sign<0. ? A.P : B.P)+A.R*HalfWidth;
				FVector F=Foot(V+A.T*(Sign*.62));
				for (int32 J=1;J<=14;++J)
				{
					const FVector W=V+A.R*(27.5/14.);
					const FVector G=J==14 ? (Sign<0. ? L : H) :
						Foot(W+A.T*(Sign*(.78+.16*FMath::Cos(J*1.7))));
					Result.Add(Sign>0. ? FFillet{V,F,G,W} : FFillet{V,W,G,F});
					V=W;
					F=G;
				}
			}
		}
		for (const auto& Node : Map.Nodes)
		{
			const auto& Ring=Node.Polygon;
			// Offset along the outward bisector at the join between adjacent faces.
			auto Outer=[&](int32 I)
			{
				const FVector P=Ring[I];
				const FVector T=(Ring[(I+1)%Ring.Num()]-Ring[(I+Ring.Num()-1)%Ring.Num()]).GetSafeNormal2D();
				return Foot(P+FVector(T.Y,-T.X,0.)*.84);
			};
			for (int32 I=0,J=Ring.Num()-1;I<Ring.Num();J=I++)
			{
				const FVector A=Ring[J], B=Ring[I];
				if (FMath::IsNearlyEqual(FVector::Dist2D(A,B),2.*HalfWidth,.001) &&
					FMath::IsNearlyEqual(FVector::Dist2D((A+B)*.5,Node.P),Cut,.001)) continue;
				Result.Add(FFillet{A,Outer(J),Outer(I),B});
			}
		}
		return Result;
	}();
	return Quads;
}

void County::BuildRoads(FFlintScene& S)
{
	const auto& Map=FCounty::Get();
	const bool bBefore=S.bCastLandscapeShadows;
	S.bCastLandscapeShadows=false;
	CountyRoads::FSurfaceDetail Detail;
	for (const auto& Edge : Map.Edges) CountyRoads::Pave(S,Edge,Detail);
	if (Showcase()) UE_LOG(LogTemp,Display,TEXT("County pavement seals=%d leaves=%d stones=%d"),Detail.Seals,Detail.Leaves,Detail.Stones);
	for (int32 I=0;I<Map.Nodes.Num();++I) CountyRoads::Intersection(S,Map,I);
	{
		TGuardValue<ECountyLayer> Gravel(S.Layer,ECountyLayer::Gravel);
		for (const auto& Q : Fillets()) S.Quad(Q.A,Q.B,Q.C,Q.D,{.151f,.132f,.096f});
	}
	S.bCastLandscapeShadows=true;
	for (const auto& Edge : Map.Edges)
	{
		if (Edge.bBridge) CountyRoads::Bridge(S,Edge);
		CountyRoads::Roadside(S,Edge);
	}
	S.bCastLandscapeShadows=bBefore;
}
