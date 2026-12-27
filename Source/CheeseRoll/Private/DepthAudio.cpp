#include "DepthAudio.h"
#include "CheeseRiderPawn.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

UDepthAudio::UDepthAudio()
{
	PrimaryComponentTick.bCanEverTick=true;
	PrimaryComponentTick.TickGroup=TG_PostPhysics;
}

void UDepthAudio::RattleCan(float Pitch)
{
	TinPhase=0.f;
	TinPitch=Pitch;
	TinRing=TinAttack=1.f;
	NextTick=3480;
}

void UDepthAudio::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Speaker) Speaker->Stop();
	Super::EndPlay(Reason);
}

void UDepthAudio::TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Tick)
{
	Super::TickComponent(Dt,Type,Tick);
	if (!Pip.IsValid()) Pip=Cast<ACheeseRiderPawn>(GetOwner());
	if (!Pip.IsValid() || !Pip->IsLocallyControlled() || !GetWorld()->AllowAudioPlayback()) return;
	constexpr int32 Rate=24000;
	if (!Wave)
	{
		Wave=NewObject<USoundWaveProcedural>(this);
		Wave->SetSampleRate(Rate);
		Wave->NumChannels=1;
		Wave->Duration=INDEFINITELY_LOOPING_DURATION;
		Wave->bLooping=false;
		Wave->SoundGroup=SOUNDGROUP_Effects;
		Last=Pip->GetActorLocation();
		UE_LOG(LogTemp,Display,TEXT("Depths procedural audio initialized"));
	}
	const int32 Chapter=Pip->GetChapter();
	const bool OnFoot=Pip->IsOnFoot() && Chapter!=5;
	const bool OnCable=Pip->IsTransported();
	const bool Underground=Chapter==3 || (Chapter==1 && Pip->GetActorLocation().X>30000);
	const bool Sliding=Pip->HasSlipped();
	const bool Contact=OnFoot ? Pip->GetStoryBeat()!=2 && !Pip->IsWalkingInAir() : Pip->IsGrounded() || Chapter==5;
	const FVector Here=Pip->GetActorLocation();
	const double Distance=FVector::Dist2D(Last,Here);
	Last=Here;
	const float Speed=Distance<125 ? FMath::Clamp(float(Distance)/FMath::Max(.0001f,Dt),0.f,1000.f) : 0.f;
	if (!bSlide && Sliding) Tremor=1.f;
	if (!bGround && Contact && !OnFoot) Tremor=.66f;
	if (bGround && !Contact && !OnFoot && !Sliding) Pop=1.f;
	bGround=Contact;
	bSlide=Sliding;
	const float Surface=Sliding ? .16f : Contact && !OnFoot ? Speed*.00025f : 0.f;
	const float Air=FMath::Min(1.f,float(FMath::Abs(Pip->GetVelocity().Z))*.00085f);
	// Keep 100 ms queued, never advance a procedural effect on a paused game frame.
	int32 Pending=FMath::Max(0,Rate/10-Wave->GetAvailableAudioByteCount()/2);
	if (Pending==0) return;
	TArray<int16,TInlineAllocator<2450>> PCM;
	PCM.SetNumUninitialized(Pending);
	for (int32 I=0; I<Pending; ++I)
	{
		const float N=2.f*Noise.FRand()-1.f;
		Low+=(N-Low)*.016f;
		Mid+=(N-Mid)*.29f;
		Wind+=(Air-Wind)*.00068f;
		Wheel+=(Surface-Wheel)*.003f;
		float Out=(Wind*.28f+.037f)*Low;
		Out+=Wheel*(1.4f*Low+.21f*Mid);
		if (OnFoot && Contact)
		{
			Step+=Speed/(Rate*(26.f+Speed*.11f));
			if (Step>=1.f) { Step-=1.f; Beat=1.f; }
		}
		Out+=Beat*(.172f*Mid+.21f*Low);
		Beat*=.99835f;
		// Two rim contacts. The high partials die before the hollow body resonance.
		if (NextTick>0 && --NextTick==0)
		{
			TinAttack=.48f;
			TinRing=.61f;
		}
		if (TinRing>.0001f)
		{
			TinPhase+=.179f*TinPitch;
			Out+=TinRing*(.105f*FMath::Sin(TinPhase)+.058f*FMath::Sin(TinPhase*1.694f));
			Out+=TinAttack*(.126f*FMath::Sin(TinPhase*4.31f)+.14f*Mid);
			TinRing*=.99951f;
			TinAttack*=.9976f;
		}
		if (Strike>.001f)
		{
			PanPhase+=.061f;
			Out+=Strike*(.086f*FMath::Sin(PanPhase)+.033f*FMath::Sin(PanPhase*2.711f)+.14f*Mid);
			Strike*=.99892f;
		}
		if (Switch>.001f) { Out+=Switch*(.2f*N+.15f*Mid); Switch*=.993f; }
		Cable+=((OnCable?1.f:0.f)-Cable)*.001f;
		if (Cable>.001f)
		{
			Roller+=.0155f+.0007f*Low;
			Out+=Cable*(.23f*Low+.023f*FMath::Sin(Roller)+.08f*Mid*FMath::Pow(FMath::Max(0.f,FMath::Sin(Roller*.062f)),12.f));
		}
		ImpactPhase+=.023f+Tremor*.015f;
		Out+=Tremor*(Low*.4f+Mid*.12f+.096f*FMath::Sin(ImpactPhase));
		Tremor*=.99936f;
		Out+=Pop*(.07f*Mid+.29f*Low);
		Pop*=.9993f;
		Out+=Latch*(.29f*Mid+.68f*Low)*(.53f+.47f*FMath::Sin(131.f*Latch));
		Latch*=.99991f;
		if (ImpactPhase>2.f*PI) ImpactPhase-=2.f*PI;
		Out+=Echo[Head]*(Underground?.42f:.15f);
		Echo[Head]=Out;
		Head=(Head+1)%UE_ARRAY_COUNT(Echo);
		PCM[I]=int16(FMath::Clamp(Out,-.91f,.91f)*32767.f);
	}
	Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),Pending*2);
	if (!Speaker) Speaker=UGameplayStatics::SpawnSound2D(this,Wave,.78f,1.f,0.f,nullptr,false,false);
}
