#pragma once

#include "FlintMix.h"
#include "FlintWorldFade.h"
#include "FlintWildlife.h"
#include "CrashCues.h"
#include "FlintImpactVoice.h"
#include "FlintChirp.h"
#include <cmath>
#include <cstdint>
#if WITH_DEV_AUTOMATION_TESTS
#include <atomic>
#endif

// Portable stereo renderer. Inputs are bounded linear controls from the last
// completed motion step. No device, game state or asset access on this path.
namespace FlintEnvironment
{
	using FlintMix::ELayer;

	struct FTread
	{
		float Pavement=0, Gravel=0, Grass=0, Scuff=0, SoftScuff=0, GravelScuff=0;
	};

	// Distances to the wet margins in metres. Leave a little low wash at
	// the landing apron. The small channel is only audible up close.
	struct FBankLevels
	{
		float River=0, Creek=0, RiverPan=0, CreekPan=0;
		static FBankLevels FromMargins(double MainM,double BrookM,float MainPan,float BrookPan)
		{
			auto Reach=[](double M,double Range)
			{
				const float X=float(std::fmin(1.,std::fmax(0.,M/Range)));
				return 1.f-X*X*(3.f-2.f*X);
			};
			return {.69f*Reach(MainM,55.)+.31f*Reach(MainM,216.),
				.70f*Reach(BrookM,19.)+.30f*Reach(BrookM,41.),.23f*MainPan,.38f*BrookPan};
		}
	};

	struct FFrame
	{
		FTread Tire[2];
		FBankLevels Banks;
		FlintWildlife::FHabitat Habitat;
		FlintMix::FChirpInput Chirp;
		float Volume=0, Forest=0, Water=0, Air=0, Scrape=0, GrassDrag=0;
		float MetalDrag=0, GravelDrag=0, Exposure=1, Turbulence=1;
		float WoodDrag=0, StoneDrag=0, BarrierDrag=0;
		FlintContact::FHistory Hits;
		std::uint32_t SkipHits=0, Reset=0;
		bool Audible=false, HardMute=false, PreviousWind=false;
		FlintMix::FLevels Levels=FlintMix::Defaults();
		int PreviewRow=-1;
	};

	struct FRandom
	{
		std::uint32_t Seed;
		float Unit()
		{
			Seed=1664525u*Seed+1013904223u;
			return float(Seed>>8)*(1.f/16777216.f);
		}
		float Noise() { return 2.f*Unit()-1.f; }
	};

	// Smoothly varying turbulence. Independent time scales avoid a repeating
	// sweep or a constant pitch behind the motor.
	struct FSwell
	{
		float X=0, From=.5f, To=.5f, Step=0;
		float Next(FRandom& Random,float SecondsPerFrame,float Duration)
		{
			if (!Step || X>=1.f)
			{
				From=To;
				To=Random.Unit();
				X=0;
				Step=SecondsPerFrame/(Duration*(.5f+Random.Unit()));
			}
			X+=Step;
			return From+(To-From)*X*X*(3.f-2.f*X);
		}
	};

	struct FBand
	{
		float Lower=0, Upper=0;
		float Next(float In,float Low,float High)
		{
			Upper+=High*(In-Upper);
			Lower+=Low*(Upper-Lower);
			return Upper-Lower;
		}
	};

	// Two perspectives on the same private stereo field recording. The river
	// keeps its slower wash. A second, offset playhead lifts the ripples for
	// the smaller channel without phase-locking the beds on the bridge.
	struct FBankVoices
	{
		FRandom Random{0x395ab9u};
		FSwell Wash, Eddy;
		FBand Gravel[2];
		float Deep[2]={};
		double Cursor=-1.;

		void Add(const FBankLevels& Gain,const std::int16_t* Take,int Frames,
			const float (&Stream)[2],float Dt,float Ratio,float (&Out)[2])
		{
			if (Gain.River<=0.f && Gain.Creek<=0.f) return;
			const float Flow=Wash.Next(Random,Dt,4.7f), Pulse=Eddy.Next(Random,Dt,.34f);
			if (Cursor<0.) Cursor=.37*Frames;
			const int Frame=int(Cursor), Next=Frame+1==Frames ? 0 : Frame+1;
			const float Fade=float(Cursor-Frame);
			for (int Ch=0;Ch<2;++Ch)
			{
				const float Side=Ch ? 1.f : -1.f;
				// Correct the slight right bias of the take before panning.
				const float Balance=Ch ? .90f : 1.12f;
				Deep[Ch]+=.13f*Ratio*(Stream[Ch]-Deep[Ch]);
				const float Main=(.79f*Deep[Ch]+.21f*Stream[Ch])*(.46f+.15f*Flow);
				const float A=Take[2*Frame+Ch], B=Take[2*Next+Ch];
				const float Wet=(A+Fade*(B-A))/32768.f;
				const float Rill=Gravel[Ch].Next(Wet,.109f*Ratio,.49f*Ratio);
				const float Brook=(.10f*Wet+.84f*Rill)*(.83f+.34f*Pulse);
				Out[Ch]=Balance*(Main*Gain.River*(1.f+Side*Gain.RiverPan)
					+Brook*Gain.Creek*(1.f+Side*Gain.CreekPan));
			}
			Cursor+=(1.106+.025*Flow)*Ratio;
			while (Cursor>=Frames) Cursor-=Frames;
		}
	};

