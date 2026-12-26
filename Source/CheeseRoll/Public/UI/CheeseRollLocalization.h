#pragma once

#include "CoreMinimal.h"
#include "UI/CheeseRollProfile.h"

/**
 * Статическая таблица строк EN/RU (F2): меню, вкладки настроек, HUD-подписи, скины.
 * Текущий язык синхронизирует UCheeseRollUIManager из профиля.
 */
class FCheeseRollLocalization
{
public:
	/** Менеджер вызывает при загрузке/смене языка профиля. */
	static void SetLanguage(ERollLanguage InLanguage) { CurrentLanguage = InLanguage; }
	static ERollLanguage GetLanguage() { return CurrentLanguage; }

	/** Строка по ключу на текущем языке; фолбэк EN, затем сам ключ. */
	static FString Get(const TCHAR* Key);

	/** То же, но сразу FText (для виджетов). */
	static FText GetText(const TCHAR* Key) { return FText::FromString(Get(Key)); }

private:
	struct FEntry
	{
		const TCHAR* Key;
		const TCHAR* English;
		const TCHAR* Russian;
	};

	static ERollLanguage CurrentLanguage;
};
