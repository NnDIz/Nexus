#pragma once

#include <string>

#include "../repositories/UserRepository.h"

#include "../weather/WeatherService.h"
#include "../weather/WeatherModule.h"

#include "../reminders/ReminderService.h"

#include "../schedule/ScheduleRepository.h"
#include "../schedule/ScheduleService.h"
#include "../schedule/ScheduleModule.h"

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

    ScheduleRepository scheduleRepository;
    ScheduleService scheduleService;
    ScheduleModule scheduleModule;

    TelegramBot telegramBot;
};
