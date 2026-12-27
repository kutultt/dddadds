// Copyright CheeseRoll. All Rights Reserved.

#include "UI/SCheeseRollSettingsMenu.h"

#include "UI/CheeseRollLocalization.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

SLATE_IMPLEMENT_WIDGET(SCheeseRollSettingsMenu)
void SCheeseRollSettingsMenu::PrivateRegisterAttributes(FSlateAttributeInitializer&) {}

namespace CheeseRollSettings
{
	struct FActionRow
	{
		ERollInputAction Action;
		const TCHAR* LocKey;
	};

	constexpr FActionRow Actions[] =
	{
		{ ERollInputAction::RollForward, TEXT("Action.RollForward") },
		{ ERollInputAction::RollBack,    TEXT("Action.RollBack") },
		{ ERollInputAction::SteerLeft,   TEXT("Action.SteerLeft") },
		{ ERollInputAction::SteerRight,  TEXT("Action.SteerRight") },
		{ ERollInputAction::Jump,        TEXT("Action.Jump") },
		{ ERollInputAction::Sprint,      TEXT("Action.Sprint") },
		{ ERollInputAction::Respawn,     TEXT("Action.Respawn") },
		{ ERollInputAction::Pause,       TEXT("Action.Pause") },
		{ ERollInputAction::PuzzleUse,   TEXT("Action.PuzzleUse") },
	};

	TSharedRef<SWidget> MakeChoice(const TSharedRef<STextBlock>& Label,
		TFunction<bool()> IsActive, TFunction<void()> OnPick)
	{
		using namespace CheeseRollUIStyle;
		return SNew(SButton)
			.ContentPadding(FMargin(0.f))
			.OnClicked_Lambda([Pick = MoveTemp(OnPick)]()
			{
				Pick();
				return FReply::Handled();
			})
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor_Lambda([Active = MoveTemp(IsActive)]()
				{
					return FSlateColor(Active() ? PanelActive : Panel);
				})
				.Padding(10.f, 8.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					Label
				]
			];
	}

	TSharedRef<SWidget> MakeFixedChoiceButton(const FString& Caption,
		TFunction<bool()> IsActive, TFunction<void()> OnPick)
	{
		return MakeChoice(SNew(STextBlock).Text(FText::FromString(Caption))
			.Font(CheeseRollUIStyle::ButtonFont()).ColorAndOpacity(CheeseRollUIStyle::TextMain),
			MoveTemp(IsActive), MoveTemp(OnPick));
	}
}

void SCheeseRollSettingsMenu::Construct(const FArguments& InArgs)
{
	using namespace CheeseRollUIStyle;
	OnChanged = InArgs._OnChanged;
	OnBack = InArgs._OnBack;

	const TSharedRef<SOverlay> Body = SNew(SOverlay);
	TabPanels.Add(BuildControlsTab());
	TabPanels.Add(BuildSensitivityTab());
	TabPanels.Add(BuildLanguageTab());
	TabPanels.Add(BuildGraphicsTab());
	for (const TSharedRef<SWidget>& Tab : TabPanels)
	{
		Body->AddSlot()[Tab];
	}

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(Background).Padding(24.f)
		.HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(960.f).HeightOverride(710.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					MakeLocalizedText(LocalizedTexts, TEXT("Settings.Title"), HeaderFont(), Accent)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 16.f)
				[
					BuildTabBar()
				]
				+ SVerticalBox::Slot().FillHeight(1.f)
				[
					Body
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 14.f, 0.f, 0.f)
				[
					SNew(SButton).ContentPadding(FMargin(50.f, 10.f)).ButtonColorAndOpacity(PanelActive)
					.OnClicked_Lambda([this]()
					{
						EndCapture();
						OnBack.ExecuteIfBound();
						return FReply::Handled();
					})
					[
						MakeLocalizedText(LocalizedTexts, TEXT("Settings.Back"), ButtonFont(), TextMain)
					]
				]
			]
		]
	];
	ShowTab(ETab::Controls);
	RefreshLocalizedText();
}

