#include "CGGameState.h"
#include "CheeseRiderPawn.h"

ACheeseRollGameState::ACheeseRollGameState()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ACheeseRollGameState::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bFinished)
	{
		return;
	}

	// Таймер идёт только после первого движения (порт GameManager._timerRunning).
	if (bFirstMoveNotified)
	{
		ElapsedTime += DeltaTime;
	}

	// Падение: центр сыра ниже порога FallZ (решение координатора: -150 см).
	if (PlayerPawn && PlayerPawn->GetActorLocation().Z < FallZ)
	{
		RequestRespawn(true);
	}
}

void ACheeseRollGameState::SetupRun(const TArray<FVector>& InRespawnPoints, int32 InTotalCheckpoints, float InTrackStartX, float InTrackEndX)
{
	RespawnPoints = InRespawnPoints;
	TotalCheckpoints = InTotalCheckpoints;
	TrackStartX = InTrackStartX;
	TrackEndX = InTrackEndX;
	GoalTotalDistanceCm = FMath::Max(0.f, TrackEndX - TrackStartX);
	GoalProgressedCm = 0.f;

	CurrentCheckpoint = 0;
	Falls = 0;
	bFinished = false;
	ElapsedTime = 0.f;
	bFirstMoveNotified = false;
}

void ACheeseRollGameState::SetPlayerPawn(APawn* InPawn)
{
	PlayerPawn = InPawn;
}

void ACheeseRollGameState::NotifyFirstMove()
{
	if (!bFinished)
	{
		bFirstMoveNotified = true;
	}
}

void ACheeseRollGameState::RegisterCheckpointReached(int32 Index)
{
	// Валидация как в Unity: индекс в диапазоне точек (1..N) и строго дальше текущего.
	if (Index < 1 || Index >= RespawnPoints.Num() || Index <= CurrentCheckpoint)
	{
		return;
	}

	CurrentCheckpoint = Index;
	bFirstMoveNotified = true;
	OnCheckpointReached.Broadcast(Index);
}

void ACheeseRollGameState::RequestRespawn(bool bFromFall)
{
	if (!PlayerPawn)
	{
		return;
	}

	if (bFromFall)
	{
		++Falls;
		OnFallHappened.Broadcast();
	}

	const FVector Pos = GetRespawnPosition(CurrentCheckpoint) + FVector(0.f, 0.f, RespawnLift);
	if (ACheeseRiderPawn* Rider = Cast<ACheeseRiderPawn>(PlayerPawn))
	{
		Rider->TeleportTo(Pos);
	}
	else
	{
		PlayerPawn->SetActorLocation(Pos);
	}
}

void ACheeseRollGameState::NotifyFinished()
{
	if (bFinished)
	{
		return;
	}

	bFinished = true;
	OnRunFinished.Broadcast();
}

void ACheeseRollGameState::UpdateGoalProgress(float PawnX)
{
	GoalProgressedCm = FMath::Clamp(PawnX - TrackStartX, 0.f, GoalTotalDistanceCm);
}

float ACheeseRollGameState::GetGoalProgress() const
{
	return GoalTotalDistanceCm > 0.f ? GoalProgressedCm / GoalTotalDistanceCm : 0.f;
}

FVector ACheeseRollGameState::GetRespawnPosition(int32 CheckpointIndex) const
{
	if (RespawnPoints.IsEmpty())
	{
		return FVector::ZeroVector;
	}

	const int32 Idx = FMath::Clamp(CheckpointIndex, 0, RespawnPoints.Num() - 1);
	return RespawnPoints[Idx];
}
