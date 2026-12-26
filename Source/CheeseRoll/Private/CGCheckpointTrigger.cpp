// Copyright CheeseRoll. All Rights Reserved.

#include "CGCheckpointTrigger.h"
#include "CGGameState.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

ACGCheckpointTrigger::ACGCheckpointTrigger()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	RootComponent = Box;
	Box->SetBoxExtent(FVector(18000.f, 58000.f, 25000.f)); // x100: 360 x 1160 x 500
	Box->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Box->SetGenerateOverlapEvents(true);
}

void ACGCheckpointTrigger::BeginPlay()
{
	Super::BeginPlay();
	Box->OnComponentBeginOverlap.AddDynamic(this, &ACGCheckpointTrigger::OnOverlap);
}

void ACGCheckpointTrigger::OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	bool bFromSweep, const FHitResult& SweepResult)
{
	// Пион — ACheeseRiderPawn : APawn (НЕ ACharacter); мышь — AActor и игнорируется.
	if (!OtherActor || !OtherActor->IsA<APawn>())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (ACheeseRollGameState* GS = World->GetGameState<ACheeseRollGameState>())
		{
			if (IsFinish)
			{
				GS->NotifyFinished();
			}
			else
			{
				GS->RegisterCheckpointReached(CheckpointIndex);
			}
		}
	}
}
