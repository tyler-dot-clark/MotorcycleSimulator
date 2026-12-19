#include "WheelDynamics.h"
#include "ManualDrive.h"
#include "MT07Reference.h"
#include "RoadSuspension.h"

namespace WheelDynamics
{
	constexpr double Dt = FEngineModel::StepSeconds;
	constexpr double Gravity = 9.81;
	constexpr double PeakSlip = .10;
	constexpr double MinSpeed = 1.5;

	static double GripFactor(double LastSlip, double Slide)
	{
		// Evaluate breakaway on the previous step to preserve a monotone
		// implicit solve. Ease towards sliding friction after the peak.
		const double Peak = Slide < 0. ? PeakSlip : .19;
		const double T = FMath::Clamp((FMath::Abs(LastSlip)-Peak)/(.50-Peak),0.,1.);
		return 1. - (Slide < 0. ? .15 : 1.-Slide)*T*T*(3.-2.*T);
	}

	// Two incremental spring/damper responses about static sag. Backward Euler,
	// driven by the last completed longitudinal step. No imposed vertical motion.
	static double Suspension(FWheelEnd& End, double AxleMass, double K, double Zeta, double Demand)
	{
		const double C = 2. * Zeta * FMath::Sqrt(K * AxleMass);
		End.TravelRate = (AxleMass * End.TravelRate + Dt * (Demand - K * End.CompressionM))
			/ (AxleMass + Dt * (C + K * Dt));
		const double Position = End.CompressionM + Dt * End.TravelRate;
		End.CompressionM = FMath::Clamp(Position, -FMath::Min(.065, AxleMass*Gravity/K), .065);
		if (End.CompressionM != Position) End.TravelRate = 0.;
		return K * End.CompressionM + C * End.TravelRate;
	}

	static void UpdateLoads(FWheelState& W, const FWheelSettings& P, const FWheelContact& Support, double Mass)
	{
		const double Weight = Mass * Gravity * FMath::Sqrt(1.-Support.SlopeSin*Support.SlopeSin);
		const double Static = Weight * P.FrontFraction;
		const double Demand = FMath::Clamp(-Mass * (W.AccelMps2+Gravity*Support.SlopeSin) * P.HeightM / WheelbaseM, -Static, Weight-Static);
		const double Front = Suspension(W.Front, Static/Gravity, P.FrontSpring, P.DampingRatio, Demand);
		const double Rear = Suspension(W.Rear, (Weight-Static)/Gravity, P.RearSpring, P.DampingRatio, -Demand);
		// Conserve the supported weight. No wheelie, stoppie or airborne pose solver.
		const double Transfer = FMath::Clamp(Static + .5*(Front-Rear), 0., Weight);
		W.Front.LoadN = !Support.Front ? 0. : Support.Rear ? Transfer : Weight;
		W.Rear.LoadN = Support.Rear ? Weight - W.Front.LoadN : 0.;
		W.Front.bContact = W.Front.LoadN > 0.;
		W.Rear.bContact = W.Rear.LoadN > 0.;
	}

	struct FSpin
	{
		double Omega, Impulse; // wheel rad/s and longitudinal N s delivered to chassis
	};

	struct FTire
	{
		double Radius, Inertia, Momentum, MaxImpulse, Slope, TotalImpulse;
		bool bProgressive;

		FTire(const FWheelEnd& End, double R, double I, double BrakeNm, double Mu, double Reference, double Slide)
			: Radius(R), Inertia(I), Momentum(End.Omega * I - Dt * BrakeNm),
			MaxImpulse(Dt * Mu * End.SurfaceGrip * End.LoadN * GripFactor(End.Slip,Slide)),
			Slope(MaxImpulse / (PeakSlip * Reference)), TotalImpulse(MaxImpulse), bProgressive(Slide>=0.) {}

		// Solve both linear pieces at end-of-step slip. Past 70% of
		// available force the slope drops to one quarter before saturation.
		double Traction(double FreeDelta, double Feedback) const
		{
			const double Raw = Slope*FMath::Abs(FreeDelta);
			const double Gain = Slope*Feedback;
			double Magnitude = Raw/(1.+Gain);
			if (bProgressive && Magnitude>.7*MaxImpulse)
				Magnitude = (.525*MaxImpulse+.25*Raw)/(1.+.25*Gain);
			return FMath::Sign(FreeDelta)*FMath::Min(MaxImpulse,Magnitude);
		}

