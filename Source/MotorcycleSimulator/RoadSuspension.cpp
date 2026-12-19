#include "RoadSuspension.h"
#include "EngineModel.h"

namespace RoadSuspension
{
	constexpr double Dt = FEngineModel::StepSeconds;
	constexpr double G = 9.81;
	constexpr double Half = .5*WheelDynamics::WheelbaseM;

	// Two sprung points. BodyZ is the world height of the sprung point minus
	// the ride height at static sag. A massless wheel can follow only as far
	// as full extension. Use the same step for crest flight and touchdown.
	static void Axle(FWheelEnd& End, const FWheelSettings& P, double Mass, double Spring,
		double Gravity, double TransferN, bool HasDeck, double Z, double InitialRate, bool Initialize)
	{
		const double Static = Mass*Gravity;
		const double Droop = FMath::Min(.065,Static/Spring);
		constexpr double Bump = .065;
		if (Initialize)
		{
			End.BodyZ = End.RoadZ = Z;
			End.VerticalMps = InitialRate;
		}
		const double RoadRate = (Z-End.RoadZ)/Dt;
		End.RoadZ = Z;
		const double FreeRate = End.VerticalMps-Dt*(Static+TransferN)/Mass;
		const double FreeTravel = Z-End.BodyZ-FreeRate*Dt;
		double Load = 0.;
		if (HasDeck && FreeTravel > -Droop)
		{
			// Solve the spring and damper implicitly. Pick the damping branch
			// from the velocity after the spring-only solve. The damper cannot
			// change its sign. Clamp the reaction to compression only.
			const double Elastic = Static+Spring*FreeTravel;
			const double Rate = RoadRate-FreeRate;
			const bool Rebounding = Rate*(Mass+Dt*Dt*Spring) < Dt*Elastic;
			const double C = 2.*P.DampingRatio*FMath::Sqrt(Spring*Mass)*(Rebounding ? P.Rebound : 1.);
			Load = Mass*(Elastic+C*Rate)/(Mass+Dt*(C+Dt*Spring));
			Load = FMath::Clamp(Load,0.,4.*Static);
		}
		End.VerticalMps = FreeRate + Dt*Load/Mass;
		End.BodyZ += End.VerticalMps*Dt;
		// Bound the virtual rig at the bump stop and beyond 25 cm of lift.
		// These safety stops dissipate motion outside the two-point model.
		const double Travel = Z-End.BodyZ;
		if (Travel>Bump || Travel < -Droop-.25)
		{
			End.BodyZ = Z - FMath::Clamp(Travel,-Droop-.25,Bump);
			End.VerticalMps = RoadRate;
		}
		const double Before = End.CompressionM;
		End.CompressionM = HasDeck ? FMath::Clamp(Travel,-Droop,Bump) : -Droop;
		End.TravelRate = (End.CompressionM-Before)/Dt;
		End.GapM = FMath::Clamp(-Droop-Travel,0.,.25);
		End.LoadN = End.GapM>0. ? 0. : Load;
		End.bContact = End.LoadN>0.;
	}

	static void Material(FWheelEnd& End, const FWheelSettings& P, EWheelSurface Type, double Scale)
	{
		End.Surface = Type;
		// Fade the loose-surface adjustment through each material blend.
		End.SurfaceGrip = Scale*FMath::Lerp(1.,double(P.LooseGrip),FMath::SmoothStep(0.,.32,1.-Scale));
	}

	void Step(FWheelState& W, const FWheelSettings& P, const FWheelContact& Road, double Mass, double Speed)
	{
		const double Gravity = G*FMath::Sqrt(1.-FMath::Square(Road.SlopeSin));
		// The last completed patch forces act below the center of mass.
		// Aerodynamic drag is taken at rider height. Include the holding
		// reaction while the forward-only grade assist keeps us at rest.
		const double Tractive = Speed==0. ? Mass*G*Road.SlopeSin : W.Front.LongN+W.Rear.LongN;
		const double Transfer = -Tractive*P.HeightM/WheelDynamics::WheelbaseM;
		const double F = Mass*P.FrontFraction;
		Axle(W.Front,P,F,P.FrontSpring,Gravity,Transfer,Road.Front,Road.CenterZ+Road.FrontZ,
			Speed*Road.SlopeSin,!W.bInitialized);
		Axle(W.Rear,P,Mass-F,P.RearSpring,Gravity,-Transfer,Road.Rear,Road.CenterZ+Road.RearZ,
			Speed*Road.SlopeSin,!W.bInitialized);
		Material(W.Front,P,Road.FrontSurface,Road.FrontGrip);
		Material(W.Rear,P,Road.RearSurface,Road.RearGrip);
		W.Front.RoadOffsetM = Road.FrontZ-Half*Road.SlopeSin;
		W.Rear.RoadOffsetM = Road.RearZ+Half*Road.SlopeSin;
		W.bInitialized = true;
	}

