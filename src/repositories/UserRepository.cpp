#include "UserRepository.h"
#include "../utils/Logger.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

UserRepository::UserRepository(const std::string& path)
    : filePath(path)
{
}

void UserRepository::load()
{
    users.clear();

    std::ifstream file(filePath);
    if (!file.is_open())
        return;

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
            continue;

        std::getline(stream, notifications, '|');
        std::getline(stream, notificationTime, '|');
        std::getline(stream, lastNotificationDate, '|');

        try
        {
            size_t parsedCharacters = 0;
            const long long id = std::stoll(idText, &parsedCharacters);

            if (parsedCharacters != idText.size() || id <= 0)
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

    if (file.bad())
        Logger::error("Error while reading user data file: " + filePath);
}

void UserRepository::save() const
{
    const std::string temporaryPath = filePath + ".tmp";

    {
        std::ofstream file(
            temporaryPath,
            std::ios::out | std::ios::trunc | std::ios::binary
        );

        if (!file.is_open())
        {
            Logger::error("Failed to open temporary user data file: " + temporaryPath);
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

        file.flush();

        if (!file.good())
        {
            Logger::error("Failed to write temporary user data file: " + temporaryPath);
            file.close();
            std::remove(temporaryPath.c_str());
            return;
        }

        file.close();

        if (file.fail())
        {
            Logger::error("Failed to close temporary user data file: " + temporaryPath);
            std::remove(temporaryPath.c_str());
            return;
        }
    }

#ifdef _WIN32
    if (!MoveFileExA(
        temporaryPath.c_str(),
        filePath.c_str(),
        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
#else
    if (std::rename(temporaryPath.c_str(), filePath.c_str()) != 0)
#endif
    {
        Logger::error("Failed to replace user data file: " + filePath);
        std::remove(temporaryPath.c_str());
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