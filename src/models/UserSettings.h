#pragma once

#include <string>

struct UserSettings
{
    std::string city = "Moscow";
    bool notifications = false;
    std::string notificationTime = "09:00";
    std::string lastNotificationDate;
};