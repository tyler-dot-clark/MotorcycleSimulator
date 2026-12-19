#include "RiderBalance.h"
#include "EngineModel.h"

namespace RiderBalance
{
	constexpr double G = 9.81;
	constexpr double Stop = 35. * UE_DOUBLE_PI / 180.;
	constexpr double Fall = 55. * UE_DOUBLE_PI / 180.;
	constexpr int32 Substeps = 4;
	constexpr double Dt = FEngineModel::StepSeconds / Substeps;

	double Spare(const FWheelEnd& End)
	{
		return End.bContact ? FMath::Sqrt(FMath::Max(0., End.BudgetN*End.BudgetN - FMath::Square(End.LongUsedN()))) : 0.;
	}

	void Lateral(FWheelEnd& End, double NominalLoad, double Coefficient, double Available, bool bRoadModel)
	{
		// Separate cornering stiffness at static sag from the instantaneous grip ceiling.
		// Scaling both by pitch transfer created a yaw impulse even at small slip angles.
		const double Demand = NominalLoad * Coefficient;
		End.LateralN = FMath::Clamp(Demand, -Available, Available);
		if (bRoadModel && Available > 0.)
		{
			// Round the knee with a quadratic matching the linear and flat slopes.
			// Re-evaluate the friction circle immediately even while the tire deforms.
			const double Width = .15*Available;
			const double Excess = FMath::Abs(Demand)-Available;
			if (FMath::Abs(Excess) < Width)
				End.LateralN = FMath::Sign(Demand)*(Available-FMath::Square(Width-Excess)/(4.*Width));
		}
		End.Usage = End.BudgetN > 0. ? FMath::Min(1., FMath::Sqrt(
			FMath::Square(End.LongUsedN()) + End.LateralN*End.LateralN) / End.BudgetN) : 0.;
	}

	void Steer(FBalanceState& S, double Parking, double Blend, double Reference, double Aid, double Skid, double Inertia)
	{
		// Virtual rider asks for opposite steer on entry and steers into the lean to catch it.
		// This is a bar servo only. No chassis state is assigned to its reference.
		const double Correction = 20.*(S.RollRad-S.TargetRollRad) + 5.*S.RollRate;
		const double Aim = (G*FMath::Tan(S.RollRad) + Correction) / Reference;
		const double Road = WheelDynamics::WheelbaseM*Aim/Reference + .13*(Aim-S.YawRate) - Skid;
		const double Desired = FMath::Lerp(Parking, FMath::Clamp(Road,-.31,.31), Blend);
		const double Passive = -20.*S.BarRad - 2.*S.BarRate;
		const double Servo = 160.*(Desired-S.BarRad) - 8.*S.BarRate;
		// At full assist the virtual rider anticipates most contact feedback.
		// Measured angles bypass this entire torque solve.
		S.AssistNm = Aid * FMath::Clamp(Servo - Passive - S.RiderNm - .925*S.TrailNm, -36., 36.);
		S.BarRate += Dt*(S.RiderNm + Passive + S.AssistNm + S.TrailNm)/Inertia;
		S.BarRad += Dt*S.BarRate;
		if (FMath::Abs(S.BarRad) >= Stop)
		{
			S.BarRad = FMath::Clamp(S.BarRad,-Stop,Stop);
			S.BarRate = 0.;
		}
	}
}

void FRiderBalance::ClearInput()
{
	State.Intent = State.TargetRollRad = State.RiderNm = 0.;
	State.bMeasured = false;
}

