// Copyright CheeseRoll. All Rights Reserved.

#include "UI/SCheeseRollHUD.h"

#include "CGGameState.h"
#include "CGPlayerController.h"
#include "UI/CheeseRollProfile.h"
#include "CheeseRiderPawn.h"
#include "CheeseRollTypes.h"
#include "UI/CheeseRollLocalization.h"
#include "Widgets/Input/SButton.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/SlateRenderer.h"

SLATE_IMPLEMENT_WIDGET(SCheeseRollHUD)
void SCheeseRollHUD::PrivateRegisterAttributes(FSlateAttributeInitializer&) {}

namespace CheeseRollHUD
{
	constexpr float GoalWidth = 600.f;
	constexpr float ChargeHeight = 165.f;
	constexpr float DialRadius = 61.f;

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
	static const FSlateRoundedBoxBrush CaptionBack(FLinearColor(.008f,.013f,.021f,.77f),21.f);
	static const FSlateRoundedBoxBrush Bubble(FLinearColor(.013f,.023f,.048f,.91f), 17.f);
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 22.f)
		[
			SAssignNew(HeightPanel, SBox)[BuildGoalPanel()]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(24.f, 22.f)
		[
			SAssignNew(ClockPanel, SBorder)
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
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(48.f, 0.f, 0.f, 26.f)
		[
			SAssignNew(DialPanel, SBox)[BuildBalanceDial()]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f,0.f,56.f,24.f)
		[
			SAssignNew(JumpPanel, SBox)[BuildJumpMeter()]
		]
		+ SOverlay::Slot().VAlign(VAlign_Bottom).HAlign(HAlign_Center).Padding(0.f,0.f,0.f,35.f)
		[
			SAssignNew(PromptPanel, SBorder).BorderImage(&Bubble).Padding(26.f,13.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[ SAssignNew(PromptTitle, STextBlock).WrapTextAt(625.f).Justification(ETextJustify::Center).Font(HudFont()).ColorAndOpacity(Accent) ]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f,3.f,0.f,0.f)
				[ SAssignNew(PromptDetail, STextBlock).WrapTextAt(605.f).Justification(ETextJustify::Center).Font(HudSmallFont()).ColorAndOpacity(TextMain) ]
			]
		]
		+ SOverlay::Slot().VAlign(VAlign_Bottom).HAlign(HAlign_Center).Padding(0.f,0.f,0.f,38.f)
		[
			SAssignNew(CaptionBox,SBox).Visibility(EVisibility::Collapsed)
			[
				SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
				.HAlign(HAlign_Center).VAlign(VAlign_Bottom)
				[
					SNew(SBorder).BorderImage(&CaptionBack).Padding(30.f,15.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)
						[ SAssignNew(Speaker,STextBlock).Margin(FMargin(0,0,0,3)) ]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[
							SAssignNew(Speech,STextBlock).ColorAndOpacity(FLinearColor::White)
							.Justification(ETextJustify::Center).AutoWrapText(false)
							.ShadowOffset(FVector2D(0,1)).ShadowColorAndOpacity(FLinearColor(0,0,0,.74f))
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
						[ SAssignNew(ContinueKey,STextBlock).Margin(FMargin(0,4,0,0)).ColorAndOpacity(FLinearColor(.79f,.83f,.84f)) ]
					]
				]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 133.f)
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
		+ SOverlay::Slot()
		[
			SAssignNew(Fade, SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor::Black).Padding(0.f)
		]
	];
	RefreshLocalizedText();
	Update(0.f);
}

