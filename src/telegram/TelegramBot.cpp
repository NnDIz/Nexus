#include "TelegramBot.h"
#include "../utils/HttpClient.h"
#include "../weather/WeatherAPI.h"

#include <nlohmann/json.hpp>

#include <fstream>
#include <iostream>
#include <sstream>
#include <ctime>
#include <thread>
#include <chrono>
#include <cctype>

using json = nlohmann::json;


static std::string mainKb()
{
    return R"([["🌤 Сейчас","📅 Прогноз"],["📍 Выбрать город","🔔 Уведомления"],["⚙️ Настройки","ℹ️ Помощь"]])";
}


static std::string cityKb()
{
    return R"([["Москва","Санкт-Петербург"],["Казань","Екатеринбург"],["Новосибирск","Нижний Новгород"],["Париж","Берлин"],["Амстердам","Лондон"],["⬅️ Назад"]])";
}


static std::string settingsKb()
{
    return R"([["🔔 Уведомления","🕐 Время уведомления"],["📍 Мой город","⬅️ Назад"]])";
}


TelegramBot::TelegramBot(const std::string& t)
    : token(t)
{
    loadUsers();
}


UserSettings& TelegramBot::getUser(long long id)
{
    return users[id];
}


void TelegramBot::sendMessage(long long id, const std::string& text)
{
    std::string u =
        "https://api.telegram.org/bot" + token + "/sendMessage";

    std::string d =
        "chat_id=" + std::to_string(id) +
        "&text=" + urlEncode(text);

    std::cout << "Telegram response: "
              << HttpClient::post(u, d)
              << '\n';
}


void TelegramBot::sendKeyboard(
    long long id,
    const std::string& text,
    const std::string& kb)
{
    std::string u =
        "https://api.telegram.org/bot" + token + "/sendMessage";

    std::string markup =
        "{\"keyboard\":" +
        kb +
        ",\"resize_keyboard\":true}";

    std::string d =
        "chat_id=" + std::to_string(id) +
        "&text=" + urlEncode(text) +
        "&reply_markup=" + urlEncode(markup);

    std::cout << "Telegram response: "
              << HttpClient::post(u, d)
              << '\n';
}


std::string TelegramBot::getUpdates()
{
    return HttpClient::get(
        "https://api.telegram.org/bot" +
        token +
        "/getUpdates?offset=" +
        std::to_string(lastUpdateId + 1) +
        "&timeout=5"
    );
}


void TelegramBot::loadUsers()
{
    std::ifstream f("data/users.txt");

    std::string l;

    while (std::getline(f, l))
    {
        if (l.empty() || l[0] == '#')
            continue;

        std::stringstream s(l);

        std::string a, b, c, d, e;

        if (!std::getline(s, a, '|') ||
            !std::getline(s, b, '|'))
            continue;

        std::getline(s, c, '|');
        std::getline(s, d, '|');
        std::getline(s, e, '|');

        try
        {
            long long id = std::stoll(a);

            users[id] =
            {
                b.empty() ? "Moscow" : b,
                c == "1",
                d.empty() ? "09:00" : d,
                e
            };
        }
        catch (...)
        {
        }
    }
}


void TelegramBot::saveUsers()
{
    std::ofstream f(
        "data/users.txt",
        std::ios::trunc
    );

    for (auto& [id, u] : users)
    {
        f
            << id << '|'
            << u.city << '|'
            << (u.notifications ? 1 : 0)
            << '|'
            << u.notificationTime
            << '|'
            << u.lastNotificationDate
            << '\n';
    }
}


static std::string nowFmt(const char* fmt)
{
    auto t = std::time(nullptr);

    std::tm x{};

#ifdef _WIN32
    localtime_s(&x, &t);
#else
    localtime_r(&t, &x);
#endif

    char b[32]{};

    std::strftime(
        b,
        sizeof(b),
        fmt,
        &x
    );

    return b;
}


void TelegramBot::checkNotifications()
{
    std::string tm =
        nowFmt("%H:%M");

    std::string day =
        nowFmt("%Y-%m-%d");

    for (auto& [id, u] : users)
    {
        if (
            u.notifications &&
            u.notificationTime == tm &&
            u.lastNotificationDate != day
        )
        {
            sendMessage(
                id,
                "🔔 Доброе утро!\n\n" +
                WeatherAPI::getWeather(u.city)
            );

            u.lastNotificationDate = day;
        }
    }

    saveUsers();
}


void TelegramBot::handleText(
    long long id,
    const std::string& text)
{
    auto& u = getUser(id);

    if (text == "/start")
    {
        sendKeyboard(
            id,
            "🌤 Weather Assistant\n\nВыбери действие:",
            mainKb()
        );

        return;
    }


    if (text == "🌤 Сейчас")
    {
        sendMessage(
            id,
            WeatherAPI::getWeather(u.city)
        );

        return;
    }


    if (text == "📅 Прогноз")
    {
        sendMessage(
            id,
            WeatherAPI::getForecast(u.city)
        );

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
        u.notifications =
            !u.notifications;

        saveUsers();

        sendKeyboard(
            id,
            u.notifications
                ? "🔔 Уведомления включены. Время: "
                  + u.notificationTime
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
        std::isdigit((unsigned char)text[0]) &&
        std::isdigit((unsigned char)text[1]) &&
        std::isdigit((unsigned char)text[3]) &&
        std::isdigit((unsigned char)text[4])
    )
    {
        int h =
            std::stoi(text.substr(0, 2));

        int m =
            std::stoi(text.substr(3, 2));

        if (h < 24 && m < 60)
        {
            u.notificationTime = text;

            saveUsers();

            sendKeyboard(
                id,
                "✅ Время уведомления установлено: " +
                text,
                mainKb()
            );

            return;
        }
    }


    u.city = text;

    saveUsers();

    sendKeyboard(
        id,
        "📍 Город установлен: " +
        text +
        "\n\n" +
        WeatherAPI::getWeather(text),
        mainKb()
    );
}


void TelegramBot::processUpdates(
    const std::string& r)
{
    try
    {
        auto d = json::parse(r);

        if (!d["ok"])
            return;

        for (auto& up : d["result"])
        {
            lastUpdateId =
                up["update_id"];

            if (
                !up.contains("message") ||
                !up["message"].contains("text")
            )
                continue;

            auto& m =
                up["message"];

            long long id =
                m["chat"]["id"];

            std::string t =
                m["text"];

            std::cout
                << "Message: "
                << t
                << '\n';

            handleText(id, t);
        }
    }
    catch (const std::exception& e)
    {
        std::cout
            << "JSON error: "
            << e.what()
            << '\n';
    }
}


void TelegramBot::start()
{
    std::cout
        << "WeatherBot started!\n";

    while (true)
    {
        auto u =
            getUpdates();

        if (!u.empty())
            processUpdates(u);

        checkNotifications();

std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}