	// Pitch is positive nose-up about the combined CG. Rotate the nominal
	// ground point (X,-HeightM) about that CG. Its height derivative with
	// respect to pitch is also the lever arm of the normal force.
	struct FLeg
	{
		double X, StaticN, Spring, Damper, Droop;
		double Offset, GroundRate;
		bool bDeck;

		double Arm(double Cos, double HSin) const { return X*Cos+HSin; }

		double Support(double Travel, double Rate, double Rebound) const
		{
			if (!bDeck || Travel <= -Droop) return 0.;
			// Massless contact cannot pull. Ramp into a progressive bump
			// stop over the last 15 mm of nominal compression travel.
			const double Bump = FMath::Max(0.,Travel-.050);
			const double Force = StaticN+Spring*Travel+Damper*Rate*(Rate<0. ? Rebound : 1.);
			return FMath::Clamp(Force+1.2e7*Bump*Bump,0.,12.*StaticN);
		}

		void Finish(FWheelEnd& End, double Body, double Velocity, double Center, double Rebound) const
		{
			const double Travel = Offset-Body;
			const double Previous = End.CompressionM;
			End.CompressionM = bDeck ? FMath::Clamp(Travel,-Droop,.065) : -Droop;
			End.TravelRate = (End.CompressionM-Previous)/Dt;
			End.GapM = FMath::Max(0.,-Droop-Travel);
			End.LoadN = Support(Travel,GroundRate-Velocity,Rebound);
			End.bContact = End.LoadN>0.;
			End.VerticalMps = Velocity;
			End.BodyZ = Center+Body;
			End.RoadOffsetM = Offset;
		}
	};

