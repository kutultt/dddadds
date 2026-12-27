#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SlateControlledConstruction.h"

/** События главного меню / меню паузы (F3). */
enum class ECheeseRollMainMenuEvent : uint8
{
	Play, Resume, ReturnToMenu,
	Settings,
	Skins,
	Quit
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnCheeseRollMainMenuEvent, ECheeseRollMainMenuEvent);

/**
 * Главное меню (F3): Play/Continue, Settings, Skins, Quit.
 * В режиме паузы (Escape) текст кнопки Play меняется на Continue.
 */
class SCheeseRollMainMenu : public SCompoundWidget
{
	SLATE_DECLARE_WIDGET(SCheeseRollMainMenu, SCompoundWidget)
public:
	SLATE_BEGIN_ARGS(SCheeseRollMainMenu)
	{
		_Visibility = EVisibility::SelfHitTestInvisible;
	}
		SLATE_ARGUMENT(FOnCheeseRollMainMenuEvent, OnEvent)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Режим паузы: подпись кнопки Play → Continue (и обратно). */
	void SetPauseMode(bool bInPauseMode);
	int32 FoundCount=0;
	TSharedPtr<STextBlock> MemoryCount;
	bool IsPauseMode() const { return bPauseMode; }

	/** Перевыставить локализованный текст (после смены языка). */
	void RefreshLocalizedText();

private:
	TSharedRef<SWidget> MakeMenuButton(const TCHAR* LocKey, ECheeseRollMainMenuEvent Event);

	bool bPauseMode = false;
	TSharedPtr<class SBox> ContinueRow, SkinsRow, QuitRow, BackRow;
	FOnCheeseRollMainMenuEvent OnEvent;

	/** Кнопка Play/Continue: её подпись меняется в SetPauseMode. */
	TSharedPtr<STextBlock> PlayButtonText;

	/** Реестр «виджет → ключ локализации» для RefreshLocalizedText. */
	TArray<TPair<TSharedRef<STextBlock>, FString>> LocalizedTexts;
};