	// One shared helmet cavity and a softer, decorrelated wash at each ear.
	// No direct noise path. Two high-pass poles reject inaudible pressure
	// drift. Two moving low-pass poles and a fixed lining rolloff tame hiss.
	struct FHelmetAir
	{
		// Mix the sheltered roar back under the engine after removing hiss.
		// Preserve quiet low-speed air and the user's downstream gain.
		static constexpr float HighwayTrim=1.52f;
		struct FFlow
		{
			float Inlet=0, Duct=0, Slow=0, Base=0, Lining=0;
			float Next(float Noise,float Low,float High,float Ratio)
			{
				Inlet+=High*Ratio*(Noise-Inlet);
				Duct+=High*Ratio*(Inlet-Duct);
				Slow+=Low*Ratio*(Duct-Slow);
				const float Ripple=Duct-Slow;
				Base+=Low*Ratio*(Ripple-Base);
				Lining+=.062f*Ratio*(Ripple-Base-Lining);
				return Lining;
			}
		};

		// A private stream keeps changes to wind independent of every other layer.
		FRandom Random{0x739ad87u};
		FFlow Pressure, Rush, Side[2];
		FSwell Gust, Pulse, Wake, Flutter, Ear[2];

		void Next(float Air,float Exposure,float Turbulence,float Dt,float Ratio,float (&Out)[2])
		{
			if (Air<=0.f) return;
			// Slow gusts and smaller eddies moving more quickly past the helmet
			// at speed. Vary both amplitude and spectral balance without a loop.
			const float Step=Dt*(.63f+.57f*Air);
			const float Broad=Gust.Next(Random,Step,1.4f)-.5f;
			const float Wave=Pulse.Next(Random,Step,.36f)-.5f;
			const float Eddy=Wake.Next(Random,Step,.11f)-.5f;
			const float Fine=Flutter.Next(Random,Step,.046f)-.5f;
			const float Depth=(.36f+.64f*Air)*(.15f+.8f*Turbulence);
			const float Envelope=Air*(1.f+Air*(HighwayTrim-1.f))*
				(1.f+Depth*(.46f*Broad+.52f*Wave+.34f*Eddy+.16f*Fine));

			// Pole coefficients at 48 kHz. Pressure runs from about 60 to
			// 150 Hz. Tucking attenuates the rush and lowers its upper cutoff,
			// retaining most of the low, centered pressure at a given speed.
			const float Cut=.057f+.012f*Air+Turbulence*(.034f*Broad+.028f*Wave+.018f*Eddy)-.027f*(1.f-Turbulence);
			const float Deep=Pressure.Next(Random.Noise(),.008f,.017f+.003f*Air+.004f*Wave*Turbulence,Ratio);
			const float Mid=Rush.Next(Random.Noise(),.023f,Cut,Ratio);
			const float Center=.113f*(.80f+.20f*Exposure)*Deep+.033f*(.30f+.70f*Turbulence)*Mid;
			for (int Ch=0;Ch<2;++Ch)
			{
				const float Local=Ear[Ch].Next(Random,Step,Ch ? .14f : .098f)-.5f;
				const float Edge=.048f+.009f*Air+.026f*Local*Turbulence-.015f*(1.f-Turbulence);
				const float Buffeting=Side[Ch].Next(Random.Noise(),.014f,Edge,Ratio);
				Out[Ch]=Envelope*(Center+(.013f+.009f*Air)*Turbulence*(1.f+.87f*Depth*Local)*Buffeting);
			}
		}
	};

	struct FEar
	{
		FRandom Random;
		FBand Wind, Foliage, Canopy, Ripple, Stream;
		FSwell Branches, Gust, Wash;
		float Foam=0, Leaf=0, Shield=0;

