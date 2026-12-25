#include "FlintEnvironment.h"
#include "FireTower.h"
#include "RiderAirflow.h"
#include "Waterfront.h"

#include "AssistedRide.h"
#include "CrashSound.h"
#include "Async/Async.h"
#include "Components/AudioComponent.h"
#include "CountyClock.h"
#include "CountyDestinations.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "FlintMixPreview.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "MotorcyclePawn.h"
#include "MT07Reference.h"
#include "Sound/SoundGenerator.h"
#include "UObject/StrongObjectPtr.h"
#include <atomic>

#if WITH_DEV_AUTOMATION_TESTS
bool FCrashSound::Verify()
{
	if (!FlintMix::FChirpVoice::Verify()) return false;
	{
		using BankType=FlintMix::FImpactBank;
		BankType TestBank;
		for (auto& Clip:TestBank.Clips) Clip.assign(24000,.25f);
		FlintEnvironment::FStrike Check;
		FCue Bump{0.,.28f,0.f,ESurface::Steel,uint8(EPart::FrontWheel),68.f,1.8f,56.f};
		constexpr float Dt=1.f/44100.f;
		Check.Trigger(Bump,Dt,&TestBank);
		if (Check.Voices[0].Recorded.Bike.Data || Check.Voices[0].Recorded.Surface.Data) return false;
		const FCue Catch{.2,.755f,.06f,ESurface::Steel,uint8(EPart::FrontWheel),6361.f,24.16f,68850.f};
		Check.Trigger(Catch,Dt,&TestBank);
		const auto& Hit=Check.Voices[1].Recorded;
		if (Hit.Bike.Layer!=BankType::ForkLoad || Hit.Surface.Layer!=BankType::SteelLoad) return false;
		// Small rebounds stay below the recorded attack threshold, even
		// after a long chain. A second major catch still breaks through.
		FCue Tap{.4,.42f,.2f,ESurface::Turf,uint8(EPart::Bar),220.f,2.1f,430.f};
		for (int I=0;I<5;++I)
		{
			Tap.Seconds+=.2;
			const int Slot=Check.Trigger(Tap,Dt,&TestBank);
			if (Slot<0 || Check.Voices[Slot].Strength>.012f ||
				Check.Voices[Slot].Recorded.Bike.Data || Check.Voices[Slot].Recorded.Surface.Data) return false;
		}
		auto Landing=Catch;
		Landing.Seconds=Tap.Seconds+.05;
		const int Next=Check.Trigger(Landing,Dt,&TestBank);
		if (Next<0 || Check.Voices[Next].Strength!=Catch.Strength || !Check.Voices[Next].Recorded.Bike.Data) return false;
		FlintEnvironment::FMix Renderer(44100,true);
		Renderer.Bank=&TestBank;
		FlintEnvironment::FFrame Frame;
		Frame.Volume=1.f;
		Frame.Audible=true;
		float Audio[256];
		// Let the normal world gain settle before measuring the strike.
		for (int I=0;I<32;++I) Renderer.Render(Frame,Audio,256);
		Frame.Hits.Seconds=.2;
		Frame.Hits.Add(Catch);
		Renderer.Render(Frame,Audio,256);
		float Maximum=0.f;
		for (float X:Audio) Maximum=FMath::Max(Maximum,FMath::Abs(X));
		if (Maximum<.1f) return false;
		Frame.Hits={};
		++Frame.Reset;
		Renderer.Render(Frame,Audio,256);
		for (float X:Audio) if (X!=0.f) return false;
		Frame.Chirp={2.f,1.f};
		Frame.Levels[int32(FlintMix::ELayer::Slip)]=0.f;
		++Frame.Reset;
		for (int I=0;I<25;++I)
		{
			Renderer.Render(Frame,Audio,256);
			for (float X:Audio) if (X!=0.f) return false;
		}
		UE_LOG(LogTemp,Display,TEXT("ImpactAudio self-check passed bump, fork transfer, reset, tire eligibility and mute at 44100 Hz"));
	}
	using FlintMix::ELayer;
	FCrashSound S;
	S.SeedPair();
	if (S.Evidence!=2 || S.Hits.Total!=2 || S.Hits.Events[1].Strength<=S.Hits.Events[0].Strength ||
		S.PeakMps!=16. || S.Level(16.)<=S.Level(12.) || S.Level(32.)<=S.Level(16.)) return false;
	FlintEnvironment::FMix Mix(48000,true);
	FlintEnvironment::FFrame T;
	T.Audible=true;
	T.Volume=1.f;
	auto Peak=[&](int32 Milliseconds)
	{
		float Maximum=0.f, Buffer[96];
		for (int32 Block=0;Block<Milliseconds;++Block)
		{
			Mix.Render(T,Buffer,96);
			for (float X:Buffer) Maximum=FMath::Max(Maximum,FMath::Abs(X));
		}
		return Maximum;
	};
	if (Peak(80)!=0.f) return false;
	T.Hits=S.Hits;
	const float Light=Peak(50);
	const float Heavy=Peak(50);
	if (Light<=.001f || Heavy<=2.f*Light) return false;
	// A once-issued strong contact must never retrigger. Body slide remains
	// audible after the strike and tails off independently of its lifetime.
	Peak(500);
	if (Peak(20)!=0.f) return false;
	T.Scrape=.75f;
	if (Peak(200)<.001f) return false;
	const float Sliding=Peak(50);
	T.Hits.Add({.10,.9f,.75f,ESurface::Barrier});
	T.Hits.Seconds=.1;
	const float StrikeOverSlide=Peak(50);
	if (StrikeOverSlide<=2.f*Sliding) return false;
	T.Scrape=0;
	Peak(550);
	if (Peak(20)!=0.f) return false;

	FCrashBody::FEvent E;
	E.bStrike=true;
	E.Part=FCrashBody::EPart::Frame;
	E.NormalNs=450.;
	S.Advance(.2);
	for (double V : {9.,14.,8.})
	{
		E.NormalMps=V;
		E.WorkJ=V==9. ? -4100. : V==14. ? -3750. : 800.;
		S.Contact(E);
	}
	S.FinishSolids();
	const auto& Grouped=S.Hits.Events[2];
	if (Grouped.LossJ!=7050.f || Grouped.ImpulseNs!=1350.f || Grouped.ClosingMps!=14.f) return false;
	if (S.Hits.Total!=3 || S.Hits.Events[2].Strength<S.Level(12.)*.95f) return false;
	S.Advance(1./30.);
	E.bGrass=true;
	E.WorkJ=-1080.;
	S.Contact(E);
	S.FinishSolids();
	E.bWater=true;
	S.Contact(E);
	if (S.Hits.Total!=5 || S.Splashes!=1) return false;
	E.bWater=false;
	E.bBed=true;
	S.Advance(.01);
	S.Contact(E);
	if (S.Hits.Total!=5 || S.Evidence!=8) return false;
	FCrashBody Body;
	Body.bCrashed=Body.bSupported=true;
	Body.SlipMps=12.f;
	Body.GrassShare=.5f;
	Body.GravelShare=.25f;
	E.bBed=E.bStrike=false;
	const auto SharedLoad=[&](double SlipMps)
	{
		E.SlipMps=SlipMps;
		E.NormalNs=10.;
		E.bGrass=true;
		S.Contact(E);
		E.bGrass=false;
		E.bGravel=true;
		E.NormalNs=5.;
		S.Contact(E);
		E.bGravel=false;
		S.Contact(E);
	};
	SharedLoad(12.);
	S.Surface(Body,.01);
	if (S.Scrape<=0.f || S.GravelDrag<=0.f || S.GrassDrag!=2.f*S.GravelDrag) return false;
	const float Loaded=S.Scrape;
	Body.SlipMps=0.f;
	S.Advance(.008);
	SharedLoad(0.);
	S.Surface(Body,.008);
	if (S.Scrape<Loaded*.85f || S.Scrape>=Loaded) return false;
	Body.bSubmerged=true;
	S.Advance(.01);
	S.Surface(Body,.01);
	if (S.Scrape+S.GravelDrag+S.GrassDrag+S.MetalDrag!=0.f) return false;
	// An obstacle can carry the load without a wheel touching the ground.
	Body.bSupported=Body.bSubmerged=false;
	Body.SlipMps=15.f;
	E.SlipMps=15.;
	E.NormalNs=20.;
	Body.GravelShare=Body.GrassShare=0.f;
	// Initial obstacle impulse before terrain support on a truncated step.
	Body.MetalShare=0.f;
	Body.GravelShare=1.f;
	S.Advance(.008);
	E.bGrass=false;
	E.bObstacle=true;
	E.Material=ESurface::Steel;
	S.Contact(E);
	S.Surface(Body,.008);
	if (S.MetalDrag<=0.f || S.GravelDrag>0.f) return false;
	S.Advance(.008);
	S.Surface(Body,.008);
	if (S.MetalDrag>0.f) return false;
	T.Hits=S.Hits;
	T.Audible=false;
	Peak(900);
	T.Audible=true;
	if (Peak(800)!=0.f) return false;
	S.Reset();
	T.Hits=S.Hits;
	++T.Reset;
	if (Peak(80)!=0.f) return false;
	// Independent surface and chassis solos, followed by both buses muted.
	struct FRoute { ESurface Surface; ELayer Layer; };
	const FRoute Routes[]={
		{ESurface::Barrier,ELayer::Impacts},{ESurface::Pavement,ELayer::Impacts},
		{ESurface::Steel,ELayer::Impacts},{ESurface::Wood,ELayer::Impacts},{ESurface::Stone,ELayer::Impacts},
		{ESurface::Gravel,ELayer::Gravel},{ESurface::Turf,ELayer::Grass},{ESurface::Water,ELayer::Water},
		{ESurface::Brush,ELayer::Foliage}
	};
	for (const auto& Route:Routes)
	{
		const bool Split=Route.Surface==ESurface::Turf || Route.Surface==ESurface::Gravel;
		auto Audition=[&](ELayer Solo)
		{
			++T.Reset;
			T.Levels.fill(Solo==ELayer::Count ? 1.f : 0.f);
			if (Solo==ELayer::Count)
			{
				T.Levels[int32(Route.Layer)]=0.f;
				if (Split) T.Levels[int32(ELayer::Impacts)]=0.f;
			}
			else T.Levels[int32(Solo)]=1.f;
			T.Hits={};
			T.Hits.Add({0.,.8f,.7f,Route.Surface});
			return Peak(80);
		};
		const float Solo=Audition(Route.Layer);
		if (Split && Audition(ELayer::Impacts)<.001f) return false;
		const float Muted=Audition(ELayer::Count);
		UE_LOG(LogTemp,Display,TEXT("CrashSound surface=%d soloPeak=%.5f mutedPeak=%.5f"),int32(Route.Surface),Solo,Muted);
		if (Solo<.001f || Solo>.95f || Muted!=0.f) return false;
	}
	// Same incident and random seed. Only the contacted object differs.
	const auto RenderPair=[&](ESurface Kind,float* Audio)
	{
		FlintEnvironment::FMix Test(48000,true);
		FlintEnvironment::FFrame Frame;
		Frame.Audible=true;
		Frame.Volume=1.f;
		Frame.Hits.Add({0.,.8f,.7f,Kind,uint8(EPart::Fork),750.f,11.f,3800.f});
		Test.Render(Frame,Audio,4096);
	};
	float Steel[4096], Wood[4096];
	RenderPair(ESurface::Steel,Steel);
	RenderPair(ESurface::Wood,Wood);
	double Delta=0.;
	for (int32 I=0;I<4096;++I) Delta+=FMath::Square(Steel[I]-Wood[I]);
	UE_LOG(LogTemp,Display,TEXT("CrashSound matched fork steel vs wood RMS difference=%.5f"),FMath::Sqrt(Delta/4096.));
	if (Delta<=.01 || !FMath::IsFinite(Delta)) return false;

	// Unsupported flight must become silent before the next landing.
	T.Levels=FlintMix::Defaults();
	T.Hits={};
	++T.Reset;
	T.Hits.Add({0.,.8f,.2f,ESurface::Turf});
	if (Peak(30)<.01f) return false;
	Peak(590);
	if (Peak(120)!=0.f) return false;
	T.Hits.Seconds=.74;
	T.Hits.Add({.74,.89f,.72f,ESurface::Turf});
	if (Peak(20)<.01f) return false;
	++T.Reset;
	T.Hits={};
	if (Peak(40)!=0.f) return false;
	T.Hits.Add({0.,.8f,.7f,ESurface::Steel});
	// Simulate a device skipping an intermediate silent menu publication.
	++T.Reset;
	T.Levels=FlintMix::Defaults();
	T.SkipHits=T.Hits.Total;
	if (Peak(80)!=0.f) return false;
	for (int32 I=0;I<12;++I)
	{
		S.Advance(1./120.);
		S.Glance(.5,8.);
	}
	UE_LOG(LogTemp,Display,TEXT("CrashSound pair separated 50ms light=%.5f heavy=%.5f slide=%.5f overSlide=%.5f glances=%u cues=%u"),
		Light,Heavy,Sliding,StrikeOverSlide,S.Evidence,S.Hits.Total);
	return S.Hits.Total==1 && S.MetalDrag>0.f;
}
#endif