TSharedRef<SWidget> SCheeseRollSettingsMenu::BuildTabBar()
{
	const TSharedRef<SHorizontalBox> Tabs = SNew(SHorizontalBox);
	auto AddTab = [this, &Tabs](const TCHAR* LocKey, ETab Tab)
	{
		Tabs->AddSlot().Padding(3.f, 0.f)[MakeTabButton(LocKey, Tab)];
	};
	AddTab(TEXT("Settings.Tab.Controls"), ETab::Controls);
	AddTab(TEXT("Settings.Tab.Sensitivity"), ETab::Sensitivity);
	AddTab(TEXT("Settings.Tab.Language"), ETab::Language);
	AddTab(TEXT("Settings.Tab.Graphics"), ETab::Graphics);
	return Tabs;
}

TSharedRef<SWidget> SCheeseRollSettingsMenu::MakeTabButton(const TCHAR* LocKey, ETab InTab)
{
	using namespace CheeseRollUIStyle;
	TSharedRef<SBorder> Frame = SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).Padding(3.f)
		[
			SNew(SButton)
			.ButtonColorAndOpacity_Lambda([this, InTab]()
			{
				return ActiveTab == InTab ? PanelActive : Panel;
			})
			.ContentPadding(FMargin(8.f, 10.f)).HAlign(HAlign_Center)
			.OnClicked_Lambda([this, InTab]()
			{
				ShowTab(InTab);
				return FReply::Handled();
			})
			[
				MakeLocalizedText(LocalizedTexts, LocKey, ButtonFont(), TextMain)
			]
		];
	TabButtonBorders.Add(Frame);
	return Frame;
}

void SCheeseRollSettingsMenu::ShowTab(ETab InTab)
{
	using namespace CheeseRollUIStyle;
	if (ActiveTab != InTab)
	{
		EndCapture();
	}
	ActiveTab = InTab;
	for (int32 Index = 0; Index < static_cast<int32>(ETab::Count); ++Index)
	{
		const bool bActive = Index == static_cast<int32>(ActiveTab);
		TabPanels[Index]->SetVisibility(bActive ? EVisibility::Visible : EVisibility::Collapsed);
		TabButtonBorders[Index]->SetBorderBackgroundColor(FSlateColor(bActive ? PanelActive : Panel));
	}
}

TSharedRef<SWidget> SCheeseRollSettingsMenu::MakeSectionHeader(const TCHAR* LocKey)
{
	using namespace CheeseRollUIStyle;
	return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(PanelActive).Padding(12.f, 5.f)
		[
			MakeLocalizedText(LocalizedTexts, LocKey, HeaderFont(), Accent)
		];
}

TSharedRef<SWidget> SCheeseRollSettingsMenu::BuildControlsTab()
{
	using namespace CheeseRollUIStyle;
	const TSharedRef<SScrollBox> Rows = SNew(SScrollBox);
	Rows->AddSlot().Padding(0.f, 4.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(0.28f)[SNullWidget::NullWidget]
		+ SHorizontalBox::Slot().FillWidth(0.30f).HAlign(HAlign_Center)
		[
			MakeLocalizedText(LocalizedTexts, TEXT("Settings.Keyboard"), ButtonFont(), TextDim)
		]
		+ SHorizontalBox::Slot().FillWidth(0.42f).HAlign(HAlign_Center)
		[
			MakeLocalizedText(LocalizedTexts, TEXT("Settings.Gamepad"), ButtonFont(), TextDim)
		]
	];

	for (const CheeseRollSettings::FActionRow& Row : CheeseRollSettings::Actions)
	{
		Rows->AddSlot().Padding(0.f, 3.f)[MakeBindingRow(Row.Action)];
	}

	Rows->AddSlot().HAlign(HAlign_Center).Padding(0.f, 8.f)
	[
		SNew(SBox).Visibility_Lambda([this]()
		{
			return bCapturing && !bCapturingGamepad ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
		})
		[
			MakeLocalizedText(LocalizedTexts, TEXT("Settings.CancelHint"), BodyFont(), Accent)
		]
	];
	return Rows;
}