TSharedRef<SWidget> SCheeseRollHUD::BuildJumpMeter()
{
	using namespace CheeseRollHUD;
	using namespace CheeseRollUIStyle;
	static const FSlateRoundedBoxBrush Back(FLinearColor(.012f,.018f,.04f,.87f), 18.f);
	static const FSlateRoundedBoxBrush Track(FLinearColor(.095f,.095f,.115f), 12.f);
	static const FSlateRoundedBoxBrush Gold(ChargeFill, 10.f);
	const TSharedRef<SOverlay> Gauge = SNew(SOverlay)
		+ SOverlay::Slot()
		[ SNew(SBorder).BorderImage(&Track).Padding(0.f) ]
		+ SOverlay::Slot().VAlign(VAlign_Bottom)
		[
			SAssignNew(ChargeBarFill, SBox).HeightOverride(0.f)
			[ SNew(SBorder).BorderImage(&Gold).Padding(0.f) ]
		];
	for (int32 Mark = 1; Mark < 5; ++Mark)
	{
		Gauge->AddSlot().VAlign(VAlign_Top).Padding(5.f, ChargeHeight * Mark / 5.f - 1.5f, 5.f, 0.f)
		[ SNew(SBox).HeightOverride(3.f)[Solid(FLinearColor(.015f,.013f,.02f,.75f))] ];
	}
	return SNew(SBorder).BorderImage(&Back).Padding(10.f,8.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[ MakeLocalizedText(LocalizedTexts, TEXT("HUD.JumpPower"), HudSmallFont(), Accent) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f,7.f)
			[ SNew(SBox).WidthOverride(36.f).HeightOverride(ChargeHeight)[Gauge] ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[ SAssignNew(ChargeValue, STextBlock).Font(HudFont()).ColorAndOpacity(ChargeFill) ]
		];
}

TSharedRef<SWidget> SCheeseRollHUD::BuildBalanceDial()
{
	using namespace CheeseRollUIStyle;
	using namespace CheeseRollHUD;
	static const FSlateRoundedBoxBrush Circle(FLinearColor::White, DialRadius);
	static const FSlateRoundedBoxBrush Rim(FLinearColor::White, DialRadius - 5.f);
	static const FSlateRoundedBoxBrush Track(FLinearColor::White, DialRadius - 9.f);
	static const FSlateRoundedBoxBrush Centre(FLinearColor::White, DialRadius - 33.f);
	static const FSlateRoundedBoxBrush OuterDot(FLinearColor::White, 9.5f);
	static const FSlateRoundedBoxBrush InnerDot(FLinearColor::White, 6.5f);
	const FLinearColor Cross(.88f, .95f, 1.f, .39f);
	return SNew(SBox).WidthOverride(2.f * DialRadius).HeightOverride(2.f * DialRadius)
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[ SNew(SBorder).BorderImage(&Circle).BorderBackgroundColor(FLinearColor(.01f,.02f,.04f,.82f)) ]
		+ SOverlay::Slot().Padding(5.f)
		[ SNew(SBorder).BorderImage(&Rim).BorderBackgroundColor(FLinearColor(.93f,.15f,.10f,.85f)) ]
		+ SOverlay::Slot().Padding(9.f)
		[ SNew(SBorder).BorderImage(&Track).BorderBackgroundColor(FLinearColor(.025f,.055f,.085f)) ]
		+ SOverlay::Slot().Padding(33.f)
		[ SNew(SBorder).BorderImage(&Centre).BorderBackgroundColor(FLinearColor(.05f,.49f,.31f)) ]
		+ SOverlay::Slot().VAlign(VAlign_Center).Padding(10.f,0.f)
		[ SNew(SBox).HeightOverride(2.f)[Solid(Cross)] ]
		+ SOverlay::Slot().HAlign(HAlign_Center).Padding(0.f,10.f)
		[ SNew(SBox).WidthOverride(2.f)[Solid(Cross)] ]
		+ SOverlay::Slot().VAlign(VAlign_Center).HAlign(HAlign_Center)
		[
			SNew(SBox).WidthOverride(19.f).HeightOverride(19.f)
			[
				SAssignNew(BalanceDot, SBorder).BorderImage(&OuterDot)
				.BorderBackgroundColor(Background).Padding(3.f)
				[ SNew(SBorder).BorderImage(&InnerDot).BorderBackgroundColor(Accent) ]
			]
		]
	];
}

