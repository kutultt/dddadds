#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DepthNode.generated.h"

class UStaticMeshComponent;

/** Authored anchors for the walking chapters. Mechanisms share a numbered circuit. */
UCLASS()
class ADepthNode : public AActor
{
	GENERATED_BODY()
public:
	ADepthNode();
	UPROPERTY(EditAnywhere, Category="Depths") FName Kind;
	UPROPERTY(EditAnywhere, Category="Depths") int32 Chapter = 1;
	UPROPERTY(EditAnywhere, Category="Depths") int32 Circuit = 0;
	UPROPERTY(EditAnywhere, Category="Depths") float Reach = 210.f;
	UPROPERTY(VisibleAnywhere, Category="Depths") TObjectPtr<UStaticMeshComponent> Model;
	bool bUsed = false;
	virtual void BeginPlay() override;
	FVector Contact() const;
	void Activate();
	void CloseGate();
	virtual void Tick(float Dt) override;
private:
	float Progress = 0.f;
};