		void ShareGrip(const FWheelEnd& End, double SideDemand)
		{
			// Freeze the combined slip direction for this longitudinal solve. Rolling
			// tires share peak force. As longitudinal sliding grows, steering fades.
			if (TotalImpulse <= 0. || End.bLocked) return;
			const double X = FMath::Max(1., FMath::Abs(End.Slip)/PeakSlip);
			const double Y = Dt * SideDemand / TotalImpulse;
			MaxImpulse = TotalImpulse * X / FMath::Sqrt(X*X + Y*Y);
		}

		// Implicit tire impulse at the candidate road speed. Solving against
		// end-of-step wheel speed avoids sign chatter as speed approaches zero.
		FSpin Solve(double Speed, double Drive = 0., double Reflected = 0.) const
		{
			const double I = Inertia + Reflected;
			const double H = Momentum + Drive;
			const double Free = Slope * (Radius * H - Speed * I) / (I + Slope * Radius * Radius);
			const double Impulse = bProgressive ? Traction(Radius*H/I-Speed,Radius*Radius/I) :
				FMath::Clamp(Free, -MaxImpulse, MaxImpulse);
			const double Omega = (H - Radius * Impulse) / I;
			if (Omega > 0.) return {Omega, Impulse};
			// Static brake consumes only the torque needed to stop rotation.
			return {0., bProgressive ? Traction(-Speed,0.) : -FMath::Min(MaxImpulse, Slope * Speed)};
		}
	};

	struct FResult
	{
		FSpin Front, Rear;
		double ClutchImpulse = 0.;
		double Reaction = 0.;
	};

	static double FinishEnd(FWheelEnd& End, const FTire& Tire, const FSpin& Spin, double Speed,
		double Reference, double BrakeNm, double Drive, double& BrakeWork, double& TireLoss)
	{
		const double UsedBrake = FMath::Clamp((End.Omega - Spin.Omega)*Tire.Inertia
			+ Drive - Tire.Radius*Spin.Impulse, 0., BrakeNm*Dt);
		const double Rotation = .5 * (End.Omega + Spin.Omega);
		BrakeWork += UsedBrake * Rotation;
		End.Angle = FMath::Fmod(End.Angle + Dt * Rotation, 2. * UE_DOUBLE_PI);
		End.Omega = Spin.Omega;
		End.LongN = Spin.Impulse / Dt;
		const double Delta = Tire.Radius * End.Omega - Speed;
		End.Slip = End.bContact ? Delta / Reference : 0.;
		TireLoss += Spin.Impulse * Delta;
		End.bLocked = End.bContact && Speed > .7 && End.Omega < .05;
		End.bSpinning = End.Slip > PeakSlip && Delta > .5;
		const double Budget = Tire.TotalImpulse / Dt;
		End.BudgetN = Budget;
		return FMath::Sqrt(FMath::Max(0., Budget*Budget - End.LongN*End.LongN));
	}

	static void Lateral(FWheelEnd& End, double Demand, double Spare, double Budget)
	{
		End.LateralN = FMath::Clamp(Demand, -Spare, Spare);
		const double Total = FMath::Sqrt(FMath::Square(End.LongN) + FMath::Square(End.LateralN));
		End.Usage = Budget > 0. ? FMath::Min(1., Total / Budget) : 0.;
	}
}

