#pragma once

#include <cmath>
#include <cstdint>
#include <vector>

namespace FlintWildlife
{
	// Owned by the environment feed. Immutable after the worker finishes.
	enum EClip { Crickets, Deep, FarA, FarB, Count };
	struct FBank
	{
		std::vector<std::int16_t> Clips[Count];
		std::uint32_t Seed=1;
	};

	struct FPoint { float X=0, Y=0; };
	struct FHabitat
	{
		float Birds=1, Insects=0;
		FPoint Listener, Right, Perches[8];
		int Sites=0;
#if WITH_DEV_AUTOMATION_TESTS
		int ReviewCall=0;
#endif
		void SetHour(double Hour)
		{
			const auto Fade=[Hour](double Start,double End)
			{
				if (Hour<=Start) return 0.f;
				if (Hour>=End) return 1.f;
				const float T=float((Hour-Start)/(End-Start));
				return T*T*(3.f-2.f*T);
			};
			Birds=Fade(4.7,6.2)-Fade(18.7,20.65);
			Insects=1.f-Fade(4.55,6.3)+Fade(19.25,21.45);
		}
	};

	// Source positions and durations are all in 48 kHz frames. Keep one
	// linked pair of read heads, including across pauses and habitat fades.
	class FChorus
	{
		std::uint32_t Seed=0;
		double Cursor=0., Incoming=0., Solo=0., Blend=0., Lull=0., LullLength=0.;
		float Depth=0.f;
		float Unit()
		{
			Seed=1664525u*Seed+1013904223u;
			return float(Seed>>8)/16777216.f;
		}
		static double Wrap(double Frame,int Frames) { return Frame>=Frames ? Frame-Frames : Frame; }
		void ScheduleLull()
		{
			Lull=-48000.*(10.+18.*Unit());
			LullLength=48000.*(5.+3.*Unit());
			Depth=.08f+.08f*Unit();
		}
		static void Mix(float* Stereo,const std::vector<std::int16_t>& Clip,int Frames,double Frame,float Gain)
		{
			const int A=int(Frame), B=A+1==Frames ? 0 : A+1;
			const float T=float(Frame-A);
			for (int I=0;I<2;++I)
				Stereo[I]+=Gain*(Clip[2*A+I]+T*(Clip[2*B+I]-Clip[2*A+I]));
		}
	public:
#if WITH_DEV_AUTOMATION_TESTS
		unsigned Transitions=0;
		bool Blending() const { return Solo<=0.; }
#endif
		void Start(std::uint32_t BankSeed,double StartFrame,int Frames)
		{
			Seed=BankSeed^0x6c914e31u;
			Cursor=StartFrame;
			Solo=Frames*(.14+.09*Unit());
			ScheduleLull();
		}
		void Add(float* Stereo,const std::vector<std::int16_t>& Clip,float Step,float Gain)
		{
			const int Frames=int(Clip.size()/2);
			if (!Frames) return;
			// Occasional 5–8 s dips with a flat slope at both ends. Never boost
			// the source, and keep this out of the shared owl scheduler.
			if (Lull>=0.)
			{
				const float T=float(Lull/LullLength);
				const float Curve=4.f*T*(1.f-T);
				Gain*=1.f-Depth*Curve*Curve;
			}
			Lull+=Step;
			if (Lull>=LullLength) ScheduleLull();

			if (Solo>0.)
			{
				Mix(Stereo,Clip,Frames,Cursor,Gain);
				Cursor=Wrap(Cursor+Step,Frames);
				Solo-=Step;
				if (Solo<=0.)
				{
					// Playback lasts .14–.23 of the clip plus two .075 fades.
					// Jump .135–.25 ahead of the outgoing playhead. This leaves
					// at least .06 of unused material on either side, even wrapping.
					Incoming=Wrap(Cursor+int(Frames*(.135+.115*Unit())),Frames);
					Blend=0.;
				}
				return;
			}

			// Constant power for unrelated parts of the stereo field. Easing
			// before normalization keeps gain slopes zero at both boundaries.
			const double Duration=Frames*.075;
			const float T=float(Blend/Duration);
			const float B=T*T*(3.f-2.f*T), A=1.f-B;
			const float Scale=Gain/std::sqrt(A*A+B*B);
			Mix(Stereo,Clip,Frames,Cursor,A*Scale);
			Mix(Stereo,Clip,Frames,Incoming,B*Scale);
			Cursor=Wrap(Cursor+Step,Frames);
			Incoming=Wrap(Incoming+Step,Frames);
			Blend+=Step;
			if (Blend>=Duration)
			{
				Cursor=Incoming;
				Solo=Frames*(.14+.09*Unit());
#if WITH_DEV_AUTOMATION_TESTS
				++Transitions;
#endif
			}
		}
	};