void FRiderBalance::Step(double V, double Mass, const FWheelSettings& P, FWheelState& W, const FRiderCommands& Input)
{
	using namespace RiderBalance;
	auto& S = State;
	if (S.bFallen) return;
	const bool bValid = Input.bValid && Input.bSteeringValid &&
		FMath::IsFinite(Input.bMeasuredBars ? Input.BarDegrees : Input.Steer);
	if (!bValid || Input.bMeasuredBars) ClearInput();
	else
	{
		const double Demand = FMath::Clamp(double(Input.Steer),-1.,1.);
		const double Rate = Demand == 0. ? Setup.Centering : Setup.Response / (1.+.02*V);
		S.Intent += (Demand-S.Intent) * Rate * FEngineModel::StepSeconds;
		if (FMath::Abs(S.Intent) < 1.e-7) S.Intent = 0.;
	}
	S.bMeasured = bValid && Input.bMeasuredBars;
	if (S.bMeasured)
	{
		S.BarRad = FMath::Clamp(FMath::DegreesToRadians(double(Input.BarDegrees)),-Stop,Stop);
		S.BarRate = S.AssistNm = 0.;
	}

	const double Blend = FMath::SmoothStep(3.,7.,V);
	const double Reference = FMath::Max(1.5,V);
	const double Parking = S.bMeasured ? S.BarRad : FMath::DegreesToRadians(double(Setup.ParkingDeg))*S.Intent;
	const double WalkingLean = FMath::Atan(V*V*FMath::Tan(Parking)/(G*WheelDynamics::WheelbaseM));
	const double Lean = FMath::DegreesToRadians(double(Setup.LeanDeg));
	// Keep the rider's request independent of short-lived changes in load or slip.
	const double Front = Spare(W.Front), Rear = Spare(W.Rear);
	const double Fraction = W.bCoupled ? W.FrontShare : P.FrontFraction;
	const double FrontStatic = Mass*G*Fraction, RearStatic = Mass*G-FrontStatic;
	const double Limit = FMath::Min(Lean,FMath::Atan(.80*P.Grip));
	S.TargetRollRad = FMath::Clamp(FMath::Lerp(WalkingLean,Lean*S.Intent,Blend),-Limit,Limit);
	S.RiderNm = Setup.TorqueNm*S.Intent*(1.-2.*Blend);
	const double A = (1.-Fraction)*WheelDynamics::WheelbaseM;
	const double B = Fraction*WheelDynamics::WheelbaseM;
	const double H = P.HeightM;
	const double RollInertia = Mass*(H*H+.19);
	const double RearThreshold = Rear/(Setup.Cornering*RearStatic);
	const bool bGround = W.Front.bContact || W.Rear.bContact;
	S.AirSteps = bGround ? 0 : S.AirSteps+1;
	// On loose ground the virtual rider cannot brace against free space.
	// Fade body support only when actual lean exceeds remaining tire capacity.
	const double ExcessLean=FMath::Abs(FMath::Tan(S.RollRad))-(Front+Rear)/(Mass*G);
	const double Loss=W.bLiveMotion && FMath::Min(W.Front.SurfaceGrip,W.Rear.SurfaceGrip)<.9 ?
		FMath::SmoothStep(.01,.14,ExcessLean)*FMath::SmoothStep(2.,5.,V) : 0.;
	const double Aid = bGround ? Setup.BalanceAssist : 0.;
	// Integrate the rolling relaxation equation exactly for constant slip.
	// Below 8 m/s bound the time constant so side force unwinds near rest.
	const double Gain = W.bRoadModel ? 1.-FMath::Exp(-Dt*FMath::Max(V,8.)/Setup.RelaxationM) : 1.;
	const double Inertia = W.bRoadModel ? Setup.SteeringInertia : .14;
	const double Trail = W.bRoadModel && W.Front.bContact ? Setup.TrailM *
		FMath::Cos(FMath::DegreesToRadians(double(Setup.RakeDeg))) * FMath::SmoothStep(.05,2.,V) : 0.;
	for (int32 I=0; I<Substeps; ++I)
	{
		// Resolve the last side force and current normal load perpendicular to
		// the leaned wheel. A balanced turn largely cancels these two moments.
		const double Cos = FMath::Cos(S.RollRad);
		const double Sin = FMath::Sin(S.RollRad);
		const double SideN = FMath::Clamp(W.Front.LateralN,-Front,Front);
		S.TrailNm = FMath::Clamp(Trail*(W.Front.LoadN*Sin-SideN*Cos),-15.,15.);
		if (!S.bMeasured)
		{
			// Ease the bars toward the slide as the rear tire starts to saturate.
			const double Slip = (B*S.YawRate-S.SideMps+.3*S.RollRad*V/Setup.Cornering)/Reference;
			// Blend into the correction over the last 10% of reserve and the
			// first 10% of overload. Match both slopes at the ends of the blend.
			const double Width = .1*RearThreshold;
			const double Excess = FMath::Abs(Slip)-RearThreshold;
			const double Skid = Excess <= -Width ? 0. : Excess >= Width ? Excess :
				FMath::Square(Excess+Width)/(4.*Width);
			Steer(S,Parking,Blend,Reference,Aid,Slip < 0. ? -Skid : Skid,Inertia);
		}

		// Single-track small-angle slip. Fade steering and camber near rest.
		const double FrontSlip = (V*S.BarRad - S.SideMps - A*S.YawRate)/Reference;
		const double RearSlip = (B*S.YawRate - S.SideMps)/Reference;
		if (W.bRoadModel)
		{
			// Discard patch memory on separation. Recontact builds force from zero.
			S.FrontSlipRad = W.Front.bContact && V>=.05 ? FMath::Lerp(S.FrontSlipRad,FrontSlip,Gain) : 0.;
			S.RearSlipRad = W.Rear.bContact && V>=.05 ? FMath::Lerp(S.RearSlipRad,RearSlip,Gain) : 0.;
		}
		else
		{
			S.FrontSlipRad = FrontSlip;
			S.RearSlipRad = RearSlip;
		}
		const double Camber = .3*S.RollRad*V/Reference;
		Lateral(W.Front, FrontStatic, Setup.Cornering*S.FrontSlipRad + Camber, Front, W.bRoadModel);
		Lateral(W.Rear, RearStatic, Setup.Cornering*S.RearSlipRad + Camber, Rear, W.bRoadModel);
		const double Ay = (W.Front.LateralN + W.Rear.LateralN)/Mass;
		const double SideAccel = Ay + W.SideGravity - V*S.YawRate;
		S.SideMps += Dt*SideAccel;
		S.YawRate += Dt*(A*W.Front.LateralN - B*W.Rear.LateralN)/(.50*Mass);
		if (V < .05 && bGround)
		{
			// Low-speed backing uses the steered wheel constraint. Keep the
			// forward slip-angle controller out of its unstable reverse region.
			S.SideMps = 0.;
			S.YawRate = V<0. && W.Front.bContact && W.Rear.bContact ?
				V*FMath::Tan(S.BarRad)/WheelDynamics::WheelbaseM : 0.;
		}

		// Artificial balance at walking speed and partial sideslip compensation on road.
		// A measured angle has no road-speed target lean or steering torque assistance.
		const double Error = S.TargetRollRad - S.RollRad;
		const double Feet = 48.*Error - 12.*S.RollRate;
		const double Body = .6*SideAccel*Cos - 3.*S.RollRate + (S.bMeasured ? 0. : 11.*Error);
		S.SupportNm = (1.-Loss)*Aid*RollInertia*FMath::Clamp(FMath::Lerp(Feet,Body,Blend),-16.,16.);
		const double Moment = bGround ? Mass*H*(G*Sin-Ay*Cos) : 0.;
		S.RollRate += Dt*((Moment+S.SupportNm)/RollInertia - Setup.RollDamping*S.RollRate);
		S.RollRad += Dt*S.RollRate;
		if (FMath::Abs(S.RollRad) >= Fall || (!W.bLiveMotion && S.AirSteps >= 24) || FMath::Abs(S.SideMps) > FMath::Max(2.5,.42*V))
		{
			// End of the supported, small-slip model. Latch until reset instead of extrapolating.
			S.bFallen = true;
			if (W.bLiveMotion) break; // pass unclamped roll, yaw and lateral velocity to the body
			S.RollRad = FMath::Clamp(S.RollRad,-Fall,Fall);
			S.BarRate = S.RollRate = S.SideMps = S.YawRate = S.SupportNm = S.AssistNm = S.TrailNm = 0.;
			ClearInput();
			break;
		}
	}
	W.YawRate = S.YawRate;
}
