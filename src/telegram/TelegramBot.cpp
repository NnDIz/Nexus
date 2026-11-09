#include "TelegramBot.h"

#include "../repositories/UserRepository.h"
#include "../weather/WeatherService.h"
#include "../weather/WeatherModule.h"
#include "../reminders/ReminderService.h"
#include "../schedule/ScheduleModule.h"
#include "../utils/Logger.h"
#include <nlohmann/json.hpp>

#include <thread>
#include <chrono>
#include <cctype>
#include <string>

TelegramBot::TelegramBot(
    const std::string& botToken,
    UserRepository& userRepository,
    WeatherService& weatherService,
    WeatherModule& weatherModule,
    ReminderService& reminderService,
    ScheduleModule& scheduleModule
)
    : telegramAPI(botToken),
      userRepository(userRepository),
      weatherService(weatherService),
      weatherModule(weatherModule),
      reminderService(reminderService),
      scheduleModule(scheduleModule)
{
}

bool TelegramBot::sendMessage(long long id, const std::string& text)
{
    const std::string response = telegramAPI.sendMessage(id, text);

    try
    {
        const auto result = nlohmann::json::parse(response);
        if (!result.is_object() ||
            !result.contains("ok") ||
            !result["ok"].is_boolean() ||
            !result["ok"].get<bool>())
        {
            Logger::error("Telegram rejected message: " + response);
            return false;
        }

        Logger::info("Telegram message sent");
        return true;
    }
    catch (const std::exception& e)
    {
        Logger::error(
            std::string("Invalid Telegram sendMessage response: ") + e.what()
        );
        return false;
    }
}

void TelegramBot::sendKeyboard(
    long long id,
    const std::string& text,
    const std::string& keyboardJson
)
{
    const std::string markup =
        "{\"keyboard\":" + keyboardJson + ",\"resize_keyboard\":true}";

    const std::string response = telegramAPI.sendKeyboard(id, text, markup);

    try
    {
        const auto result = nlohmann::json::parse(response);
        if (!result.is_object() ||
            !result.contains("ok") ||
            !result["ok"].is_boolean() ||
            !result["ok"].get<bool>())
            Logger::error("Telegram rejected keyboard: " + response);
        else
            Logger::info("Telegram keyboard sent");
    }
    catch (const std::exception& e)
    {
        Logger::error(
            std::string("Invalid Telegram keyboard response: ") + e.what()
        );
    }
}

void TelegramBot::showMenu(
    long long id,
    MenuState state,
    const std::string& message
)
{
    menuStates[id] = state;
    sendKeyboard(id, message, MenuManager::getKeyboard(state));
}

