// Standalone C++17. Read the approved local stereo River.wav edit, never
// version the input or the optional private 48 kHz float stereo output.
#include "../../Source/MotorcycleSimulator/FlintEnvironmentDSP.h"
#include <cstdio>
#include <fstream>
#include <stdexcept>

using namespace FlintEnvironment;

static void Require(bool Pass,const char* Reason)
{
	if (!Pass) throw std::runtime_error(Reason);
}

struct FMeter
{
	double Left=0, Right=0, Bright=0, Peak=0;
	int Frames=0;
	double Power() const { return .5*(Left+Right)/Frames; }
	double Db() const { return 10.*std::log10(Power()); }
	double Edge() const { return 10.*std::log10(Bright/Left); }
};

int main(int Count,char** Args)
{
	Require(Count==2 || Count==3,"Expected River.wav [private_output.f32]");
	const int Frames=878400;
	std::vector<std::int16_t> Input(2*Frames);
	std::ifstream File(Args[1],std::ios::binary|std::ios::ate);
	Require(File.tellg()==44+4*Frames,"Expected approved 18.3 s field edit");
	File.seekg(44);
	Require(bool(File.read(reinterpret_cast<char*>(Input.data()),Frames*4)),"Short input");
	std::ofstream Output;
	if (Count==3) Output.open(Args[2],std::ios::binary);
	for (int Rate : {44100,48000,96000})
	{
		FMix Mix(Rate,true);
		FFrame T;
		T.Volume=1.f;
		T.Audible=true;
		T.Levels.fill(0);
		auto& Water=T.Levels[int(ELayer::Water)];
		Water=1.f;
		float Last=0;
		auto Listen=[&](FBankLevels Banks,int Seconds,bool Recorded=true)
		{
			T.Banks=Banks;
			FMeter M;
			for (int I=0;I<Rate*Seconds;)
			{
				float Buffer[1024];
				const int N=std::min(512,Rate*Seconds-I);
				Mix.Render(T,Buffer,N*2,Recorded ? Input.data() : nullptr,Recorded ? Frames : 0);
				if (Count==3 && Rate==48000)
					Output.write(reinterpret_cast<const char*>(Buffer),N*2*sizeof(float));
				for (int J=0;J<N;++J,++I)
				{
					const float L=Buffer[2*J], R=Buffer[2*J+1];
					Require(std::isfinite(L) && std::isfinite(R),"Non-finite output");
					if (I>=Rate*(Seconds-1))
					{
						M.Left+=L*L;
						M.Right+=R*R;
						M.Bright+=(L-Last)*(L-Last);
						++M.Frames;
					}
					M.Peak=std::max(M.Peak,double(std::max(std::abs(L),std::abs(R))));
					Last=L;
				}
			}
			Require(M.Peak<.25,"Insufficient headroom");
			return M;
		};
		const auto Shore=FBankLevels::FromMargins(1.,55.,0,0);
		const auto Bridge=FBankLevels::FromMargins(55.,0.,0,0);
		const auto Inland=FBankLevels::FromMargins(300.,100.,0,0);
		Require(Listen(Inland,1).Peak==0,"Inland leakage");
		const auto Main=Listen(Shore,21);
		const auto Creek=Listen(Bridge,20);
		const auto Landing=Listen(FBankLevels::FromMargins(155.,101.,0,0),4);
		Require(Main.Db()>-50 && Creek.Db()>-50 && Creek.Edge()>Main.Edge()+3.,"Lost water contrast");
		Require(Landing.Power()>0 && Landing.Db()<Main.Db()-12.,"Unexpected apron level");
		const auto A=Listen(FBankLevels::FromMargins(4.,55.,-1,0),3);
		const auto B=Listen(FBankLevels::FromMargins(4.,55.,1,0),3);
		Require(A.Left>1.5*A.Right && B.Right>1.5*B.Left,"Stereo orientation");
		Require(Listen(Inland,4).Power()==0,"Bank fade did not end");
		Water=2.f;
		const auto Both=Listen(FBankLevels::FromMargins(0.,0.,1,1),3);
		T.Audible=false;
		Require(Listen(Bridge,2).Power()==0,"Pause leak");
		T.Audible=true;
		Water=0;
		Require(Listen(Shore,1).Peak==0,"Water mute leak");
		Water=1.f;
		Require(Listen(Bridge,1,false).Peak==0,"Missing take generated sound");
		std::printf("%d Hz river %.1f creek %.1f apron %.1f dBFS, creek difference-band delta %+.1f dB, max overlap at 200%% %.3f\n",
			Rate,Main.Db(),Creek.Db(),Landing.Db(),Creek.Edge()-Main.Edge(),Both.Peak);
	}
}
