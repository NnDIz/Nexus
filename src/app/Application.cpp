#include "Application.h"

Application::Application(const std::string& botToken)
    : userRepository(),
      weatherService(),
      weatherModule(weatherService),
      reminderService(userRepository, weatherService),
      scheduleRepository(),
      scheduleService(scheduleRepository),
      scheduleModule(scheduleService),
      telegramBot(
          botToken,
          userRepository,
          weatherService,
          weatherModule,
          reminderService,
          scheduleModule
      )
{
    userRepository.load();
    scheduleRepository.load();
}

void Application::run()
{
    telegramBot.start();
}