TSharedRef<SWidget> SCheeseRollSettingsMenu::MakeBindingRow(ERollInputAction Action)
{
	using namespace CheeseRollUIStyle;
	auto MakeBinding = [this, Action](bool bForGamepad)
	{
		TSharedRef<STextBlock> Text = SNew(STextBlock).Font(BodyFont()).AutoWrapText(true)
			.Justification(ETextJustify::Center);
		(bForGamepad ? GamepadKeyLabels : KeyboardKeyLabels).Add(Action, Text);
		return SNew(SButton)
			.ButtonColorAndOpacity(PanelActive).HAlign(HAlign_Center).VAlign(VAlign_Center)
			.ContentPadding(FMargin(6.f, 8.f))
			.OnClicked_Lambda([this, Action, bForGamepad]()
			{
				BeginCapture(Action, bForGamepad);
				return FReply::Handled();
			})
			[
				Text
			];
	};

	const auto& Row = CheeseRollSettings::Actions[static_cast<uint8>(Action)];
	check(Row.Action == Action);
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(0.28f).VAlign(VAlign_Center).Padding(12.f, 0.f)
		[
			MakeLocalizedText(LocalizedTexts, Row.LocKey, BodyFont(), TextMain)
		]
		+ SHorizontalBox::Slot().FillWidth(0.30f).Padding(4.f, 0.f)[MakeBinding(false)]
		+ SHorizontalBox::Slot().FillWidth(0.42f).Padding(4.f, 0.f)[MakeBinding(true)];
}

void SCheeseRollSettingsMenu::BeginCapture(ERollInputAction Action, bool bInGamepad)
{
	if (!Profile)
	{
		return;
	}
	EndCapture();
	bCapturing = true;
	bCapturingGamepad = bInGamepad;
	CapturingAction = Action;
	RefreshBindingLabel(Action, bInGamepad);
}

void SCheeseRollSettingsMenu::EndCapture()
{
	if (bCapturing)
	{
		bCapturing = false;
		bCapturingGamepad = false;
		RefreshBindingLabel(CapturingAction, false);
		RefreshBindingLabel(CapturingAction, true);
	}
}

bool SCheeseRollSettingsMenu::HandleCaptureKeyEvent(const FKey& Key)
{
	if (!bCapturing)
	{
		return false;
	}
	if (!Profile || Key == EKeys::Escape)
	{
		EndCapture();
		return true;
	}
	if (!Key.IsValid())
	{
		return false;
	}
	if (Key.IsGamepadKey() != bCapturingGamepad) return true;

	for (const auto& Entry : Profile->Bindings)
	{
		if (Entry.Key == CapturingAction) continue;
		if (Entry.Key != ERollInputAction::PuzzleUse && CapturingAction != ERollInputAction::PuzzleUse) continue;
		if (Key == Entry.Value.Keyboard || Key == Entry.Value.Gamepad)
		{
			const auto& Labels = bCapturingGamepad ? GamepadKeyLabels : KeyboardKeyLabels;
			Labels.FindChecked(CapturingAction)->SetText(FCheeseRollLocalization::GetText(TEXT("Settings.InUse")));
			return true;
		}
	}

	FCGActionBinding& Binding = Profile->Bindings.FindOrAdd(CapturingAction);
	(bCapturingGamepad ? Binding.Gamepad : Binding.Keyboard) = Key;
	EndCapture();
	NotifyChanged();
	return true;
}

void SCheeseRollSettingsMenu::RefreshBindingLabel(ERollInputAction Action, bool bGamepad)
{
	using namespace CheeseRollUIStyle;
	const TSharedRef<STextBlock>& Label = (bGamepad ? GamepadKeyLabels : KeyboardKeyLabels).FindChecked(Action);
	if (bCapturing && CapturingAction == Action && bCapturingGamepad == bGamepad)
	{
		Label->SetText(FCheeseRollLocalization::GetText(bGamepad ? TEXT("Settings.PressButton") : TEXT("Settings.PressKey")));
		Label->SetColorAndOpacity(FSlateColor(Accent));
		return;
	}

	const FCGActionBinding* Binding = Profile ? Profile->Bindings.Find(Action) : nullptr;
	const FKey Key = Binding ? (bGamepad ? Binding->Gamepad : Binding->Keyboard) : FKey();
	Label->SetText(Key.IsValid() ? FText::FromString(Key.ToString()) :
		FCheeseRollLocalization::GetText(bGamepad ? TEXT("Settings.Gamepad") : TEXT("Settings.Keyboard")));
	Label->SetColorAndOpacity(FSlateColor(TextMain));
}

