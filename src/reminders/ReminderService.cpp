#include "ReminderService.h"
#include "../repositories/UserRepository.h"
#include "../weather/WeatherService.h"
#include "../utils/Logger.h"

#include <ctime>

ReminderService::ReminderService(
    UserRepository& repository,
    WeatherService& weather
)
    : userRepository(repository),
      weatherService(weather)
{
}

std::string ReminderService::getCurrentTime() const
{
    const auto timestamp = std::time(nullptr);
    std::tm localTime{};

#ifdef _WIN32
    localtime_s(&localTime, &timestamp);
#else
    localtime_r(&timestamp, &localTime);
#endif

    char buffer[32]{};
    std::strftime(buffer, sizeof(buffer), "%H:%M", &localTime);

    return buffer;
}

std::string ReminderService::getCurrentDate() const
{
    const auto timestamp = std::time(nullptr);
    std::tm localTime{};

#ifdef _WIN32
    localtime_s(&localTime, &timestamp);
#else
    localtime_r(&timestamp, &localTime);
#endif

    char buffer[32]{};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &localTime);

    return buffer;
}

void ReminderService::check(const SendCallback& sendMessage)
{
    const std::string currentTime = getCurrentTime();
    const std::string currentDate = getCurrentDate();

    bool changed = false;

    for (auto& [id, user] : userRepository.getAll())
    {
        if (
            user.notifications &&
            user.notificationTime == currentTime &&
            user.lastNotificationDate != currentDate
        )
        {
            try
            {
                if (sendMessage &&
                    sendMessage(
                        id,
                        "🔔 Доброе утро!\n\n" +
                        weatherService.getCurrent(user.city)
                    ))
                {
                    user.lastNotificationDate = currentDate;
                    changed = true;
                }
                else
                {
                    Logger::warning(
                        "Reminder delivery failed for user " + std::to_string(id)
                    );
                }
            }
            catch (const std::exception& e)
            {
                Logger::error(
                    std::string("Reminder delivery exception: ") + e.what()
                );
            }
        }
    }

    if (changed)
        userRepository.save();
}

