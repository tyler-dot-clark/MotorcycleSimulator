#pragma once

#include "FlintWorldFade.h"
#include <cmath>
#include <cstdint>

// Portable stereo renderer. Inputs are bounded linear controls from the last
// completed motion step. No device, game state or asset access on this path.
namespace FlintEnvironment
{
	struct FTread
	{
		float Pavement=0, Gravel=0, Grass=0, Scuff=0;
	};

	struct FFrame
	{
		FTread Tire[2];
		float Volume=0, Forest=0, Water=0, Air=0, Scrape=0;
		float Strike=0;
		std::uint32_t Hit=0, Reset=0;
		bool Audible=false, HardMute=false;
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

	struct FEar
	{
		FRandom Random;
		FBand Wind, Foliage, Canopy, Ripple, Stream;
		FSwell Branches, Gust, Wash;
		float Foam=0, Leaf=0;

		float Bed(const FFrame& Gain,float Dt,float Ratio,float Breeze,float River,bool Recorded)
		{
			const float Air=Wind.Next(Random.Noise(),.0055f*Ratio,.032f*Ratio)
				*(.15f+.13f*Gust.Next(Random,Dt,.34f))*Gain.Air;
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
			return Air+Leaves+(Body*(.7f+.51f*Flow)+Detail)*Gain.Water;
		}
	};

	struct FPatch
	{
		FRandom Random;
		FBand Road, Rub, Earth, Hiss;
		FSwell Bumps;
		float Stone=0, Stalk=0;

		float Roll(const FTread& G,float Dt,float Ratio)
		{
			const float Texture=Bumps.Next(Random,Dt,.089f);
			const float Rumbling=Road.Next(Random.Noise(),.012f*Ratio,.064f*Ratio);
			const float Swish=Hiss.Next(Random.Noise(),.093f*Ratio,.30f*Ratio);
			const float Soft=Earth.Next(Random.Noise(),.005f*Ratio,.021f*Ratio);
			const float Scrub=Rub.Next(Random.Noise(),.108f*Ratio,.40f*Ratio);
			Stone*=1.f-310.f*Dt;
			if (Random.Unit()<Dt*(14.f+G.Gravel*116.f)) Stone=Random.Unit();
			Stalk*=1.f-55.f*Dt;
			if (Random.Unit()<Dt*(9.f+G.Grass*46.f)) Stalk=Random.Unit();
			const float Paved=.078f*Rumbling+.013f*Swish;
			const float Loose=.15f*Rumbling+(.016f+.18f*Stone)*Swish;
			const float Verge=.24f*Soft+(.011f+.064f*Stalk)*Swish;
			return (.73f+.54f*Texture)*(G.Pavement*Paved+G.Gravel*Loose+G.Grass*Verge)
				+G.Scuff*(.038f*Scrub+.062f*Rumbling);
		}
	};

	struct FStrike
	{
		float Low=0, Sharp=0, Phase=0, Tone=0, Cooldown=0, Resonance=0, Rattle=0;
		FBand Shell, Drag;
		void Trigger(float Strength,FRandom& Random)
		{
			if (Cooldown>0 || Strength<=0) return;
			Tone=68.f+36.f*Random.Unit();
			Low=Sharp=Strength;
			Phase=Resonance=0;
			Cooldown=.103f;
		}
		float Next(FRandom& Random,float Dt,float Ratio,float Scrape)
		{
			if (Cooldown>0)
			{
				Cooldown-=Dt;
				if (Cooldown<=.056f && Cooldown>.056f-Dt) Sharp+=Low*.85f;
			}
			const float Rough=Shell.Next(Random.Noise(),.025f*Ratio,.31f*Ratio);
			Rattle*=1.f-156.f*Dt;
			if (Random.Unit()<Dt*49.f) Rattle=Random.Unit();
			const float Grind=Drag.Next(Random.Noise(),.016f*Ratio,.084f*Ratio);
			float Y=Scrape*(.11f*Grind+(.032f+.22f*Rattle)*Rough);
			if (Low>.0001f)
			{
				Phase+=Dt*6.2831853f*Tone*(1.f+.63f*Sharp);
				Resonance+=Dt*6.2831853f*(483.f+Tone);
				Y+=Low*(.122f*std::sin(Phase)+.19f*Grind+.026f*std::sin(Resonance))
					+Sharp*(.22f*Rough+.042f*std::sin(2.63f*Resonance));
				Low*=1.f-21.f*Dt;
				Sharp*=1.f-76.f*Dt;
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
		FSwell Breeze;
		FEar Ears[2]{{{3423u}},{{96283u}}};
		FPatch Patches[2]{{{925321u}},{{431913u}}};
		FCall Call;
		FStrike Strike;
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
			Ease(A.Scuff,B.Scuff,Rate);
		}
	public:
		FMix(int Rate,bool InitiallyAudible)
			: Dt(1.f/Rate), Ratio(48000.f/Rate), Left(Rate,InitiallyAudible), Right(Rate,InitiallyAudible) {}

		void Render(const FFrame& T,float* Out,int Count,const std::int16_t* River=nullptr,int RiverFrames=0)
		{
			const bool Wake=T.Audible && !T.HardMute;
			Left.SetAudible(Wake);
			Right.SetAudible(Wake);
			if (First || G.Reset!=T.Reset || T.HardMute)
			{
				// Recovery and travel can replace everything between two audio blocks.
				Strike={};
				Call={};
				Call.Wait=First ? 1.9f : 3.5f+Random.Unit()*12.f;
				G=T;
				G.Volume=0;
				Left.ClearHistory();
				Right.ClearHistory();
				First=false;
			}
			if (Wake && T.Hit!=G.Hit) Strike.Trigger(T.Strike,Random);
			G.Hit=T.Hit;
			const bool Recorded=River && RiverFrames>1;
			int I=0;
			for (; I+1<Count; I+=2)
			{
				if (T.HardMute || Left.Silent())
				{
					Left.Process(0);
					Right.Process(0);
					Out[I]=Out[I+1]=0;
					Strike={};
					continue;
				}
				Ease(G.Volume,T.Volume,220.f*Dt);
				Ease(G.Forest,T.Forest,5.f*Dt);
				Ease(G.Water,T.Water,7.f*Dt);
				Ease(G.Air,T.Air,32.f*Dt);
				Ease(G.Scrape,T.Scrape,98.f*Dt);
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
				const float Front=Patches[0].Roll(G.Tire[0],Dt,Ratio);
				const float Rear=Patches[1].Roll(G.Tire[1],Dt,Ratio);
				const float Body=Strike.Next(Random,Dt,Ratio,G.Scrape);
				const float Song=Call.Next(Random,Dt)*G.Forest;
				const float L=Ears[0].Bed(G,Dt,Ratio,Branches,Stream[0],Recorded);
				const float R=Ears[1].Bed(G,Dt,Ratio,Branches,Stream[1],Recorded);
				Out[I]=Left.Process(L+Front+.78f*Rear+Body+Song*(1.f-Call.Pan))*G.Volume;
				Out[I+1]=Right.Process(R+.78f*Front+Rear+Body+Song*(1.f+Call.Pan))*G.Volume;
			}
			if (I<Count) Out[I]=0;
		}
	};
}