struct FFlintEnvironmentFeed
{
#if WITH_DEV_AUTOMATION_TESTS
	FlintEnvironment::FCueAudit Audit;
	void DrainAudit()
	{
		unsigned I=Audit.Tail.load(std::memory_order_relaxed);
		const unsigned End=Audit.Head.load(std::memory_order_acquire);
		for (;I!=End;++I)
		{
			const auto& A=Audit.Rows[I%Audit.Capacity];
			if (A.Delay<=-10)
			{
				UE_LOG(LogTemp,Display,TEXT("ImpactLayer reset=%u id=%u sample=%llu time=%.6f code=%d peak=%.8f value=%.6f step=%.6f"),
					A.Reset,A.Serial,static_cast<unsigned long long>(A.Sample),A.Time,-A.Delay,A.Peak,A.Impacts,A.Grass);
				continue;
			}
			UE_LOG(LogTemp,Display,TEXT("CrashMixAudit reset=%u serial=%u sample=%llu time=%.6f gain=%.4f impact=%.3f grass=%.3f gravel=%.3f bodyPeak=%.7f delay=%d"),
				A.Reset,A.Serial,static_cast<unsigned long long>(A.Sample),A.Time,A.Gain,A.Impacts,A.Grass,A.Gravel,A.Peak,A.Delay);
		}
		Audit.Tail.store(I,std::memory_order_release);
		if (const unsigned Lost=Audit.Dropped.exchange(0))
			UE_LOG(LogTemp,Warning,TEXT("CrashMixAudit dropped=%u"),Lost);
	}
#endif
	// Three slots, one producer and one generator. Each owns its current
	// slot exclusively. Exchange the third slot, marking new data with bit 2.
	FlintEnvironment::FFrame Slots[3];
	int32 Writer=0, Reader=1;
	std::atomic<int32> Middle{2};
	std::atomic<bool> Active{false};
	TArray<int16> River;
	FlintWildlife::FBank Wildlife;
	TUniquePtr<const FlintMix::FImpactBank> Bank;
	void Send(const FlintEnvironment::FFrame& Target)
	{
		Slots[Writer]=Target;
		Writer=Middle.exchange(Writer|4,std::memory_order_acq_rel)&3;
	}
	const FlintEnvironment::FFrame& Receive()
	{
		if (Middle.load(std::memory_order_acquire)&4)
			Reader=Middle.exchange(Reader,std::memory_order_acq_rel)&3;
		return Slots[Reader];
	}
};