void SCheeseRollHUD::ShowCaption(const FString& Key, const FString& Who, const FText& Control)
{
	using Loc=FCheeseRollLocalization;
	const FVector2D View=GetCachedGeometry().GetLocalSize();
	const float Scale=View.Y>0 ? View.Y/1080.f : 1.f;
	const float Width=View.X>0 ? View.X*.6f : 1152.f;
	const FString Line=Loc::Get(*Key);
	if (CaptionWidth==Width && CaptionScale==Scale && LastLine==Line &&
		LastSpeaker==Who && ContinueKey->GetText().EqualTo(Control)) return;
	CaptionWidth=Width;
	CaptionScale=Scale;
	LastLine=Line;
	LastSpeaker=Who;
	CaptionBox->SetWidthOverride(Width);
	const auto Font=[Scale](FName Style,float Pt)
	{
		return FCoreStyle::GetDefaultFontStyle(Style,FMath::Max(1,FMath::RoundToInt(Pt*Scale)));
	};
	const auto Body=Font("Regular",24.f); // 24 pt at 96 dpi = 32 px
	Speech->SetFont(Body);

	// Choose at most one line break. The scale box also bounds long words on narrow displays.
	FString Text=Line;
	const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	auto Pixels=[&](const FString& S){ return Measure->Measure(S,Body).X; };
	if (Pixels(Line)>FMath::Min(Width-60.f,810.f*Scale))
	{
		double Best=DBL_MAX;
		for (int32 I=1; I<Line.Len()-1; ++I)
		{
			if (Line[I]!=' ') continue;
			const double A=Pixels(Line.Left(I)), B=Pixels(Line.Mid(I+1));
			const bool Punctuation=Line[I-1]=='?' || Line[I-1]=='!' || Line[I-1]=='.' || Line[I-1]==',';
			const double Cost=FMath::Max(A,B)-(Punctuation?95.*Scale:0.);
			if (Cost<Best) { Best=Cost; Text=Line; Text[I]='\n'; }
		}
	}
	Speech->SetText(FText::FromString(Text));
	Speaker->SetVisibility(Who.IsEmpty()?EVisibility::Collapsed:EVisibility::HitTestInvisible);
	if (!Who.IsEmpty())
	{
		const FColor Color(255,209,116);
		Speaker->SetColorAndOpacity(FLinearColor(Color));
		Speaker->SetFont(Font("Bold",18.f));
		Speaker->SetText(Loc::GetText(*Who));
	}
	ContinueKey->SetVisibility(Control.IsEmpty()?EVisibility::Collapsed:EVisibility::HitTestInvisible);
	ContinueKey->SetFont(Font("Regular",14.f));
	ContinueKey->SetText(Control);
}

