#include "MenuManager.h"

std::string MenuManager::getKeyboard(MenuState state)
{
    switch (state)
    {
    case MenuState::Main:
        return R"JSON([["🌤 Погода","📅 Расписание"],["🔔 Напоминания","☑️ Задачи"],["📝 Заметки","📦 Другое"],["⚙️ Настройки","ℹ️ Помощь"],["🧠 AI-режим (скоро)"]])JSON";

    case MenuState::Weather:
        return R"JSON([["🌤 Сейчас","📅 Прогноз"],["📍 Выбрать город","🔔 Уведомления"],["⏰ Время уведомлений"],["🏠 Главное меню","⬅️ Назад"]])JSON";

    case MenuState::Schedule:
        return R"JSON([["📆 Календарь месяца","📅 Сегодня"],["🗓 Неделя","➕ Добавить событие"],["🏠 Главное меню","⬅️ Назад"]])JSON";

    case MenuState::Reminders:
        return R"JSON([["➕ Создать напоминание","📋 Мои напоминания"],["🔁 Повторяющиеся","🕘 Предстоящие"],["🏠 Главное меню","⬅️ Назад"]])JSON";

    case MenuState::Tasks:
        return R"JSON([["➕ Создать задачу","📋 Все задачи"],["📅 На сегодня","⭐ Важные"],["✅ Выполненные","🏠 Главное меню"],["⬅️ Назад"]])JSON";

    case MenuState::Notes:
        return R"JSON([["➕ Новая заметка","📋 Все заметки"],["⭐ Избранное","🔎 Поиск"],["🏠 Главное меню","⬅️ Назад"]])JSON";

    case MenuState::Other:
        return R"JSON([["🎮 Steam","🧮 Калькулятор"],["🔄 Конвертер","🎵 Музыка (скоро)"],["🏠 Главное меню","⬅️ Назад"]])JSON";

    case MenuState::Settings:
        return R"JSON([["📍 Город","🔔 Уведомления"],["⏰ Время уведомлений","🌐 Часовой пояс"],["🏠 Главное меню","⬅️ Назад"]])JSON";

    case MenuState::Help:
        return R"JSON([["📖 Возможности","❔ Инструкция"],["⌨️ Команды","ℹ️ Версия"],["🏠 Главное меню","⬅️ Назад"]])JSON";

    case MenuState::CitySelection:
        return R"JSON([["Москва","Санкт-Петербург"],["Казань","Екатеринбург"],["Новосибирск","Нижний Новгород"],["Париж","Берлин"],["Амстердам","Лондон"],["🏠 Главное меню","⬅️ Назад"]])JSON";

    case MenuState::NotificationTime:
        return R"JSON([["09:00","12:00"],["18:00","21:00"],["🏠 Главное меню","⬅️ Назад"]])JSON";
    }

    return R"JSON([["🏠 Главное меню"]])JSON";
}

MenuState MenuManager::getParent(MenuState state)
{
    switch (state)
    {
    case MenuState::CitySelection:
    case MenuState::NotificationTime:
        return MenuState::Weather;

    case MenuState::Main:
        return MenuState::Main;

    default:
        return MenuState::Main;
    }
}