	class FVoices
	{
		const FBank* Bank=nullptr;
		std::uint32_t Seed=0;
		FChorus Chorus;
		double CallFrame=0., Wait=0.;
		int Playing=0;
		FPoint Perch;
		float Gain[2]={}, Target[2]={};
		float Unit()
		{
			Seed=1664525u*Seed+1013904223u;
			return float(Seed>>8)/16777216.f;
		}
		// The WAVs already share a reference level. Apply one common trim.
		static constexpr float Trim=.16f/32768.f;
		static float Sample(const std::vector<std::int16_t>& Clip,int A,int B,float Fraction)
		{
			return (Clip[A]+Fraction*(Clip[B]-Clip[A]))*Trim;
		}
	public:
#if WITH_DEV_AUTOMATION_TESTS
		unsigned Transitions() const { return Chorus.Transitions; }
		bool Blending() const { return Chorus.Blending(); }
		unsigned Completed=0;
		int LastReview=0;
#endif
		void Bind(const FBank& Loaded)
		{
			Bank=&Loaded;
			Seed=Bank->Seed;
			// Retain the original random start and owl sequence. All subsequent
			// chorus choices use their own stream.
			const int Frames=int(Bank->Clips[Crickets].size()/2);
			Chorus.Start(Bank->Seed,Unit()*double(Frames),Frames);
			Wait=60.+120.*Unit();
		}

		// The call scheduler runs on *audible device seconds*, even if the
		// clock is held. No catch-up or re-seeding on recovery, travel or pause.
		void Block(const FHabitat& Scene,double Seconds)
		{
			if (!Bank) return;
			int Pick=0;
			if (Seconds>0. && Scene.Insects>.65f && (Wait-=Seconds)<=0.)
			{
				Wait=60.+120.*Unit();
				if (Unit()<.7f)
					Pick=Unit()<.72f ? Deep : (Unit()<.5f ? FarA : FarB);
			}
#if WITH_DEV_AUTOMATION_TESTS
			if (Seconds>0. && Scene.ReviewCall!=LastReview)
			{
				LastReview=Scene.ReviewCall;
				if (LastReview>=Deep && LastReview<=FarB) Pick=LastReview;
			}
#endif
			if (!Playing && Pick && Scene.Sites && !Bank->Clips[Pick].empty())
			{
				Playing=Pick;
				Perch=Scene.Perches[int(Unit()*Scene.Sites)];
				CallFrame=0.;
			}
			if (!Playing) return;
			// Keep each phrase fixed in county space while the rider passes
			// or turns their head. Soften the near field and pan across ears.
			const float X=Perch.X-Scene.Listener.X, Y=Perch.Y-Scene.Listener.Y;
			const float Distance=std::sqrt(X*X+Y*Y+144.f);
			const float Pan=.74f*(X*Scene.Right.X+Y*Scene.Right.Y)/Distance;
			const float Level=1.3f/(1.f+Distance/145.f);
			Target[0]=Level*std::sqrt(1.f-Pan);
			Target[1]=Level*std::sqrt(1.f+Pan);
		}

		void Add(float* Stereo,float Step,float Insects,float Level)
		{
			if (!Bank) return;
			if (Insects>0.f)
				Chorus.Add(Stereo,Bank->Clips[Crickets],Step,.70f*Trim*Level*Insects);
			if (!Playing) return;
			const auto& Call=Bank->Clips[Playing];
			const int A=int(CallFrame), B=A+1<int(Call.size()) ? A+1 : A;
			const float Mono=Level*Sample(Call,A,B,float(CallFrame-A));
			for (int I=0;I<2;++I)
			{
				Gain[I]+=(Target[I]-Gain[I])*(.003f*Step);
				Stereo[I]+=Gain[I]*Mono;
			}
			CallFrame+=Step;
			if (CallFrame>=double(Call.size()))
			{
#if WITH_DEV_AUTOMATION_TESTS
				Completed|=1u<<Playing;
#endif
				Playing=0;
			}
		}
	};
}