	void StepCoupled(FWheelState& W, const FWheelSettings& P, const FWheelContact& Road,
		double Mass, double Speed, double RiderKg, double Shift)
	{
		constexpr double L = WheelDynamics::WheelbaseM;
		const double Gravity = G*FMath::Sqrt(1.-FMath::Square(Road.SlopeSin));
		const double H = P.HeightM;
		// Provisional 0.50 m pitch radius of gyration. Shift the rider's
		// share of mass ±24 cm over a finite time without changing preload.
		const double Inertia = Mass*.50*.50;
		W.bCoupled = true;
		W.RiderShift += (FMath::Clamp(Shift,-1.,1.)-W.RiderShift)*(1.-FMath::Exp(-Dt/.18));
		// A brief change in acceleration displaces the rider before bracing.
		// The equilibrium is the requested posture even under steady drive.
		W.BracedAccel += (W.AccelMps2-W.BracedAccel)*(1.-FMath::Exp(-Dt/.36));
		// Less initial bracing against forward acceleration than braking.
		const double Lag=FMath::SmoothStep(1.5,4.,Speed)*FMath::SmoothStep(0.,5.,W.AccelMps2);
		const double OffsetM=FMath::Clamp((.019+.008*Lag)*(W.BracedAccel-W.AccelMps2),-.17,.17);
		W.TorsoM += (OffsetM-W.TorsoM)*(1.-FMath::Exp(-Dt/.065));
		const double RiderM=FMath::Clamp(.24*W.RiderShift+W.TorsoM,-.30,.30);
		W.FrontShare = P.FrontFraction+RiderM*RiderKg/(L*Mass);

		const double OffsetF = Road.FrontZ-Half*Road.SlopeSin;
		const double OffsetR = Road.RearZ+Half*Road.SlopeSin;
		if (!W.bInitialized)
		{
			W.HeaveRate = Speed*Road.SlopeSin;
			W.HeaveM = .5*(OffsetF+OffsetR);
			W.PitchRad = FMath::Atan((OffsetF-OffsetR)/L);
			W.Front.RoadOffsetM = OffsetF;
			W.Rear.RoadOffsetM = OffsetR;
		}
		else
		{
			// Follow acceleration along a constant grade. Only changes of
			// slope and surface offsets should excite normal motion.
			W.HeaveRate += Dt*W.AccelMps2*Road.SlopeSin;
		}
		// Interpolate both patch heights across the step. The CG stores
		// deck-relative displacement and world vertical velocity so a
		// change in grade excites heave even at constant road speed.
		const double CenterRate = W.bInitialized
			? (Road.CenterZ-.5*(W.Front.RoadZ-W.Front.RoadOffsetM+W.Rear.RoadZ-W.Rear.RoadOffsetM))/Dt
			: W.HeaveRate;
		const auto Leg = [&](const FWheelEnd& End, double X, double Fraction, double K, double Offset, bool Deck)
		{
			const double M = Mass*Fraction;
			return FLeg{X,M*Gravity,K,2.*P.DampingRatio*FMath::Sqrt(K*M),FMath::Min(.065,M*Gravity/K),
				Offset,CenterRate+(Offset-End.RoadOffsetM)/Dt,Deck};
		};
		const FLeg Front = Leg(W.Front,L*(1.-W.FrontShare),P.FrontFraction,P.FrontSpring,OffsetF,Road.Front);
		const FLeg Rear = Leg(W.Rear,-L*W.FrontShare,1.-P.FrontFraction,P.RearSpring,OffsetR,Road.Rear);
		const double Force = W.Front.LongN+W.Rear.LongN-W.LimitForceN;

		// Symplectic Euler at 960 Hz for stiff end stops. Each end acts
		// on the same two states. Longitudinal impulses and the reaction
		// to spinning the wheels come from the last completed tire solve.
		constexpr int32 Count = 8;
		constexpr double Sub = Dt/Count;
		for (int32 I=0; I<Count; ++I)
		{
			const double Sin = FMath::Sin(W.PitchRad), Cos = FMath::Cos(W.PitchRad);
			const double Base = W.HeaveM+H*(1.-Cos);
			const double ArmF = Front.Arm(Cos,H*Sin), ArmR = Rear.Arm(Cos,H*Sin);
			const auto Normal = [&](const FLeg& A, double Arm)
			{
				const double Offset = A.Offset-(Count-I)*Sub*(A.GroundRate-CenterRate);
				return A.Support(Offset-Base-A.X*Sin,A.GroundRate-W.HeaveRate-Arm*W.PitchRate,P.Rebound);
			};
			const double F = Normal(Front,ArmF), R = Normal(Rear,ArmR);
			const double Moment = ArmF*F+ArmR*R+(H+W.HeaveM)*Force+W.SpinTorqueNm;
			W.HeaveRate += Sub*((F+R)/Mass-Gravity);
			W.PitchRate += Sub*Moment/Inertia;
			W.HeaveM += Sub*(W.HeaveRate-CenterRate);
			W.PitchRad += Sub*W.PitchRate;
			if (W.PitchRad>50.*UE_DOUBLE_PI/180. || W.PitchRad< -40.*UE_DOUBLE_PI/180.)
			{
				W.bPitchFall = true;
				break;
			}
		}

		const double Sin = FMath::Sin(W.PitchRad), Cos = FMath::Cos(W.PitchRad);
		const double Base = W.HeaveM+H*(1.-Cos);
		Front.Finish(W.Front,Base+Front.X*Sin,W.HeaveRate+Front.Arm(Cos,H*Sin)*W.PitchRate,Road.CenterZ,P.Rebound);
		Rear.Finish(W.Rear,Base+Rear.X*Sin,W.HeaveRate+Rear.Arm(Cos,H*Sin)*W.PitchRate,Road.CenterZ,P.Rebound);
		W.Front.RoadZ = Road.CenterZ+Road.FrontZ;
		W.Rear.RoadZ = Road.CenterZ+Road.RearZ;
		Material(W.Front,P,Road.FrontSurface,Road.FrontGrip);
		Material(W.Rear,P,Road.RearSurface,Road.RearGrip);
		W.bInitialized = true;
	}
}
