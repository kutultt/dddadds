#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SalvageSet.generated.h"

// Local-space props. Only explicit guards block the walking sweep.
UCLASS()
class ASalvageSet : public AActor
{
	GENERATED_BODY()
public:
	ASalvageSet();
protected:
	USceneComponent* Group(FVector At);
	UStaticMeshComponent* Piece(int32 Shape,FVector At,FVector Size,uint32 Color,
		FRotator Rot=FRotator::ZeroRotator,float Glow=.05f,USceneComponent* Parent=nullptr);
	class UPointLightComponent* Lamp(FVector At,uint32 Color,float Power,float Radius);
	void Guard(FVector At,FVector Size);
	UPROPERTY() TObjectPtr<class UMaterialInterface> Paint;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Shapes;
	UPROPERTY() TMap<uint64,TObjectPtr<class UMaterialInstanceDynamic>> Palette;
};