		float Bed(const FFrame& Gain,float Dt,float Ratio,float Breeze,float River,bool Recorded,float Air)
		{
			// Keep these draws in both modes. Leaves and water share this stream.
			const float Noise=Random.Noise();
			const float LegacyGust=Gust.Next(Random,Dt,.34f);
			if (Gain.PreviousWind)
			{
				const float Pressure=Wind.Next(Noise,.006f*Ratio,(.024f+.009f*Gain.Air)*Ratio);
				Shield+=.042f*Ratio*(Pressure-Shield);
				Air=Shield*(.035f+.066f*LegacyGust)*Gain.Air;
			}
			const float Movement=Breeze*Branches.Next(Random,Dt,.88f);
			Leaf*=1.f-67.f*Dt;
			if (Random.Unit()<Dt*(3.f+Movement*37.f)) Leaf=Random.Unit();
			const float Low=Canopy.Next(Random.Noise(),.011f*Ratio,.076f*Ratio);
			const float High=Foliage.Next(Random.Noise(),.074f*Ratio,.35f*Ratio);
			const float Leaves=(Low*(.012f+.085f*Movement)+High*(.002f+.016f*Movement+.026f*Leaf))*Gain.Forest;
			const float Flow=Wash.Next(Random,Dt,2.7f);
			const float Body=Recorded ? .41f*River : .065f*Stream.Next(Random.Noise(),.019f*Ratio,.11f*Ratio);
			// A handful of tiny ripples above the slower wash, different at each ear.
			Foam*=1.f-55.f*Dt;
			if (Random.Unit()<Dt*8.f) Foam=Random.Unit();
			const float Detail=Ripple.Next(Random.Noise(),.14f*Ratio,.45f*Ratio)*(.003f+.014f*Foam);
			return Air*FlintMix::Level(Gain.Levels,ELayer::Wind)+Leaves*FlintMix::Level(Gain.Levels,ELayer::Foliage)
				+(Body*(.7f+.51f*Flow)+Detail)*Gain.Water*FlintMix::Level(Gain.Levels,ELayer::Water);
		}
	};

	struct FPatch
	{
		FRandom Random;
		FBand Road, Rub, Earth, Hiss;
		FSwell Bumps;
		float Stone=0, Brush=0, Casing=0;
		float Band=0, Low=0;

		// Damped rubber resonance follows slip, road speed and contact texture.
		// No free-running oscillator or exposed white-noise band.
		float Rubber(float Input,const FTread& G,float Texture,float Ratio)
		{
			const float W=(.055f+.038f*G.Scuff+.050f*G.Pavement+.012f*Texture)*Ratio;
			Low+=W*Band;
			Band+=W*(Input-Low-(.090f+.048f*Texture)*Band);
			return Band;
		}

		float Roll(const FTread& G,float Dt,float Ratio,const FlintMix::FLevels& Levels)
		{
			const float Texture=Bumps.Next(Random,Dt,.089f);
			const float Rumbling=Road.Next(Random.Noise(),.012f*Ratio,.064f*Ratio);
			const float Swish=Hiss.Next(Random.Noise(),.093f*Ratio,.30f*Ratio);
			const float Soft=Earth.Next(Random.Noise(),.005f*Ratio,.021f*Ratio);
			const float Grain=Rub.Next(Random.Noise(),.013f*Ratio,.133f*Ratio);
			const float Scrub=Rubber(Grain,G,Texture,Ratio);
			Stone*=1.f-310.f*Dt;
			if (Random.Unit()<Dt*(14.f+G.Gravel*116.f)) Stone=Random.Unit();
			// A continuous brush on turf, without discrete high-frequency drops.
			Brush+=.061f*Ratio*(Grain-Brush);
			Casing+=.083f*Ratio*(Rumbling-Casing);
			const float Paved=.061f*Casing+.0035f*Swish;
			const float Loose=.15f*Rumbling+(.016f+.18f*Stone)*Swish;
			const float Verge=.119f*Soft+(.023f+.024f*Texture)*Brush;
			// Change output gains only. The slip resonance still follows road speed
			// even if the player turns the pavement bed down to zero.
			const float Gravel=FlintMix::Level(Levels,ELayer::Gravel), Grass=FlintMix::Level(Levels,ELayer::Grass);
			const float Rolling=G.Pavement*Paved*FlintMix::Level(Levels,ELayer::Pavement)+G.Gravel*Loose*Gravel+G.Grass*Verge*Grass;
			return (.73f+.54f*Texture)*Rolling+(G.SoftScuff*Grass+G.GravelScuff*Gravel)*(.048f*Brush+.028f*Soft)
				+G.Scuff*(.011f*Scrub+.012f*Casing)*FlintMix::Level(Levels,ELayer::Slip);
		}
	};

#if WITH_DEV_AUTOMATION_TESTS
	// One generator writes, game thread drains. Never log or wait on a mixer thread.
	struct FCueAudit
	{
		struct FRow
		{
			std::uint64_t Sample=0;
			std::uint32_t Reset=0, Serial=0;
			double Time=0.;
			float Gain=0, Impacts=0, Grass=0, Gravel=0, Peak=0;
			int Delay=0;
		};
		static constexpr unsigned Capacity=1024;
		FRow Rows[Capacity];
		std::atomic<unsigned> Head{0}, Tail{0}, Dropped{0};
		void Push(FRow Row)
		{
			const unsigned Index=Head.load(std::memory_order_relaxed);
			if (Index-Tail.load(std::memory_order_acquire)==Capacity) { ++Dropped; return; }
			Rows[Index%Capacity]=Row;
			Head.store(Index+1,std::memory_order_release);
		}
	};
#endif

