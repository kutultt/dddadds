// Copyright CheeseRoll. All Rights Reserved.

#include "UI/CheeseRollUIManager.h"

#include "CGGameState.h"
#include "CGCameraRig.h"
#include "CGPlayerController.h"
#include "CheeseRiderPawn.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Layout/Children.h"
#include "UI/CheeseRollLocalization.h"
#include "UI/CheeseRollProfile.h"
#include "UI/SCheeseRollHUD.h"
#include "UI/SCheeseRollMainMenu.h"
#include "UI/SCheeseRollSettingsMenu.h"
#include "UI/SCheeseRollSkinsMenu.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SViewport.h"

namespace CheeseRollUI
{
	// Обходим дерево только при открытии экрана. Скрытые карточки и вкладки пропускаем.
	TSharedPtr<SWidget> FindFirstButton(const TSharedRef<SWidget>& Root)
	{
		if (!Root->GetVisibility().IsVisible() || !Root->IsEnabled())
		{
			return nullptr;
		}
		if (Root->SupportsKeyboardFocus() && Root->GetType() == TEXT("SButton"))
		{
			return Root;
		}
		if (FChildren* Children = Root->GetChildren())
		{
			for (int32 Index = 0; Index < Children->Num(); ++Index)
			{
				if (TSharedPtr<SWidget> Button = FindFirstButton(Children->GetChildAt(Index)))
				{
					return Button;
				}
			}
		}
		return nullptr;
	}
}

// Готовые SCompoundWidget сами не принимают фокус. Общий корень отдаёт его
// первой доступной кнопке и перехватывает переназначение до навигации Slate.
class SCheeseRollMenuRoot final : public SCompoundWidget
{
	SLATE_DECLARE_WIDGET(SCheeseRollMenuRoot, SCompoundWidget)
public:
	SLATE_BEGIN_ARGS(SCheeseRollMenuRoot) {}
		SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_EVENT(FOnKeyEvent, RouteKey)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		RouteKey = InArgs._RouteKey;
		ChildSlot[InArgs._Content.Widget];
	}

	virtual bool SupportsKeyboardFocus() const override { return true; }

	virtual FReply OnFocusReceived(const FGeometry&, const FFocusEvent&) override
	{
		if (const TSharedPtr<SWidget> First = CheeseRollUI::FindFirstButton(ChildSlot.GetWidget()))
		{
			return FReply::Handled().SetUserFocus(First.ToSharedRef(), EFocusCause::Navigation);
		}
		return FReply::Handled();
	}

	virtual FReply OnPreviewKeyDown(const FGeometry&, const FKeyEvent& KeyEvent) override
	{
		return RouteKey.IsBound() ? RouteKey.Execute(KeyEvent) : FReply::Unhandled();
	}

	virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override
	{
		// Щелчок в пустой области меню не должен возвращать управление вьюпорту.
		return FReply::Handled();
	}

private:
	FOnKeyEvent RouteKey;
};

SLATE_IMPLEMENT_WIDGET(SCheeseRollMenuRoot)
void SCheeseRollMenuRoot::PrivateRegisterAttributes(FSlateAttributeInitializer&) {}

void UCheeseRollUIManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (IsRunningDedicatedServer() || IsRunningCommandlet())
	{
		return;
	}

	Profile = UCheeseRollProfile::LoadOrCreate();
	FCheeseRollLocalization::SetLanguage(Profile->Language);
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetUnhandledKeyDownEventHandler(
			FOnKeyEvent::CreateUObject(this, &ThisClass::HandleUnhandledKey));
	}

	CleanupHandle = FWorldDelegates::OnWorldCleanup.AddUObject(this, &ThisClass::HandleWorldCleanup);
	FTickerDelegate TickDelegate;
	TickDelegate.BindUObject(this, &ThisClass::HandleTick);
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(TickDelegate, 0.f);
}

