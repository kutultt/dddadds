#pragma once

#include "CoreMinimal.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
#include "UI/CheeseRollLocalization.h"

/**
 * Общие стили Pure Slate UI CheeseRoll: палитра, шрифты, обновление локализованных надписей.
 * Заголовочный файл без .cpp — только inline-хелперы.
 */
namespace CheeseRollUIStyle
{
	inline const FLinearColor Background = FLinearColor(0.05f, 0.06f, 0.08f, 0.96f);
	inline const FLinearColor Panel = FLinearColor(0.12f, 0.13f, 0.16f, 1.0f);
	inline const FLinearColor PanelActive = FLinearColor(0.22f, 0.24f, 0.30f, 1.0f);
	inline const FLinearColor Accent = FLinearColor(1.00f, 0.84f, 0.00f, 1.00f); // цвет сыра
	inline const FLinearColor TextMain = FLinearColor::White;
	inline const FLinearColor TextDim = FLinearColor(0.62f, 0.62f, 0.66f, 1.0f);
	inline const FLinearColor BarBack = FLinearColor(0.0f, 0.0f, 0.0f, 0.55f);
	inline const FLinearColor ChargeFill = FLinearColor(1.00f, 0.84f, 0.00f, 1.00f); // жёлтая шкала заряда прыжка
	inline const FLinearColor GoalFill = FLinearColor(0.30f, 0.85f, 0.35f, 1.00f);
	inline const FLinearColor Locked = FLinearColor(0.35f, 0.35f, 0.38f, 1.0f);

	inline FSlateFontInfo TitleFont() { return FCoreStyle::GetDefaultFontStyle("Bold", 40); }
	inline FSlateFontInfo HeaderFont() { return FCoreStyle::GetDefaultFontStyle("Bold", 18); }
	inline FSlateFontInfo ButtonFont() { return FCoreStyle::GetDefaultFontStyle("Bold", 15); }
	inline FSlateFontInfo BodyFont() { return FCoreStyle::GetDefaultFontStyle("Regular", 13); }
	inline FSlateFontInfo HudFont() { return FCoreStyle::GetDefaultFontStyle("Bold", 20); }
	inline FSlateFontInfo HudSmallFont() { return FCoreStyle::GetDefaultFontStyle("Bold", 14); }

	/** Привязка «виджет надписи → ключ локализации»; пересобирается при смене языка. */
	using FLocalizedTexts = TArray<TPair<TSharedRef<STextBlock>, FString>>;

	/** Создать надпись с фиксированным ключом локализации и зарегистрировать её для Refresh. */
	inline TSharedRef<STextBlock> MakeLocalizedText(
		FLocalizedTexts& OutRegistry,
		const TCHAR* LocKey,
		const FSlateFontInfo& Font,
		const FLinearColor& Color)
	{
		TSharedRef<STextBlock> Block = SNew(STextBlock)
			.Font(Font)
			.ColorAndOpacity(Color)
			.AutoWrapText(true);
		OutRegistry.Emplace(Block, FString(LocKey));
		Block->SetText(FText::FromString(FCheeseRollLocalization::Get(LocKey)));
		return Block;
	}

	/** Перевыставить все зарегистрированные надписи (вызывать после смены языка). */
	inline void RefreshLocalizedTexts(const FLocalizedTexts& Registry)
	{
		for (const TPair<TSharedRef<STextBlock>, FString>& Pair : Registry)
		{
			Pair.Key->SetText(FText::FromString(FCheeseRollLocalization::Get(*Pair.Value)));
		}
	}
}
