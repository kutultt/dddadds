#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SlateControlledConstruction.h"
#include "Widgets/Layout/SBorder.h"
#include "UI/CheeseRollProfile.h"
#include "UI/CheeseRollUIStyle.h"

class UCheeseRollProfile;

/**
 * Меню настроек (F2), 4 вкладки:
 *  - Controls: ремап клавиатуры и геймпада отдельно (захват клавиши);
 *  - Sensitivity: два слайдера (мышь/стик);
 *  - Language: EN/RU (мгновенное обновление текста);
 *  - Graphics: пресет, тени, дальность, лимит FPS, оконный режим.
 *
 * Захват клавиш: менеджер маршрутизирует сюда необработанные нажатия Slate,
 * пока IsCapturingKey() == true (см. HandleCaptureKeyEvent).
 */
class SCheeseRollSettingsMenu : public SCompoundWidget
{
	SLATE_DECLARE_WIDGET(SCheeseRollSettingsMenu, SCompoundWidget)
public:
	SLATE_BEGIN_ARGS(SCheeseRollSettingsMenu)
	{
		_Visibility = EVisibility::SelfHitTestInvisible;
	}
		SLATE_EVENT(FSimpleDelegate, OnChanged) // профиль изменён → менеджер применяет и сохраняет
		SLATE_EVENT(FSimpleDelegate, OnBack)    // назад в главное меню / паузу
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Профиль читается/пишется напрямую (владеет менеджер). */
	void SetProfile(UCheeseRollProfile* InProfile) { Profile = InProfile; }

	/** Перевыставить весь локализованный текст (после смены языка). */
	void RefreshLocalizedText();

	// --- Захват клавиш (вызывает менеджер из unhandled key handler) ---

	/** Идёт ли сейчас захват клавиши/кнопки для ремапа. */
	bool IsCapturingKey() const { return bCapturing; }

	/** Обработать нажатие во время захвата. True = событие поглощено меню. */
	bool HandleCaptureKeyEvent(const FKey& Key);

private:
	enum class ETab : uint8 { Controls, Sensitivity, Language, Graphics, Count };

	void ShowTab(ETab InTab);

	TSharedRef<SWidget> BuildTabBar();
	TSharedRef<SWidget> BuildControlsTab();
	TSharedRef<SWidget> BuildSensitivityTab();
	TSharedRef<SWidget> BuildLanguageTab();
	TSharedRef<SWidget> BuildGraphicsTab();

	TSharedRef<SWidget> MakeTabButton(const TCHAR* LocKey, ETab InTab);
	TSharedRef<SWidget> MakeBindingRow(ERollInputAction Action);
	TSharedRef<SWidget> MakeChoiceButton(const TCHAR* LocKey, TFunction<bool()> IsActive, TFunction<void()> OnPick);
	TSharedRef<SWidget> MakeSectionHeader(const TCHAR* LocKey);
	TSharedRef<SWidget> MakeSliderRow(
		const TCHAR* LocKey,
		float MinValue, float MaxValue,
		float StepSize,
		TFunction<float()> GetValue,
		TFunction<void(float)> SetValue,
		TFunction<FString()> FormatValue);

	void BeginCapture(ERollInputAction Action, bool bInGamepad);
	void EndCapture();
	void RefreshBindingLabel(ERollInputAction Action, bool bGamepad);
	void SetLanguage(ERollLanguage InLanguage);
	void NotifyChanged() { OnChanged.ExecuteIfBound(); }

	UCheeseRollProfile* Profile = nullptr;
	FSimpleDelegate OnChanged;
	FSimpleDelegate OnBack;

	ETab ActiveTab = ETab::Controls;
	/** Панели вкладок в порядке ETab::Controls..Graphics (видимость переключается в ShowTab). */
	TArray<TSharedRef<SWidget>> TabPanels;
	/** Рамки кнопок вкладок в том же порядке (подсветка активной). */
	TArray<TSharedRef<SBorder>> TabButtonBorders;

	// Реестр локализованных надписей (меню обновляется при смене языка)
	CheeseRollUIStyle::FLocalizedTexts LocalizedTexts;

	// Подписи текущих клавиш ремапа
	TMap<ERollInputAction, TSharedRef<STextBlock>> KeyboardKeyLabels;
	TMap<ERollInputAction, TSharedRef<STextBlock>> GamepadKeyLabels;

	// Состояние захвата
	bool bCapturing = false;
	bool bCapturingGamepad = false;
	ERollInputAction CapturingAction = ERollInputAction::RollForward;
};