void UCheeseRollUIManager::Deinitialize()
{
	if (TickHandle.IsValid())
	{
		FTSTicker::RemoveTicker(TickHandle);
		TickHandle.Reset();
	}
	if (CleanupHandle.IsValid())
	{
		FWorldDelegates::OnWorldCleanup.Remove(CleanupHandle);
		CleanupHandle.Reset();
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().SetUnhandledKeyDownEventHandler(FOnKeyEvent());
		}
	}
	DetachWorld();
	AfterRestart.Reset();
	Profile = nullptr;
	Super::Deinitialize();
}

bool UCheeseRollUIManager::HandleTick(float DeltaTime)
{
	// Один тикер, два периода. Проверка мира не ограничивает частоту отрисовки заряда.
	UntilWorldCheck -= DeltaTime;
	if (UntilWorldCheck <= 0.f)
	{
		UntilWorldCheck = 0.25f;
		CheckWorld();
	}
	if (HUD.IsValid())
	{
		HUD->Update(DeltaTime);
	}
	return true;
}

void UCheeseRollUIManager::CheckWorld()
{
	UWorld* World = GetGameInstance()->GetWorld();
	ACheeseRollPlayerController* PC = World ? World->GetFirstPlayerController<ACheeseRollPlayerController>() : nullptr;
	ACheeseRollGameState* GS = World ? World->GetGameState<ACheeseRollGameState>() : nullptr;
	UGameViewportClient* Client = World ? World->GetGameViewport() : nullptr;
	if (!IsValid(World) || !IsValid(PC) || !IsValid(GS) || !IsValid(Client) ||
		!PC->HasActorBegunPlay() || !PC->IsLocalController() || !FSlateApplication::IsInitialized() ||
		!Client->GetGameViewportWidget().IsValid())
	{
		if (HUD.IsValid())
		{
			DetachWorld();
		}
		return;
	}

	ACheeseRiderPawn* Rider = PC->GetPawn<ACheeseRiderPawn>();
	if (HUD.IsValid() && BoundWorld.Get() == World && Controller.Get() == PC &&
		GameState.Get() == GS && Viewport.Get() == Client)
	{
		if (PlayerPawn.Get() != Rider)
		{
			PlayerPawn = Rider;
			HUD->SetPlayerPawn(Rider);
			if (Rider)
			{
				PC->ApplyProfile(Profile.Get());
			}
		}
		return;
	}

	DetachWorld();
	BoundWorld = World;
	Controller = PC;
	GameState = GS;
	Viewport = Client;
	PlayerPawn = Rider;
	PC->OnPauseToggleRequested.AddDynamic(this, &ThisClass::HandlePause);
	GS->OnRunFinished.AddDynamic(this, &ThisClass::HandleFinished);
	GS->OnFallHappened.AddDynamic(this, &ThisClass::HandleFall);

	CreateWidgets();
	PC->ApplyProfile(Profile.Get());

	// RestartLevel начинает переход асинхронно. Только новый мир получает выбранный режим.
	const EState Initial = AfterRestart.Get(EState::MainMenu);
	AfterRestart.Reset();
	PrevStateBeforeSubscreen = EState::MainMenu;
	SetState(GS->IsFinished() ? EState::WinScreen : Initial);
}

