#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "CheeseRollTypes.h"
#include "CGGameState.generated.h"

class APawn;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRunFinished);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFallHappened);

/** Состояние забега: таймер, высота, падения, финиш, прогресс до цели (порт GameManager.cs). */
UCLASS()
class ACheeseRollGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ACheeseRollGameState();

	virtual void Tick(float DeltaTime) override;

	// --- Состояние (читает UI/HUD) ---
	float GetElapsedTime() const { return ElapsedTime; }
	float GetBestHeightMeters() const { return BestHeightCm / 100.f; }
	bool IsScrapyard() const { return bScrapyard; }
	const FVector& GetStart() const { return StartPoint; }
	void RecordFall();
	void RestoreRun(int32 NumFalls, float Time, float PeakM);
	int32 GetFalls() const { return Falls; }
	bool IsFinished() const { return bFinished; }
	/** Прогресс до финиша для HUD «как в Only Up»: 0..1 вдоль трассы. */
	float GetGoalProgress() const;
	bool IsSpiral() const { return bSpiral; }
	FRotator GetRouteFrame(const FVector& Pos) const;
	float ProgressAxis(const FVector& Pos) const { return bSpiral ? Pos.Z : Pos.X; }
	float GetRouteFraction(const FVector& Pos) const
	{
		return GoalTotalDistanceCm > 0.f ? FMath::Clamp((ProgressAxis(Pos) - StartAxis) / GoalTotalDistanceCm, 0.f, 1.f) : 0.f;
	}
	float GetGoalDistanceMeters() const { return GoalTotalDistanceCm / 100.f; }
	float GetGoalProgressMeters() const { return GoalProgressedCm / 100.f; }

	// --- Управление (вызывает GameMode/триггеры/pawn) ---
	void SetupRun(const FVector& Start, bool bInSpiral, bool bInScrapyard, const FVector& Finish);
	void NotifyFirstMove();
	void RequestRespawn(bool bFromFall);
	void NotifyFinished();
	void StopClock() { bFirstMoveNotified=false; }
	/** Вызывается pawn-ом каждый тик для прогресса цели. */
	void UpdateGoalProgress(const FVector& Pos);

	/** Пион задаётся GameMode-ом; тик GameState проверяет падение по Z. */
	void SetPlayerPawn(APawn* InPawn);

	UPROPERTY(BlueprintAssignable)
	FOnRunFinished OnRunFinished;

	UPROPERTY(BlueprintAssignable)
	FOnFallHappened OnFallHappened;

private:
	float ElapsedTime = 0.f;
	bool bFirstMoveNotified = false;   // таймер идёт после первого движения (Unity _timerRunning)
	bool bFinished = false;
	float BestHeightCm = 0.f;
	bool bScrapyard = false;
	int32 Falls = 0;

	UPROPERTY()
	TObjectPtr<APawn> PlayerPawn;
	FVector StartPoint = FVector::ZeroVector;
	float StartAxis = 0.f;
	bool bSpiral = false;
	float GoalTotalDistanceCm = 0.f;
	float GoalProgressedCm = 0.f;
};
