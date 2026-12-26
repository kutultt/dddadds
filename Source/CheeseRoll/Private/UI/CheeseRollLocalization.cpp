#include "UI/CheeseRollLocalization.h"

ERollLanguage FCheeseRollLocalization::CurrentLanguage = ERollLanguage::English;

FString FCheeseRollLocalization::Get(const TCHAR* Key)
{
	// Таблица строк (F2). Английский — базовый, русский — полный перевод.
	static const FEntry Table[] =
	{
		// --- Главное меню / пауза ---
		{ TEXT("Menu.Title"),            TEXT("CHEESEROLL"),                 TEXT("CHEESEROLL") },
		{ TEXT("Menu.Play"),             TEXT("Play"),                      TEXT("Играть") },
		{ TEXT("Menu.Continue"),         TEXT("Continue"),                  TEXT("Продолжить") },
		{ TEXT("Menu.Settings"),         TEXT("Settings"),                  TEXT("Настройки") },
		{ TEXT("Menu.Skins"),            TEXT("Skins"),                     TEXT("Скины") },
		{ TEXT("Menu.Quit"),             TEXT("Quit"),                      TEXT("Выход") },

		// --- Настройки: вкладки и общее ---
		{ TEXT("Settings.Title"),              TEXT("Settings"),              TEXT("Настройки") },
		{ TEXT("Settings.Tab.Controls"),       TEXT("Controls"),              TEXT("Управление") },
		{ TEXT("Settings.Tab.Sensitivity"),    TEXT("Sensitivity"),           TEXT("Сенса") },
		{ TEXT("Settings.Tab.Language"),       TEXT("Language"),              TEXT("Язык") },
		{ TEXT("Settings.Tab.Graphics"),       TEXT("Graphics"),              TEXT("Графика") },
		{ TEXT("Settings.Back"),               TEXT("Back"),                  TEXT("Назад") },
		{ TEXT("Settings.PressKey"),           TEXT("Press a key..."),        TEXT("Нажмите клавишу...") },
		{ TEXT("Settings.PressButton"),        TEXT("Press a button..."),     TEXT("Нажмите кнопку...") },
		{ TEXT("Settings.CancelHint"),         TEXT("Esc - cancel"),          TEXT("Esc - отмена") },
		{ TEXT("Settings.Keyboard"),           TEXT("Keyboard"),              TEXT("Клавиатура") },
		{ TEXT("Settings.Gamepad"),            TEXT("Gamepad"),               TEXT("Геймпад") },
		{ TEXT("Settings.MouseYaw"),           TEXT("Mouse sensitivity"),     TEXT("Чувствительность мыши") },
		{ TEXT("Settings.StickScale"),         TEXT("Stick sensitivity"),     TEXT("Чувствительность стика") },

		// --- Настройки: графика ---
		{ TEXT("Settings.Preset"),             TEXT("Quality preset"),        TEXT("Пресет качества") },
		{ TEXT("Settings.Shadows"),            TEXT("Shadows"),               TEXT("Тени") },
		{ TEXT("Settings.ViewDistance"),       TEXT("View distance"),         TEXT("Дальность прорисовки") },
		{ TEXT("Settings.FPSCap"),             TEXT("FPS limit"),             TEXT("Лимит FPS") },
		{ TEXT("Settings.FPSCap.Unlimited"),   TEXT("Unlimited"),             TEXT("Без лимита") },
		{ TEXT("Settings.WindowMode"),         TEXT("Window mode"),           TEXT("Оконный режим") },
		{ TEXT("Settings.Window.Windowed"),    TEXT("Windowed"),              TEXT("В окне") },
		{ TEXT("Settings.Window.Borderless"),  TEXT("Borderless"),            TEXT("Без рамки") },
		{ TEXT("Settings.Window.Fullscreen"),  TEXT("Fullscreen"),            TEXT("На весь экран") },
		{ TEXT("Settings.Preset.Low"),         TEXT("Low"),                   TEXT("Низкий") },
		{ TEXT("Settings.Preset.Medium"),      TEXT("Medium"),                TEXT("Средний") },
		{ TEXT("Settings.Preset.High"),        TEXT("High"),                  TEXT("Высокий") },
		{ TEXT("Settings.Preset.Epic"),        TEXT("Epic"),                  TEXT("Эпик") },

		// --- Действия (вкладка «Управление», F1) ---
		{ TEXT("Action.RollForward"), TEXT("Roll forward"), TEXT("Вперёд (газ)") },
		{ TEXT("Action.RollBack"),    TEXT("Roll back"),    TEXT("Назад (тормоз)") },
		{ TEXT("Action.SteerLeft"),   TEXT("Steer left"),   TEXT("Руль влево") },
		{ TEXT("Action.SteerRight"),  TEXT("Steer right"),  TEXT("Руль вправо") },
		{ TEXT("Action.Jump"),        TEXT("Jump"),         TEXT("Прыжок") },
		{ TEXT("Action.Sprint"),      TEXT("Sprint"),       TEXT("Бег") },
		{ TEXT("Action.Respawn"),     TEXT("Respawn"),      TEXT("Респаун") },
		{ TEXT("Action.Pause"),       TEXT("Pause"),        TEXT("Пауза") },

		// --- HUD (F4/F6) ---
		{ TEXT("HUD.Time"),                 TEXT("TIME"),                          TEXT("ВРЕМЯ") },
		{ TEXT("HUD.Checkpoint"),           TEXT("CHECKPOINT {0}/{1}"),            TEXT("ЧЕКПОИНТ {0}/{1}") },
		{ TEXT("HUD.Falls"),                TEXT("Falls: {0}"),                    TEXT("Падения: {0}") },
		{ TEXT("HUD.Goal"),                 TEXT("🏁 {0} / {1} m"), TEXT("🏁 {0} / {1} м") },
		{ TEXT("HUD.Message.Checkpoint"),   TEXT("Checkpoint!"),                   TEXT("Чекпоинт!") },
		{ TEXT("HUD.Message.Fall"),         TEXT("Fall! Back to checkpoint"),      TEXT("Падение! Возвращаемся на чекпоинт") },
		{ TEXT("HUD.Win.Title"),            TEXT("You made it!"),                  TEXT("Ты доехал!") },
		{ TEXT("HUD.Win.Time"),             TEXT("Time: {0}"),                     TEXT("Время: {0}") },
		{ TEXT("HUD.Win.Again"),            TEXT("Again"),                         TEXT("Заново") },
		{ TEXT("HUD.Win.Menu"),             TEXT("Main menu"),                     TEXT("Главное меню") },

		// --- Скины (F5) ---
		{ TEXT("Skin.White"),    TEXT("White"),           TEXT("Белый") },
		{ TEXT("Skin.SantaHat"), TEXT("Santa Hat"),       TEXT("Новогодняя шапка") },
		{ TEXT("Skin.NJacket"),  TEXT("New Year Jacket"), TEXT("Новогодняя куртка") },
		{ TEXT("Skin.NPants"),   TEXT("New Year Pants"), TEXT("Новогодние штаны") },
		{ TEXT("Skin.Locked"),   TEXT("Not found"),       TEXT("Не найдено") },
		{ TEXT("Skin.Equip"),    TEXT("Equip"),           TEXT("Надеть") },
		{ TEXT("Skin.Unequip"),  TEXT("Remove"),          TEXT("Снять") },
	};

	const bool bRussian = (CurrentLanguage == ERollLanguage::Russian);

	for (const FEntry& Entry : Table)
	{
		if (FCString::Strcmp(Entry.Key, Key) == 0)
		{
			const TCHAR* Value = bRussian ? Entry.Russian : Entry.English;
			if (Value && Value[0] != TEXT('\0'))
			{
				return FString(Value);
			}
			// Пустой перевод — фолбэк на английский.
			if (Entry.English && Entry.English[0] != TEXT('\0'))
			{
				return FString(Entry.English);
			}
			break;
		}
	}

	// Ключ не найден — возвращаем его же (видно в UI при ошибке).
	return FString(Key);
}
