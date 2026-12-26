// Copyright CheeseRoll. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "UI/CheeseRollUIStyle.h"

class SButton;

/** Меню меняет только экипировку. Доступность скинов определяет профиль. */
class SCheeseRollSkinsMenu : public SCompoundWidget
{
	SLATE_DECLARE_WIDGET(SCheeseRollSkinsMenu, SCompoundWidget)
public:
	SLATE_BEGIN_ARGS(SCheeseRollSkinsMenu)
	{
		_Visibility = EVisibility::SelfHitTestInvisible;
	}
		SLATE_EVENT(FSimpleDelegate, OnChanged)
		SLATE_EVENT(FSimpleDelegate, OnBack)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetProfile(UCheeseRollProfile* InProfile);
	void RefreshLocalizedText();

private:
	struct FCard
	{
		ECheeseSkin Skin;
		TSharedPtr<STextBlock> LockedLabel;
		TSharedPtr<STextBlock> ActionLabel;
		TSharedPtr<SButton> Button;
	};

	TSharedRef<SWidget> MakeCard(ECheeseSkin Skin, const TCHAR* LocKey);
	FReply ToggleSkin(ECheeseSkin Skin);
	void RefreshCards();

	TWeakObjectPtr<UCheeseRollProfile> Profile;
	FSimpleDelegate OnChanged;
	FSimpleDelegate OnBack;
	CheeseRollUIStyle::FLocalizedTexts LocalizedTexts;
	TArray<FCard> Cards;
};
