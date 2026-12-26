#include "UI/SCheeseRollMainMenu.h"

#include "UI/CheeseRollUIStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

SLATE_IMPLEMENT_WIDGET(SCheeseRollMainMenu)
void SCheeseRollMainMenu::PrivateRegisterAttributes(FSlateAttributeInitializer& AttributeInitializer) {}

void SCheeseRollMainMenu::Construct(const FArguments& InArgs)
{
	OnEvent = InArgs._OnEvent;

	ChildSlot
	[
		SNew(SBorder)
		.BorderBackgroundColor(CheeseRollUIStyle::Background)
		[
			SNew(SVerticalBox)
			// Заголовок
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 60.f, 0.f, 48.f)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				CheeseRollUIStyle::MakeLocalizedText(
					LocalizedTexts, TEXT("Menu.Title"),
					CheeseRollUIStyle::TitleFont(), CheeseRollUIStyle::Accent)
			]
			// Кнопки
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(8.f, 6.f)
			.HAlign(HAlign_Center)
			[
				SNew(SBox).WidthOverride(320.f)
				[
					MakeMenuButton(TEXT("Menu.Play"), ECheeseRollMainMenuEvent::Play)
				]
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(8.f, 6.f)
			.HAlign(HAlign_Center)
			[
				SNew(SBox).WidthOverride(320.f)
				[
					MakeMenuButton(TEXT("Menu.Settings"), ECheeseRollMainMenuEvent::Settings)
				]
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(8.f, 6.f)
			.HAlign(HAlign_Center)
			[
				SNew(SBox).WidthOverride(320.f)
				[
					MakeMenuButton(TEXT("Menu.Skins"), ECheeseRollMainMenuEvent::Skins)
				]
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(8.f, 6.f)
			.HAlign(HAlign_Center)
			[
				SNew(SBox).WidthOverride(320.f)
				[
					MakeMenuButton(TEXT("Menu.Quit"), ECheeseRollMainMenuEvent::Quit)
				]
			]
		]
	];
}

TSharedRef<SWidget> SCheeseRollMainMenu::MakeMenuButton(const TCHAR* LocKey, ECheeseRollMainMenuEvent Event)
{
	TSharedRef<STextBlock> Label = CheeseRollUIStyle::MakeLocalizedText(
		LocalizedTexts, LocKey, CheeseRollUIStyle::ButtonFont(), CheeseRollUIStyle::TextMain);

	if (Event == ECheeseRollMainMenuEvent::Play)
	{
		PlayButtonText = Label;
	}

	const ECheeseRollMainMenuEvent EventCopy = Event;
	return SNew(SButton)
		.OnClicked_Lambda([this, EventCopy]() -> FReply
		{
			OnEvent.Broadcast(EventCopy);
			return FReply::Handled();
		})
		[
			SNew(SBorder)
			.Padding(10.f)
			.BorderBackgroundColor(CheeseRollUIStyle::Panel)
			[
				Label
			]
		];
}

void SCheeseRollMainMenu::SetPauseMode(bool bInPauseMode)
{
	bPauseMode = bInPauseMode;
	if (PlayButtonText.IsValid())
	{
		PlayButtonText->SetText(FText::FromString(
			FCheeseRollLocalization::Get(bPauseMode ? TEXT("Menu.Continue") : TEXT("Menu.Play"))));
	}
}

void SCheeseRollMainMenu::RefreshLocalizedText()
{
	CheeseRollUIStyle::RefreshLocalizedTexts(LocalizedTexts);
	SetPauseMode(bPauseMode); // подпись Play/Continue тоже локазована
}
