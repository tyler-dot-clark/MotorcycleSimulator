#pragma once

#include "CrashCues.h"
#include <array>
#include <vector>
#include <algorithm>
#include <cmath>

namespace FlintMix
{
	// Constructed on the loader worker. The generator holds the owning feed
	// and only reads the buffers. All positions below are in 48 kHz frames.
	struct FImpactBank
	{
		enum ELayerId { Chassis, ForkLoad, SteelLoad, Trunk, Soil, RubberChirp, Count };
		std::array<std::vector<float>,Count> Clips;
		bool Body=true, Tire=true;
	};

	struct FImpactSample
	{
		const float* Data=nullptr;
		int Layer=-1, Length=0;
		float Cursor=0, Step=0, Gain=0, Damping=1, FadeIn=1;
		bool Start(const FImpactBank& Bank,int Index,float Level,float Rate,float Dt,float Decay)
		{
			if (Index<0 || Level<.012f || Bank.Clips[Index].size()<2) return false;
			const auto& Samples=Bank.Clips[Index];
			Layer=Index;
			Data=Samples.data();
			Length=int(Samples.size());
			Step=48000.f*Rate*Dt;
			Gain=Level;
			Damping=1.f-Decay*Dt;
			return true;
		}
		float Read()
		{
			if (!Data) return 0.f;
			const int I=int(Cursor);
			const float Value=Data[I]+(Data[I+1]-Data[I])*(Cursor-I);
			Cursor+=Step;
			Gain*=Damping;
			if (Cursor>=Length-1 || Gain<.00001f) Data=nullptr;
			FadeIn=std::fmin(1.f,FadeIn+Step/192.f);
			return Value*Gain*FadeIn;
		}
	};

	// A simultaneous contact manifold can energize two surfaces but has
	// only one frame. Keep the strongest bike response and both surface cues.
	struct FRecordedHit
	{
		FImpactSample Bike, Surface;
		float ShellMix=1.f, DetailMix=1.f;

		static float Ramp(float A,float B,float X)
		{
			const float T=std::clamp((X-A)/(B-A),0.f,1.f);
			return T*T*(3.f-2.f*T);
		}
		static float Transfer(const FlintContact::FCue& C)
		{
			// A real load through a wheel must close, lose energy AND impart
			// impulse. A fast rolling brush never qualifies on speed alone.
			return Ramp(330.f,1340.f,C.ImpulseNs)*Ramp(680.f,6500.f,C.LossJ)*Ramp(2.f,9.f,C.ClosingMps);
		}
		void Start(const FImpactBank& Bank,const FlintContact::FCue& C,float Dt,std::uint32_t Key,bool Primary,bool Settle)
		{
			using BankId=FImpactBank;
			using Part=FlintContact::EPart;
			using Kind=FlintContact::ESurface;
			const auto Piece=Part(C.Part);
			if (C.Surface==Kind::Water || C.Surface==Kind::Brush || Piece==Part::Mirror || C.ImpulseNs<=0.f) return;
			const bool Tire=Piece==Part::FrontWheel || Piece==Part::RearWheel;
			const float Fork=Tire ? Transfer(C) : 0.f;
			if (Tire && Fork<=0.f) return;

			const bool Front=Piece==Part::Fork || (Tire && Piece==Part::FrontWheel);
			const bool Steel=C.Surface==Kind::Steel, Wood=C.Surface==Kind::Wood, Soil=C.Surface==Kind::Turf;
			const int Material=Steel ? BankId::SteelLoad : Wood ? BankId::Trunk : Soil ? BankId::Soil : -1;
			const int Frame=Front ? BankId::ForkLoad : BankId::Chassis;
			// Use the tail only on one confirmed closing tap. Never trigger on sleep.
			if (Settle && Primary && !Tire && Bike.Start(Bank,BankId::Chassis,.48f*C.Strength,.92f,Dt,12.f))
			{
				Bike.Cursor=.46f*Bike.Length;
				Bike.FadeIn=0.f;
				ShellMix=.38f;
				return;
			}
			// C.Strength already accounts for the struck part. Recover only
			// the wheel cushion fraction actually transferred to structure.
			const float Load=C.Strength*(1.f+(.21f/.79f)*Fork);
			const float Blend=Tire ? Fork : Ramp(52.f,320.f,C.ImpulseNs)*Ramp(20.f,420.f,C.LossJ);
			// A dragging bar, a road bump and a structural landing should not
			// all release the same long tail. Only an energetic catch opens up
			// the full sample. Preserve distinct steel and timber onsets.
			const float Energy=Ramp(110.f,8100.f,C.LossJ);
			const float Closing=Ramp(.8f,10.f,C.ClosingMps);
			const float Size=.55f*Energy+.45f*Closing;
			const float Gain=Load*Blend*(.32f+.53f*Size);
			const float Decay=2.f+23.f*(1.f-Size)*(1.f-Size);
			const float Pitch=1.04f-.145f*Load+.085f*(float((Key>>8)&65535u)/65535.f-.5f);
			const float TargetPitch=.91f+.13f*(float(Key>>24)/255.f);
			// Relative source trims from the private audition. No offline
			// equal-loudness trim. Retain the original branch when missing.
			const float BodyLevel=Front ? .944f : Soil ? .501f : .794f;
			const float SurfaceLevel=Steel ? .708f : Wood ? .944f : .891f;
			const float Dry=Front ? .422f : Soil ? .224f : Wood ? .316f : .355f;
			if (Primary && Bike.Start(Bank,Frame,Gain*BodyLevel,Pitch,Dt,Decay))
				ShellMix=1.f-Blend*(1.f-Dry);
			if (!Primary && !Bank.Clips[Frame].empty()) ShellMix=1.f-Blend;
			if (Surface.Start(Bank,Material,Gain*SurfaceLevel,TargetPitch,Dt,Decay*.68f))
				DetailMix=1.f-Blend*(1.f-Dry);
		}
	};
}