	struct FStrike
	{
		using ESurface=FlintContact::ESurface;
		FImpactVoice Voices[12]{};
		bool Settled=false;
		double LastHard=-1., LastLoad=-1.;
		int Active=0, Elapsed=0;
		double Previous=-1.;
		FRandom Chips{0xff36c12u};
		std::uint32_t Scatter=0xc095163au;
		FBand Shell, Drag;
		float Turf=0, GrassBlade=0, Friction=0, Grit=0, Stone=0, Clod=0, Stalk=0;
		int Trigger(const FlintContact::FCue& Cue,float Dt,const FlintMix::FImpactBank* Bank=nullptr,bool Primary=true)
		{
			int Slot=Active;
			if (Active==int(sizeof(Voices)/sizeof(*Voices)))
			{
				Slot=0;
				for (int I=1;I<Active;++I) if (Voices[I].Low<Voices[Slot].Low) Slot=I;
				if (Voices[Slot].Low>Cue.Strength) return -1;
			}
			else ++Active;
			// Preserve onset separation when two steps reach one audio block.
			// Do not bank a long delay if the device skips a game update.
			int Wait=0;
			const double Delta=Cue.Seconds-Previous;
			if (Delta>=0. && Delta<.125)
			{
				Wait=int(Delta/Dt+.5)-Elapsed;
				if (Wait<0) Wait=0;
				if (Wait>int(.067f/Dt)) Wait=int(.067f/Dt);
			}
			Previous=Cue.Seconds;
			Elapsed=-Wait;
			Scatter=1664525u*Scatter+1013904223u;
			// Group repeated loading by audio energy only. Keep every solver
			// timestamp, but don't re-strike the bike on each small rebound.
			auto Sound=Cue;
			if (Cue.ImpulseNs>0.f && Cue.Surface!=ESurface::Brush && Cue.Surface!=ESurface::Water)
			{
				if (LastLoad>=0. && Cue.Seconds-LastLoad<.85 && Cue.LossJ<3800.f)
				{
					const float Rise=FlintMix::FRecordedHit::Ramp(650.f,3800.f,Cue.LossJ);
					Sound.Strength*=.025f+.975f*Rise;
				}
				LastLoad=Cue.Seconds;
			}
			Voices[Slot].Start(Sound,Dt,Wait,Scatter);
			if (Bank && Bank->Body)
			{
				if (Cue.LossJ>=1500.f) LastHard=Cue.Seconds;
				const bool Closing=LastHard>=0. && !Settled && Cue.Seconds-LastHard>.32 &&
					Cue.LossJ>40.f && Cue.LossJ<200.f && Cue.ClosingMps<1.35f && Cue.Slip<.08f &&
					Cue.Part==std::uint8_t(FlintContact::EPart::Frame);
				auto& Hit=Voices[Slot].Recorded;
				if (Closing || Sound.Strength>=.04f) Hit.Start(*Bank,Sound,Dt,Scatter,Primary,Closing);
				if (Closing && Hit.Bike.Data) Settled=true;
			}
			return Slot;
		}
		float Next(FRandom& Random,float Dt,float Ratio,const FFrame& G,float Texture)
		{
			if (Elapsed<1000000) ++Elapsed;
			const float Rough=Shell.Next(Random.Noise(),.025f*Ratio,.31f*Ratio);
			const float Grind=Drag.Next(Random.Noise(),.016f*Ratio,.084f*Ratio);
			Turf+=.039f*Ratio*(Grind-Turf);
			GrassBlade+=(.09f+.079f*Texture)*Ratio*(Rough-GrassBlade);
			// Continuous contact: a low grinding bed with a finer, speed-dependent
			// abrasive edge. Vary pressure smoothly instead of firing random ticks.
			Friction+=.068f*Ratio*(Grind-Friction);
			Grit+=(.062f+.065f*G.Scrape)*Ratio*(Rough-Grit);
			const float DragSound=(.126f+.066f*Texture)*Friction+(.040f+.073f*G.Scrape)*Grit;
			const float Impacts=FlintMix::Level(G.Levels,ELayer::Impacts), Grass=FlintMix::Level(G.Levels,ELayer::Grass);
			const float Gravel=FlintMix::Level(G.Levels,ELayer::Gravel);
			// Irregular clumps of packed soil break away at speed. Keep the
			// soft layer distinct from both the tire bed and gravel chatter.
			Clod*=1.f-78.f*Dt;
			if (G.GrassDrag>0 && Chips.Unit()<Dt*(7.f+31.f*G.GrassDrag)) Clod=Chips.Unit();
			Stalk+=.033f*Ratio*(Turf-Stalk);
			Stone*=1.f-160.f*Dt;
			if (G.GravelDrag>0 && Chips.Unit()<Dt*(13.f+75.f*G.GravelDrag)) Stone=Chips.Unit();
			float Y=(G.Scrape*DragSound+G.MetalDrag*(.19f*Grind+.17f*Grit+.066f*Rough)
				+G.WoodDrag*((.16f+.14f*Texture)*Friction+.078f*GrassBlade)
				+G.StoneDrag*(.166f*Grind+.123f*Grit+.025f*Rough)
				+G.BarrierDrag*(.127f*Friction+.071f*Grit))*Impacts
				+G.GrassDrag*((.075f+.15f*Texture)*Stalk+(.034f+.18f*Clod)*Turf
					+(.023f+.085f*Texture*Texture)*GrassBlade+.047f*Clod*Rough)*Grass
				+G.GravelDrag*(.11f*Friction+.047f*Grit+(.013f+.094f*Stone)*Rough)*Gravel;
			for (int I=0;I<Active;)
			{
				auto& V=Voices[I];
				if (V.Delay>0)
				{
					if (!G.Audible) { Voices[I]=Voices[--Active]; continue; }
					--V.Delay;
					++I;
					continue;
				}
				if (V.Surface==ESurface::Water)
				{
					// Preserve the existing splash and independent water gain.
					V.Attack+=(1.f-V.Attack)*210.f*Dt;
					const float Punch=V.Low*V.Attack;
					const float Edge=V.Sharp*V.Attack*(.8f+.4f*V.Slip);
					Y+=(Punch*(.32f*Turf+(.06f+.20f*Texture)*GrassBlade)
						+Edge*(.48f*Grind+.18f*Rough))*FlintMix::Level(G.Levels,ELayer::Water);
					V.Low*=1.f-5.1f*Dt;
					V.Sharp*=1.f-16.f*Dt;
				}
				else Y+=V.Next(Dt,Ratio,G.Levels);
				if (V.Low<.0001f && !V.Recorded.Bike.Data && !V.Recorded.Surface.Data) Voices[I]=Voices[--Active];
				else ++I;
			}
			return Y;
		}
	};

