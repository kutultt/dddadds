#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "CheeseRollTypes.h"
#include "CGGameState.generated.h"

class APawn;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCheckpointReached, int32, Index);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRunFinished);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFallHappened);

/** Состояние забега: таймер, чекпоинты, падения, финиш, прогресс до цели (порт GameManager.cs). */
UCLASS()
class ACheeseRollGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ACheeseRollGameState();

	virtual void Tick(float DeltaTime) override;

	// --- Состояние (читает UI/HUD) ---
	float GetElapsedTime() const { return ElapsedTime; }
	int32 GetCurrentCheckpoint() const { return CurrentCheckpoint; }
	int32 GetTotalCheckpoints() const { return TotalCheckpoints; }
	int32 GetFalls() const { return Falls; }
	bool IsFinished() const { return bFinished; }
	/** Прогресс до финиша для HUD «как в Only Up»: 0..1 вдоль трассы. */
	float GetGoalProgress() const;
	float GetGoalDistanceMeters() const { return GoalTotalDistanceCm / 100.f; }
	float GetGoalProgressMeters() const { return GoalProgressedCm / 100.f; }

	// --- Управление (вызывает GameMode/триггеры/pawn) ---
	void SetupRun(const TArray<FVector>& InRespawnPoints, int32 InTotalCheckpoints, float InTrackStartX, float InTrackEndX);
	void NotifyFirstMove();
	void RegisterCheckpointReached(int32 Index);
	void RequestRespawn(bool bFromFall);
	void NotifyFinished();
	/** Вызывается pawn-ом каждый тик для прогресса цели. */
	void UpdateGoalProgress(float PawnX);

	/** Пион задаётся GameMode-ом; тик GameState проверяет падение по Z. */
	void SetPlayerPawn(APawn* InPawn);
	float GetFallZ() const { return FallZ; }

	const TArray<FVector>& GetRespawnPoints() const { return RespawnPoints; }
	FVector GetRespawnPosition(int32 CheckpointIndex) const;

	UPROPERTY(BlueprintAssignable)
	FOnCheckpointReached OnCheckpointReached;

	UPROPERTY(BlueprintAssignable)
	FOnRunFinished OnRunFinished;

	UPROPERTY(BlueprintAssignable)
	FOnFallHappened OnFallHappened;

protected:
	// Порог падения: ниже этой Z (см) считается «упал с трассы» (решение координатора).
	UPROPERTY(EditAnywhere, Category = "CheeseRoll")
	float FallZ = CheeseRollScale::FallZ;

	// Подъём над точкой респауна при телепорте.
	UPROPERTY(EditAnywhere, Category = "CheeseRoll")
	float RespawnLift = 100.f;

private:
	float ElapsedTime = 0.f;
	bool bFirstMoveNotified = false;   // таймер идёт после первого движения/чекпоинта (Unity _timerRunning)
	bool bFinished = false;
	int32 CurrentCheckpoint = 0;       // 0 = старт (Unity-семантика индекса точки респауна)
	int32 TotalCheckpoints = 0;
	int32 Falls = 0;

	TObjectPtr<APawn> PlayerPawn;
	TArray<FVector> RespawnPoints;
	float TrackStartX = CheeseRollScale::TrackStartX;
	float TrackEndX = CheeseRollScale::TrackEndX;
	float GoalTotalDistanceCm = 0.f;
	float GoalProgressedCm = 0.f;
};