TSharedRef<SWidget> SCheeseRollSettingsMenu::MakeSliderRow(
	const TCHAR* LocKey, float MinValue, float MaxValue, float StepSize,
	TFunction<float()> GetValue, TFunction<void(float)> SetValue, TFunction<FString()> FormatValue)
{
	using namespace CheeseRollUIStyle;
	const TSharedRef<SSlider> Slider = SNew(SSlider)
		.MinValue(MinValue).MaxValue(MaxValue).StepSize(StepSize)
		.SliderHandleColor(Accent).SliderBarColor(TextDim)
		.OnValueChanged_Lambda([this, MinValue, MaxValue, StepSize, GetValue, SetValue](float NewValue)
		{
			const float Rounded = MinValue + FMath::GridSnap(NewValue - MinValue, StepSize);
			const float Clamped = FMath::Clamp(Rounded, MinValue, MaxValue);
			if (Profile && !FMath::IsNearlyEqual(GetValue(), Clamped))
			{
				SetValue(Clamped);
				NotifyChanged();
			}
		});

	// SetProfile вызывается после Construct. Привязка читает и первое сохранённое значение.
	Slider->SetValue(TAttribute<float>::CreateLambda([GetValue]() { return GetValue(); }));

	return SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(Panel).Padding(14.f, 12.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.4f).VAlign(VAlign_Center)
			[
				MakeLocalizedText(LocalizedTexts, LocKey, BodyFont(), TextMain)
			]
			+ SHorizontalBox::Slot().FillWidth(0.6f).VAlign(VAlign_Center).Padding(16.f, 0.f)[Slider]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(64.f).HAlign(HAlign_Right)
				[
					SNew(STextBlock).Font(ButtonFont()).ColorAndOpacity(Accent)
					.Text_Lambda([GetValue, FormatValue, Previous = -1.f, Display = FText::GetEmpty()]() mutable
					{
						const float Current = GetValue();
						if (Previous != Current)
						{
							Previous = Current;
							Display = FText::FromString(FormatValue());
						}
						return Display;
					})
				]
			]
		];
}

TSharedRef<SWidget> SCheeseRollSettingsMenu::BuildSensitivityTab()
{
	auto MakeSensitivity = [this](const TCHAR* LocKey, float UCheeseRollProfile::* Field)
	{
		auto Read = [this, Field]() { return Profile ? Profile->*Field : 1.f; };
		return MakeSliderRow(LocKey, 0.1f, 5.f, 0.1f, Read,
			[this, Field](float NewValue) { Profile->*Field = NewValue; },
			[Read]() { return FString::Printf(TEXT("%.1f"), Read()); });
	};
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
		[
			MakeSensitivity(TEXT("Settings.MouseYaw"), &UCheeseRollProfile::MouseYaw)
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
		[
			MakeSensitivity(TEXT("Settings.StickScale"), &UCheeseRollProfile::StickScale)
		];
}

TSharedRef<SWidget> SCheeseRollSettingsMenu::BuildLanguageTab()
{
	auto LanguageButton = [this](const TCHAR* Caption, ERollLanguage Language)
	{
		return CheeseRollSettings::MakeFixedChoiceButton(Caption,
			[this, Language]() { return Profile && Profile->Language == Language; },
			[this, Language]() { SetLanguage(Language); });
	};
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().Padding(3.f)[LanguageButton(TEXT("English"), ERollLanguage::English)]
			+ SHorizontalBox::Slot().Padding(3.f)[LanguageButton(TEXT("Русский"), ERollLanguage::Russian)]
		];
}

void SCheeseRollSettingsMenu::SetLanguage(ERollLanguage InLanguage)
{
	if (Profile && Profile->Language != InLanguage)
	{
		Profile->Language = InLanguage;
		FCheeseRollLocalization::SetLanguage(InLanguage);
		NotifyChanged();
		RefreshLocalizedText();
	}
}

TSharedRef<SWidget> SCheeseRollSettingsMenu::MakeChoiceButton(
	const TCHAR* LocKey, TFunction<bool()> IsActive, TFunction<void()> OnPick)
{
	using namespace CheeseRollUIStyle;
	return CheeseRollSettings::MakeChoice(
		MakeLocalizedText(LocalizedTexts, LocKey, ButtonFont(), TextMain),
		MoveTemp(IsActive), MoveTemp(OnPick));
}

