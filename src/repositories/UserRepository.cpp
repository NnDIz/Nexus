#include "UserRepository.h"
#include "../utils/Logger.h"
#include <fstream>
#include <sstream>
#include <string>

UserRepository::UserRepository(const std::string& path)
    : filePath(path)
{
}

void UserRepository::load()
{
    users.clear();

    std::ifstream file(filePath);

    if (!file.is_open())
    {
        // A missing file is acceptable on first launch.
        return;
    }

    std::string line;

    while (std::getline(file, line))
    {
        if (line.empty() || line[0] == '#')
            continue;

        std::stringstream stream(line);

        std::string idText;
        std::string city;
        std::string notifications;
        std::string notificationTime;
        std::string lastNotificationDate;

        if (!std::getline(stream, idText, '|') ||
            !std::getline(stream, city, '|'))
        {
            continue;
        }

        std::getline(stream, notifications, '|');
        std::getline(stream, notificationTime, '|');
        std::getline(stream, lastNotificationDate, '|');

        try
        {
            size_t parsedCharacters = 0;
            const long long id = std::stoll(idText, &parsedCharacters);

            if (parsedCharacters != idText.size())
                continue;

            users[id] = {
                city.empty() ? "Moscow" : city,
                notifications == "1",
                notificationTime.empty() ? "09:00" : notificationTime,
                lastNotificationDate
            };
        }
        catch (const std::exception&)
        {
            continue;
        }
    }
}

void UserRepository::save() const
{
    std::ofstream file(filePath, std::ios::trunc);

    if (!file.is_open())
    {
        Logger::error("Failed to open user data file for writing: " + filePath);
        return;
    }

    for (const auto& [id, user] : users)
    {
        file
            << id << '|'
            << user.city << '|'
            << (user.notifications ? 1 : 0) << '|'
            << user.notificationTime << '|'
            << user.lastNotificationDate
            << '\n';
    }

    if (!file.good())
    {
        Logger::error("Failed to write user data file: " + filePath);
    }
}

UserSettings& UserRepository::get(long long userId)
{
    return users[userId];
}

std::map<long long, UserSettings>& UserRepository::getAll()
{
    return users;
}

