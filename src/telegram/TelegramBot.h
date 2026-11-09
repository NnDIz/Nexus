
#pragma once

#include <string>
#include <map>

#include "../navigation/MenuManager.h"
#include "TelegramAPI.h"
#include "UpdateHandler.h"

class UserRepository;
class WeatherService;
class WeatherModule;
class ReminderService;
class ScheduleModule;

class TelegramBot
{
private:
    TelegramAPI telegramAPI;
    UpdateHandler updateHandler;

    UserRepository& userRepository;
    WeatherService& weatherService;
    WeatherModule& weatherModule;
    ReminderService& reminderService;
    ScheduleModule& scheduleModule;

    long long lastUpdateId = 0;

    std::map<long long, MenuState> menuStates;
    std::map<long long, MenuState> returnStates;

    bool sendMessage(long long id, const std::string& text);

    void sendKeyboard(
        long long id,
        const std::string& text,
        const std::string& keyboardJson
    );

    void showMenu(
        long long id,
        MenuState state,
        const std::string& message
    );

    void handleText(long long id, const std::string& text);

public:
    TelegramBot(
        const std::string& botToken,
        UserRepository& userRepository,
        WeatherService& weatherService,
        WeatherModule& weatherModule,
        ReminderService& reminderService,
        ScheduleModule& scheduleModule
    );

    void start();
};
