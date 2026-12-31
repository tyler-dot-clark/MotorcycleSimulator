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

	static double GripFactor(double LastSlip, double Slide, bool Signed, double DrivePeak)
	{
		// Evaluate breakaway on the previous step to preserve a monotone
		// implicit solve. Ease towards sliding friction after the peak.
		const double Peak = Slide < 0. ? PeakSlip : LastSlip>0. ? DrivePeak : .19;
		// In the coupled model a locked tire reaches sliding grip at -100%.
		// For positive wheelspin allow a broader transition to +120%.
		const double Sliding = Signed ? (LastSlip>0. ? 1.20 : 1.) : .50;
		const double T = FMath::Clamp((FMath::Abs(LastSlip)-Peak)/(Sliding-Peak),0.,1.);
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
		double BrakeLimit = 0.;
		bool bSigned = false;
		double DriveScale, Stiffness, DrivePeak;

		FTire(const FWheelEnd& End, double R, double I, double BrakeNm, double Mu, double Reference, double Slide,
			bool Signed, double DryDrive=0.)
			: Radius(R), Inertia(I), Momentum(End.Omega * I - (Signed ? 0. : Dt * BrakeNm)),
			bProgressive(Slide>=0.), BrakeLimit(Dt*BrakeNm), bSigned(Signed),
			DriveScale(1.+.08*DryDrive), Stiffness(1.+.5*DryDrive), DrivePeak(.19/Stiffness)
		{
			const double Grip=GripFactor(Signed ? End.PatchSlip : End.Slip,Slide,Signed,DrivePeak);
			TotalImpulse=MaxImpulse=Dt*Mu*End.SurfaceGrip*End.LoadN*Grip;
			Slope=MaxImpulse/(PeakSlip*Reference);
		}

		// Solve both linear pieces at end-of-step slip. Past 70% of
		// available force the slope drops to one quarter before saturation.
		double Traction(double FreeDelta, double Feedback) const
		{
			// Extend only the positive longitudinal axis. The same tire still
			// has to share its remaining budget with cornering forces.
			const double Cap = FreeDelta>0. ? MaxImpulse*DriveScale : MaxImpulse;
			const double K = FreeDelta>0. ? Slope*DriveScale*Stiffness : Slope;
			const double Raw = K*FMath::Abs(FreeDelta);
			const double Gain = K*Feedback;
			double Magnitude = Raw/(1.+Gain);
			if (bProgressive && Magnitude>.7*Cap)
				Magnitude = (.525*Cap+.25*Raw)/(1.+.25*Gain);
			return FMath::Sign(FreeDelta)*FMath::Min(Cap,Magnitude);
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
			double H = Momentum + Drive;
			if (bSigned && BrakeLimit>0.)
			{
				// Find the brake impulse needed for zero angular velocity,
				// then saturate in either direction. A brake cannot drive.
				const double Locked = Traction(-Speed,0.);
				const double Stop = H-Radius*Locked;
				if (FMath::Abs(Stop)<=BrakeLimit) return {0.,Locked};
				H -= FMath::Sign(Stop)*BrakeLimit;
			}
			const double Free = Slope * (Radius * H - Speed * I) / (I + Slope * Radius * Radius);
			const double Impulse = bProgressive ? Traction(Radius*H/I-Speed,Radius*Radius/I) :
				FMath::Clamp(Free, -MaxImpulse, MaxImpulse);
			const double Omega = (H - Radius * Impulse) / I;
			if (bSigned || Omega > 0.) return {Omega, Impulse};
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

	// At rest each brake can supply any impulse inside its torque range.
	// Intersect the two ranges with the friction limits and chassis balance.
	// This also catches the last few mm/s without a permanent hill hold.
	static bool Rest(const FTire& Front, const FTire& Rear, double Need, double Drive, FResult& Result)
	{
		const double F0=Front.Momentum/Front.Radius, R0=(Rear.Momentum+Drive)/Rear.Radius;
		const double F=Front.BrakeLimit/Front.Radius, R=Rear.BrakeLimit/Rear.Radius;
		const double Low=FMath::Max(FMath::Max(-Front.MaxImpulse,F0-F),Need-FMath::Min(Rear.MaxImpulse,R0+R));
		const double High=FMath::Min(FMath::Min(Front.MaxImpulse,F0+F),Need-FMath::Max(-Rear.MaxImpulse,R0-R));
		if (Low>High) return false;
		const double FrontShare=FMath::Clamp(.5*Need,Low,High);
		Result.Front={0.,FrontShare};
		Result.Rear={0.,Need-FrontShare};
		return true;
	}

	static double FinishEnd(FWheelEnd& End, const FTire& Tire, const FSpin& Spin, double Speed,
		double Reference, double BrakeNm, double Drive, double& BrakeWork, double& TireLoss)
	{
		const double UsedBrake = FMath::Clamp((End.Omega - Spin.Omega)*Tire.Inertia
			+ Drive - Tire.Radius*Spin.Impulse, Tire.bSigned ? -BrakeNm*Dt : 0., BrakeNm*Dt);
		const double Rotation = .5 * (End.Omega + Spin.Omega);
		BrakeWork += FMath::Max(0.,UsedBrake * Rotation);
		End.TreadTravelM += Dt * Rotation * Tire.Radius;
		End.Angle = FMath::Fmod(End.Angle + Dt * Rotation, 2. * UE_DOUBLE_PI);
		End.Omega = Spin.Omega;
		End.LongN = Spin.Impulse / Dt;
		const double Delta = Tire.Radius * End.Omega - Speed;
		End.Slip = End.bContact ? Delta / Reference : 0.;
		TireLoss += Spin.Impulse * Delta;
		End.bLocked = End.bContact && FMath::Abs(Speed) > .7 && FMath::Abs(End.Omega) < .05;
		if (Tire.bSigned)
		{
			// Finite tread relaxation delays breakaway and recovery. Only the
			// friction envelope has memory. Force always opposes current slip.
			const double Gain=1.-FMath::Exp(-Dt*FMath::Max(4.,FMath::Abs(Speed))/.38);
			End.PatchSlip=End.bContact && (Speed!=0. || End.Omega!=0.) ?
				FMath::Lerp(End.PatchSlip,FMath::Clamp(End.Slip,-1.,1.20),Gain) : 0.;
		}
		End.DriveScale=Tire.DriveScale;
		// Raw slip also includes ordinary tread deformation under load.
		// Require excess slip in both the instantaneous and relaxed patch.
		End.bSpinning = End.bContact && Delta>.5 && (Tire.bSigned ?
			Speed>=0. && End.Slip>Tire.DrivePeak && End.PatchSlip>Tire.DrivePeak : End.Slip>PeakSlip);
		const double Budget = Tire.TotalImpulse / Dt;
		End.BudgetN = Budget;
		return FMath::Sqrt(FMath::Max(0., Budget*Budget - FMath::Square(End.LongUsedN())));
	}

	static void Lateral(FWheelEnd& End, double Demand, double Spare, double Budget)
	{
		End.LateralN = FMath::Clamp(Demand, -Spare, Spare);
		const double Total = FMath::Sqrt(FMath::Square(End.LongUsedN()) + FMath::Square(End.LateralN));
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
		if (bCoupled)
		{
			W.bCoupled=true;
			RoadSuspension::StepCoupled(W,P,Contact,Mass,V,Settings.RiderKg,Input.bValid ? Input.RiderShift : 0.);
			if (W.bPitchFall) { Balance.State.bFallen=true; return W.bLiveMotion ? V : 0.; }
		}
		else RoadSuspension::Step(W,P,Contact,Mass,V);
		// Replace baseline rolling resistance with a load-dependent term.
		const double Rolling = W.Front.LoadN*(1.+2.*(1.-W.Front.SurfaceGrip))
			+ W.Rear.LoadN*(1.+2.*(1.-W.Rear.SurfaceGrip));
		S.RoadForceN += MT07::Rolling*(Rolling - (Contact.Front || Contact.Rear ? Mass*Gravity : 0.));
	}
	else UpdateLoads(W, P, Contact, Mass);
	// A 1.5 m/s slip denominator left a compliant equilibrium on a hill
	// even at a locked rear wheel. Resolve rolling slip closer to rest.
	// Lateral slip and camber keep the walking-speed reference.
	const double Ref = FMath::Max(bRoadModel ? .10 : MinSpeed, FMath::Abs(V));
	const double Slide = bRoadModel ? P.Breakaway : -1.;
	FTire Front(W.Front, FrontRadiusM, P.FrontInertia, S.FrontNm, P.Grip, Ref,Slide,bCoupled);
	// Fade in above walking speed and use the raw surface blend, independent
	// of the F2 loose-grip adjustment. No change to hill holds or braking.
	const double DryDrive=bCoupled ? FMath::SmoothStep(1.5,4.,V)*FMath::SmoothStep(.66,1.,Contact.RearGrip) : 0.;
	FTire Rear(W.Rear, MT07::RadiusM, P.RearInertia, S.RearNm, P.Grip, Ref,Slide,bCoupled,DryDrive);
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
		Result.ClutchImpulse = FMath::Clamp(Required, -Capacity, bCoupled ? FMath::Min(Capacity,J*FreeOmega) : Capacity);
		Result.Reaction = Result.ClutchImpulse * Q;
		Result.Rear = Result.ClutchImpulse == Required ? Locked : Rear.Solve(Speed, Result.Reaction);
		return Result;
	};

	// Both tire impulses decrease monotonically with road speed. Bracket the
	// chassis momentum balance using the combined grip and practice limits.
	const double Grade = bCoupled ? Mass*Gravity*Contact.SlopeSin : 0.;
	const double DragStep = bCoupled ? Dt*S.RoadForceN/Mass : 0.;
	const double FreeV = V - Dt * (bCoupled ? Grade : S.RoadForceN) / Mass;
	const double Range = (Front.MaxImpulse + Rear.MaxImpulse) / Mass;
	// Rolling resistance and drag oppose either direction without reversing it.
	const auto Resist = [DragStep](double Raw)
	{
		return FMath::Sign(Raw)*FMath::Max(0.,FMath::Abs(Raw)-DragStep);
	};
	const double Minimum = bCoupled ? -Settings.SpeedLimit : 0.;
	double Low = FMath::Clamp(Resist(FreeV - Range), Minimum, Limit);
	const double DriveRange = (Front.MaxImpulse+Rear.MaxImpulse*Rear.DriveScale)/Mass;
	double High = FMath::Clamp(Resist(FreeV + DriveRange), Minimum, Limit);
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
	bool bHold = V == 0. && W.Front.Omega == 0. && W.Rear.Omega == 0. &&
		Push <= Rear.MaxImpulse && FrontHold <= Front.MaxImpulse && FrontHold * Front.Radius <= Dt*S.FrontNm;
	FResult Held{{0.,-FrontHold},{0.,Push},StaticClutch,StaticDrive};
	if (bCoupled)
	{
		bHold = FMath::Abs(V)<.03 && W.Front.bContact && W.Rear.bContact &&
			Rest(Front,Rear,-Mass*FreeV,StaticDrive,Held);
		if (bParked && V==0.) { Held={}; bHold=true; }
	}
	if (bHold) High = Low = 0.;
	for (int32 I=0; I<26 && High-Low>1.e-10; ++I)
	{
		const double Mid = .5 * (Low+High);
		const auto Trial = Solve(Mid);
		if (Mid < Resist(FreeV+(Trial.Front.Impulse+Trial.Rear.Impulse)/Mass)) Low = Mid;
		else High = Mid;
	}
	double Next = FMath::Abs(High)<1.e-7 ? 0. : .5 * (Low+High);
	FResult Result = bHold ? Held : Solve(Next);
	// On a descent one stopped wheel can arrest the bike while its partner
	// still rolls. Include the free wheel's angular momentum in the impulse
	// needed at the braked contact. Never apply torque to an open brake.
	if (!bCoupled && bRoadModel && Contact.SlopeSin<0. && V>0. && Next<.03 && !Capacity && FreeV>0. &&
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
	const double Raw = Resist(FreeV + (Result.Front.Impulse + Result.Rear.Impulse) / Mass);
	if (bCoupled)
	{
		S.RoadForceN = Grade + FMath::Sign(Next)*S.RoadForceN;
		W.LimitForceN = bHold ? 0. : Mass*FMath::Max(0.,Raw-Limit)/Dt;
		W.SpinTorqueNm=(Front.Inertia*(Result.Front.Omega-W.Front.Omega) +
			Rear.Inertia*(Result.Rear.Omega-W.Rear.Omega))/Dt;
	}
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
