#pragma once

#include <string>

#include "../repositories/UserRepository.h"
#include "../weather/WeatherService.h"
#include "../weather/WeatherModule.h"
#include "../reminders/ReminderService.h"
#include "../telegram/TelegramBot.h"

class Application
{
public:
    explicit Application(const std::string& botToken);

    void run();

private:
    UserRepository userRepository;

    WeatherService weatherService;
    WeatherModule weatherModule;
    ReminderService reminderService;

    TelegramBot telegramBot;
};