namespace FlintEnvironment
{
	using FBus=TSharedPtr<FFlintEnvironmentFeed,ESPMode::ThreadSafe>;

#if WITH_DEV_AUTOMATION_TESTS
	static float ReviewTuck=-1.f;
	static int32 ReviewCall=0;
	static constexpr uint32 NightReviewSeed=2308;
	static std::atomic<uint32> ReviewTransitions{0}, ReviewFinished{0};
	void SetReviewCall(int32 Call)
	{
		check(IsInGameThread());
		ReviewCall=Call;
	}
	void ReadNightReview(uint32& Transitions,uint32& Finished)
	{
		Transitions=ReviewTransitions.load(std::memory_order_relaxed);
		Finished=ReviewFinished.load(std::memory_order_relaxed);
	}
	void SetReviewTuck(float Tuck)
	{
		check(IsInGameThread());
		ReviewTuck=Tuck;
	}
#endif

	// Optional private field recording. File I/O runs once, off both game
	// and audio threads. Otherwise synthesize the wash from two noise bands.
	// Private audition accepts only the canonical 48 kHz mono PCM16
	// layout. Bound allocations before reading. A bad file fails alone.
	static const TCHAR* Decode(const FString& Path,std::vector<float>& Clip)
	{
		const int64 Size=IFileManager::Get().FileSize(*Path);
		if (Size<0) return TEXT("missing");
		if (Size<44+9600 || Size>44+96000 || Size%2) return TEXT("length");
		TArray<uint8> Raw;
		if (!FFileHelper::LoadFileToArray(Raw,*Path) || Raw.Num()!=Size) return TEXT("read");
		const uint8* P=Raw.GetData();
		const auto U32=[P](int32 Offset) { uint32 V; FMemory::Memcpy(&V,P+Offset,4); return V; };
		const uint32 Bytes=uint32(Size)-44;
		if (FMemory::Memcmp(P,"RIFF",4) || U32(4)!=Bytes+36 || FMemory::Memcmp(P+8,"WAVEfmt ",8) ||
			U32(16)!=16 || U32(20)!=0x00010001 || U32(24)!=48000 || U32(28)!=96000 ||
			U32(32)!=0x00100002 || FMemory::Memcmp(P+36,"data",4) || U32(40)!=Bytes) return TEXT("format");
		Clip.resize(Bytes/2);
		float Peak=0;
		for (uint32 I=0;I<Bytes/2;++I)
		{
			int16 Value;
			FMemory::Memcpy(&Value,P+44+I*2,2);
			Clip[I]=float(Value)/32768.f;
			Peak=FMath::Max(Peak,FMath::Abs(Clip[I]));
		}
		if (Peak<.001f) { Clip.clear(); return TEXT("silent"); }
		return TEXT("none");
	}
	// Only the prepared, canonical PCM16 assets. Reject bad lengths before
	// allocating, then verify frame layout independently for each voice.
	static const TCHAR* ReadWildlife(const FString& Path,int32 Channels,std::vector<int16>& Clip)
	{
		const int64 Size=IFileManager::Get().FileSize(*Path);
		if (Size<0) return TEXT("missing");
		const int32 Stride=Channels*2;
		const int32 FramesPerSecond=48000;
		const int32 ByteRate=Stride*FramesPerSecond;
		const int32 MinSeconds=Channels==2 ? 15 : 1, MaxSeconds=Channels==2 ? 30 : 6;
		if (Size<44+MinSeconds*ByteRate || Size>44+MaxSeconds*ByteRate || (Size-44)%Stride) return TEXT("length");
		TArray<uint8> Data;
		if (!FFileHelper::LoadFileToArray(Data,*Path) || Data.Num()!=Size) return TEXT("read");
		const uint8* P=Data.GetData();
		const auto Word=[P](int32 Offset) { uint32 V; FMemory::Memcpy(&V,P+Offset,4); return V; };
		const uint32 Bytes=uint32(Size)-44;
		if (FMemory::Memcmp(P,"RIFF",4) || Word(4)!=Bytes+36 || FMemory::Memcmp(P+8,"WAVEfmt ",8) ||
			Word(16)!=16 || Word(20)!=uint32((Channels<<16)|1) || Word(24)!=48000 || Word(28)!=uint32(ByteRate) ||
			Word(32)!=uint32((16<<16)|Stride) || FMemory::Memcmp(P+36,"data",4) || Word(40)!=Bytes) return TEXT("format");
		Clip.resize(Bytes/2);
		FMemory::Memcpy(Clip.data(),P+44,Bytes);
		for (int16 Sample:Clip) if (Sample>32 || Sample< -32) return TEXT("loaded");
		Clip.clear();
		return TEXT("silent");
	}
#if WITH_DEV_AUTOMATION_TESTS
	// After the real master capture has stopped, render the isolated voice
	// against the previous looping reader. Identical file, offset and trim.
	bool SaveCricketComparison()
	{
		FlintWildlife::FBank Bank;
		Bank.Seed=NightReviewSeed;
		auto& Clip=Bank.Clips[FlintWildlife::Crickets];
		ReadWildlife(FPaths::ProjectSavedDir()/TEXT("FlintEnvironment/Night/Crickets.wav"),2,Clip);
		if (Clip.empty()) return false;
		const int32 Frames=int32(Clip.size()/2);
		const uint32 Initial=(1664525u*Bank.Seed+1013904223u)>>8;
		const double Offset=double(Initial)*Frames/16777216.;
		const float Fraction=float(Offset-int32(Offset));
		FlintWildlife::FVoices Voice;
		Voice.Bind(Bank);
		constexpr int32 Hz=48000, Excerpt=12*Hz;
		TArray<float> Delay,Pair;
		Delay.SetNumZeroed(2*Frames);
		Pair.SetNumUninitialized(4*Excerpt);
		double Original=0., Revised=0., Dot=0., Delayed=0., Current=0.;
		float Previous[2]={}, Reference[2]={};
		float EdgeStep=0.f, SourceStep=0.f, MatchError=0.f;
		bool Blending=false;
		for (int32 N=0;N<90*Hz;++N)
		{
			const bool Boundary=Blending!=Voice.Blending();
			Blending=Voice.Blending();
			float Stereo[2]={};
			Voice.Add(Stereo,1.f,1.f,1.f);
			const int32 A=(int32(Offset)+N)%Frames, B=(A+1)%Frames;
			for (int32 I=0;I<2;++I)
			{
				const float Old=(Clip[2*A+I]+Fraction*(Clip[2*B+I]-Clip[2*A+I]))*(.16f/32768.f);
				const float New=Stereo[I];
				if (N<Excerpt)
				{
					Pair[2*N+I]=Old;
					Pair[2*(N+Excerpt)+I]=New;
				}
				// No crossfade or lull during the first two seconds.
				if (N<2*Hz)
				{
					Original+=Old*Old;
					Revised+=New*New;
					MatchError=FMath::Max(MatchError,FMath::Abs(New-.70f*Old));
				}
				if (N) SourceStep=FMath::Max(SourceStep,FMath::Abs(Old-Reference[I]));
				if (Boundary) EdgeStep=FMath::Max(EdgeStep,FMath::Abs(New-Previous[I]));
				Reference[I]=Old;
				Previous[I]=New;
				float& Lag=Delay[2*A+I];
				if (N>=Frames)
				{
					Dot+=Lag*New;
					Delayed+=Lag*Lag;
					Current+=New*New;
				}
				Lag=New;
			}
		}
		if (!(Original>0. && Revised>0. && Delayed>0. && Current>0.)) return false;
		const double Correlation=Dot/std::sqrt(Delayed*Current);
		UE_LOG(LogTemp,Display,TEXT("CricketSolo seconds=90 fades=%u trimDb=%.4f edgeStep=%.6f sourceStep=%.6f lag=%.3f correlation=%.6f"),
			Voice.Transitions(),10.*std::log10(Revised/Original),EdgeStep,SourceStep,double(Frames)/Hz,Correlation);
		if (Voice.Transitions()<9 || MatchError>1.e-6f || EdgeStep>.701f*SourceStep ||
			!FMath::IsFinite(Correlation) || FMath::Abs(Correlation)>.25) return false;
		const auto Bytes=MakeArrayView(reinterpret_cast<const uint8*>(Pair.GetData()),Pair.Num()*int32(sizeof(float)));
		return FFileHelper::SaveArrayToFile(Bytes,*(FPaths::ProjectSavedDir()/TEXT("AudioReview/Crickets.f32")),
			&IFileManager::Get(),FILEWRITE_NoReplaceExisting);
	}
#endif