double FManualDrive::SolveWheels(double V, double FreeOmega, double Limit, const FRiderCommands& Input)
{
	using namespace WheelDynamics;
	auto& W = Wheels;
	auto& S = State;
	const auto& P = WheelSetup;
	const double Mass = MT07::CurbKg + Settings.RiderKg;
	W.bRoadModel = bRoadModel;
	if (bRoadModel)
	{
		RoadSuspension::Step(W,P,Contact,Mass,V);
		// Replace baseline rolling resistance with a load-dependent term.
		const double Rolling = W.Front.LoadN*(1.+2.*(1.-W.Front.SurfaceGrip))
			+ W.Rear.LoadN*(1.+2.*(1.-W.Rear.SurfaceGrip));
		S.RoadForceN += MT07::Rolling*(Rolling - (Contact.Front || Contact.Rear ? Mass*Gravity : 0.));
	}
	else UpdateLoads(W, P, Contact, Mass);
	// A 1.5 m/s slip denominator left a compliant equilibrium on a hill
	// even at a locked rear wheel. Resolve rolling slip closer to rest.
	// Lateral slip and camber keep the walking-speed reference.
	const double Ref = FMath::Max(bRoadModel ? .10 : MinSpeed, V);
	const double Slide = bRoadModel ? P.Breakaway : -1.;
	FTire Front(W.Front, FrontRadiusM, P.FrontInertia, S.FrontNm, P.Grip, Ref,Slide);
	FTire Rear(W.Rear, MT07::RadiusM, P.RearInertia, S.RearNm, P.Grip, Ref,Slide);
	if (bUseBalance && V > 0.)
	{
		const auto& B = Balance.State;
		const double Camber = .3*B.RollRad*V/FMath::Max(V,MinSpeed);
		const double K = Balance.Setup.Cornering;
		Front.ShareGrip(W.Front,Mass*Gravity*P.FrontFraction*(K*B.FrontSlipRad+Camber));
		Rear.ShareGrip(W.Rear,Mass*Gravity*(1.-P.FrontFraction)*(K*B.RearSlipRad+Camber));
	}
	const double J = Engine.InertiaKgM2;
	const double Capacity = S.CapacityNm * Dt;
	const auto Solve = [&](double Speed)
	{
		FResult Result{Front.Solve(Speed), Rear.Solve(Speed)};
		if (Capacity <= 0.) return Result;

		// Try a locked clutch by reflecting the crank's free momentum and
		// inertia onto the rear wheel. If it slips, re-solve at the torque limit.
		const bool bDrive = FreeOmega >= S.Ratio * Result.Rear.Omega;
		const double Q = S.Ratio * (bDrive ? MT07::Efficiency : 1./MT07::Efficiency);
		const FSpin Locked = Rear.Solve(Speed, Q * J * FreeOmega, Q * J * S.Ratio);
		const double Required = J * (FreeOmega - S.Ratio * Locked.Omega);
		Result.ClutchImpulse = FMath::Clamp(Required, -Capacity, Capacity);
		Result.Reaction = Result.ClutchImpulse * Q;
		Result.Rear = FMath::Abs(Required) <= Capacity ? Locked : Rear.Solve(Speed, Result.Reaction);
		return Result;
	};

	// Both tire impulses decrease monotonically with road speed. Bracket the
	// chassis momentum balance using the combined grip and practice limits.
	const double FreeV = V - Dt * S.RoadForceN / Mass;
	const double Range = (Front.MaxImpulse + Rear.MaxImpulse) / Mass;
	double Low = FMath::Clamp(FreeV - Range, 0., Limit);
	double High = FMath::Clamp(FreeV + Range, 0., Limit);
	// A stopped bike can balance clutch drag against the front brake at zero
	// slip. Limit the reaction by brake capacity and by both contact patches.
	const double StaticClutch = FMath::Min(Capacity, FreeOmega * J);
	const double StaticDrive = StaticClutch * S.Ratio * MT07::Efficiency;
	const double Push = FMath::Max(0., StaticDrive - Dt*S.RearNm) / Rear.Radius;
	// At a hill start the grade opposes drive before the front brake has
	// to react. The existing stationary assist supplies any missing uphill
	// reaction while the machine is stopped. Do not assist a forward launch.
	const double GradeResistance = bRoadModel ? Dt*Mass*Gravity*FMath::Max(0.,Contact.SlopeSin) : 0.;
	const double FrontHold = FMath::Max(0.,Push-GradeResistance);
	const bool bHold = V == 0. && W.Front.Omega == 0. && W.Rear.Omega == 0. &&
		Push <= Rear.MaxImpulse && FrontHold <= Front.MaxImpulse && FrontHold * Front.Radius <= Dt*S.FrontNm;
	if (bHold) High = Low = 0.;
	for (int32 I=0; I<26 && High-Low>1.e-10; ++I)
	{
		const double Mid = .5 * (Low+High);
		const auto Trial = Solve(Mid);
		if ((Mid-FreeV)*Mass < Trial.Front.Impulse + Trial.Rear.Impulse) Low = Mid;
		else High = Mid;
	}
	double Next = High < 1.e-7 ? 0. : .5 * (Low+High);
	FResult Result = bHold ? FResult{{0.,-FrontHold},{0.,Push},StaticClutch,StaticDrive} : Solve(Next);
	// On a descent one stopped wheel can arrest the bike while its partner
	// still rolls. Include the free wheel's angular momentum in the impulse
	// needed at the braked contact. Never apply torque to an open brake.
	if (bRoadModel && Contact.SlopeSin<0. && V>0. && Next<.03 && !Capacity && FreeV>0. &&
		W.Front.bContact && W.Rear.bContact && (!Result.Front.Omega || !Result.Rear.Omega))
	{
		const double F=FMath::Min(-Front.Momentum/Front.Radius,Front.MaxImpulse);
		const double R=FMath::Min(-Rear.Momentum/Rear.Radius,Rear.MaxImpulse);
		const double Need=Mass*FreeV;
		if (F>=-Front.MaxImpulse && R>=-Rear.MaxImpulse && F+R>=Need)
		{
			const double Share=F<0. ? F : R<0. ? Need-R : Need*F/(F+R);
			Next=0.;
			Result.Front={0.,-Share};
			Result.Rear={0.,Share-Need};
		}
	}
	// On a descent the compliant tire law can balance gravity at a tiny
	// positive speed even with both wheels stopped. Capture rest only if
	// the brake and grip left after stopping each wheel can stop the bike
	// in this step. The existing stationary hold owns subsequent steps.
	if (!bRoadModel && Contact.SlopeSin<0. && V>0. && Next<.03 && !Capacity && FreeV>0. &&
		!Result.Front.Omega && !Result.Rear.Omega && Contact.Front && Contact.Rear)
	{
		const double F=FMath::Clamp(-Front.Momentum/Front.Radius,0.,Front.MaxImpulse);
		const double R=FMath::Clamp(-Rear.Momentum/Rear.Radius,0.,Rear.MaxImpulse);
		const double Need=Mass*FreeV;
		if (F+R>=Need)
		{
			Next=0.;
			Result.Front.Impulse=-Need*F/(F+R);
			Result.Rear.Impulse=-Need*R/(F+R);
		}
	}
	const double Raw = FreeV + (Result.Front.Impulse + Result.Rear.Impulse) / Mass;
	S.LimitJ = Raw > Limit ? .5 * Mass * (Raw*Raw - Limit*Limit) : 0.;
	S.ClutchNm = Result.ClutchImpulse / Dt;
	S.Omega = FMath::Max(0., FreeOmega - Result.ClutchImpulse/J);
	S.SlipRadSec = S.Gear ? S.Omega - S.Ratio*Result.Rear.Omega : 0.;
	S.bLocked = Capacity > 0. && FMath::Abs(S.SlipRadSec) < 1.e-6;
	S.SlipJ = FMath::Max(0., Result.ClutchImpulse * .5 * (S.SlipRadSec + FreeOmega - S.Ratio*W.Rear.Omega));
	S.BrakeJ = W.TireLossJ = 0.;
	const double FrontSpare = FinishEnd(W.Front,Front,Result.Front,Next,Ref,S.FrontNm,0.,S.BrakeJ,W.TireLossJ);
	const double RearSpare = FinishEnd(W.Rear,Rear,Result.Rear,Next,Ref,S.RearNm,Result.Reaction,S.BrakeJ,W.TireLossJ);

	W.AccelMps2 = (Next-V) / Dt;
	if (bUseBalance)
	{
		Balance.Step(Next, Mass, P, W, Input);
		return Next;
	}

	// Provisional assisted turn: split requested centripetal force by static
	// load, then clip each axle to its remaining friction circle independently.
	const double Demand = Mass * Next * Contact.YawDemand;
	Lateral(W.Front, Demand * P.FrontFraction, FrontSpare, Front.MaxImpulse/Dt);
	Lateral(W.Rear, Demand * (1. - P.FrontFraction), RearSpare, Rear.MaxImpulse/Dt);
	W.YawRate = Next > .001 ? (W.Front.LateralN + W.Rear.LateralN) / (Mass*Next) : 0.;
	return Next;
}
