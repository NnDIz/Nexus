#pragma once

#include <string>
#include <functional>


class UserRepository;
class WeatherService;

class ReminderService
{
public:
    using SendCallback =
        std::function<void(long long, const std::string&)>;

    ReminderService(
        UserRepository& userRepository,
        WeatherService& weatherService
    );

    void check(const SendCallback& sendMessage);

private:
    UserRepository& userRepository;
    WeatherService& weatherService;

    std::string getCurrentTime() const;
    std::string getCurrentDate() const;
};


