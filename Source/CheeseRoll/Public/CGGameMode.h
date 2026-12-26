// Copyright CheeseRoll. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CGGameMode.generated.h"

class ACameraRig;

/**
 * Игровой режим (порт GameBootstrap.cs runtime-части, mapping.md раздел 3).
 *
 * - InitGame: настройка забега (точки респауна из mapping.md раздел 5).
 * - RestartPlayer: спавн пиона; если на уровне нет PlayerStart — спавн над
 *   стартовой доской (-460, 0, 79).
 * - PostLogin: possession пиона, камера-риг как view target, профиль игрока.
 */
UCLASS()
class ACGGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACGGameMode();

protected:
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void RestartPlayer(AController* NewPlayer) override;

private:
	/** Позиция спавна пиона: центр сыра над стартовой доской (mapping.md раздел 5). */
	static FVector GetPlayerSpawnPosition();

	UPROPERTY()
	TObjectPtr<ACameraRig> CameraRig;
};