TSharedRef<SWidget> SCheeseRollSettingsMenu::BuildGraphicsTab()
{
	using namespace CheeseRollUIStyle;
	const TSharedRef<SScrollBox> Rows = SNew(SScrollBox);
	auto AddSection = [this, &Rows](const TCHAR* LocKey)
	{
		Rows->AddSlot().Padding(0.f, 6.f, 0.f, 2.f)[MakeSectionHeader(LocKey)];
		TSharedRef<SHorizontalBox> Choices = SNew(SHorizontalBox);
		Rows->AddSlot()[Choices];
		return Choices;
	};

	auto AddOption = [this](const TSharedRef<SHorizontalBox>& Choices, const TCHAR* LocKey, auto Field, auto Option)
	{
		Choices->AddSlot().Padding(3.f)
		[
			MakeChoiceButton(LocKey,
				[this, Field, Option]() { return Profile && Profile->*Field == Option; },
				[this, Field, Option]()
				{
					if (Profile && Profile->*Field != Option)
					{
						Profile->*Field = Option;
						NotifyChanged();
					}
				})
		];
	};

	const auto Presets = AddSection(TEXT("Settings.Preset"));
	AddOption(Presets, TEXT("Settings.Preset.Low"), &UCheeseRollProfile::GraphicsPreset, ERollGraphicsPreset::Low);
	AddOption(Presets, TEXT("Settings.Preset.Medium"), &UCheeseRollProfile::GraphicsPreset, ERollGraphicsPreset::Medium);
	AddOption(Presets, TEXT("Settings.Preset.High"), &UCheeseRollProfile::GraphicsPreset, ERollGraphicsPreset::High);
	AddOption(Presets, TEXT("Settings.Preset.Epic"), &UCheeseRollProfile::GraphicsPreset, ERollGraphicsPreset::Epic);

	Rows->AddSlot().Padding(0.f, 8.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()[MakeSectionHeader(TEXT("Settings.Shadows"))]
		+ SHorizontalBox::Slot().AutoWidth().Padding(6.f, 0.f)
		[
			SNew(SBox).WidthOverride(150.f)
			[
				CheeseRollSettings::MakeChoice(
					SNew(STextBlock).Font(ButtonFont()).ColorAndOpacity(TextMain)
					.Text_Lambda([this, On = FText::FromString(TEXT("ON")), Off = FText::FromString(TEXT("OFF"))]()
					{
						return Profile && Profile->bShadows ? On : Off;
					}),
					[this]() { return Profile && Profile->bShadows; },
					[this]()
					{
						if (Profile)
						{
							Profile->bShadows = !Profile->bShadows;
							NotifyChanged();
						}
					})
			]
		]
	];

	auto ReadDistance = [this]() { return Profile ? Profile->ViewDistance : 1.f; };
	Rows->AddSlot()
	[
		MakeSliderRow(TEXT("Settings.ViewDistance"), 0.5f, 2.f, 0.05f, ReadDistance,
			[this](float NewValue) { Profile->ViewDistance = NewValue; },
			[ReadDistance]() { return FString::Printf(TEXT("%.2f"), ReadDistance()); })
	];

	const auto Limits = AddSection(TEXT("Settings.FPSCap"));
	AddOption(Limits, TEXT("Settings.FPSCap.Unlimited"), &UCheeseRollProfile::FPSCap, 0);
	for (const int32 Limit : { 30, 60, 120, 144, 240 })
	{
		Limits->AddSlot().Padding(3.f)
		[
			CheeseRollSettings::MakeFixedChoiceButton(FString::FromInt(Limit),
				[this, Limit]() { return Profile && Profile->FPSCap == Limit; },
				[this, Limit]()
				{
					if (Profile && Profile->FPSCap != Limit)
					{
						Profile->FPSCap = Limit;
						NotifyChanged();
					}
				})
		];
	}

	const auto Modes = AddSection(TEXT("Settings.WindowMode"));
	AddOption(Modes, TEXT("Settings.Window.Windowed"), &UCheeseRollProfile::WindowMode, ERollWindowMode::Windowed);
	AddOption(Modes, TEXT("Settings.Window.Borderless"), &UCheeseRollProfile::WindowMode, ERollWindowMode::Borderless);
	AddOption(Modes, TEXT("Settings.Window.Fullscreen"), &UCheeseRollProfile::WindowMode, ERollWindowMode::Fullscreen);
	return Rows;
}

void SCheeseRollSettingsMenu::RefreshLocalizedText()
{
	CheeseRollUIStyle::RefreshLocalizedTexts(LocalizedTexts);
	for (const CheeseRollSettings::FActionRow& Row : CheeseRollSettings::Actions)
	{
		RefreshBindingLabel(Row.Action, false);
		RefreshBindingLabel(Row.Action, true);
	}
	// Значения слайдеров, тени и цвет вариантов привязаны к полям профиля.
	ShowTab(ActiveTab);
}
