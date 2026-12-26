// Copyright CheeseRoll. All Rights Reserved.

#include "UI/SCheeseRollHUD.h"

#include "CGGameState.h"
#include "CheeseRiderPawn.h"
#include "CheeseRollTypes.h"
#include "UI/CheeseRollLocalization.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

SLATE_IMPLEMENT_WIDGET(SCheeseRollHUD)
void SCheeseRollHUD::PrivateRegisterAttributes(FSlateAttributeInitializer&) {}

namespace CheeseRollHUD
{
	constexpr float GoalWidth = 600.f;
	constexpr float ChargeWidth = 400.f;
	constexpr float MarkerWidth = 3.f;

	FText FormatTime(int32 Centiseconds)
	{
		return FText::FromString(FString::Printf(TEXT("%02d:%02d.%02d"),
			Centiseconds / 6000, (Centiseconds / 100) % 60, Centiseconds % 100));
	}

	TSharedRef<SBorder> Solid(const FLinearColor& Tint)
	{
		return SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(Tint)
			.Padding(0.f);
	}

	TSharedRef<SOverlay> MakeBar(TSharedPtr<SBox>& Fill, const FLinearColor& Tint)
	{
		return SNew(SOverlay)
			+ SOverlay::Slot()
			[
				Solid(CheeseRollUIStyle::BarBack)
			]
			+ SOverlay::Slot().HAlign(HAlign_Left)
			[
				SAssignNew(Fill, SBox).WidthOverride(0.f)
				[
					Solid(Tint)
				]
			];
	}
}

void SCheeseRollHUD::Construct(const FArguments& InArgs)
{
	using namespace CheeseRollUIStyle;
	GameState = InArgs._GameState;
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 22.f)
		[
			BuildGoalPanel()
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(24.f, 22.f)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(BarBack)
			.Padding(16.f, 8.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
				[
					MakeLocalizedText(LocalizedTexts, TEXT("HUD.Time"), HudSmallFont(), Accent)
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
				[
					SAssignNew(TimeText, STextBlock).Font(HudFont()).ColorAndOpacity(TextMain)
				]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 54.f)
		[
			SAssignNew(ChargeBar, SBox)
			.WidthOverride(CheeseRollHUD::ChargeWidth).HeightOverride(10.f)
			.Visibility(EVisibility::Collapsed)
			[
				CheeseRollHUD::MakeBar(ChargeBarFill, ChargeFill)
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SAssignNew(MessageText, STextBlock)
			.Font(HudFont()).ColorAndOpacity(Accent)
			.ShadowOffset(FVector2D(1.f, 2.f)).ShadowColorAndOpacity(FLinearColor::Black)
			.Visibility(EVisibility::Collapsed)
		]
		+ SOverlay::Slot()
		[
			BuildWinScreen(InArgs)
		]
	];
	RefreshLocalizedText();
	Update(0.f);
}

TSharedRef<SWidget> SCheeseRollHUD::BuildGoalPanel()
{
	using namespace CheeseRollUIStyle;
	using namespace CheeseRollHUD;
	const TSharedRef<SOverlay> Bar = MakeBar(GoalBarFill, GoalFill);

	// Точка 0 — старт. Отметки остальных точек создаём один раз для этого мира.
	if (const ACheeseRollGameState* Run = GameState.Get())
	{
		const TArray<FVector>& Points = Run->GetRespawnPoints();
		constexpr float Length = CheeseRollScale::TrackEndX - CheeseRollScale::TrackStartX;
		for (int32 Index = 1; Index < Points.Num(); ++Index)
		{
			const float Fraction = (static_cast<float>(Points[Index].X) - CheeseRollScale::TrackStartX) / Length;
			const float Left = FMath::Clamp(Fraction * GoalWidth - 0.5f * MarkerWidth, 0.f, GoalWidth - MarkerWidth);
			Bar->AddSlot().HAlign(HAlign_Left).Padding(Left, 0.f, 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(MarkerWidth)
				[
					Solid(Accent)
				]
			];
		}
	}

	return SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(BarBack).Padding(16.f, 8.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SAssignNew(GoalText, STextBlock).Font(HudFont()).ColorAndOpacity(TextMain)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f)
			[
				SNew(SBox).WidthOverride(GoalWidth).HeightOverride(14.f)
				[
					Bar
				]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				[
					SAssignNew(CheckpointText, STextBlock).Font(HudSmallFont()).ColorAndOpacity(TextDim)
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SAssignNew(FallsText, STextBlock).Font(HudSmallFont()).ColorAndOpacity(TextDim)
				]
			]
		];
}

