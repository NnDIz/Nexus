#include "Application.h"

Application::Application(const std::string& botToken)
    : userRepository(),
      weatherService(),
      weatherModule(weatherService),
      reminderService(userRepository, weatherService),
      telegramBot(
          botToken,
          userRepository,
          weatherService,
          weatherModule,
          reminderService
      )
{
    userRepository.load();
}

void Application::run()
{
    telegramBot.start();
}