	static FBus Load(const FString& File,const FString& Directory,bool Body,bool Tire)
	{
		FBus Result=MakeShared<FFlintEnvironmentFeed,ESPMode::ThreadSafe>();
		Result->Wildlife.Seed=FPlatformTime::Cycles();
#if WITH_DEV_AUTOMATION_TESTS
		if (FParse::Param(FCommandLine::Get(),TEXT("SoundNight"))) Result->Wildlife.Seed=NightReviewSeed;
#endif
		const FString Night=FPaths::GetPath(File)/TEXT("Night");
		const TCHAR* NamesNight[]={TEXT("Crickets"),TEXT("OwlDeep"),TEXT("OwlFarA"),TEXT("OwlFarB")};
		static_assert(UE_ARRAY_COUNT(NamesNight)==FlintWildlife::Count);
		for (int32 I=0;I<FlintWildlife::Count;++I)
		{
			const int32 Channels=I==FlintWildlife::Crickets ? 2 : 1;
			auto& Clip=Result->Wildlife.Clips[I];
			const TCHAR* Status=ReadWildlife(Night/(FString(NamesNight[I])+TEXT(".wav")),Channels,Clip);
			UE_LOG(LogTemp,Display,TEXT("FlintNight name=%s frames=%d status=%s"),NamesNight[I],int32(Clip.size())/Channels,Status);
		}
		if (!Directory.IsEmpty())
		{
			auto Bank=MakeUnique<FlintMix::FImpactBank>();
			Bank->Body=Body;
			Bank->Tire=Tire;
			const TCHAR* Names[]={TEXT("Chassis"),TEXT("ForkLoad"),TEXT("SteelLoad"),
				TEXT("Trunk"),TEXT("Soil"),TEXT("RubberChirp")};
			static_assert(UE_ARRAY_COUNT(Names)==FlintMix::FImpactBank::Count);
			for (int32 I=0;I<FlintMix::FImpactBank::Count;++I)
			{
				const FString Path=Directory/(FString(Names[I])+TEXT(".wav"));
				const TCHAR* Status=Decode(Path,Bank->Clips[I]);
				UE_LOG(LogTemp,Display,TEXT("ImpactAudio layer=%d name=%s frames=%d enabled=%d fallback=%s"),
					I,Names[I],int32(Bank->Clips[I].size()),int32(I==FlintMix::FImpactBank::RubberChirp ? Tire : Body),Status);
			}
			Result->Bank=MoveTemp(Bank);
		}
		constexpr int32 Bytes=183*4800*4;
		TArray<uint8> Data;
		if (IFileManager::Get().FileSize(*File)!=Bytes+44 ||
			!FFileHelper::LoadFileToArray(Data,*File) || Data.Num()!=Bytes+44) return Result;
		const uint8* P=Data.GetData();
		const auto Word=[P](int32 I) { uint32 V; FMemory::Memcpy(&V,P+I,4); return V; };
		if (FMemory::Memcmp(P,"RIFF",4) || Word(4)!=Bytes+36 || FMemory::Memcmp(P+8,"WAVEfmt ",8) ||
			Word(16)!=16 || Word(20)!=0x00020001 || Word(24)!=48000 || Word(28)!=192000 ||
			Word(32)!=0x00100004 || FMemory::Memcmp(P+36,"data",4) || Word(40)!=Bytes) return Result;
		Result->River.SetNumUninitialized(Bytes/2);
		FMemory::Memcpy(Result->River.GetData(),P+44,Bytes);
		return Result;
	}

