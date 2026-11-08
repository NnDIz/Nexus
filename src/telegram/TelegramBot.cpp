#include "TelegramBot.h"

#include "../repositories/UserRepository.h"
#include "../weather/WeatherService.h"
#include "../weather/WeatherModule.h"
#include "../reminders/ReminderService.h"
#include "../utils/Logger.h"
#include <thread>
#include <chrono>
#include <cctype>

static std::string mainKb()
{
    return R"([["🌤 Сейчас","📅 Прогноз"],["📍 Выбрать город","🔔 Уведомления"],["⚙️ Настройки","ℹ️ Помощь"]])";
}

static std::string cityKb()
{
    return R"([["Москва","Санкт-Петербург"],["Казань","Екатеринбург"],["Новосибирск","Нижний Новгород"],["Париж","Берлин"],["Амстердам","Лондон"],["⬅️ Назад"]])";
}

TelegramBot::TelegramBot(
    const std::string& botToken,
    UserRepository& userRepository,
    WeatherService& weatherService,
    WeatherModule& weatherModule,
    ReminderService& reminderService
)
    : telegramAPI(botToken),
      userRepository(userRepository),
      weatherService(weatherService),
      weatherModule(weatherModule),
      reminderService(reminderService)
{
}

void TelegramBot::sendMessage(
    long long id,
    const std::string& text)
{
    const std::string response =
        telegramAPI.sendMessage(id, text);

    if (response.empty())
        Logger::error("Failed to send Telegram message: empty response");
    else
        Logger::info("Telegram message sent");
}

void TelegramBot::sendKeyboard(
    long long id,
    const std::string& text,
    const std::string& keyboardJson)
{
    const std::string markup =
        "{\"keyboard\":" +
        keyboardJson +
        ",\"resize_keyboard\":true}";

    const std::string response =
        telegramAPI.sendKeyboard(id, text, markup);

    if (response.empty())
        Logger::error("Failed to send Telegram keyboard: empty response");
    else
        Logger::info("Telegram keyboard sent");
}

void TelegramBot::handleText(
    long long id,
    const std::string& text)
{
    auto& user = userRepository.get(id);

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

    if (text == "📍 Выбрать город")
    {
        sendKeyboard(
            id,
            "📍 Выбери город:",
            cityKb()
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
            mainKb()
        );

        return;
    }

    if (text == "⬅️ Назад")
    {
        sendKeyboard(
            id,
            "Главное меню:",
            mainKb()
        );

        return;
    }

    if (
        text.size() == 5 &&
        text[2] == ':' &&
        std::isdigit(static_cast<unsigned char>(text[0])) &&
        std::isdigit(static_cast<unsigned char>(text[1])) &&
        std::isdigit(static_cast<unsigned char>(text[3])) &&
        std::isdigit(static_cast<unsigned char>(text[4]))
    )
    {
        const int hours = std::stoi(text.substr(0, 2));
        const int minutes = std::stoi(text.substr(3, 2));

        if (hours < 24 && minutes < 60)
        {
            user.notificationTime = text;

            userRepository.save();

            sendKeyboard(
                id,
                "✅ Время уведомления установлено: " + text,
                mainKb()
            );

            return;
        }
    }

    user.city = text;

    userRepository.save();

    sendKeyboard(
        id,
        "📍 Город установлен: " +
        text +
        "\n\n" +
        weatherService.getCurrent(text),
        mainKb()
    );
}

void TelegramBot::start()
{
    Logger::info("WeatherBot started");

    while (true)
    {
        std::string updates =
            telegramAPI.getUpdates(lastUpdateId + 1);

        if (!updates.empty())
        {
            updateHandler.process(
                updates,
                lastUpdateId,
                [this](long long chatId, const std::string& text)
                {
                    messageHandler.process(
                        chatId,
                        text,
                        [this](
                            long long id,
                            const std::string& message,
                            const std::string& keyboard)
                        {
                            sendKeyboard(id, message, keyboard);
                        },
                        [this](
                            long long id,
                            const std::string& message)
                        {
                            handleText(id, message);
                        }
                    );
                }
            );
        }

        reminderService.check(
            [this](
                long long id,
                const std::string& message)
            {
                sendMessage(id, message);
            }
        );

        std::this_thread::sleep_for(
            std::chrono::seconds(1)
        );
    }
}




