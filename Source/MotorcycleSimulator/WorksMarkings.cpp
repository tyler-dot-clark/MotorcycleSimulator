#include "WorksMarkings.h"
#include "MotorWorks.h"
#include "WorksArt.h"

namespace Works
{
	// Thin surface paint. No lane edges, trigger volumes or new collision.
	void Markings(FFlintScene& S)
	{
		const FLinearColor Ivory(.69f,.65f,.51f),Ochre(.87f,.385f,.071f),Oxide(.55f,.088f,.015f);
		const FLinearColor Green(.018f,.091f,.067f),Rubber(.016f,.017f,.018f),Galv(.29f,.31f,.3f);
		const FVector Up=FVector::UpVector,East(1,0,0),South(0,1,0);
		TGuardValue<ECountyLayer> Layer(S.Layer,ECountyLayer::Base);
		auto Line=[&](FVector A,FVector B,double Width,FLinearColor Color)
		{
			const FVector Side=FVector::CrossProduct(Up,(B-A).GetSafeNormal2D())*(.5*Width);
			const auto Lift=Up*.006;
			S.Quad(A-Side+Lift,B-Side+Lift,B+Side+Lift,A+Side+Lift,Color);
		};
		auto Arrow=[&](FVector A,FVector Forward)
		{
			const auto R=Up.Cross(Forward);
			Line(A-Forward*1.55,A+Forward*.52,.18,Ivory);
			Line(A+Forward*.24-R*.49,A+Forward*1.38,.2,Ivory);
			Line(A+Forward*1.38,A+Forward*.24+R*.49,.2,Ivory);
		};
		auto Board=[&](FVector Center,FVector Right,const FString& Legend,bool bGrade=false,bool bDistance=false)
		{
			const FVector Out=Up.Cross(Right);
			const double Yaw=Right.Rotation().Yaw;
			const FVector C=Center+Up*1.18;
			S.Box(Center+Up*.34,{.084,.081,1.39},Galv,Yaw,true);
			S.Box(C-Out*.04,{1.52,.085,.75},Galv,Yaw);
			S.Box(C+Out*.012,{1.47,.025,.698},Ivory,Yaw);
			S.Box(C+Out*.034,{1.414,.022,.643},Green,Yaw);
			S.Box(C+Out*.048-Up*.258,{1.406,.013,.08},Ochre,Yaw);
			const auto Face=C+Out*.064+Up*.036;
			if (!bDistance) SignLight(S,C,Right,false);
			CountyRoads::Label(S,Right,Face-(bGrade ? Right*.25 : FVector::ZeroVector),Legend,.39,1.25,Ivory);
			if (bGrade)
			{
				const auto Q=Face+Right*.165;
				S.Rod(Q-Right*.114-Up*.16,Q+Right*.114+Up*.16,.021,Ivory);
				for(double D : {-1.,1.})
				{
					const auto Dot=Q+(Right-Up)*(.121*D);
					S.Rod(Dot,Dot+Out*.016,.052,Ivory);
				}
			}
		};

		// Small two-line direction panels on the grass islands, clear of
		// the marked lanes. Read from the shop apron and the return lane.
		auto Guide=[&](FVector Foot,FVector Right,const TCHAR* Top,const TCHAR* Bottom,bool TurnRight)
		{
			const FVector Out=Up.Cross(Right);
			const double Yaw=Right.Rotation().Yaw;
			const FVector C=Foot+Up*1.29;
			for(double D : {-1.,1.})
				S.Box(Foot+Right*(1.11*D)+Up*.57,{.088,.088,2.04},Galv,Yaw,true);
			S.Box(C,{3.12,.11,1.08},Ivory,Yaw,true);
			S.Box(C+Out*.055,{3.04,.04,1.00},Green,Yaw);
			const FVector Face=C+Out*.084;
			SignLight(S,C,Right,true);
			const FVector To=Right*(TurnRight?1.:-1.);
			CountyRoads::Label(S,Right,Face-To*.39+Up*.154,Top,.319,2.02,Ivory);
			CountyRoads::Label(S,Right,Face-To*.39-Up*.23,Bottom,.19,1.97,Ochre);
			const FVector Tip=Face+To*1.351;
			S.Rod(Tip-To*.625,Tip,.048,Ivory);
			for(double D : {-1.,1.}) S.Rod(Tip,Tip-To*.24+Up*(D*.212),.048,Ivory);
		};
		Guide(P(210.,606.95),-South,TEXT("RIVER"),TEXT("300 M STRAIGHT"),true);
		Guide(P(143.,584.5),-South,TEXT("RIVER"),TEXT("NEXT LEFT"),false);
		Guide(P(138.,585.),-East,TEXT("PAD"),TEXT("WORKSHOP"),false);
		Board(P(183.,616.4),-South,TEXT("GRAVEL"));
		// Finish, datum and decametre ticks. Set the posts beyond the shoulder.
		for(int32 I=0;I<=int32(ZeroY-FinishY);I+=10)
		{
			const double Y=ZeroY-I;
			for(double K : {-1.,1.})
			{
				const double X=StraightX+K*(StraightWidth*.5-.33);
				Line(P(X,Y),P(X-K*(I%50 ? .58 : 1.32),Y),.134,Ivory);
			}
			if(I%50==0) Board(P(StraightX+StraightWidth*.5+1.26,Y),East,FString::FromInt(I)+TEXT(" M"),false,true);
		}
		for(double Y : {ZeroY,FinishY})
			Line(P(StraightX-3.34,Y),P(StraightX+3.34,Y),.22,Ochre);
		for(double K : {-1.,1.})
		{
			const double X=StraightX+K*(StraightWidth*.5-.25);
			Line(P(X,SouthY),P(X,NorthY),.096,Ivory*.84f);
			// Chevron pairs on the margins leave a clear braking corridor.
			for(double Y=FinishY-14.;Y>NorthY+10.;Y-=12.)
				Line(P(X-K*.14,Y),P(X-K*1.05,Y+1.48),.24,Ochre);
		}
		for(double Y=NorthY+18.;Y<SouthY;Y+=75.) Arrow(P(ReturnX,Y),South);
		Arrow(P(StraightX,ZeroY-12.),-South);
		for(double Y : {ToeY+3.,TopY-5.})
		{
			if (Y<ToeY) Arrow(P(UphillX,Y),-South);
			Arrow(P(DownhillX,Y),South);
		}
		Board(P(UphillX+5.3,ToeY),East,TEXT("5"),true);
		Board(P(DownhillX-5.3,TopY),-East,TEXT("5"),true);
		for(double X : {UphillX,DownhillX})
			for(double Y : {ToeY-Ease,TopY+Ease})
				for(double K : {-1.,1.})
					Line(P(X+K*2.55,Y),P(X+K*3.64,Y),.125,Ochre);

		for(int32 I=0;I<240;++I)
		{
			const auto Ring=[&](int32 J,double Radius)
			{
				const double A=J*UE_DOUBLE_PI/120.;
				return P(RingX+Radius*FMath::Cos(A),RingY+Radius*FMath::Sin(A),.006);
			};
			S.Quad(Ring(I,RingRadius+.07),Ring(I+1,RingRadius+.07),Ring(I+1,RingRadius-.07),Ring(I,RingRadius-.07),Ivory);
		}
		// Match each little orange launch cradle to the precise reset datum.
		for(int32 I=0;I<StartCount;++I)
		{
			const auto T=Start(I);
			const FVector F=T.GetRotation().GetAxisX(),R=T.GetRotation().GetAxisY(),Base=T.GetLocation()-F*1.38;
			Line(Base-R,Base+R,.114,Ochre);
			for(double K : {-1.,1.}) Line(Base+R*K,Base+R*K+F*2.74,.096,Ochre);
			Arrow(Base+F*5.,F);
		}
		const auto Lane=Start(1).GetLocation();
		for(double K : {-1.,1.})
		{
			const auto Side=Lane+East*(K*1.57);
			for(int32 M=0;M<60;M+=5)
			{
				Line(Side-South*M,Side-South*(M+2.43),.09,Ivory);
				Line(Side+East*K*.16-South*M,Side+East*K*(M%10 ? .53 : .95)-South*M,.09,Ivory);
			}
			Line(Side-South*60.,Side-South*64.,.127,Ivory);
		}
		for(double D : {60.,64.}) Line(Lane-South*D-East*1.63,Lane-South*D+East*1.63,.157,Ivory);
		Board(P(251.,PadN-1.45),East,TEXT("STOP"));
		// Flexible cones sit outside the usable rectangle.
		for(int32 I=0;I<7;++I)
		{
			const auto Foot=P(PadE+.54,PadN+14.+8.*I);
			S.Box(Foot+Up*.033,{.395,.395,.082},Rubber,I*29.);
			for(int32 J=0;J<12;++J)
			{
				auto V=[&](int32 Seg,double H)
				{
					const double A=Seg*UE_DOUBLE_PI/6.;
					return Foot+FVector(FMath::Cos(A),FMath::Sin(A),0.)*(.157-.209*H)+Up*H;
				};
				double Z=.068;
				for(double H : {.274,.371,.485,.549,.62})
				{
					S.Quad(V(J,Z),V(J+1,Z),V(J+1,H),V(J,H),H==.371 || H==.549 ? Ivory : Oxide);
					Z=H;
				}
			}
		}
	}
}