	class FGenerator final : public ISoundGenerator
	{
		FBus Bus;
		FMix Mix;
		FPreview Preview;
		bool bActive=false;
	public:
		FGenerator(FBus InBus,int Rate) : Bus(MoveTemp(InBus)), Mix(Rate,false), Preview(Rate)
		{
			Mix.Bank=Bus->Bank.Get();
			Mix.Wildlife.Bind(Bus->Wildlife);
#if WITH_DEV_AUTOMATION_TESTS
			if (FParse::Param(FCommandLine::Get(),TEXT("CrashMix")) || FParse::Param(FCommandLine::Get(),TEXT("SoundSlide")))
				Mix.Audit=&Bus->Audit;
#endif
		}
		virtual int32 GetNumChannels() const override { return 2; }
		virtual int32 OnGenerateAudio(float* Out,int32 Count) override
		{
			const auto& Frame=Bus->Receive();
			Mix.Render(Frame,Out,Count,Bus->River.GetData(),Bus->River.Num()/2);
#if WITH_DEV_AUTOMATION_TESTS
			if (Frame.Habitat.ReviewCall)
			{
				ReviewTransitions.store(Mix.Wildlife.Transitions(),std::memory_order_relaxed);
				ReviewFinished.store(Mix.Wildlife.Completed,std::memory_order_relaxed);
			}
#endif
			Preview.Add(Frame,Out,Count,Bus->River.GetData(),Bus->River.Num()/2);
			if (!bActive)
			{
				for (int32 I=0;I<Count;++I)
				{
					if (std::abs(Out[I])<=.0001f) continue;
					bActive=true;
					Bus->Active.store(true,std::memory_order_relaxed);
					break;
				}
			}
			return Count;
		}
	};

