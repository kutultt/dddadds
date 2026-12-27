// Copyright CheeseRoll. All Rights Reserved.

#include "CGGameMode.h"
#include "CGGameState.h"
#include "CGCheckpointTrigger.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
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

void ACGGameMode::InitGameState()
{
	Super::InitGameState();
	// The map owns all positions. InitGame runs before the GameState exists.
	FVector Start(0, 0, CheeseRollScale::WheelRadius + 2.f);
	bool bSpiral = false;
	bool bScrapyard = false;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		Start = It->GetActorLocation();
		bSpiral = It->ActorHasTag(TEXT("SpiralStart"));
		bScrapyard = It->ActorHasTag(TEXT("PitStart"));
		break;
	}
	FVector Finish = Start;
	for (TActorIterator<ACGCheckpointTrigger> It(GetWorld()); It; ++It)
	{
		if (It->IsFinish)
		{
			Finish = It->GetActorLocation() + It->RespawnOffset;
		}
	}
	GetGameState<ACheeseRollGameState>()->SetupRun(Start, bSpiral, bScrapyard, Finish);
}

void ACGGameMode::RestartPlayer(AController* NewPlayer)
{
	if (!NewPlayer) return;
	ACheeseRollGameState* GS = GetGameState<ACheeseRollGameState>();
	const FVector Start = GS->GetStart();
	RestartPlayerAtTransform(NewPlayer, FTransform(FRotator::ZeroRotator, Start));
	GS->SetPlayerPawn(NewPlayer->GetPawn());
	if (CameraRig)
	{
		CameraRig->SetTarget(NewPlayer->GetPawn());
		if (APlayerController* PC = Cast<APlayerController>(NewPlayer)) PC->SetViewTarget(CameraRig);
	}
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

}
