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
}