	static FTread Contact(const FWheelEnd& End,double RadiusM,double Speed,double LateralRad)
	{
		FTread T;
		if (!End.bContact || End.LoadN<=0.) return T;
		const double Rolling=FMath::Abs(End.Omega)*RadiusM;
		const double Load=FMath::Sqrt(FMath::Clamp(End.LoadN/1350.,0.,1.65));
		const double Pace=FMath::Min(.74*Speed+.26*Rolling,48.);
		const float Level=float(Load*FMath::Sqrt(Pace/34.)*FMath::SmoothStep(.1,2.,Pace));
		switch (End.Surface)
		{
		case EWheelSurface::Asphalt: T.Pavement=Level; break;
		case EWheelSurface::Gravel: T.Gravel=Level; break;
		case EWheelSurface::Grass: T.Grass=Level; break;
		}
		// A single high slip ratio also occurs under normal tread deformation.
		// Use confirmed breakaway, sustained slip or a genuine lateral scrub.
		const double Sustained=FMath::Min(FMath::Abs(End.Slip),FMath::Abs(End.PatchSlip));
		const double Longitudinal=End.bLocked ? 1. : FMath::SmoothStep(.17,.57,
			End.bSpinning ? FMath::Abs(End.Slip) : Sustained);
		const double Lateral=FMath::SmoothStep(.105,.30,FMath::Abs(LateralRad));
		const double Motion=FMath::SmoothStep(.9,7.,FMath::Max(Speed,Rolling));
		const float Scuff=float(FMath::Min(1.,Load*Motion*FMath::Max(Longitudinal,Lateral)));
		if (End.Surface==EWheelSurface::Asphalt) T.Scuff=Scuff;
		else if (End.Surface==EWheelSurface::Gravel) T.GravelScuff=Scuff;
		else T.SoftScuff=Scuff;
		return T;
	}

	static void Habitat(FVector P,FFrame& T)
	{
		if (FireTower::Enabled())
		{
			T.Water=0.f;
			T.Forest=.85f;
			return;
		}
		// County coordinates in metres. Blend the river channel, reservoir
		// and authored listening locations rather than snapping to a road ID.
		double Water=1.-FMath::SmoothStep(36.,193.,FMath::Abs(P.X));
		if (P.Y<2850. && P.Y>1600.)
		{
			const double Lake=FMath::Min(FVector2D(P.X+49.,P.Y-2280.).Size()-383.,
				FVector2D(P.X-185.,P.Y-2360.).Size()-271.);
			Water=FMath::Max(Water,1.-FMath::SmoothStep(0.,168.,FMath::Max(Lake,P.Y-2619.)));
		}
		for (const auto& D:CountyDestinations())
		{
			if (D.Id==TEXT("canoe-landing") || D.Id==TEXT("lookout-dam"))
				Water=FMath::Max(Water,1.-FMath::SmoothStep(28.,208.,FVector::Dist(D.Point,P)));
		}
		T.Water=float(Water*(1.-FMath::SmoothStep(9.,46.,P.Z)));
		T.Forest=float((.34+.66*County::ForestCover(P))*(1.-.57*T.Water));
	}
}

ISoundGeneratorPtr UFlintEnvironmentWave::CreateSoundGenerator(const FSoundGeneratorInitParams& Params)
{
	if (!Feed) return nullptr;
	return MakeShared<FlintEnvironment::FGenerator,ESPMode::ThreadSafe>(Feed,Params.SampleRate);
}

Audio::EAudioMixerStreamDataFormat::Type UFlintEnvironmentWave::GetGeneratedPCMDataFormat() const
{
	return Audio::EAudioMixerStreamDataFormat::Float;
}