void UCheeseRollUIManager::CreateWidgets()
{
	FOnCheeseRollMainMenuEvent MenuEvents;
	MenuEvents.AddUObject(this, &ThisClass::HandleMenuEvent);
	const FSimpleDelegate Changed = FSimpleDelegate::CreateUObject(this, &ThisClass::HandleProfileChanged);
	const FSimpleDelegate Back = FSimpleDelegate::CreateUObject(this, &ThisClass::BackToOrigin);

	HUD = SNew(SCheeseRollHUD)
		.GameState(GameState)
		.OnPlayAgain(FSimpleDelegate::CreateUObject(this, &ThisClass::RestartRun, EState::Playing))
		.OnMainMenu(FSimpleDelegate::CreateUObject(this, &ThisClass::RestartRun, EState::MainMenu));
	HUD->SetPlayerPawn(PlayerPawn.Get());
	MainMenu = SNew(SCheeseRollMainMenu).OnEvent(MenuEvents);
	SettingsMenu = SNew(SCheeseRollSettingsMenu).OnChanged(Changed).OnBack(Back);
	SettingsMenu->SetProfile(Profile.Get());
	SkinsMenu = SNew(SCheeseRollSkinsMenu).OnChanged(Changed).OnBack(Back);
	SkinsMenu->SetProfile(Profile.Get());
	SettingsMenu->RefreshLocalizedText();

	MenuRoot = SNew(SCheeseRollMenuRoot)
		.RouteKey(FOnKeyEvent::CreateUObject(this, &ThisClass::HandleUnhandledKey))
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[MainMenu.ToSharedRef()]
			+ SOverlay::Slot()[SettingsMenu.ToSharedRef()]
			+ SOverlay::Slot()[SkinsMenu.ToSharedRef()]
		];

	Viewport->AddViewportWidgetContent(HUD.ToSharedRef(), 0);
	Viewport->AddViewportWidgetContent(MenuRoot.ToSharedRef(), 10);
}

void UCheeseRollUIManager::HandleWorldCleanup(UWorld* World, bool, bool)
{
	if (BoundWorld.Get() == World)
	{
		DetachWorld();
		UntilWorldCheck = 0.f;
	}
}

void UCheeseRollUIManager::DetachWorld()
{
	if (ACheeseRollPlayerController* PC = Controller.Get())
	{
		PC->OnPauseToggleRequested.RemoveDynamic(this, &ThisClass::HandlePause);
	}
	if (ACheeseRollGameState* GS = GameState.Get())
	{
		GS->OnRunFinished.RemoveDynamic(this, &ThisClass::HandleFinished);
		GS->OnFallHappened.RemoveDynamic(this, &ThisClass::HandleFall);
	}
	if (UGameViewportClient* Client = Viewport.Get())
	{
		if (MenuRoot.IsValid())
		{
			Client->RemoveViewportWidgetContent(MenuRoot.ToSharedRef());
		}
		if (HUD.IsValid())
		{
			Client->RemoveViewportWidgetContent(HUD.ToSharedRef());
		}
	}
	MenuRoot.Reset();
	MainMenu.Reset();
	SettingsMenu.Reset();
	SkinsMenu.Reset();
	HUD.Reset();
	PlayerPawn.Reset();
	Controller.Reset();
	GameState.Reset();
	Viewport.Reset();
	BoundWorld.Reset();
}

