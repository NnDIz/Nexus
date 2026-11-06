#pragma once

#include <string>
#include <map>

struct UserSettings
{
    std::string city = "Moscow";
    bool notifications = false;
    std::string notificationTime = "09:00";
    std::string lastNotificationDate;
};

class TelegramBot
{
    std::string token;
    long long lastUpdateId = 0;
    std::map<long long, UserSettings> users;

    std::string getUpdates();

    void processUpdates(const std::string&);

    void sendMessage(
        long long,
        const std::string&
    );

    void sendKeyboard(
        long long,
        const std::string&,
        const std::string&
    );

    void loadUsers();
    void saveUsers();

    UserSettings& getUser(long long id);

    void handleText(
        long long,
        const std::string&
    );

    void checkNotifications();

public:
    explicit TelegramBot(
        const std::string& botToken
    );

    void start();
};

