// Copyright CheeseRoll. All Rights Reserved.

#include "CGGameMode.h"
#include "CGGameState.h"
#include "CGPlayerController.h"
#include "CGCameraRig.h"
#include "CheeseRiderPawn.h"
#include "UI/CheeseRollProfile.h"
#include "Engine/World.h"

ACGGameMode::ACGGameMode()
{
	GameStateClass = ACheeseRollGameState::StaticClass();
	PlayerControllerClass = ACheeseRollPlayerController::StaticClass();
	DefaultPawnClass = ACheeseRiderPawn::StaticClass();
}

FVector ACGGameMode::GetPlayerSpawnPosition()
{
	// mapping.md раздел 5: PlayerSpawn = центр сыра над стартовой доской
	// (верх доски z=8 + R=70 + запас ≈1).
	return FVector(CheeseRollScale::TrackStartX, 0.f, 79.f);
}

void ACGGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	if (ACheeseRollGameState* GS = GetGameState<ACheeseRollGameState>())
	{
		// Точки респауна из mapping.md раздел 5 (UE см):
		// 0 — старт (доска), 1..3 — чекпоинты вдоль трассы.
		const TArray<FVector> RespawnPoints = {
			FVector(-460.f, 0.f, 8.f),
			FVector(-140.f, 0.f, 0.f),
			FVector(320.f, 0.f, 0.f),
			FVector(392.f, 0.f, 0.f)
		};

		GS->SetupRun(RespawnPoints, /*InTotalCheckpoints=*/3,
			CheeseRollScale::TrackStartX, CheeseRollScale::TrackEndX);
	}
}

void ACGGameMode::RestartPlayer(AController* NewPlayer)
{
	// Если на уровне нет PlayerStart — спавним над стартовой доской сами.
	if (NewPlayer && !NewPlayer->GetPawn() && FindPlayerStart(NewPlayer) == nullptr)
	{
		RestartPlayerAtTransform(NewPlayer,
			FTransform(FRotator::ZeroRotator, GetPlayerSpawnPosition()));
		return;
	}

	Super::RestartPlayer(NewPlayer);
}

void ACGGameMode::PostLogin(APlayerController* NewPlayer)
{
	// Super спавнит и possessions пиона (HandleStartingNewPlayer → RestartPlayer).
	Super::PostLogin(NewPlayer);

	if (!NewPlayer)
	{
		return;
	}

	// Профиль игрока (биндинги/графика/скины): контроллер уже загрузил свой в BeginPlay,
	// но ApplyProfile ещё раз применяет его к только что заспавненному пиону.
	if (ACheeseRollPlayerController* CGPC = Cast<ACheeseRollPlayerController>(NewPlayer))
	{
		if (!CGPC->GetProfile())
		{
			CGPC->ApplyProfile(UCheeseRollProfile::LoadOrCreate());
		}
		else
		{
			CGPC->ApplyProfile(CGPC->GetProfile());
		}
	}

	// Камера: спавним риг один раз и делаем его view target-ом контроллера.
	UWorld* World = GetWorld();
	if (World)
	{
		if (!CameraRig)
		{
			CameraRig = World->SpawnActor<ACameraRig>(ACameraRig::StaticClass());
		}
		if (CameraRig)
		{
			CameraRig->SetTarget(NewPlayer->GetPawn());
			NewPlayer->SetViewTarget(CameraRig);
		}
	}

	// GameState: регистрируем пиона (тикет проверяет падение по FallZ).
	if (ACheeseRollGameState* GS = GetGameState<ACheeseRollGameState>())
	{
		GS->SetPlayerPawn(NewPlayer->GetPawn());
	}
}
