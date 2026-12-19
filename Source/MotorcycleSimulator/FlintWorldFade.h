#pragma once
#include <cmath>

// Optional post-mix reference, one instance per channel, called only from its render thread.
// Use the audio device rate. The caller must KEEP the source alive during a fade to silence.
// Bypass channels for UI and score. Seed hidden on the title, audible on a direct ride.
namespace FlintAudio
{
    class FWorldFade
    {
        double Rate, A=0., B=0., Gain, Filter, Coefficient=1., FilterMix=0.;
        double From, FromFilter;
        int Samples=0, GainLength=0, FilterLength=0;
        bool Audible;
        static double Curve(double X)
        {
            if (X>=1.) return 1.;
            return X*X*(3.-2.*X);
        }
        void UpdateFilter()
        {
            double Top=.42*Rate;
            if(Top>18000.) Top=18000.;
            const double Hz=Top*std::exp(std::log(620./Top)*Filter);
            Coefficient=1.-std::exp(-6.283185307179586*Hz/Rate);
            FilterMix=Curve(Filter*4.);
        }
    public:
        FWorldFade(int InRate, bool InitiallyAudible)
          : Rate(InRate>=8000 ? InRate : 48000), Gain(InitiallyAudible ? 1. : 0.),
            Filter(1.-Gain), From(Gain), FromFilter(Filter), Audible(InitiallyAudible) { UpdateFilter(); }
        // Call once per block. Repeated commands do not restart ramps.
        void SetAudible(bool Next)
        {
            if (Next==Audible) return;
            Audible=Next;
            From=Gain;
            FromFilter=Filter;
            Samples=0;
            GainLength=int(Rate*(Next ? .65 : .85)+.5);
            FilterLength=int(Rate*(Next ? .42 : .32)+.5);
        }
        bool Silent() const { return !Audible && Gain==0.; }
        void ClearHistory() { A=B=0.; }
        float Process(float X)
        {
            if (Samples<GainLength)
            {
                ++Samples;
                const double Target=Audible ? 1. : 0.;
                Gain=From+(Target-From)*Curve(double(Samples)/GainLength);
                if (Samples<=FilterLength)
                {
                    Filter=FromFilter+(1.-Target-FromFilter)*Curve(double(Samples)/FilterLength);
                    if (Samples%8==0 || Samples==FilterLength) UpdateFilter();
                }
                if (Samples==GainLength) Gain=Target;
            }
            if (Silent()) { ClearHistory(); return 0.f; }
            if (FilterMix==0.) { A=B=X; return float(Gain*X); }
            A+=(X-A)*Coefficient;
            B+=(A-B)*Coefficient;
            return float(Gain*(X+(B-X)*FilterMix));
        }
    };
}
