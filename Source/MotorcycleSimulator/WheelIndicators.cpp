#include "WheelIndicators.h"
#include "CountyArt.h"
#include "Garage05.h"
#include "WheelDynamics.h"

namespace WheelIndicators
{
	EEvent Read(const FWheelEnd& End,bool bCoupled)
	{
		if (!End.bContact) return bCoupled && End.GapM>.005 ? EEvent::Lift : EEvent::None;
		return End.bLocked ? EEvent::Lock : End.bSpinning ? EEvent::Spin : EEvent::None;
	}

	void Draw(UCanvas& Canvas,float X,float Y,float S,bool bFront,EEvent Event,float Opacity)
	{
		using namespace CountyCartography;
		if (Event==EEvent::None || Opacity<=0.f || S<=0.f) return;
		FArt Art(Canvas,S);
		const V Origin(X,Y);
		const bool Garage=Garage05::On();
		const C Paper=C::FromSRGBColor(FColor(252,246,228));
		const C Graphite=Garage05::On() && Garage05::Options().Contrast ? C::Black : C::FromSRGBColor(FColor(20,36,38));
		const C Dark=Alpha(Garage ? Paper : Ink,Opacity);
		const C Body=Alpha(Garage ? Graphite : Pale,Opacity);
		const C Mark=Alpha(Garage ? C::FromSRGBColor(FColor(252,99,45)) :
			Event==EEvent::Lock ? C(1.f,.31f,.16f) : C(1.f,.68f,.15f),Opacity);
		const C Bright=Alpha(Garage ? Graphite : White,Opacity);
		if(Garage)
		{
			Art.Box(Origin-V(1.,1.),V(100,60)*S+V(2.,2.),Body);
			Art.Box(Origin,V(100,60)*S,Dark);
		}
		else Art.Panel(Origin,V(100,60)*S,9*S,Alpha(Ink,.91f*Opacity));

		// Raise the whole front or tail about the opposite axle. Keep the
		// instrument symbols upright even when the motorcycle is pitched.
		const bool bLift=Event==EEvent::Lift;
		auto Point=[&](double U,double VPos)
		{
			const double Rise=bLift ? (bFront ? U-22 : 78-U)*.22 : 0.;
			return Origin+V(U,VPos-Rise)*S;
		};
		auto Tube=[&](double A,double B,double D,double E,double Thickness)
		{
			Art.Line(Point(A,B),Point(D,E),Thickness*S,Body);
		};
		const V Rear=Point(22,39), Front=Point(78,39);
		const V Active=bFront ? Front : Rear, Idle=bFront ? Rear : Front;
		Tube(18,19,40,23,4);       // Tail and seat
		Tube(22,39,46,39,3);
		Tube(22,39,38,23,2.5);
		Tube(35,22,45,39,3);
		Tube(46,39,54,39,3);
		Tube(54,39,65,20,3);
		Tube(43,28,54,28,5);
		Tube(46,33,53,33,4);
		Tube(38,23,47,18,4);
		Tube(47,19,58,19,7);      // Tank
		Tube(57,18,64,22,4);
		Tube(56,13,65,15,3);
		Tube(64,14,78,39,3);      // Fork
		Tube(70,16,72,21,4);
		Art.Disc(Idle,11*S,Body,8*S);
		Art.Disc(Idle,2.4*S,Body,0.,16);
		Art.Disc(Active,15*S,Dark);
		auto Line=[&](double A,double B,double D,double E,double Width,C Color)
		{
			Art.Line(Active+V(A,B)*S,Active+V(D,E)*S,Width*S,Color);
		};
		if (Event==EEvent::Spin)
		{
			Art.Disc(Active,6*S,Bright,3.5*S,24);
			for (double Side : {-1.,1.})
			{
				V Prev=Active+FArt::Polar(.44)*(13*S*Side);
				for (int32 I=1;I<=18;++I)
				{
					const V Next=Active+FArt::Polar(.44+.02*I)*(13*S*Side);
					Art.Line(Prev,Next,3.3*S,Mark);
					Prev=Next;
				}
				const V A=Active+V(10,-10)*(S*Side), B=Active+V(0,-18)*(S*Side), D=Active+V(-1,-8)*(S*Side);
				Art.Tri(A,B,D,Mark,Mark,Mark);
			}
			return;
		}
		Art.Disc(Active,14*S,Mark,11*S);
		if (bLift)
		{
			Line(0,7,0,-7,3.3,Bright);
			Line(-6,0,1,-7,3.3,Bright);
			Line(6,0,-1,-7,3.3,Bright);
			Art.Line(Origin+V(9,52)*S,Origin+V(91,52)*S,2.4*S,Body);
			Line(-13,25.3,13,25.3,3,Mark);
		}
		else
		{
			Art.Disc(Active-V(0,3.5)*S,5.9*S,Bright,3.2*S,20);
			Art.Panel(Active+V(-7,-2)*S,V(14,10)*S,1.5*S,Bright);
			Line(0,1,0,5,2.4,Dark);
		}
	}
}