void UCheeseRollUIManager::SetState(EState NewState)
{
	ACheeseRollPlayerController* PC = Controller.Get();
	if (!PC || !HUD.IsValid() || !FSlateApplication::IsInitialized())
	{
		return;
	}

	const bool bSubscreen = NewState == EState::Settings || NewState == EState::Skins;
	if (bSubscreen && (State == EState::MainMenu || State == EState::PausedMenu))
	{
		PrevStateBeforeSubscreen = State;
	}
	State = NewState;
	if (ACameraRig* Camera = Cast<ACameraRig>(PC->GetViewTarget()))
	{
		Camera->SetPortrait(State == EState::MainMenu ||
			(bSubscreen && PrevStateBeforeSubscreen == EState::MainMenu));
	}
	const bool bPlaying = State == EState::Playing;
	if (bPlaying && PlayerPawn.IsValid()) PlayerPawn->BeginAdventure();
	const bool bWin = State == EState::WinScreen;
	const bool bMain = State == EState::MainMenu || State == EState::PausedMenu;
	const bool bShowHUD = bPlaying || State == EState::PausedMenu ||
		(bSubscreen && PrevStateBeforeSubscreen == EState::PausedMenu);

	// Freeze physics and the balance timer while the pause menu or its settings are open.
	UGameplayStatics::SetGamePaused(PC, bShowHUD && !bPlaying);
	MainMenu->FoundCount=PlayerPawn.IsValid()?PlayerPawn->GetMemoryCount():0;
	MainMenu->SetPauseMode(State == EState::PausedMenu);
	MainMenu->SetVisibility(bMain ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
	SettingsMenu->SetVisibility(State == EState::Settings ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
	SkinsMenu->SetVisibility(State == EState::Skins ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
	MenuRoot->SetVisibility(bMain || bSubscreen ? EVisibility::Visible : EVisibility::Collapsed);
	if (State == EState::Skins)
	{
		// За время забега игрок мог найти новые скины.
		SkinsMenu->RefreshLocalizedText();
	}

	if (bWin)
	{
		HUD->ShowWinScreen();
	}
	else
	{
		HUD->HideWinScreen();
		if (!bShowHUD)
		{
			HUD->SetVisibility(EVisibility::Collapsed);
		}
	}

	FSlateApplication& Slate = FSlateApplication::Get();
	PC->SetShowMouseCursor(!bPlaying);
	if (bPlaying)
	{
		PC->EnableInput(PC);
		PC->SetInputMode(FInputModeGameOnly());
		Slate.SetUserFocusToGameViewport(0, EFocusCause::SetDirectly);
	}
	else
	{
		PC->FlushPressedKeys();
		PC->DisableInput(PC);
		const TSharedPtr<SWidget> FocusTarget = bWin ? CheeseRollUI::FindFirstButton(HUD.ToSharedRef()) : MenuRoot;
		PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(FocusTarget));
		Slate.SetUserFocus(0, FocusTarget, EFocusCause::SetDirectly);
	}
}

void UCheeseRollUIManager::HandleMenuEvent(ECheeseRollMainMenuEvent Event)
{
	switch (Event)
	{
	case ECheeseRollMainMenuEvent::Play:
		SetState(EState::Playing);
		break;
	case ECheeseRollMainMenuEvent::Resume:
		if (State==EState::MainMenu && PlayerPawn.IsValid())
		{
			PlayerPawn->BeginAdventure(true);
			SetState(EState::Playing);
		}
		break;
	case ECheeseRollMainMenuEvent::ReturnToMenu:
		if (State==EState::PausedMenu) RestartRun(EState::MainMenu);
		break;
	case ECheeseRollMainMenuEvent::Settings:
		SetState(EState::Settings);
		break;
	case ECheeseRollMainMenuEvent::Skins:
		SetState(EState::Skins);
		break;
	case ECheeseRollMainMenuEvent::Quit:
		if (ACheeseRollPlayerController* PC = Controller.Get())
		{
			UKismetSystemLibrary::QuitGame(PC->GetWorld(), PC, EQuitPreference::Quit, false);
		}
		break;
	}
}

void UCheeseRollUIManager::BackToOrigin()
{
	if (State == EState::Settings || State == EState::Skins)
	{
		SetState(PrevStateBeforeSubscreen);
	}
}

void UCheeseRollUIManager::HandlePause()
{
	if (State == EState::Playing)
	{
		SetState(EState::PausedMenu);
	}
	else if (State == EState::PausedMenu)
	{
		SetState(EState::Playing);
	}
}

FReply UCheeseRollUIManager::HandleUnhandledKey(const FKeyEvent& KeyEvent)
{
	if (!Profile || !Controller.IsValid() || !Viewport.IsValid() || !MenuRoot.IsValid() ||
		KeyEvent.GetUserIndex() != 0 || State == EState::MainMenu || State == EState::WinScreen)
	{
		return FReply::Unhandled();
	}

	// Глобальный обработчик Slate вызывается и для окон редактора вне PIE.
	const FSlateApplication& Slate = FSlateApplication::Get();
	const TSharedPtr<SWidget> Focus = Slate.GetUserFocusedWidget(0);
	const TSharedPtr<SViewport> GameView = Viewport->GetGameViewportWidget();
	if (!GameView.IsValid() || (Focus.IsValid() && Focus != GameView && Focus != MenuRoot &&
		!MenuRoot->HasUserFocusedDescendants(0)))
	{
		return FReply::Unhandled();
	}
	if (!Focus.IsValid() && Slate.FindWidgetWindow(GameView.ToSharedRef()) != Slate.GetActiveTopLevelWindow())
	{
		return FReply::Unhandled();
	}

	const FKey Key = KeyEvent.GetKey();
	if (State == EState::Settings && SettingsMenu->IsCapturingKey())
	{
		return KeyEvent.IsRepeat() || SettingsMenu->HandleCaptureKeyEvent(Key) ? FReply::Handled() : FReply::Unhandled();
	}

	const FCGActionBinding* Pause = Profile->Bindings.Find(ERollInputAction::Pause);
	if (!Pause || !Key.IsValid() || (Key != Pause->Keyboard && Key != Pause->Gamepad))
	{
		return FReply::Unhandled();
	}
	if (!KeyEvent.IsRepeat())
	{
		if (State == EState::Settings || State == EState::Skins)
		{
			BackToOrigin();
		}
		else
		{
			HandlePause();
		}
	}
	return FReply::Handled();
}

void UCheeseRollUIManager::HandleProfileChanged()
{
	if (!Profile)
	{
		return;
	}
	FCheeseRollLocalization::SetLanguage(Profile->Language);
	if (ACheeseRollPlayerController* PC = Controller.Get())
	{
		PC->ApplyProfile(Profile.Get());
	}
	UCheeseRollProfile::Save(Profile.Get());
	RefreshLabels();
}

void UCheeseRollUIManager::RefreshLabels()
{
	if (MainMenu.IsValid())
	{
		MainMenu->RefreshLocalizedText();
		SettingsMenu->RefreshLocalizedText();
		SkinsMenu->RefreshLocalizedText();
		HUD->RefreshLocalizedText();
	}
}

bool UCheeseRollUIManager::HasSkin(int32 Index) const
{
	return !Profile || Index < 0 || Index > static_cast<int32>(ECheeseSkin::NPants)
		|| Profile->UnlockedSkins.Contains(static_cast<ECheeseSkin>(Index));
}

void UCheeseRollUIManager::UnlockSkin(int32 Index)
{
	if (HasSkin(Index)) return;
	Profile->UnlockedSkins.Add(static_cast<ECheeseSkin>(Index));
	UCheeseRollProfile::Save(Profile.Get());
	if (SkinsMenu) SkinsMenu->RefreshLocalizedText();
	if (HUD) HUD->ShowMessage(TEXT("HUD.Message.Skin"), 2.f);
}

void UCheeseRollUIManager::HandleFall()
{
	if (HUD.IsValid())
	{
		HUD->ShowMessage(TEXT("HUD.Message.Fall"), .7f);
	}
}

void UCheeseRollUIManager::HandleFinished()
{
	SetState(EState::WinScreen);
}

void UCheeseRollUIManager::RestartRun(EState NextState)
{
	if ((State == EState::WinScreen || State==EState::PausedMenu) && !AfterRestart.IsSet())
	{
		if (ACheeseRollPlayerController* PC = Controller.Get())
		{
			if (PlayerPawn.IsValid()) PlayerPawn->SaveOnExit();
			UGameplayStatics::SetGamePaused(PC,false);
			AfterRestart = NextState;
			PC->RestartLevel();
		}
	}
}

/*
 * Для интеграции с исходными заголовками меню в UE 5.9:
 * SCheeseRollMainMenu.h — для multicast нужен SLATE_ARGUMENT(FOnCheeseRollMainMenuEvent, OnEvent).
 * SCheeseRollSettingsMenu.h — в NotifyChanged() одиночный FSimpleDelegate вызывается
 * через OnChanged.ExecuteIfBound(). Вызов Broadcast() доступен только у multicast.
 */