void SCheeseRollHUD::UpdateRiderOverlay(const ACheeseRiderPawn* Rider, float DeltaTime)
{
	auto Visibility = [](bool bShow)
	{
		return bShow ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
	};
	const bool bClimbing = Rider && !Rider->IsPrologue() && !Rider->IsOnFoot() &&
		!Rider->IsSearching() && !(GameState.IsValid() && GameState->IsFinished());
	const bool bRiding = bClimbing && !Rider->HasSlipped();
	HeightPanel->SetVisibility(Visibility(bClimbing));
	ClockPanel->SetVisibility(Visibility(bClimbing));
	JumpPanel->SetVisibility(Visibility(bRiding));
	DialPanel->SetVisibility(Visibility(bRiding));
	const float Opacity = Rider ? FMath::Clamp(Rider->GetFadeAlpha(), 0.f, 1.f) : 0.f;
	Fade->SetVisibility(Visibility(Opacity > 0.f));
	Fade->SetRenderOpacity(Opacity);
	if (bRiding)
	{
		// Game coordinates are right/forward. Slate points down on the second axis.
		const FVector2D Lean = Rider->GetBalance().GetClampedToMaxSize(1.05);
		const FVector2f Offset(float(Lean.X), float(-Lean.Y));
		BalanceDot->SetRenderTransform(TOptional<FSlateRenderTransform>(
			FSlateRenderTransform(Offset * (CheeseRollHUD::DialRadius - 7.f))));
	}

	// Arm the hint during the search so it appears once, after the first mount.
	if (Rider && Rider->IsSearching()) BalanceTipSeconds = 4.f;
	else if (!Rider || Rider->HasSlipped()) BalanceTipSeconds = 0.f;
	else if (bRiding && Opacity <= 0.f) BalanceTipSeconds = FMath::Max(0.f, BalanceTipSeconds - DeltaTime);

	constexpr int32 GrabPrompt = 6;
	constexpr int32 BalanceTip = 7;
	int32 Prompt = Rider ? Rider->GetStoryBeat() : 0;
	if (Rider && Rider->CanGrab()) Prompt = GrabPrompt;
	else if (bRiding && BalanceTipSeconds > 0.f) Prompt = BalanceTip;
	if (Prompt == LastPrompt && (Prompt==GrabPrompt || Prompt==BalanceTip || Prompt==0)) return;
	LastPrompt = Prompt;
	const float Elapsed=Rider ? Rider->GetBeatTime() : 0.f;
	const bool Film=(Prompt==1 && Elapsed>.55f && Elapsed<4.55f) ||
		(Prompt==2 && Elapsed<3.2f) || (Prompt==3 && Elapsed>4.6f && Elapsed<8.6f) ||
		(Prompt==8 && Elapsed>9.3f && Elapsed<14.6f);
	const bool Walking=Prompt==4;
	const bool Puzzle=Walking && Rider->IsInPuzzle();
	const bool Smell=Walking && !Puzzle && Rider->GetBeatTime()<11.f &&
		Rider->GetFootHint().IsEmpty() && Rider->GetFootPrompt().IsEmpty();
	const bool Subtitle=Film || (Walking && !Puzzle && !Rider->GetFootHint().IsEmpty());
	const bool Instructions=Puzzle || Smell || Prompt==GrabPrompt || Prompt==BalanceTip ||
		(Walking && !Subtitle && !Rider->GetFootPrompt().IsEmpty());
	CaptionBox->SetVisibility(Visibility(Subtitle));
	PromptPanel->SetVisibility(Visibility(Instructions));
	if (!Instructions && !Subtitle) return;

	const auto* PC = Cast<ACheeseRollPlayerController>(Rider->GetController());
	const auto* Profile = PC ? PC->GetProfile() : nullptr;
	auto Binding = [Profile](ERollInputAction Action)
	{
		const auto* Entry = Profile ? Profile->Bindings.Find(Action) : nullptr;
		return Entry ? *Entry : UCheeseRollProfile::GetDefaultBinding(Action);
	};
	using Loc = FCheeseRollLocalization;
	auto KeyPair = [&Binding](ERollInputAction Action)
	{
		const auto Keys = Binding(Action);
		const FString Keyboard = Keys.Keyboard == EKeys::SpaceBar ? Loc::Get(TEXT("HUD.Space")) : Keys.Keyboard.GetDisplayName(false).ToString();
		FString Button;
		if (Keys.Gamepad == EKeys::Gamepad_FaceButton_Bottom) Button = Loc::Get(TEXT("HUD.SouthButton"));
		else if (Keys.Gamepad == EKeys::Gamepad_FaceButton_Left) Button = Loc::Get(TEXT("HUD.WestButton"));
		else if (Keys.Gamepad == EKeys::Gamepad_Special_Left) Button = Loc::Get(TEXT("HUD.ViewButton"));
		else Button = Keys.Gamepad.GetDisplayName(false).ToString();
		return FText::FromString(Keyboard + TEXT(" / ") + Button);
	};
	const auto Jump = Binding(ERollInputAction::Jump);
	const FString Keyboard = Jump.Keyboard == EKeys::SpaceBar ? Loc::Get(TEXT("HUD.Space")) : Jump.Keyboard.GetDisplayName(false).ToString();
	const FString Button = Jump.Gamepad == EKeys::Gamepad_FaceButton_Bottom ? Loc::Get(TEXT("HUD.SouthButton")) : Jump.Gamepad.GetDisplayName(false).ToString();
	const FText JumpKeys = FText::FromString(Keyboard + TEXT(" / ") + Button);
	PromptTitle->SetVisibility(Visibility(true));
	PromptDetail->SetVisibility(Visibility(Prompt == BalanceTip));
	if (Prompt == 4)
	{
		const FString& Action = Rider->GetFootPrompt();
		const FString& Line = Rider->GetFootHint();
		PromptTitle->SetVisibility(Visibility(true));
		if (Puzzle)
		{
			const int32 Track=Rider->CrossingType();
			PromptTitle->SetVisibility(Visibility(Track!=0 || !Action.IsEmpty()));
			if (Rider->IsAtConsole())
			{
				const auto Name=Loc::GetText(*FString::Printf(TEXT("Lock.%d"),Rider->ConsoleKind()));
				PromptTitle->SetVisibility(Visibility(true));
				PromptTitle->SetText(Action.IsEmpty()?Name:FText::Format(Loc::GetText(TEXT("Depth.Use")),KeyPair(ERollInputAction::PuzzleUse),Loc::GetText(*Action)));
				PromptDetail->SetVisibility(Visibility(true));
				PromptDetail->SetText(FText::Format(Loc::GetText(TEXT("Lock.Controls")),Line.IsEmpty()?Name:Loc::GetText(*Line),KeyPair(ERollInputAction::Respawn)));
				if (Action.IsEmpty() && Line.IsEmpty()) PromptDetail->SetText(FText::Format(Loc::GetText(TEXT("Lock.Approach")),KeyPair(ERollInputAction::PuzzleUse),KeyPair(ERollInputAction::Respawn)));
				return;
			}
			if (Track) PromptTitle->SetText(Loc::GetText(*FString::Printf(TEXT("Crossing.%d"),Track)));
			else if (!Action.IsEmpty()) PromptTitle->SetText(FText::Format(Loc::GetText(TEXT("Depth.Use")),KeyPair(ERollInputAction::PuzzleUse),Loc::GetText(*Action)));
			const auto Detail=FText::Format(Loc::GetText(TEXT("Puzzle.Controls")),JumpKeys,KeyPair(ERollInputAction::Respawn));
			PromptDetail->SetVisibility(Visibility(true));
			PromptDetail->SetText(Line.IsEmpty()?Detail:FText::FromString(Loc::Get(*Line)+TEXT("\n")+Detail.ToString()));
			return;
		}
		if (Smell) PromptTitle->SetText(FText::Format(Loc::GetText(Rider->GetChapter()==3 ? TEXT("Dark.Guide") : TEXT("Bottom.Scent")),KeyPair(ERollInputAction::PuzzleUse)));
		else if (!Line.IsEmpty())
		{
			ShowCaption(Line,FString(),Action.IsEmpty()?FText::GetEmpty():
				FText::Format(Loc::GetText(TEXT("Depth.Use")),JumpKeys,Loc::GetText(*Action)));
		}
		else if (!Action.IsEmpty())
			PromptTitle->SetText(FText::Format(Loc::GetText(TEXT("Depth.Use")),JumpKeys,Loc::GetText(*Action)));
	}
	else if (Prompt == GrabPrompt)
	{
		PromptTitle->SetText(FText::Format(Loc::GetText(TEXT("HUD.Grab")), JumpKeys));
	}
	else if (Prompt == BalanceTip)
	{
		FString Keys;
		for (const ERollInputAction Action : {ERollInputAction::RollForward, ERollInputAction::SteerLeft,
			ERollInputAction::RollBack, ERollInputAction::SteerRight})
		{
			if (!Keys.IsEmpty()) Keys += TEXT("  ");
			Keys += Binding(Action).Keyboard.GetDisplayName(false).ToString();
		}
		PromptTitle->SetText(Loc::GetText(TEXT("HUD.Balance")));
		PromptDetail->SetText(FText::Format(Loc::GetText(TEXT("HUD.SearchKeys")), FText::FromString(Keys)));
	}
	else
	{
		const TCHAR* Caption = Prompt == 8 ? TEXT("Depth.Light") : Prompt == 1 ? TEXT("HUD.Chase") : Prompt == 2 ? TEXT("HUD.Drop") : TEXT("HUD.Wake");
		ShowCaption(Caption,Prompt==2 ? TEXT("") : TEXT("Subtitle.Pip"),
			FText::Format(Loc::GetText(TEXT("HUD.Skip")),JumpKeys));
	}
}