struct FFlintEnvironmentSession
{
	TFuture<FlintEnvironment::FBus> Pending;
	FlintEnvironment::FBus Bus;
	TStrongObjectPtr<UAudioComponent> Voice;
	uint32 Revision=0, SkipHits=0, Generation=0;
	int32 Restarts=INDEX_NONE;
	bool bReported=false, bDisabled=false;
	FVector SurveyAt=FVector::ZeroVector;
	FlintWildlife::FHabitat Perches;
	bool bSurveyed=false;

#if WITH_DEV_AUTOMATION_TESTS
	FlintEnvironment::FBankLevels LastBanks{-1.f,-1.f};
#endif
	void PublishBanks(FlintEnvironment::FFrame& T)
	{
		const auto& H=T.Habitat;
		double MainM, BrookM;
		FVector2D Main=FVector2D::ZeroVector, Brook=FVector2D::ZeroVector;
		if (!Waterfront::Distances(FVector(H.Listener.X,H.Listener.Y,0.),MainM,BrookM,&Main,&Brook)) return;
		// Broaden the apparent source across each channel. Crossing
		// the centreline takes the pan smoothly through the middle.
		auto Pan=[&H](const FVector2D& Offset,double Spread)
		{
			return float((H.Right.X*Offset.X+H.Right.Y*Offset.Y)/
				FMath::Sqrt(Offset.SizeSquared()+Spread*Spread));
		};
		T.Banks=FlintEnvironment::FBankLevels::FromMargins(MainM,BrookM,Pan(Main,13.),Pan(Brook,2.));
#if WITH_DEV_AUTOMATION_TESTS
		static const bool Review=FParse::Param(FCommandLine::Get(),TEXT("WaterViews"));
		const auto& B=T.Banks;
		if (Review && (FMath::Abs(B.River-LastBanks.River)>.1f || FMath::Abs(B.Creek-LastBanks.Creek)>.1f ||
			B.River*FMath::Abs(B.RiverPan-LastBanks.RiverPan)>.08f || B.Creek*FMath::Abs(B.CreekPan-LastBanks.CreekPan)>.08f))
		{
			LastBanks=B;
			UE_LOG(LogTemp,Display,TEXT("WaterAudio take=%d riverM=%.2f gain=%.3f pan=%.3f creekM=%.2f gain=%.3f pan=%.3f bus=%.3f"),
				!Bus->River.IsEmpty(),MainM,B.River,B.RiverPan,BrookM,B.Creek,B.CreekPan,
				T.Audible ? T.Volume*FlintMix::Level(T.Levels,FlintMix::ELayer::Water) : 0.f);
		}
#endif
	}

	void PublishWildlife(AMotorcyclePawn& Bike,FlintWildlife::FHabitat& Habitat)
	{
		const FVector P=Bike.GetActorLocation()*.01;
		const double Hour=CountyClock::Hour(Bike.GetWorld());
		// Cache a ring of wooded, dry sites beside the county roads. Survey
		// only on approach, never on the audio thread or in the test lot.
		if (County::Enabled() && (Hour>19. || Hour<6.5) && (!bSurveyed || FVector::DistSquared2D(P,SurveyAt)>400.))
		{
			bSurveyed=true;
			SurveyAt=P;
			Perches.Sites=0;
			const auto& Map=FCounty::Get();
			for (int32 I=0;I<8;++I)
			{
				const double Angle=.23+I*UE_DOUBLE_PI/4.;
				const FVector Direction(FMath::Cos(Angle),FMath::Sin(Angle),0.);
				for (double Radius : {64.,121.,178.})
				{
					FVector Site=P+Direction*Radius;
					if (FireTower::Enabled())
					{
						FireTowerData::Hit Ground{};
						if (!FireTower::Data().Query(Site.X,Site.Y,Ground) || Ground.Kind!=0) continue;
					}
					else
					{
						Site.Z=Map.Ground(Site);
						if (Site.Z<County::WaterZ+.4 || County::ForestCover(Site)<.23 || Map.Clearance(Site)<16.) continue;
					}
					Perches.Perches[Perches.Sites++]={float(Site.X),float(Site.Y)};
					break;
				}
			}
		}
		Habitat=Perches;
		Habitat.SetHour(Hour);
		FVector Listener=Bike.GetActorLocation();
		FRotator Facing=Bike.GetActorRotation();
		if (const auto* PC=Cast<APlayerController>(Bike.GetController())) PC->GetPlayerViewPoint(Listener,Facing);
		const FVector Right=Facing.Quaternion().GetRightVector();
		Habitat.Listener={float(Listener.X*.01),float(Listener.Y*.01)};
		Habitat.Right={float(Right.X),float(Right.Y)};
#if WITH_DEV_AUTOMATION_TESTS
		Habitat.ReviewCall=FlintEnvironment::ReviewCall;
#endif
	}

