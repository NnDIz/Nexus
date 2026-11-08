#pragma once

#include <string>
#include <functional>

class WeatherService;

class WeatherModule
{
public:
    using SendCallback =
        std::function<void(long long, const std::string&)>;

    explicit WeatherModule(WeatherService& service);

    bool handle(
        long long chatId,
        const std::string& text,
        const std::string& city,
        const SendCallback& sendMessage
    ) const;

private:
    WeatherService& weatherService;
};
