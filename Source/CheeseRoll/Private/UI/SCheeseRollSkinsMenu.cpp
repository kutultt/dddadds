// Copyright CheeseRoll. All Rights Reserved.

#include "UI/SCheeseRollSkinsMenu.h"

#include "UI/CheeseRollLocalization.h"
#include "UI/CheeseRollProfile.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"

SLATE_IMPLEMENT_WIDGET(SCheeseRollSkinsMenu)
void SCheeseRollSkinsMenu::PrivateRegisterAttributes(FSlateAttributeInitializer&) {}

void SCheeseRollSkinsMenu::Construct(const FArguments& InArgs)
{
	using namespace CheeseRollUIStyle;
	OnChanged = InArgs._OnChanged;
	OnBack = InArgs._OnBack;

	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	auto AddCard = [this, &List](ECheeseSkin Skin, const TCHAR* LocKey)
	{
		List->AddSlot().AutoHeight().Padding(0.f, 5.f)
		[
			MakeCard(Skin, LocKey)
		];
	};
	AddCard(ECheeseSkin::White, TEXT("Skin.White"));
	AddCard(ECheeseSkin::SantaHat, TEXT("Skin.SantaHat"));
	AddCard(ECheeseSkin::NJacket, TEXT("Skin.NJacket"));
	AddCard(ECheeseSkin::NPants, TEXT("Skin.NPants"));

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(Background)
		.Padding(24.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(720.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 24.f)
				[
					MakeLocalizedText(LocalizedTexts, TEXT("Menu.Skins"), TitleFont(), Accent)
				]
				+ SVerticalBox::Slot().FillHeight(1.f)
				[
					SNew(SScrollBox)
					+ SScrollBox::Slot()
					[
						List
					]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 24.f, 0.f, 0.f)
				[
					SNew(SButton)
					.ButtonColorAndOpacity(PanelActive).ContentPadding(FMargin(50.f, 10.f))
					.OnClicked_Lambda([this]()
					{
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
	RefreshCards();
}

TSharedRef<SWidget> SCheeseRollSkinsMenu::MakeCard(ECheeseSkin Skin, const TCHAR* LocKey)
{
	using namespace CheeseRollUIStyle;
	FCard& Card = Cards.AddDefaulted_GetRef();
	Card.Skin = Skin;
	Card.LockedLabel = MakeLocalizedText(LocalizedTexts, TEXT("Skin.Locked"), BodyFont(), Locked);

	return SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(Panel).Padding(22.f, 14.f)
		[
			SNew(SBox).MinDesiredHeight(48.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f, 0.f)
				[
					MakeLocalizedText(LocalizedTexts, LocKey, HeaderFont(), TextMain)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					Card.LockedLabel.ToSharedRef()
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SAssignNew(Card.Button, SButton)
					.ButtonColorAndOpacity(PanelActive)
					.OnClicked(this, &SCheeseRollSkinsMenu::ToggleSkin, Skin)
					.ContentPadding(FMargin(10.f, 8.f))
					[
						SNew(SBox).WidthOverride(140.f).HAlign(HAlign_Center)
						[
							SAssignNew(Card.ActionLabel, STextBlock).Font(ButtonFont())
						]
					]
				]
			]
		];
}

void SCheeseRollSkinsMenu::SetProfile(UCheeseRollProfile* InProfile)
{
	Profile = InProfile;
	RefreshCards();
}

FReply SCheeseRollSkinsMenu::ToggleSkin(ECheeseSkin Skin)
{
	UCheeseRollProfile* Current = Profile.Get();
	if (!Current || !Current->UnlockedSkins.Contains(Skin))
	{
		return FReply::Handled();
	}

	TSet<ECheeseSkin>& Equipped = Current->EquippedSkins;
	if (!Equipped.Remove(Skin))
	{
		// Белая мышь заменяет модель целиком. Аксессуары можно сочетать.
		if (Skin == ECheeseSkin::White)
		{
			Equipped.Reset();
		}
		else
		{
			Equipped.Remove(ECheeseSkin::White);
		}
		Equipped.Add(Skin);
	}
	RefreshCards();
	OnChanged.ExecuteIfBound();
	return FReply::Handled();
}

void SCheeseRollSkinsMenu::RefreshCards()
{
	using namespace CheeseRollUIStyle;
	const UCheeseRollProfile* Current = Profile.Get();
	for (const FCard& Card : Cards)
	{
		const bool bUnlocked = Current && Current->UnlockedSkins.Contains(Card.Skin);
		Card.LockedLabel->SetVisibility(bUnlocked ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
		Card.Button->SetVisibility(bUnlocked ? EVisibility::Visible : EVisibility::Collapsed);
		if (bUnlocked)
		{
			const bool bEquipped = Current->EquippedSkins.Contains(Card.Skin);
			Card.ActionLabel->SetText(FCheeseRollLocalization::GetText(bEquipped ? TEXT("Skin.Unequip") : TEXT("Skin.Equip")));
			Card.ActionLabel->SetColorAndOpacity(FSlateColor(bEquipped ? Accent : TextMain));
		}
	}
}

void SCheeseRollSkinsMenu::RefreshLocalizedText()
{
	CheeseRollUIStyle::RefreshLocalizedTexts(LocalizedTexts);
	RefreshCards();
}
