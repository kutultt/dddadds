// Copyright CheeseRoll. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CheeseRollUIManager.generated.h"

class ACheeseRiderPawn;
class ACheeseRollGameState;
class ACheeseRollPlayerController;
class SCheeseRollHUD;
class SCheeseRollMainMenu;
class SCheeseRollSettingsMenu;
class SCheeseRollSkinsMenu;
class SWidget;
class UCheeseRollProfile;
class UGameViewportClient;
struct FKeyEvent;
class FReply;
enum class ECheeseRollMainMenuEvent : uint8;

/** Профиль живёт до закрытия игры. Привязки и виджеты принадлежат одному миру. */
UCLASS()
class UCheeseRollUIManager : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	bool HasSkin(int32 Index) const;
	void UnlockSkin(int32 Index);

private:
	enum class EState : uint8 { MainMenu, Playing, PausedMenu, Settings, Skins, WinScreen };

	bool HandleTick(float DeltaTime);
	void CheckWorld();
	void DetachWorld();
	void HandleWorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources);
	void CreateWidgets();
	void SetState(EState NewState);
	void BackToOrigin();
	void RestartRun(EState NextState);
	void HandleMenuEvent(ECheeseRollMainMenuEvent Event);
	FReply HandleUnhandledKey(const FKeyEvent& KeyEvent);
	void HandleProfileChanged();
	void RefreshLabels();

	UFUNCTION()
	void HandlePause();
	UFUNCTION()
	void HandleFall();
	UFUNCTION()
	void HandleFinished();

	UPROPERTY(Transient)
	TObjectPtr<UCheeseRollProfile> Profile;

	TWeakObjectPtr<UWorld> BoundWorld;
	TWeakObjectPtr<ACheeseRollPlayerController> Controller;
	TWeakObjectPtr<ACheeseRollGameState> GameState;
	TWeakObjectPtr<UGameViewportClient> Viewport;
	TWeakObjectPtr<ACheeseRiderPawn> PlayerPawn;

	TSharedPtr<SCheeseRollHUD> HUD;
	TSharedPtr<SCheeseRollMainMenu> MainMenu;
	TSharedPtr<SCheeseRollSettingsMenu> SettingsMenu;
	TSharedPtr<SCheeseRollSkinsMenu> SkinsMenu;
	TSharedPtr<SWidget> MenuRoot;

	FTSTicker::FDelegateHandle TickHandle;
	FDelegateHandle CleanupHandle;
	float UntilWorldCheck = 0.f;
	EState State = EState::MainMenu;
	EState PrevStateBeforeSubscreen = EState::MainMenu;
	TOptional<EState> AfterRestart;
};