TSharedRef<SWidget> SCheeseRollHUD::BuildWinScreen(const FArguments& InArgs)
{
	using namespace CheeseRollUIStyle;
	auto MakeWinButton = [this](const TCHAR* LocKey, FSimpleDelegate Callback)
	{
		return SNew(SButton)
			.HAlign(HAlign_Center).ContentPadding(FMargin(18.f, 10.f))
			.ButtonColorAndOpacity(PanelActive)
			.OnClicked_Lambda([Callback]()
			{
				Callback.ExecuteIfBound();
				return FReply::Handled();
			})
			[
				MakeLocalizedText(LocalizedTexts, LocKey, ButtonFont(), TextMain)
			];
	};

	return SAssignNew(WinPanel, SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(Background)
		.HAlign(HAlign_Center).VAlign(VAlign_Center)
		.Visibility(EVisibility::Collapsed)
		[
			SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(Panel).Padding(40.f, 32.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					MakeLocalizedText(LocalizedTexts, TEXT("HUD.Win.Title"), TitleFont(), Accent)
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 20.f)
				[
					SAssignNew(WinTimeText, STextBlock).Font(HudFont()).ColorAndOpacity(TextMain)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
				[
					MakeWinButton(TEXT("HUD.Win.Again"), InArgs._OnPlayAgain)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
				[
					MakeWinButton(TEXT("HUD.Win.Menu"), InArgs._OnMainMenu)
				]
			]
		];
}

void SCheeseRollHUD::SetPlayerPawn(ACheeseRiderPawn* InPawn)
{
	PlayerPawn = InPawn;
}

void SCheeseRollHUD::Update(float DeltaTime)
{
	if (MessageRemaining > 0.f)
	{
		MessageRemaining -= DeltaTime;
		if (MessageRemaining <= 0.f)
		{
			MessageText->SetVisibility(EVisibility::Collapsed);
		}
	}

	const ACheeseRiderPawn* Rider = PlayerPawn.Get();
	const float Charge = Rider ? FMath::Clamp(Rider->GetChargeAlpha(), 0.f, 1.f) : 0.f;
	if (Charge != LastCharge)
	{
		ChargeBar->SetVisibility(Charge > 0.001f ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
		ChargeBarFill->SetWidthOverride(FOptionalSize(CheeseRollHUD::ChargeWidth * Charge));
		LastCharge = Charge;
	}

	if (const ACheeseRollGameState* Run = GameState.Get())
	{
		const float Progress = FMath::Clamp(Run->GetGoalProgress(), 0.f, 1.f);
		if (Progress != LastProgress)
		{
			GoalBarFill->SetWidthOverride(FOptionalSize(CheeseRollHUD::GoalWidth * Progress));
			LastProgress = Progress;
		}
		RefreshCounters();
		TextDelay -= DeltaTime;
		if (TextDelay <= 0.f)
		{
			RefreshTimeAndGoal();
		}
	}
}

void SCheeseRollHUD::RefreshCounters()
{
	const ACheeseRollGameState* Run = GameState.Get();
	if (!Run)
	{
		return;
	}

	if (LastCheckpoint != Run->GetCurrentCheckpoint() || LastTotal != Run->GetTotalCheckpoints())
	{
		LastCheckpoint = Run->GetCurrentCheckpoint();
		LastTotal = Run->GetTotalCheckpoints();
		CheckpointText->SetText(FText::Format(FCheeseRollLocalization::GetText(TEXT("HUD.Checkpoint")),
			FText::AsNumber(LastCheckpoint), FText::AsNumber(LastTotal)));
	}
	if (LastFalls != Run->GetFalls())
	{
		LastFalls = Run->GetFalls();
		FallsText->SetText(FText::Format(FCheeseRollLocalization::GetText(TEXT("HUD.Falls")), FText::AsNumber(LastFalls)));
	}
}

void SCheeseRollHUD::RefreshTimeAndGoal()
{
	const ACheeseRollGameState* Run = GameState.Get();
	if (!Run)
	{
		return;
	}

	TextDelay = 0.1f;
	// При усечении 65,27 с могут превратиться в 6526 сотых из-за погрешности float.
	const int32 Centiseconds = FMath::RoundToInt(Run->GetElapsedTime() * 100.f);
	if (Centiseconds != LastCentiseconds)
	{
		LastCentiseconds = Centiseconds;
		TimeText->SetText(CheeseRollHUD::FormatTime(Centiseconds));
	}
	const int32 DistanceCm = FMath::RoundToInt(Run->GetGoalProgressMeters() * 100.f);
	const int32 TotalCm = FMath::RoundToInt(Run->GetGoalDistanceMeters() * 100.f);
	if (LastDistanceCm != DistanceCm || LastTotalCm != TotalCm)
	{
		LastDistanceCm = DistanceCm;
		LastTotalCm = TotalCm;
		FNumberFormattingOptions Options;
		Options.SetMinimumFractionalDigits(2).SetMaximumFractionalDigits(2);
		GoalText->SetText(FText::Format(FCheeseRollLocalization::GetText(TEXT("HUD.Goal")),
			FText::AsNumber(DistanceCm / 100.0, &Options), FText::AsNumber(TotalCm / 100.0, &Options)));
	}
}

void SCheeseRollHUD::ShowMessage(const TCHAR* LocKey, float DurationSec)
{
	RefreshCounters();
	MessageKey = LocKey;
	MessageRemaining = DurationSec;
	MessageText->SetText(FCheeseRollLocalization::GetText(*MessageKey));
	MessageText->SetVisibility(DurationSec > 0.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
}

void SCheeseRollHUD::RefreshWinTime()
{
	WinTimeText->SetText(FText::Format(FCheeseRollLocalization::GetText(TEXT("HUD.Win.Time")), TimeText->GetText()));
}

void SCheeseRollHUD::ShowWinScreen()
{
	// Финиш может прийти между обновлениями таймера.
	RefreshTimeAndGoal();
	RefreshWinTime();
	WinPanel->SetVisibility(EVisibility::Visible);
	SetVisibility(EVisibility::SelfHitTestInvisible);
}

void SCheeseRollHUD::HideWinScreen()
{
	WinPanel->SetVisibility(EVisibility::Collapsed);
	SetVisibility(EVisibility::HitTestInvisible);
}

void SCheeseRollHUD::RefreshLocalizedText()
{
	CheeseRollUIStyle::RefreshLocalizedTexts(LocalizedTexts);
	LastDistanceCm = LastCheckpoint = LastFalls = INDEX_NONE;
	RefreshCounters();
	RefreshTimeAndGoal();
	if (MessageRemaining > 0.f)
	{
		MessageText->SetText(FCheeseRollLocalization::GetText(*MessageKey));
	}
	if (WinPanel->GetVisibility().IsVisible())
	{
		RefreshWinTime();
	}
}
