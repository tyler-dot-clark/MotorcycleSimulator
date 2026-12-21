#pragma once

#include "FlintImpactBank.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#if WITH_DEV_AUTOMATION_TESTS
#include "WheelDynamics.h"
#endif

namespace FlintMix
{
	// One input per publication, built from the two live contact patches.
	// Thresholds tune audibility only. No crash state or rider command is used.
	struct FChirpInput
	{
		float Drive=0.f, Strength=0.f;

		static double Smooth(double Lo,double Hi,double Value)
		{
			const double T=std::clamp((Value-Lo)/(Hi-Lo),0.,1.);
			return T*T*(3.-2.*T);
		}

		template<class TWheel>
		void Observe(const TWheel& End,double RadiusM,double SpeedMps,double LateralRad)
		{
			const double Speed=std::abs(SpeedMps);
			if (!End.bContact || End.Surface!=decltype(End.Surface)::Asphalt || End.LoadN<=120. || Speed<=2.) return;

			// Exclude ordinary tread deformation, sign reversals during recovery
			// and lean alone. A confirmed lock need not wait for patch relaxation.
			const double Skid=std::abs(std::abs(End.Omega)*RadiusM-Speed);
			const double Together=End.Slip*End.PatchSlip>0. ? std::fmin(std::abs(End.Slip),std::abs(End.PatchSlip)) : 0.;
			const double Along=End.bLocked ? 1. : (Skid>.9 ? Together : 0.);
			const double Across=End.Usage>.8 ? std::abs(LateralRad) : 0.;
			const double Amount=std::fmax(Along/.22,Across/.125);
			if (Amount<.65) return;
			const double Load=std::sqrt(std::fmin(End.LoadN/1350.,1.));
			const double Pace=Smooth(2.,10.,Speed);
			const float Level=float(Load*Pace*(.42+.58*Smooth(.65,3.,Amount)));
			// Prefer a qualifying wheel over a louder one below threshold.
			const bool Qualifies=Amount>=1., AlreadyQualified=Drive>=1.f;
			if (Qualifies!=AlreadyQualified ? Qualifies : Level>Strength)
			{
				Drive=float(Amount);
				Strength=Level;
			}
		}
	};

	// One fragment at breakaway. The normal rolling and synthetic slip
	// voices continue unchanged underneath and when no recording is present.
	struct FChirpVoice
	{
		std::uint32_t Starts=0;
		float Peak=0.f;
		float Tick(const FChirpInput& Input,const FImpactBank* Bank,float Dt)
		{
			if (!Bank || Bank->Clips[5].size()<2) return 0.f;
			const auto& Clip=Bank->Clips[5];
			if (!bLatched)
			{
				Held=Input.Drive>=1.f ? Held+Dt : 0.f;
				if (Held<.008f) return 0.f;
				bLatched=true;
				Held=0.f;
				++Starts;
				// Sample the irregular body of the source, avoiding its quiet
				// ends. Shorten and soften a light scrub relative to a lock.
				Position=(.046f+.212f*Unit())*48000.f;
				Pitch=.84f+.14f*Unit()+.08f*Input.Strength;
				Remaining=.108f+.074f*Unit()+.062f*Input.Strength;
				Gain=0.f;
			}
			if (Input.Drive<.65f)
			{
				// Short fade on grip recovery, airborne transfer or dirt exit.
				// A brief fluctuation cannot retrigger a sustained skid.
				Remaining=std::fmin(Remaining,.018f);
				Held+=Dt;
				if (Held>=.090f) { bLatched=false; Held=0.f; }
			}
			else Held=0.f;
			if (Remaining<=0.f) return 0.f;
			const int I=int(Position);
			if (I+1>=int(Clip.size())) { Remaining=0.f; return 0.f; }
			const float Value=Clip[I]+(Clip[I+1]-Clip[I])*(Position-float(I));
			const float End=std::fmin(Remaining,float(int(Clip.size())-1-I)/(48000.f*Pitch));
			Gain+=(Input.Strength-Gain)*175.f*Dt;
			const float Tail=std::fmin(1.f,End/.018f);
			const float Sample=.164f*Value*Gain*Tail*Tail*(3.f-2.f*Tail);
			Position+=Pitch*(48000.f*Dt);
			Remaining-=Dt;
			Peak=std::fmax(Peak,std::abs(Sample));
			return Sample;
		}

#if WITH_DEV_AUTOMATION_TESTS
		// Game thread only. Use a known signal so the test never requires
		// private media or a particular output sample rate.
		static bool Verify()
		{
			FImpactBank Bank;
			FWheelEnd End;
			End.bContact=End.bLocked=true;
			End.LoadN=1300.;
			const auto Observe=[&](double Speed=16.,double Side=0.)
			{
				FChirpInput Input;
				Input.Observe(End,.31,Speed,Side);
				return Input;
			};
			const FChirpInput Lock=Observe();
			if (Lock.Drive<1.f || Observe(1.).Drive!=0.f) return false;
			End.bContact=false;
			if (Observe().Drive!=0.f) return false;
			End.bContact=true;
			End.LoadN=45.;
			if (Observe().Drive!=0.f) return false;
			End.LoadN=900.;
			for (auto Kind:{EWheelSurface::Grass,EWheelSurface::Gravel})
			{
				End.Surface=Kind;
				if (Observe().Drive!=0.f) return false;
			}
			End.Surface=EWheelSurface::Asphalt;
			End.bLocked=false;
			End.Omega=16./.31;
			if (Observe().Drive!=0.f || Observe(16.,.2).Drive!=0.f) return false;
			End.Usage=.95;
			if (Observe(16.,.15).Drive<1.f) return false;
			End.Omega=20./.31;
			End.Slip=.25;
			End.PatchSlip=.12;
			if (Observe().Drive>=1.f) return false;
			End.PatchSlip=.23;
			if (Observe().Drive<1.f) return false;

			FChirpVoice Voice;
			constexpr float Dt=1.f/44100.f;
			auto Run=[&](FChirpInput Input,int Frames)
			{
				float Maximum=0.f;
				for (int I=0;I<Frames;++I)
					Maximum=std::fmax(Maximum,std::abs(Voice.Tick(Input,&Bank,Dt)));
				return Maximum;
			};
			if (Run(Lock,4410)!=0.f || Voice.Starts) return false;
			Bank.Clips[5].assign(31056,.5f);
			if (Run(Lock,200)>0.f || Run({},1000)>0.f || Voice.Starts) return false;
			if (Run(Lock,1800)<.01f || Voice.Starts!=1) return false;
			if (Run({.75f,.4f},11025)<=0.f || Run(Lock,44100)!=0.f || Voice.Starts!=1) return false;
			Run({},4410);
			if (Run(Lock,1800)<.01f || Voice.Starts!=2) return false;
			if (Run({},900)<=0.f || Run({},2205)!=0.f) return false;
			return Voice.Peak>0.f && Voice.Peak<.09f;
		}
#endif

	private:
		bool bLatched=false;
		float Held=0.f, Position=0.f, Pitch=1.f, Remaining=0.f, Gain=0.f;
		std::uint32_t Seed=0xb60c423u;
		float Unit()
		{
			Seed=1664525u*Seed+1013904223u;
			return float(Seed>>8)*(1.f/16777216.f);
		}
	};
}
