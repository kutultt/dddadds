#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DepthAudio.generated.h"

class UAudioComponent;
class USoundWaveProcedural;

/** Short PCM blocks let the wheel texture and room tone follow motion continuously. */
UCLASS()
class UDepthAudio : public UActorComponent
{
	GENERATED_BODY()
public:
	UDepthAudio();
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Tick) override;
	void TurnValve() { Latch=1.f; }
	void LandOnMetal() { Strike=1.f; PanPhase=0.f; }
	void ClickSwitch() { Switch=.7f; }
	void RattleCan(float Pitch);
private:
	UPROPERTY() TObjectPtr<USoundWaveProcedural> Wave;
	UPROPERTY() TObjectPtr<UAudioComponent> Speaker;
	TWeakObjectPtr<class ACheeseRiderPawn> Pip;
	FRandomStream Noise{8745};
	float Strike=0, PanPhase=0, Switch=0, Cable=0, Roller=0;
	float Low=0, Mid=0, Wind=0, Wheel=0, Step=0, ImpactPhase=0;
	float Tremor=0, Latch=0, Beat=0, Pop=0;
	float TinPhase=0.f, TinPitch=1.f, TinRing=0.f, TinAttack=0.f;
	int32 NextTick=0;
	float Echo[4051]={};
	int32 Head=0;
	bool bGround=false, bSlide=false;
	FVector Last=FVector::ZeroVector;
};
