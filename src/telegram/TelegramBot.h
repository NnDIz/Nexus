#pragma once

#include <string>

#include "../handlers/MessageHandler.h"
#include "TelegramAPI.h"
#include "UpdateHandler.h"

class UserRepository;
class WeatherService;
class WeatherModule;
class ReminderService;

class TelegramBot
{
private:
    TelegramAPI telegramAPI;
    UpdateHandler updateHandler;
    MessageHandler messageHandler;

    UserRepository& userRepository;
    WeatherService& weatherService;
    WeatherModule& weatherModule;
    ReminderService& reminderService;

    long long lastUpdateId = 0;

    void sendMessage(
        long long id,
        const std::string& text
    );

    void sendKeyboard(
        long long id,
        const std::string& text,
        const std::string& keyboardJson
    );

    void handleText(
        long long id,
        const std::string& text
    );

public:
    TelegramBot(
        const std::string& botToken,
        UserRepository& userRepository,
        WeatherService& weatherService,
        WeatherModule& weatherModule,
        ReminderService& reminderService
    );

    void start();
};
