#pragma once
#include "SalvageSet.h"
#include "GlowScout.generated.h"

/** Follows the shoulder; on command the insect scouts the next bend and returns. */
UCLASS()
class AGlowScout : public ASalvageSet
{
	GENERATED_BODY()
public:
	virtual void BeginPlay() override;
	void Follow(float Dt,FVector Pivot,float Yaw);
	void Fly(FVector Origin,FVector Destination);
	bool Away() const { return Flight<3.8f; }
private:
	UPROPERTY() TObjectPtr<class UPointLightComponent> Glow;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Wings;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Sparks;
	FVector Goal=FVector::ZeroVector;
	float Age=0.f;
	float Flight=10.f;
};