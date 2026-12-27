#pragma once

#include "SalvageSet.h"
#include "BottomLife.generated.h"

class ACheeseRiderPawn;
class UPointLightComponent;
class UMaterialInstanceDynamic;

/** Scenery on the bottom. The pawn advances it only during the walking chapter. */
UCLASS()
class ABottomLife : public ASalvageSet
{
	GENERATED_BODY()
public:
	void Install(FVector Origin, float Yaw, int32 Mode);
	void Update(float Dt, ACheeseRiderPawn* Pip);

private:
	// Parts are registered scene components owned by this actor.
	struct FProp
	{
		TWeakObjectPtr<USceneComponent> Pivot;
		FVector Home = FVector::ZeroVector;
		FVector Delta = FVector::ZeroVector;
		float Age = -1.f;
		float Heading = 0.f;
	};
	struct FBeetle : FProp
	{
		TWeakObjectPtr<USceneComponent> Legs[2];
		float Turn = 0.f;
	};
	struct FFixture
	{
		TWeakObjectPtr<UPointLightComponent> Light;
		TWeakObjectPtr<UMaterialInstanceDynamic> Glass;
		FVector Base = FVector::ZeroVector;
		float Age = -1.f;
	};
	TArray<FProp> Tins;
	TArray<FBeetle> Bugs;
	TArray<FFixture> Fixtures;
	void AddTin(FVector At, float Heading, bool Red);
	void AddBeetle(FVector At, float Heading, int32 Index);
	void AddLamp(FVector At);
	FVector ClearPath(FVector Start, FVector Delta, float Radius) const;
};