	// Distant infrequent phrases with randomized pitch, attack, spacing and pan.
	struct FCall
	{
		float Wait=2.7f, Age=0, Pan=0, Length=0, Frequency=0, Phase=0, Sweep=0;
		int Notes=0;
		float Next(FRandom& Random,float Dt)
		{
			if ((Wait-=Dt)>0) return 0;
			if (Age>=Length)
			{
				if (Notes<=0)
				{
					Frequency=1450.f+1120.f*Random.Unit();
					Pan=.74f*Random.Noise();
					Notes=2+int(Random.Unit()*3.f);
				}
				else Frequency*=.81f+.33f*Random.Unit();
				Age=Phase=0;
				Length=.066f+.105f*Random.Unit();
				Sweep=.34f*Random.Noise();
				return 0;
			}
			Age+=Dt;
			const float U=Age/Length;
			const float E=4.f*U*(1.f-U);
			Phase+=Dt*6.2831853f*Frequency*(.83f+.19f*E+Sweep*U+.009f*Random.Noise());
			// Start the gap after the note, including the last note of a phrase.
			if (Age>=Length) Wait=--Notes>0 ? .045f+.132f*Random.Unit() : 7.f+20.f*Random.Unit();
			return .0085f*E*E*(std::sin(Phase)+.14f*std::sin(2.01f*Phase));
		}
	};

