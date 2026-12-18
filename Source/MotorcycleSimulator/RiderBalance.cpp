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
		return End.bContact ? FMath::Sqrt(FMath::Max(0., End.BudgetN*End.BudgetN - End.LongN*End.LongN)) : 0.;
	}

	void Lateral(FWheelEnd& End, double Coefficient, double Available)
	{
		End.LateralN = FMath::Clamp(End.LoadN * Coefficient, -Available, Available);
		End.Usage = End.BudgetN > 0. ? FMath::Min(1., FMath::Sqrt(
			End.LongN*End.LongN + End.LateralN*End.LateralN) / End.BudgetN) : 0.;
	}

	void Steer(FBalanceState& S, double Parking, double Blend, double Reference, double Aid, double Skid)
	{
		// Virtual rider asks for opposite steer on entry and steers into the lean to catch it.
		// This is a bar servo only. No chassis state is assigned to its reference.
		const double Correction = 20.*(S.RollRad-S.TargetRollRad) + 5.*S.RollRate;
		const double Aim = (G*FMath::Tan(S.RollRad) + Correction) / Reference;
		const double Road = WheelDynamics::WheelbaseM*Aim/Reference + .13*(Aim-S.YawRate) - 1.5*Skid;
		const double Desired = FMath::Lerp(Parking, FMath::Clamp(Road,-.31,.31), Blend);
		const double Passive = -20.*S.BarRad - 2.*S.BarRate;
		const double Servo = 160.*(Desired-S.BarRad) - 8.*S.BarRate;
		S.AssistNm = Aid * FMath::Clamp(Servo - Passive - S.RiderNm, -36., 36.);
		S.BarRate += Dt*(S.RiderNm + Passive + S.AssistNm)/.14;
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
	// Leave a reserve on BOTH axles. Engine braking can exhaust rear grip even without pedal input.
	const double Front = Spare(W.Front), Rear = Spare(W.Rear);
	const double Reserve = FMath::Min(Front/P.FrontFraction,Rear/(1.-P.FrontFraction))/(Mass*G);
	const double Limit = FMath::Min(Lean,FMath::Atan(.80*Reserve));
	S.TargetRollRad = FMath::Clamp(FMath::Lerp(WalkingLean,Lean*S.Intent,Blend),-Limit,Limit);
	S.RiderNm = Setup.TorqueNm*S.Intent*(1.-2.*Blend);
	const double A = (1.-P.FrontFraction)*WheelDynamics::WheelbaseM;
	const double B = P.FrontFraction*WheelDynamics::WheelbaseM;
	const double H = P.HeightM;
	const double RollInertia = Mass*(H*H+.19);
	const double RearThreshold = .82*Rear/(Setup.Cornering*FMath::Max(1.,W.Rear.LoadN));
	const bool bGround = W.Front.bContact || W.Rear.bContact;
	S.AirSteps = bGround ? 0 : S.AirSteps+1;
	const double Aid = bGround ? Setup.BalanceAssist : 0.;
	for (int32 I=0; I<Substeps; ++I)
	{
		if (!S.bMeasured)
		{
			// Ease the bars toward the slide as the rear tire starts to saturate.
			const double Slip = (B*S.YawRate-S.SideMps+.3*S.RollRad*V/Setup.Cornering)/Reference;
			Steer(S,Parking,Blend,Reference,Aid,Slip-FMath::Clamp(Slip,-RearThreshold,RearThreshold));
		}

		// Single-track small-angle slip. Fade steering and camber near rest.
		S.FrontSlipRad = (V*S.BarRad - S.SideMps - A*S.YawRate)/Reference;
		S.RearSlipRad = (B*S.YawRate - S.SideMps)/Reference;
		const double Camber = .3*S.RollRad*V/Reference;
		Lateral(W.Front, Setup.Cornering*S.FrontSlipRad + Camber, Front);
		Lateral(W.Rear, Setup.Cornering*S.RearSlipRad + Camber, Rear);
		const double Ay = (W.Front.LateralN + W.Rear.LateralN)/Mass;
		const double SideAccel = Ay - V*S.YawRate;
		S.SideMps += Dt*SideAccel;
		S.YawRate += Dt*(A*W.Front.LateralN - B*W.Rear.LateralN)/(.50*Mass);
		if (V < .05 && bGround) S.SideMps = S.YawRate = 0.;

		// Artificial balance at walking speed and partial sideslip compensation on road.
		// A measured angle has no road-speed target lean or steering torque assistance.
		const double Cos = FMath::Cos(S.RollRad);
		const double Error = S.TargetRollRad - S.RollRad;
		const double Feet = 48.*Error - 12.*S.RollRate;
		const double Body = .6*SideAccel*Cos - 3.*S.RollRate + (S.bMeasured ? 0. : 11.*Error);
		S.SupportNm = Aid*RollInertia*FMath::Clamp(FMath::Lerp(Feet,Body,Blend),-16.,16.);
		const double Moment = bGround ? Mass*H*(G*FMath::Sin(S.RollRad)-Ay*Cos) : 0.;
		S.RollRate += Dt*((Moment+S.SupportNm)/RollInertia - Setup.RollDamping*S.RollRate);
		S.RollRad += Dt*S.RollRate;
		if (FMath::Abs(S.RollRad) >= Fall || S.AirSteps >= 24 || FMath::Abs(S.SideMps) > FMath::Max(2.5,.42*V))
		{
			// End of the supported, small-slip model. Latch until reset instead of extrapolating.
			S.bFallen = true;
			S.RollRad = FMath::Clamp(S.RollRad,-Fall,Fall);
			S.BarRate = S.RollRate = S.SideMps = S.YawRate = S.SupportNm = S.AssistNm = 0.;
			ClearInput();
			break;
		}
	}
	W.YawRate = S.YawRate;
}