void TelegramBot::handleText(long long id, const std::string& text)
{
    auto& user = userRepository.get(id);

    MenuState state = MenuState::Main;

    const auto stateIt = menuStates.find(id);

    if (stateIt != menuStates.end())
        state = stateIt->second;

    // Commands
    if (text == "/start")
    {
        scheduleModule.cancel(id);
        returnStates.erase(id);

        showMenu(
            id,
            MenuState::Main,
            "👋 Добро пожаловать в Nexus!\n\n"
            "Твой персональный помощник.\n"
            "Выбери нужный раздел:"
        );

        return;
    }

    if (text == "/help")
    {
        scheduleModule.cancel(id);
        returnStates.erase(id);

        showMenu(
            id,
            MenuState::Help,
            "ℹ️ Помощь\n\nВыбери интересующий пункт:"
        );

        return;
    }

    // Global navigation
    if (text == "🏠 Главное меню")
    {
        scheduleModule.cancel(id);
        returnStates.erase(id);

        showMenu(id, MenuState::Main, "🏠 Главное меню:");
        return;
    }

    if (text == "⬅️ Назад")
    {
        if (state == MenuState::Schedule)
            scheduleModule.cancel(id);

        MenuState targetState = MenuManager::getParent(state);

        if (state == MenuState::CitySelection ||
            state == MenuState::NotificationTime)
        {
            auto returnIt = returnStates.find(id);

            if (returnIt != returnStates.end())
            {
                targetState = returnIt->second;
                returnStates.erase(returnIt);
            }
        }

        showMenu(id, targetState, "⬅️ Возвращаемся назад:");
        return;
    }

    // Input modes: city selection
    if (state == MenuState::CitySelection)
    {
        if (text.empty() || text.size() > 64)
        {
            sendMessage(
                id,
                "❌ Некорректное название города. Попробуй ещё раз."
            );

            return;
        }

        user.city = text;
        userRepository.save();

        MenuState targetState = MenuState::Weather;

        auto returnIt = returnStates.find(id);

        if (returnIt != returnStates.end())
        {
            targetState = returnIt->second;
            returnStates.erase(returnIt);
        }

        std::string message = "📍 Город установлен: " + text;

        if (targetState == MenuState::Weather)
            message += "\n\n" + weatherService.getCurrent(text);

        showMenu(id, targetState, message);
        return;
    }

    // Input modes: notification time
    if (state == MenuState::NotificationTime)
    {
        if (text.size() != 5 ||
            text[2] != ':' ||
            !std::isdigit(static_cast<unsigned char>(text[0])) ||
            !std::isdigit(static_cast<unsigned char>(text[1])) ||
            !std::isdigit(static_cast<unsigned char>(text[3])) ||
            !std::isdigit(static_cast<unsigned char>(text[4])))
        {
            sendMessage(
                id,
                "❌ Введи время в формате ЧЧ:ММ, например 09:30."
            );

            return;
        }

        const int hours = std::stoi(text.substr(0, 2));
        const int minutes = std::stoi(text.substr(3, 2));

        if (hours >= 24 || minutes >= 60)
        {
            sendMessage(
                id,
                "❌ Такого времени не существует. Попробуй ещё раз."
            );

            return;
        }

        user.notificationTime = text;
        userRepository.save();

        MenuState targetState = MenuState::Weather;

        auto returnIt = returnStates.find(id);

        if (returnIt != returnStates.end())
        {
            targetState = returnIt->second;
            returnStates.erase(returnIt);
        }

        showMenu(
            id,
            targetState,
            "✅ Время уведомлений установлено: " + text
        );

        return;
    }

    // Main menu
    if (state == MenuState::Main)
    {
        if (text == "🌤 Погода")
        {
            showMenu(id, MenuState::Weather, "🌤 Раздел погоды:");
            return;
        }

        if (text == "📅 Расписание")
        {
            showMenu(id, MenuState::Schedule, "📅 Твоё расписание:");
            return;
        }

        if (text == "🔔 Напоминания")
        {
            showMenu(id, MenuState::Reminders, "🔔 Напоминания:");
            return;
        }

        if (text == "☑️ Задачи")
        {
            showMenu(id, MenuState::Tasks, "☑️ Список задач:");
            return;
        }

        if (text == "📝 Заметки")
        {
            showMenu(id, MenuState::Notes, "📝 Твои заметки:");
            return;
        }

        if (text == "📦 Другое")
        {
            showMenu(id, MenuState::Other, "📦 Дополнительные инструменты:");
            return;
        }

        if (text == "⚙️ Настройки")
        {
            showMenu(id, MenuState::Settings, "⚙️ Настройки Nexus:");
            return;
        }

        if (text == "ℹ️ Помощь")
        {
            showMenu(id, MenuState::Help, "ℹ️ Раздел помощи:");
            return;
        }

        if (text == "🧠 AI-режим (скоро)")
        {
            sendMessage(id, "🧠 AI-режим пока находится в разработке.");
            return;
        }
    }

    // Weather module
    if (state == MenuState::Weather)
    {
        if (weatherModule.handle(
            id,
            text,
            user.city,
            [this](long long chatId, const std::string& message)
            {
                sendMessage(chatId, message);
            }))
        {
            return;
        }

        if (text == "📍 Выбрать город" || text == "📍 Город")
        {
            returnStates[id] = state;

            showMenu(
                id,
                MenuState::CitySelection,
                "📍 Выбери город или введи его название:"
            );

            return;
        }

        if (text == "🔔 Уведомления")
        {
            user.notifications = !user.notifications;
            userRepository.save();

            sendKeyboard(
                id,
                user.notifications
                    ? "🔔 Уведомления включены. Время: " + user.notificationTime
                    : "🔕 Уведомления выключены.",
                MenuManager::getKeyboard(MenuState::Weather)
            );

            return;
        }

        if (text == "⏰ Время уведомлений")
        {
            returnStates[id] = state;

            showMenu(
                id,
                MenuState::NotificationTime,
                "⏰ Выбери время или введи своё в формате ЧЧ:ММ:"
            );

            return;
        }
    }

    // Schedule module
    if (state == MenuState::Schedule)
    {
        if (scheduleModule.handle(
            id,
            text,
            [this](long long chatId, const std::string& message)
            {
                sendMessage(chatId, message);
            }))
        {
            return;
        }
    }

    // Settings
    if (state == MenuState::Settings)
    {
        if (text == "📍 Город")
        {
            returnStates[id] = state;

            showMenu(
                id,
                MenuState::CitySelection,
                "📍 Выбери город или введи его название:"
            );

            return;
        }

        if (text == "🔔 Уведомления")
        {
            user.notifications = !user.notifications;
            userRepository.save();

            sendKeyboard(
                id,
                user.notifications
                    ? "🔔 Уведомления включены."
                    : "🔕 Уведомления выключены.",
                MenuManager::getKeyboard(MenuState::Settings)
            );

            return;
        }

        if (text == "⏰ Время уведомлений")
        {
            returnStates[id] = state;

            showMenu(
                id,
                MenuState::NotificationTime,
                "⏰ Выбери время или введи своё в формате ЧЧ:ММ:"
            );

            return;
        }

        if (text == "🌐 Часовой пояс")
        {
            sendMessage(
                id,
                "🌐 Настройку часового пояса добавим отдельным этапом."
            );

            return;
        }
    }

    // Other module
    if (state == MenuState::Other)
    {
        if (text == "🎵 Музыка (скоро)")
        {
            sendMessage(id, "🎵 Музыкальный модуль появится позже.");
            return;
        }

        if (text == "🎮 Steam")
        {
            sendMessage(id, "🎮 Модуль Steam пока находится в разработке.");
            return;
        }

        if (text == "🧮 Калькулятор")
        {
            sendMessage(
                id,
                "🧮 Калькулятор будет реализован отдельным модулем."
            );

            return;
        }

        if (text == "🔄 Конвертер")
        {
            sendMessage(
                id,
                "🔄 Конвертер будет реализован отдельным модулем."
            );

            return;
        }
    }

    // Temporary placeholders for modules under development
    if (state == MenuState::Reminders ||
        state == MenuState::Tasks ||
        state == MenuState::Notes ||
        state == MenuState::Help)
    {
        sendMessage(id, "🚧 Этот раздел пока находится в разработке.");
        return;
    }

    // Do not interpret arbitrary messages as a city or another command.
    sendMessage(
        id,
        "Не совсем понял запрос. Выбери действие на клавиатуре "
        "или вернись в главное меню."
    );
}

void TelegramBot::start()
{
    Logger::info("Nexus started");

    while (true)
    {
        std::string updates = telegramAPI.getUpdates(lastUpdateId + 1);

        if (!updates.empty())
        {
            updateHandler.process(
                updates,
                lastUpdateId,
                [this](long long chatId, const std::string& text)
                {
                    handleText(chatId, text);
                }
            );
        }

        reminderService.check(
            [this](long long id, const std::string& message)
            {
                return sendMessage(id, message);
            }
        );

        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}