	class FMix
	{
		const float Dt, Ratio;
		FlintAudio::FWorldFade Left, Right;
		FFrame G;
		FRandom Random{0x8710953u};
		FSwell Breeze, DragTexture;
		FRandom Tufts{0x6a20013u};
		FEar Ears[2]{{{3423u}},{{96283u}}};
		FHelmetAir Helmet;
		FBankVoices Banks;
		FPatch Patches[2]{{{925321u}},{{431913u}}};
		FCall Call;
		FStrike Strike;
		FlintMix::FChirpVoice Chirp;
		double LastBody=-1.;
		double Cursor=0;
		bool First=true;

		static void Ease(float& Value,float Target,float Rate)
		{
			Value+=(Target-Value)*Rate;
			if (std::abs(Value-Target)<.000001f) Value=Target;
		}
		static void Ease(FTread& A,const FTread& B,float Rate)
		{
			Ease(A.Pavement,B.Pavement,Rate);
			Ease(A.Grass,B.Grass,Rate);
			Ease(A.Gravel,B.Gravel,Rate);
			Ease(A.Scuff,B.Scuff,Rate*.32f);
			Ease(A.SoftScuff,B.SoftScuff,Rate*.32f);
			Ease(A.GravelScuff,B.GravelScuff,Rate*.32f);
		}
	public:
		const FlintMix::FImpactBank* Bank=nullptr;
		FlintWildlife::FVoices Wildlife;
#if WITH_DEV_AUTOMATION_TESTS
		FCueAudit* Audit=nullptr;
		std::uint32_t ReportedChirps=0;
		std::uint64_t Rendered=0;
#endif
		FMix(int Rate,bool InitiallyAudible)
			: Dt(1.f/Rate), Ratio(48000.f/Rate), Left(Rate,InitiallyAudible), Right(Rate,InitiallyAudible) {}