TSharedRef<SWidget> SCheeseRollHUD::BuildGoalPanel()
{
	using namespace CheeseRollUIStyle;
	using namespace CheeseRollHUD;
	const TSharedRef<SOverlay> Bar = MakeBar(GoalBarFill, GoalFill);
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
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SAssignNew(FallsText, STextBlock).Font(HudSmallFont()).ColorAndOpacity(TextDim)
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
					SNew(SBox).WidthOverride(476.f).HAlign(HAlign_Center)
					[ MakeLocalizedText(LocalizedTexts, TEXT("HUD.Win.Title"), FCoreStyle::GetDefaultFontStyle("Bold", 31), Accent) ]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 20.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[ SAssignNew(WinHeight, STextBlock).Font(HudFont()).ColorAndOpacity(TextMain) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[ SAssignNew(WinPeak, STextBlock).Font(HudFont()).ColorAndOpacity(GoalFill) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f,11.f,0.f,0.f)
					[ SAssignNew(WinTimeText, STextBlock).Font(HeaderFont()).ColorAndOpacity(TextMain) ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[ SAssignNew(WinFalls, STextBlock).Font(HeaderFont()).ColorAndOpacity(TextMain) ]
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
	LastPrompt = INDEX_NONE;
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
	UpdateRiderOverlay(Rider, DeltaTime);
	const float Charge = Rider ? FMath::Clamp(Rider->GetChargeAlpha(), 0.f, 1.f) : 0.f;
	if (Charge != LastCharge)
	{
		ChargeBarFill->SetHeightOverride(FOptionalSize(CheeseRollHUD::ChargeHeight * Charge));
		ChargeValue->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(100.f * Charge))));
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
		GoalText->SetText(FText::Format(FCheeseRollLocalization::GetText(TEXT("HUD.Height")),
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

void SCheeseRollHUD::RefreshResults()
{
	const ACheeseRollGameState* Run = GameState.Get();
	if (!Run) return;
	FNumberFormattingOptions Options;
	Options.SetMinimumFractionalDigits(2).SetMaximumFractionalDigits(2);
	WinHeight->SetText(FText::Format(FCheeseRollLocalization::GetText(TEXT("HUD.Win.Height")),
		FText::AsNumber(Run->GetGoalProgressMeters(), &Options)));
	WinPeak->SetText(FText::Format(FCheeseRollLocalization::GetText(TEXT("HUD.Win.Best")),
		FText::AsNumber(Run->GetBestHeightMeters(), &Options)));
	WinFalls->SetText(FText::Format(FCheeseRollLocalization::GetText(TEXT("HUD.Falls")), FText::AsNumber(Run->GetFalls())));
	WinTimeText->SetText(FText::Format(FCheeseRollLocalization::GetText(TEXT("HUD.Win.Time")), TimeText->GetText()));
}

void SCheeseRollHUD::ShowWinScreen()
{
	// Финиш может прийти между обновлениями таймера.
	RefreshTimeAndGoal();
	RefreshResults();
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
	LastPrompt = INDEX_NONE;
	LastDistanceCm = LastFalls = INDEX_NONE;
	RefreshCounters();
	RefreshTimeAndGoal();
	if (MessageRemaining > 0.f)
	{
		MessageText->SetText(FCheeseRollLocalization::GetText(*MessageKey));
	}
	if (WinPanel->GetVisibility().IsVisible())
	{
		RefreshResults();
	}
}
