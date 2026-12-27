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

	if (PlayerPawn && PlayerPawn->GetActorLocation().Z < StartPoint.Z - 700.f)
	{
		RequestRespawn(true);
	}
}

void ACheeseRollGameState::SetupRun(const FVector& Start, bool bInSpiral, bool bInScrapyard, const FVector& Finish)
{
	StartPoint = Start;
	bSpiral = bInSpiral;
	bScrapyard = bInScrapyard;
	StartAxis = ProgressAxis(Start);
	GoalTotalDistanceCm = FMath::Max(0.f, ProgressAxis(Finish) - StartAxis);
	GoalProgressedCm = BestHeightCm = ElapsedTime = 0.f;
	Falls = 0;
	bFinished = bFirstMoveNotified = false;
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

void ACheeseRollGameState::RecordFall()
{
	if (bFinished) return;
	++Falls;
	OnFallHappened.Broadcast();
}

void ACheeseRollGameState::RequestRespawn(bool bFromFall)
{
	if (!PlayerPawn || bFinished) return;
	if (bFromFall) RecordFall();
	if (auto* Rider = Cast<ACheeseRiderPawn>(PlayerPawn)) Rider->TeleportTo(StartPoint);
}

void ACheeseRollGameState::NotifyFinished()
{
	if (bFinished)
	{
		return;
	}

	bFinished = true;
	GoalProgressedCm = GoalTotalDistanceCm;
	BestHeightCm = FMath::Max(BestHeightCm, GoalTotalDistanceCm);
	OnRunFinished.Broadcast();
}

FRotator ACheeseRollGameState::GetRouteFrame(const FVector& Pos) const
{
	// The tower axis is the world Z axis. The start is on the negative Y radius.
	return bSpiral ? FVector(-Pos.Y, Pos.X, 0.).Rotation() : FRotator::ZeroRotator;
}

void ACheeseRollGameState::UpdateGoalProgress(const FVector& Pos)
{
	if (bFinished) return;
	GoalProgressedCm = FMath::Max(0.f, ProgressAxis(Pos) - StartAxis);
	BestHeightCm = FMath::Max(BestHeightCm, GoalProgressedCm);
}

float ACheeseRollGameState::GetGoalProgress() const
{
	return GoalTotalDistanceCm > 0.f ? FMath::Min(1.f, GoalProgressedCm / GoalTotalDistanceCm) : 0.f;
}

void ACheeseRollGameState::RestoreRun(int32 NumFalls, float Time, float PeakM)
{
	Falls=NumFalls;
	ElapsedTime=Time;
	bFirstMoveNotified=Time>0.f;
	BestHeightCm=PeakM*100.f;
}