		void Render(const FFrame& T,float* Out,int Count,const std::int16_t* River=nullptr,int RiverFrames=0)
		{
			const bool Wake=T.Audible && !T.HardMute;
			// Commit edits while the world is still silent. Once SetAudible
			// starts the return ramp, even a single old block can leak a muted layer.
			const bool WasSilent=Left.Silent();
			const bool PreviewBirds=Wake && T.PreviewRow==static_cast<int>(ELayer::Birds);
			Left.SetAudible(Wake);
			Right.SetAudible(Wake);
			if (First || G.Reset!=T.Reset || T.HardMute)
			{
				// Recovery and travel can replace everything between two audio blocks.
				Strike={};
				Chirp={};
				LastBody=-1.;
#if WITH_DEV_AUTOMATION_TESTS
				ReportedChirps=0;
#endif
				Call={};
				Call.Wait=PreviewBirds ? .10f : (First ? 1.9f : 3.5f+Random.Unit()*12.f);
				G=T;
				G.Hits.Total=0;
				G.Volume=0;
				Left.ClearHistory();
				Right.ClearHistory();
				First=false;
			}
			if (WasSilent)
			{
				G.Levels=T.Levels;
				G.Volume=T.Volume;
			}
			if (Wake)
			{
				const auto& H=T.Hits;
				auto FirstNew=G.Hits.Total>T.SkipHits ? G.Hits.Total : T.SkipHits;
				if (H.Total>H.Capacity && FirstNew<H.Total-H.Capacity) FirstNew=H.Total-H.Capacity;
				for (auto J=FirstNew;J<H.Total;++J)
				{
					const auto& Cue=H.Events[J%H.Capacity];
					// FinishSolids publishes the strongest candidate first.
					const int Slot=H.Seconds-Cue.Seconds<=.125 ? Strike.Trigger(Cue,Dt,Bank,Cue.Seconds!=LastBody) : -2;
					if (Slot>=0 && Strike.Voices[Slot].Recorded.Bike.Data) LastBody=Cue.Seconds;
#if WITH_DEV_AUTOMATION_TESTS
					if (Audit)
					{
						if (Slot>=0) Strike.Voices[Slot].Pending=J+1;
						Audit->Push({Rendered,T.Reset,J+1,Cue.Seconds,T.Volume,T.Levels[int(ELayer::Impacts)],
							T.Levels[int(ELayer::Grass)],T.Levels[int(ELayer::Gravel)],0.f,Slot<0 ? Slot : Strike.Voices[Slot].Delay});
					}
#else
					(void)Slot;
#endif
				}
			}
			G.Hits.Total=T.Hits.Total;
			G.Audible=Wake;
			const bool Listen=Wake && T.Volume>0.f && FlintMix::Level(T.Levels,ELayer::Birds)>0.f;
			Wildlife.Block(T.Habitat,Listen ? .5*Count*Dt : 0.);
			const bool Recorded=River && RiverFrames>1;
#if WITH_DEV_AUTOMATION_TESTS
			float BodyPeak=0, LayerPeak[FlintMix::FImpactBank::Count]={};
			unsigned Trimmed=0;
#endif
			int I=0;
			for (; I+1<Count; I+=2)
			{
				if (T.HardMute || Left.Silent())
				{
					Left.Process(0);
					Right.Process(0);
					Out[I]=Out[I+1]=0;
					if (Strike.Active) Strike={};
					Chirp={};
					continue;
				}
				Ease(G.Volume,T.Volume,220.f*Dt);
				for (int N=0;N<static_cast<int>(ELayer::Count);++N)
					Ease(G.Levels[N],T.Levels[N],180.f*Dt);
				Ease(G.Forest,T.Forest,5.f*Dt);
				Ease(G.Habitat.Birds,T.Habitat.Birds,8.f*Dt);
				Ease(G.Habitat.Insects,T.Habitat.Insects,8.f*Dt);
				Ease(G.Water,T.Water,7.f*Dt);
				Ease(G.Banks.River,T.Banks.River,6.f*Dt);
				Ease(G.Banks.Creek,T.Banks.Creek,9.f*Dt);
				Ease(G.Banks.RiverPan,T.Banks.RiverPan,14.f*Dt);
				Ease(G.Banks.CreekPan,T.Banks.CreekPan,14.f*Dt);
				Ease(G.Air,T.Air,32.f*Dt);
				Ease(G.Exposure,T.Exposure,24.f*Dt);
				Ease(G.Turbulence,T.Turbulence,24.f*Dt);
				// Smooth brief gaps between contact probes without masking the onset.
				Ease(G.Scrape,T.Scrape,(T.Scrape>G.Scrape ? 98.f : 32.f)*Dt);
				Ease(G.GrassDrag,T.GrassDrag,42.f*Dt);
				Ease(G.MetalDrag,T.MetalDrag,48.f*Dt);
				Ease(G.WoodDrag,T.WoodDrag,46.f*Dt);
				Ease(G.StoneDrag,T.StoneDrag,46.f*Dt);
				Ease(G.BarrierDrag,T.BarrierDrag,46.f*Dt);
				Ease(G.GravelDrag,T.GravelDrag,38.f*Dt);
				Ease(G.Tire[0],T.Tire[0],100.f*Dt);
				Ease(G.Tire[1],T.Tire[1],100.f*Dt);

				float Stream[2]={};
				if (Recorded)
				{
					const int Frame=int(Cursor);
					const int Next=Frame+1==RiverFrames ? 0 : Frame+1;
					const float Fraction=float(Cursor-Frame);
					for (int Ch=0;Ch<2;++Ch)
					{
						const float A=River[2*Frame+Ch], B=River[2*Next+Ch];
						Stream[Ch]=(A+(B-A)*Fraction)/32768.f;
					}
					Cursor+=48000.*Dt;
					if (Cursor>=RiverFrames) Cursor-=RiverFrames;
				}
				const float Branches=Breeze.Next(Random,Dt,4.4f);
				const float Front=Patches[0].Roll(G.Tire[0],Dt,Ratio,G.Levels);
				const float Rear=Patches[1].Roll(G.Tire[1],Dt,Ratio,G.Levels);
				const float Movement=DragTexture.Next(Tufts,Dt,.082f);
#if WITH_DEV_AUTOMATION_TESTS
				if (Audit && Wake)
				{
					for (int J=0;J<Strike.Active;++J)
					{
						auto& V=Strike.Voices[J];
						if (V.Pending && V.Delay==0)
						{
							for (const auto* Lane:{&V.Recorded.Bike,&V.Recorded.Surface})
								if (Lane->Data) Audit->Push({Rendered+I/2,T.Reset,V.Pending,T.Hits.Seconds,G.Volume,
									Lane->Gain,Lane->Step,0.f,0.f,-10-Lane->Layer});
							Audit->Push({Rendered+I/2,T.Reset,V.Pending,T.Hits.Seconds,G.Volume,G.Levels[int(ELayer::Impacts)],
								G.Levels[int(ELayer::Grass)],G.Levels[int(ELayer::Gravel)],0.f,-3});
							V.Pending=0;
						}
					}
				}
#endif
				const float Body=Strike.Next(Random,Dt,Ratio,G,Movement);
				const float Tire=Chirp.Tick(Wake && T.Volume>0.f ? T.Chirp : FlintMix::FChirpInput{},
					Bank && Bank->Tire ? Bank : nullptr,Dt)*FlintMix::Level(G.Levels,ELayer::Slip);
#if WITH_DEV_AUTOMATION_TESTS
				if (Audit)
				{
					BodyPeak=std::fmax(BodyPeak,std::abs(Body*G.Volume));
					for (int J=0;J<Strike.Active;++J)
					{
						const auto& V=Strike.Voices[J];
						const int A=V.Recorded.Bike.Layer, B=V.Recorded.Surface.Layer;
						if (A>=0) LayerPeak[A]=std::fmax(LayerPeak[A],std::abs(V.BikeSample*G.Volume));
						if (B>=0) LayerPeak[B]=std::fmax(LayerPeak[B],std::abs(V.SurfaceSample*G.Volume));
					}
					LayerPeak[5]=std::fmax(LayerPeak[5],std::abs(Tire*G.Volume));
					if (Chirp.Starts!=ReportedChirps)
					{
						ReportedChirps=Chirp.Starts;
						if (Chirp.Starts) Audit->Push({Rendered+I/2,T.Reset,Chirp.Starts,T.Hits.Seconds,G.Volume,
							T.Chirp.Drive,T.Chirp.Strength,0.f,0.f,-15});
					}
				}
#endif
				const float Birds=FlintMix::Level(G.Levels,ELayer::Birds);
				const float Song=Call.Next(Random,Dt)*G.Forest*Birds*G.Habitat.Birds;
				float Night[2]={};
				const float Cover=.3f+.7f*G.Forest+.31f*G.Water;
				Wildlife.Add(Night,Ratio,G.Habitat.Insects*Cover,Birds*(1.f-.8f*G.Air));
				if (PreviewBirds && Call.Wait>1.f) Call.Wait=.8f;
				float Air[2]={};
				if (!G.PreviousWind) Helmet.Next(G.Air,G.Exposure,G.Turbulence,Dt,Ratio,Air);
				float Shore[2]={};
				if (Recorded) Banks.Add(G.Banks,River,RiverFrames,Stream,Dt,Ratio,Shore);
				const float WaterLevel=FlintMix::Level(G.Levels,ELayer::Water);
				const float L=Ears[0].Bed(G,Dt,Ratio,Branches,Stream[0],Recorded,Air[0])+Shore[0]*WaterLevel;
				const float R=Ears[1].Bed(G,Dt,Ratio,Branches,Stream[1],Recorded,Air[1])+Shore[1]*WaterLevel;
				Out[I]=Left.Process(L+Front+.78f*Rear+Body+Tire+Song*(1.f-Call.Pan)+Night[0])*G.Volume;
				Out[I+1]=Right.Process(R+.78f*Front+Rear+Body+Tire+Song*(1.f+Call.Pan)+Night[1])*G.Volume;
				// Multiple 200% layers can coincide with a severe impact. Keep
				// quieter samples exact and preserve the stereo image on peaks.
				const float Peak=std::fmax(std::abs(Out[I]),std::abs(Out[I+1]));
				if (Peak>.8f)
				{
#if WITH_DEV_AUTOMATION_TESTS
					++Trimmed;
#endif
					const float Excess=Peak-.8f;
					const float Trim=(.8f+.15f*Excess/(.15f+Excess))/Peak;
					Out[I]*=Trim;
					Out[I+1]*=Trim;
				}
			}
			if (I<Count) Out[I]=0;
#if WITH_DEV_AUTOMATION_TESTS
			if (Audit && BodyPeak>.00001f)
				Audit->Push({Rendered,T.Reset,0,T.Hits.Seconds,G.Volume,G.Levels[int(ELayer::Impacts)],
					G.Levels[int(ELayer::Grass)],G.Levels[int(ELayer::Gravel)],BodyPeak,-4});
			if (Audit)
			{
				for (int K=0;K<FlintMix::FImpactBank::Count;++K)
					if (LayerPeak[K]>0.f) Audit->Push({Rendered,T.Reset,0,T.Hits.Seconds,G.Volume,0.f,0.f,0.f,LayerPeak[K],-20-K});
				if (Trimmed) Audit->Push({Rendered,T.Reset,Trimmed,T.Hits.Seconds,G.Volume,0.f,0.f,0.f,0.f,-30});
			}
			Rendered+=Count/2;
#endif
		}
	};
}
