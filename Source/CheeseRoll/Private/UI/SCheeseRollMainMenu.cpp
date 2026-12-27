#include "UI/SCheeseRollMainMenu.h"

#include "UI/CheeseRollUIStyle.h"
#include "DepthSave.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

SLATE_IMPLEMENT_WIDGET(SCheeseRollMainMenu)
void SCheeseRollMainMenu::PrivateRegisterAttributes(FSlateAttributeInitializer& AttributeInitializer) {}

void SCheeseRollMainMenu::Construct(const FArguments& InArgs)
{
	OnEvent = InArgs._OnEvent;
	auto Title = CheeseRollUIStyle::MakeLocalizedText(LocalizedTexts, TEXT("Menu.Title"),
		CheeseRollUIStyle::TitleFont(), CheeseRollUIStyle::Accent);
	auto Subtitle=CheeseRollUIStyle::MakeLocalizedText(LocalizedTexts,TEXT("Menu.Subtitle"),
		CheeseRollUIStyle::ButtonFont(),CheeseRollUIStyle::TextMain);
	Subtitle->SetAutoWrapText(false);
	Subtitle->SetShadowOffset(FVector2D(1.f,2.f));
	Title->SetShadowOffset(FVector2D(2.f, 3.f));
	Title->SetShadowColorAndOpacity(FLinearColor(.012f, .031f, .041f, .95f));

	ChildSlot
	[
		SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(42.f, 0.f)
		[
			SNew(SVerticalBox)
			// Заголовок
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 0.f, 0.f, 4.f)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				Title
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,0,0,10)
			[ Subtitle ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[ SAssignNew(MemoryCount,STextBlock).Font(CheeseRollUIStyle::ButtonFont()).ColorAndOpacity(CheeseRollUIStyle::Accent).Margin(FMargin(0,4,0,12)) ]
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
					SAssignNew(ContinueRow,SBox)
					[
						MakeMenuButton(TEXT("Menu.Continue"),ECheeseRollMainMenuEvent::Resume)
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f,6.f).HAlign(HAlign_Center)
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
					SAssignNew(SkinsRow,SBox)[MakeMenuButton(TEXT("Menu.Skins"), ECheeseRollMainMenuEvent::Skins)]
				]
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(8.f, 6.f)
			.HAlign(HAlign_Center)
			[
				SNew(SBox).WidthOverride(320.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[ SAssignNew(QuitRow,SBox)[MakeMenuButton(TEXT("Menu.Quit"), ECheeseRollMainMenuEvent::Quit)] ]
					+ SVerticalBox::Slot().AutoHeight()
					[ SAssignNew(BackRow,SBox)[MakeMenuButton(TEXT("HUD.Win.Menu"), ECheeseRollMainMenuEvent::ReturnToMenu)] ]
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
		.ContentPadding(0.f)
		.ButtonColorAndOpacity(CheeseRollUIStyle::PanelActive)
		.OnClicked_Lambda([this, EventCopy]() -> FReply
		{
			OnEvent.Broadcast(EventCopy);
			return FReply::Handled();
		})
		[
			SNew(SBorder)
			.Padding(18.f, 12.f)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(.025f, .059f, .074f, .97f))
			[
				Label
			]
		];
}

void SCheeseRollMainMenu::SetPauseMode(bool bInPauseMode)
{
	bPauseMode = bInPauseMode;
	MemoryCount->SetVisibility(bPauseMode?EVisibility::HitTestInvisible:EVisibility::Collapsed);
	MemoryCount->SetText(FText::Format(FCheeseRollLocalization::GetText(TEXT("Memory.Counter")),FText::AsNumber(FoundCount)));
	const EVisibility Front = bPauseMode ? EVisibility::Collapsed : EVisibility::Visible;
	ContinueRow->SetVisibility(Front);
	SkinsRow->SetVisibility(Front);
	QuitRow->SetVisibility(Front);
	BackRow->SetVisibility(bPauseMode ? EVisibility::Visible : EVisibility::Collapsed);
	if (!bPauseMode) ContinueRow->SetEnabled(UDepthSave::Read()!=nullptr);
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
