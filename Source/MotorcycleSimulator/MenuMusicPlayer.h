#pragma once

#include <cstdint>

// Audio-thread state only. The loop is stereo, interleaved, little-endian PCM16.
// The cursor advances through the release and rests when Ride reaches silence.
namespace FlintScore
{
	enum class EScene : std::uint8_t { Ride, Title, Pause, Map };

	struct FFade
	{
		float Value=0.f, From=0.f, To=0.f;
		int Elapsed=0, Length=0;

		void Begin(float Target,float Seconds,int Rate)
		{
			From=Value;
			To=Target;
			Elapsed=0;
			Length=static_cast<int>(Seconds*Rate+.5f);
			if (Length<1) { Length=0; Value=To; }
		}

		float Step()
		{
			if (Elapsed>=Length) return Value;
			if (++Elapsed==Length) return Value=To;
			const float T=static_cast<float>(Elapsed)/Length;
			Value=From+(To-From)*(T*T*(3.f-2.f*T));
			return Value;
		}
	};

	class FPlayer
	{
		const int Rate;
		FFade SceneGain, Volume;
		FFade PreviewGain{1.f,1.f,1.f};
		EScene Scene=EScene::Ride;
		double Position=0.;

	public:
		explicit FPlayer(int InRate) : Rate(InRate>=8000 ? InRate : 48000) {}
		double Cursor() const { return Position; }
		float Gain() const { return SceneGain.Value; }

		void Set(EScene Next, float Mix, bool bPreview=false)
		{
			// Keep audition transitions independent of player volume and transport.
			const float TargetGain=bPreview ? 0.f : 1.f;
			if (TargetGain!=PreviewGain.To) PreviewGain.Begin(TargetGain,bPreview ? .14f : .25f,Rate);
			Mix=Mix>0.f ? (Mix<1.f ? Mix : 1.f) : 0.f;
			if (Mix!=Volume.To) Volume.Begin(Mix,.025f,Rate);
			if (Next==Scene) return;

			float Target=0.f, Seconds=.75f;
			switch (Next)
			{
			case EScene::Title: Target=1.f; Seconds=2.4f; break;
			case EScene::Pause: Target=.80f; Seconds=.95f; break;
			case EScene::Map:   Target=.68f; Seconds=1.25f; break;
			case EScene::Ride:  break;
			}
			if (Scene!=EScene::Ride && Next!=EScene::Ride) Seconds=.65f;
			SceneGain.Begin(Target,Seconds,Rate);
			Scene=Next;
		}

		void Render(const std::int16_t* Samples,int Frames,float* Out,int Count)
		{
			const double Stride=48000./Rate;
			int I=0;
			for (; I+1<Count; I+=2)
			{
				const float Level=SceneGain.Step();
				const float Mix=Volume.Step()*PreviewGain.Step();
				if ((Level==0.f && Scene==EScene::Ride) || !Samples || Frames<1)
				{
					Out[I]=Out[I+1]=0.f;
					continue;
				}
				const int Frame=static_cast<int>(Position);
				const int A=Frame*2, B=(Frame+1==Frames) ? 0 : A+2;
				const float Fraction=static_cast<float>(Position-Frame);
				// Allow the short selection sounds to sit above the pad.
				const float GainScale=Level*Mix*(1.8f/32768.f);
				for (int Ch=0;Ch<2;++Ch)
				{
					const float L=Samples[A+Ch], R=Samples[B+Ch];
					const float X=(L+(R-L)*Fraction)*GainScale;
					Out[I+Ch]=(X>1.f) ? 1.f : ((X< -1.f) ? -1.f : X);
				}
				Position+=Stride;
				while (Position>=Frames) Position-=Frames;
			}
			if (I<Count) Out[I]=0.f;
		}
	};
}
