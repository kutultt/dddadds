#pragma once

#include "SalvageSet.h"
#include "BottomFinds.generated.h"

/** Optional memories, and a short-lived scent plume independent of the collectibles. */
UCLASS()
class ABottomFinds : public ASalvageSet
{
	GENERATED_BODY()
public:
	ABottomFinds();
	void Install(FVector Position, int32 Id);
	int32 Check(float Dt, FVector Pip, uint8 Mask);
	void Sniff(FVector From, FVector To);

private:
	struct FMemoryToken
	{
		TWeakObjectPtr<USceneComponent> Item;
		TWeakObjectPtr<USceneComponent> Spark;
		TWeakObjectPtr<class UPointLightComponent> Halo;
		FVector Position = FVector::ZeroVector;
		bool Hidden = false;
		bool Near = false;
	};
	FMemoryToken Memories[5];
	UPROPERTY() TObjectPtr<UMaterialInterface> Thin;
	UPROPERTY() TObjectPtr<UStaticMesh> Plane;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Puffs;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Motes;
	float Clock = 0.f;
	float Age = 2.f;
	FVector Nose = FVector::ZeroVector;
	FVector Reach = FVector::ZeroVector;
	FVector Across = FVector::ZeroVector;
	void Model(int32 Id, USceneComponent* Parent);
	UMaterialInstanceDynamic* MistMaterial(bool Marble);
	void Advance(float Dt);
};
