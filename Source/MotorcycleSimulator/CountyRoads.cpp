#include "County.h"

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
						FVector P=Site.P+Site.R*(Side*(6.33+.12*FMath::Cos(Site.D*.281)));
						P.Z=FCounty::Get().Ground(P)-.046;
						return P;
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
		S.Quad(P-Along*.28-W*.053,P+Along*.05-W*.053,P+Along*.05+W*.053,P-Along*.28+W*.053,Ink);
		S.Tri(P-W*.196,P+Along*.308,P+W*.196,Ink);
	}

	void Stop(FFlintScene& S,const FFlintPoint& Out)
	{
		const FVector T=Out.T, R=Out.R;
		const FVector Bar=Out.P+Up*.009;
		S.Quad(Bar-R*3.77,Bar-R*3.77+T*.425,Bar-R*.21+T*.425,Bar-R*.21,White);
		const FVector P=Out.P-R*5.92+Up*2.06;
		S.Box(P-Up*1.03,{.078,.078,2.7},Zinc);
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

	// One roadside guide in advance of each decision, in both directions of travel.
	// Arrows use the actual angle at the mouth so a fork reads differently from a T.
	void Sign(FFlintScene& S,const FCounty& Map,int32 NodeIndex,int32 Inbound)
	{
		const auto& Node=Map.Nodes[NodeIndex];
		const auto& Approach=Map.Edges[Inbound];
		const auto At=Approach.Out(NodeIndex,38.);
		const FVector P=At.P-At.R*8.86;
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
		const double Height=.87+Exits.Num()*.825;
		const FVector Center=P+Up*(1.76+Height*.5);
		for (double Y : {-2.45,2.45})
		{
			S.Box(Center+R*Y-T*.135-Up*1.13,{.16,.13,Height+2.09},Zinc,Yaw);
			S.Box(P+R*Y+Up*.059,{.29,.28,.54},Rim,Yaw);
		}
		S.Box(Center,{.145,6.49,Height+.09},White,Yaw);
		if (County::Enhanced())
		{
			TGuardValue<ECountyLayer> Hardware(S.Layer,ECountyLayer::Metal);
			S.Box(Center-T*.084,{.026,6.49,Height+.09},Rim,Yaw);
			for (double Z : {-.38,0.,.38})
			{
				const FVector Rib=Center-T*.124+Up*(Height*Z);
				S.Box(Rib,{.072,6.36,.094},Zinc,Yaw);
				for (double Side : {-1.,1.})
					S.Box(Rib+R*(Side*2.45)-T*.095,{.049,.273,.196},Rim,Yaw);
			}
		}
		S.Box(Center+T*.079,{.035,6.38,Height},Green,Yaw);
		const FVector Header=Center+Up*(Height*.5-.406);
		S.Box(Header+T*.105,{.028,6.38,.813},Blue,Yaw);
		S.Text(Header+T*.139,Yaw,.566,Node.Name.ToUpper(),White);
		for (int32 I=0;I<Exits.Num();++I)
		{
			const FExit& Exit=Exits[I];
			const int32 Home=Map.HomeEdge[NodeIndex];
			const bool bReturn=Home!=INDEX_NONE && Map.Edges[Home].Other(NodeIndex)==Exit.Node;
			const FLinearColor Ink=bReturn ? FLinearColor(1.f,.54f,.016f) : White;
			const FVector Row=Header+T*.126-Up*((I+1)*.825);
			S.Text(Row-R*.25,Yaw,.527,Map.Nodes[Exit.Node].Name,Ink);
			S.Text(Row+R*2.485,Yaw,.415,FString::Printf(TEXT("%.1f mi"),Exit.Miles),White);
			Arrow(S,Row-R*2.73,R*FMath::Sin(Exit.Angle)+Up*FMath::Cos(Exit.Angle),T,Ink);
		}
		S.Reserve(P,4.);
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
		S.Box(P-Up*1.07,{.072,.084,2.35},Zinc,Yaw);
		S.Box(P,{.114,.782,.983},Black,Yaw);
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
				S.Beam(P,Q,.174,.284,Zinc,true);
				if (County::Showcase()) GuardFace(S,P,Q,A.R*Side,B.R*Side);
				if (County::Enhanced() && FMath::Fmod(D,16.)==0.) County::Reflector(S,P,Q);
				S.Beam(P+Up*.127,Q+Up*.127,.206,.054,Rim);
				S.Box(P+A.R*(Side*.136)-Up*.286,{.152,.144,.882},Zinc,A.T.Rotation().Yaw);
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
					S.Beam(A,Crown,.216,.166,Iron);
					S.Beam(Crown,B,.216,.166,Iron);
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

void County::BuildRoads(FFlintScene& S)
{
	const auto& Map=FCounty::Get();
	const bool bBefore=S.bCastLandscapeShadows;
	S.bCastLandscapeShadows=false;
	CountyRoads::FSurfaceDetail Detail;
	for (const auto& Edge : Map.Edges) CountyRoads::Pave(S,Edge,Detail);
	if (Showcase()) UE_LOG(LogTemp,Display,TEXT("County pavement seals=%d leaves=%d stones=%d"),Detail.Seals,Detail.Leaves,Detail.Stones);
	for (int32 I=0;I<Map.Nodes.Num();++I) CountyRoads::Intersection(S,Map,I);
	S.bCastLandscapeShadows=true;
	for (const auto& Edge : Map.Edges)
	{
		if (Edge.bBridge) CountyRoads::Bridge(S,Edge);
		CountyRoads::Roadside(S,Edge);
	}
	S.bCastLandscapeShadows=bBefore;
}
