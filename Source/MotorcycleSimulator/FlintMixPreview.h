#pragma once

#include "FlintEnvironmentDSP.h"

namespace FlintEnvironment
{
	// Auditions have their own renderer, random history, river cursor and hit
	// counter. No simulation input, motion events or live world fades are changed.
	class FPreview
	{
		FMix Renderer;
		const int Rate;
		int Active=-1;
		std::uint32_t Generation=0;
		std::uint64_t Frames=0;
		float Gate=0;

		FFrame Example(const FFrame& Current) const
		{
			FFrame T;
			T.Reset=Generation;
			T.Audible=true;
			T.PreviewRow=Active;
			T.Volume=Current.Volume;
			T.Levels.fill(0.f);
			T.Levels[Active]=Current.Levels[Active];
			switch (static_cast<ELayer>(Active))
			{
			case ELayer::Wind:
				T.Air=.85f;
				T.PreviousWind=Current.PreviousWind;
				break;
			case ELayer::Pavement: T.Tire[0].Pavement=T.Tire[1].Pavement=.87f; break;
			case ELayer::Slip:
				T.Tire[0].Pavement=.75f;
				T.Tire[0].Scuff=.9f;
				break;
			case ELayer::Grass:
				if ((Frames/Rate)%2==0) T.Tire[0].Grass=T.Tire[1].Grass=.7f;
				else T.GrassDrag=.8f;
				break;
			case ELayer::Gravel:
				T.Tire[0].Gravel=T.Tire[1].Gravel=.68f;
				break;
			case ELayer::Birds:
			case ELayer::Foliage: T.Forest=1.f; break;
			case ELayer::Water: T.Water=1.f; break;
			case ELayer::Impacts:
				T.Hits.Total=static_cast<std::uint32_t>(Frames/Rate);
				T.Hits.Seconds=double(Frames)/Rate;
				if (Frames%Rate>=static_cast<std::uint64_t>(Rate/10))
					T.Hits.Add({T.Hits.Seconds,.32f,.3f,FlintContact::ESurface::Pavement});
				T.Scrape=.14f;
				break;
			default: break;
			}
			return T;
		}
	public:
		explicit FPreview(int InRate) : Renderer(InRate,true), Rate(InRate) {}

		void Add(const FFrame& Current,float* Out,int Count,const std::int16_t* River=nullptr,int RiverFrames=0)
		{
			if (Current.HardMute) { Active=-1; Gate=0; return; }
			const int Wanted=!Current.Audible && Current.PreviewRow>=0 &&
				Current.PreviewRow<static_cast<int>(ELayer::Count) ? Current.PreviewRow : -1;
			if (Active<0 && Wanted<0) return;
			const float Step=1.f/(.012f*Rate);
			constexpr int Capacity=256;
			float Buffer[Capacity];
			for (int Offset=0;Offset+1<Count;)
			{
				if (Active<0)
				{
					if (Wanted<0) return;
					Active=Wanted;
					++Generation;
					Frames=0;
					Gate=0;
				}
				const int Size=Count-Offset>Capacity ? Capacity : (Count-Offset)&~1;
				Renderer.Render(Example(Current),Buffer,Size,River,RiverFrames);
				for (int I=0;I<Size;I+=2)
				{
					Gate+=Active==Wanted ? Step : -Step;
					if (Gate<=0.f) { Active=-1; break; }
					if (Gate>1.f) Gate=1.f;
					Out[Offset+I]+=Buffer[I]*Gate;
					Out[Offset+I+1]+=Buffer[I+1]*Gate;
				}
				Offset+=Size;
				Frames+=Size/2;
			}
		}
	};
}