	FFlintEnvironmentSession()
	{
		const FString File=FPaths::ProjectSavedDir()/TEXT("FlintEnvironment/River.wav");
		const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("ImpactAudition"));
		const FString Directory=Enabled ? FPaths::ProjectSavedDir()/TEXT("ImpactAudio") : FString();
		const bool Body=!FParse::Param(FCommandLine::Get(),TEXT("NoRecordedBody"));
		const bool Tire=!FParse::Param(FCommandLine::Get(),TEXT("NoRubberChirp"));
		Pending=Async(EAsyncExecution::ThreadPool,[File,Directory,Body,Tire]{return FlintEnvironment::Load(File,Directory,Body,Tire);});
	}
	~FFlintEnvironmentSession()
	{
		if (IsValid(Voice.Get())) Voice->Stop();
	}

	void Publish(AMotorcyclePawn& Bike,const UAssistedRide& Ride,FlintEnvironment::FFrame& T)
	{
		PublishWildlife(Bike,T.Habitat);
		if (FireTower::Enabled()) PublishBanks(T);
		const auto& Contact=Ride.CrashSound;
		if (Restarts!=Bike.GetResetCount() || Revision!=Contact.Generation)
		{
			++Generation;
			SkipHits=0;
		}
		Restarts=Bike.GetResetCount();
		Revision=Contact.Generation;
		T.Reset=Generation;
		T.Hits=Contact.Hits;
		// Even if the mixer skips a menu frame, it must never replay its history.
		if (!T.Audible || T.Volume<=0.f) SkipHits=T.Hits.Total;
		T.SkipHits=SkipHits;
		T.Scrape=Contact.Scrape;
		T.GrassDrag=Contact.GrassDrag;
		T.MetalDrag=Contact.MetalDrag;
		T.GravelDrag=Contact.GravelDrag;
		T.WoodDrag=Contact.WoodDrag;
		T.StoneDrag=Contact.StoneDrag;
		T.BarrierDrag=Contact.BarrierDrag;
		const double Speed=Ride.GetSpeedKmh()/3.6;
		double Tuck=Ride.RiderPose().Tuck;
#if WITH_DEV_AUTOMATION_TESTS
		static const bool Previous=FParse::Param(FCommandLine::Get(),TEXT("PreviousRiderExperience")) ||
			FParse::Param(FCommandLine::Get(),TEXT("OriginalRiderExperience"));
		T.PreviousWind=Previous;
		if (FlintEnvironment::ReviewTuck>=0.f) Tuck=FlintEnvironment::ReviewTuck;
#endif
		const auto Flow=FRiderAirflow::Sample(Speed,Tuck);
		const double AirMps=T.PreviousWind ? Speed : Flow.Airspeed*FRiderAirflow::ReferenceMps;
		T.Air=float(FMath::SmoothStep(.4,5.,AirMps)*FMath::Pow(FMath::Min(AirMps/44.,1.),1.26));
		T.Exposure=float(Flow.Exposure);
		T.Turbulence=float(Flow.Turbulence);
		// Free-body motion owns a different contact model. Wheel telemetry
		// may still describe the last upright step on the transfer frame.
		if (Ride.UsesWheels() && !Ride.IsFallen() && !Ride.IsAirborne() && !Ride.IsStranded())
		{
			const auto& Wheels=Ride.Wheels();
			const auto& S=Ride.Balance();
			T.Tire[0]=FlintEnvironment::Contact(Wheels.Front,WheelDynamics::FrontRadiusM,Speed,S.FrontSlipRad);
			T.Tire[1]=FlintEnvironment::Contact(Wheels.Rear,MT07::RadiusM,Speed,S.RearSlipRad);
			if (Bus->Bank && Bus->Bank->Tire && !Ride.IsCrashed())
			{
				T.Chirp.Observe(Wheels.Front,WheelDynamics::FrontRadiusM,Speed,S.FrontSlipRad);
				T.Chirp.Observe(Wheels.Rear,MT07::RadiusM,Speed,S.RearSlipRad);
			}
		}
		Bus->Send(T);
	}
};

FFlintEnvironment::FFlintEnvironment()=default;
FFlintEnvironment::~FFlintEnvironment()=default;

void FFlintEnvironment::Update(AMotorcyclePawn& Bike,float Volume,bool bAudible,bool bHardMute,
	const FlintMix::FLevels& Levels,int32 PreviewRow)
{
	if (!GEngine || !GEngine->UseSound() || !FApp::CanEverRenderAudio()) return;
	if (!Session) Session=MakeUnique<FFlintEnvironmentSession>();
	auto& S=*Session;
	if (S.bDisabled) return;
	if (!S.Bus)
	{
		if (!S.Pending.IsReady()) return;
		S.Bus=S.Pending.Get();
	}
	FlintEnvironment::FFrame T;
	T.Volume=FMath::Clamp(Volume,0.f,1.f);
#if WITH_DEV_AUTOMATION_TESTS
	S.Bus->DrainAudit();
#endif
	T.Audible=bAudible && !bHardMute;
	T.HardMute=bHardMute;
	T.Levels=Levels;
	T.PreviewRow=(bHardMute || bAudible) ? INDEX_NONE : PreviewRow;
	FlintEnvironment::Habitat(Bike.GetActorLocation()*.01,T);
	S.Publish(Bike,Bike.GetRide(),T);
	if (!IsValid(S.Voice.Get()))
	{
		if (!T.Audible && T.PreviewRow==INDEX_NONE) return;
		auto* Sound=NewObject<UFlintEnvironmentWave>(&Bike);
		Sound->Feed=S.Bus;
		Sound->NumChannels=2;
		Sound->SetSampleRate(48000);
		Sound->Duration=INDEFINITELY_LOOPING_DURATION;
		Sound->bLooping=true;
		Sound->bCanProcessAsync=true;
		Sound->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
		if (auto* Component=UGameplayStatics::CreateSound2D(&Bike,Sound))
		{
			S.Voice.Reset(Component);
			Component->Play();
		}
		else S.bDisabled=true;
	}
	if (!S.bReported && S.Bus->Active.load(std::memory_order_relaxed))
	{
		S.bReported=true;
		UE_LOG(LogTemp,Display,TEXT("FlintEnvironment active=1 river=%d stereo=1"),!S.Bus->River.IsEmpty());
	}
}
