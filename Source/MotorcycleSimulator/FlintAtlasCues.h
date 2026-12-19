#pragma once
#include <cmath>
#include <cstdint>

// Original UI sounds for Flint County. Bake once off the mixer thread.
// Each buffer is mono float at 48 kHz. Apply the user's UI and master levels once on playback.
namespace FlintAtlasCues
{
    constexpr int SampleRate = 48000;
    enum class ECue { MapOpen, MapClose, Focus, Step, Choose, Cancel, Recenter, Travel, Reject, Arrive, PauseIn, Resume };
    inline int Frames(ECue Cue)
    {
        using C = ECue;
        switch (Cue)
        {
        case C::MapOpen: return 28800;
        case C::MapClose: return 20160;
        case C::Focus: return 8400;
        case C::Step: return 4320;
        case C::Choose: return 14400;
        case C::Cancel: return 11520;
        case C::Recenter: return 11040;
        case C::Travel: return 14400;
        case C::Reject: return 13920;
        case C::Arrive: return 30720;
        case C::PauseIn: return 17760;
        case C::Resume: return 14400;
        }
        return 0;
    }
    inline bool Bake(ECue Cue, float* Out, int Capacity)
    {
        const int N=Frames(Cue);
        if (!Out || N<=0 || Capacity<N) return false;
        using C = ECue;
        constexpr double Tau=6.283185307179586;
        std::uint32_t Seed=0x8a002db1u+static_cast<std::uint32_t>(Cue);
        double Low=0., High=0.;
        for (int I=0; I<N; ++I)
        {
            const double T=double(I)/SampleRate, U=double(I)/(N-1);
            Seed=1664525u*Seed+1013904223u;
            const double R=double(Seed>>8)/8388608.-1.;
            const bool Closing=Cue==C::MapClose || Cue==C::Resume;
            const double Travel=Closing ? 1.-U : U;
            Low+=.044*(R-Low);
            High+=(.080+.27*Travel)*(R-High);
            const double Grain=High-Low;
            const auto Voice=[&](double Start,double Hz,double Decay,double Attack,double Sweep)
            {
                const double X=T-Start;
                if (X<=0.) return 0.;
                const double Env=(1.-std::exp(-X/Attack))*std::exp(-X/Decay);
                const double A=Tau*Hz*(X+Sweep*.011*(1.-std::exp(-X/.011)));
                return Env*(std::sin(A)+.23*std::sin(A*2.012)*std::exp(-50.*X)
                          +.13*std::sin(A*3.91)*std::exp(-95.*X));
            };
            const auto Note=[&](double Start,double Hz,double Decay)
            {
                return Voice(Start,Hz,Decay,.003,.006)+.14*Voice(Start+.042,Hz*1.003,Decay,.009,0.);
            };
            const auto Key=[&](double Start,double Hz)
            {
                const double X=T-Start;
                if (X<=0.) return 0.;
                return .72*Voice(Start,Hz,.016,.00065,.40)
                    +.31*Voice(Start+.0023,2.71*Hz,.008,.00045,.07)
                    +.95*Grain*std::exp(-X/.007)*(1.-std::exp(-X/.00036));
            };
            const double Air=Grain*std::sin(Tau*.5*U)*std::exp(-2.8*U);
            double Y=0.;
            switch(Cue)
            {
            case C::MapOpen:
                Y=.148*Key(0.,234.)+.170*Voice(0.,98.,.088,.004,1.6)+.136*Air
                 +.064*Note(.018,246.94,.137)+.049*Note(.067,369.99,.121)+.020*Note(.100,739.99,.105);
                break;
            case C::MapClose:
                Y=.098*Key(0.,275.)+.135*Voice(.012,98.,.090,.006,1.3)+.108*Air
                 +.047*Note(0.,369.99,.065)+.049*Note(.048,246.94,.073);
                break;
            case C::Focus:
                Y=.122*Key(0.,620.)+.052*Voice(.002,293.66,.030,.001,.15)+.027*Note(.005,987.77,.027);
                break;
            case C::Step: Y=.105*Key(0.,744.)+.036*Voice(0.,369.99,.012,.001,.16); break;
            case C::Choose: Y=.130*Key(0.,428.)+.058*Note(.006,493.88,.055)+.041*Note(.039,739.99,.050); break;
            case C::Cancel: Y=.124*Key(0.,339.)+.049*Note(.002,369.99,.036)+.040*Note(.032,246.94,.043); break;
            case C::Recenter: Y=.112*Key(0.,455.)+.052*Note(.008,587.33,.041)+.048*Air; break;
            case C::Travel: Y=.132*Key(0.,308.)+.134*Voice(0.,123.47,.072,.003,1.5)+.155*Air; break;
            case C::Reject: Y=.125*Key(0.,320.)+.093*Key(.086,255.)+.060*Voice(.081,146.83,.046,.003,.18); break;
            case C::Arrive:
                Y=.115*Key(0.,293.)+.070*Note(.002,293.66,.131)+.058*Note(.052,493.88,.131)
                 +.029*Note(.107,739.99,.097)+.069*Air; break;
            case C::PauseIn: Y=.112*Key(0.,384.)+.119*Voice(0.,123.47,.069,.003,1.1)+.048*Note(.012,369.99,.079)+.078*Air; break;
            case C::Resume: Y=.112*Key(0.,324.)+.064*Note(.004,246.94,.052)+.110*Air; break;
            }
            const double Fade=(U<.80) ? 1. : .5+.5*std::cos(Tau*2.5*(U-.80));
            Out[I]=float(Y*Fade);
        }
        return true;
    }
}
