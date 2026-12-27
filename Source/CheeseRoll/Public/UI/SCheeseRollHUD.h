// Copyright CheeseRoll. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "UI/CheeseRollUIStyle.h"

class ACheeseRiderPawn;
class ACheeseRollGameState;
class SBox;
class SBorder;

/** Виджеты забега не перехватывают ввод. На финише интерактивна только панель победы. */
class SCheeseRollHUD : public SCompoundWidget
{
	SLATE_DECLARE_WIDGET(SCheeseRollHUD, SCompoundWidget)
public:
	SLATE_BEGIN_ARGS(SCheeseRollHUD)
	{
		_Visibility = EVisibility::HitTestInvisible;
	}
		SLATE_ARGUMENT(TWeakObjectPtr<ACheeseRollGameState>, GameState)
		SLATE_EVENT(FSimpleDelegate, OnPlayAgain)
		SLATE_EVENT(FSimpleDelegate, OnMainMenu)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetPlayerPawn(ACheeseRiderPawn* InPawn);
	void Update(float DeltaTime);
	void ShowMessage(const TCHAR* LocKey, float DurationSec);
	void ShowWinScreen();
	void HideWinScreen();
	void RefreshLocalizedText();

private:
	TSharedRef<SWidget> BuildGoalPanel();
	TSharedRef<SWidget> BuildBalanceDial();
	TSharedRef<SWidget> BuildJumpMeter();
	void UpdateRiderOverlay(const ACheeseRiderPawn* Rider, float DeltaTime);
	TSharedRef<SWidget> BuildWinScreen(const FArguments& InArgs);
	void RefreshCounters();
	void RefreshTimeAndGoal();
	void RefreshResults();

	TWeakObjectPtr<ACheeseRollGameState> GameState;
	TWeakObjectPtr<ACheeseRiderPawn> PlayerPawn;
	CheeseRollUIStyle::FLocalizedTexts LocalizedTexts;

	TSharedPtr<SBox> GoalBarFill;
	TSharedPtr<SBox> ChargeBarFill;
	TSharedPtr<SWidget> HeightPanel, ClockPanel, JumpPanel, DialPanel, PromptPanel;
	TSharedPtr<SBorder> BalanceDot, Fade;
	TSharedPtr<STextBlock> PromptTitle, PromptDetail;
	void ShowCaption(const FString& Key,const FString& Who,const FText& Control);
	TSharedPtr<SBox> CaptionBox;
	TSharedPtr<STextBlock> Speaker, Speech, ContinueKey;
	FString LastLine, LastSpeaker;
	float CaptionWidth=0.f, CaptionScale=0.f;
	int32 LastPrompt = INDEX_NONE;
	float BalanceTipSeconds = 0.f;
	TSharedPtr<STextBlock> ChargeValue;
	TSharedPtr<SWidget> WinPanel;
	TSharedPtr<STextBlock> GoalText;
	TSharedPtr<STextBlock> FallsText;
	TSharedPtr<STextBlock> TimeText;
	TSharedPtr<STextBlock> MessageText;
	TSharedPtr<STextBlock> WinTimeText, WinHeight, WinPeak, WinFalls;

	FString MessageKey;
	float MessageRemaining = 0.f;
	float TextDelay = 0.f;
	float LastProgress = -1.f;
	float LastCharge = -1.f;
	int32 LastCentiseconds = INDEX_NONE;
	int32 LastDistanceCm = INDEX_NONE;
	int32 LastTotalCm = INDEX_NONE;
	int32 LastFalls = INDEX_NONE;
};
