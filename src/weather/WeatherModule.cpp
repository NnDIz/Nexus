#include "WeatherModule.h"
#include "WeatherService.h"

WeatherModule::WeatherModule(WeatherService& service)
    : weatherService(service)
{
}

bool WeatherModule::handle(
    long long chatId,
    const std::string& text,
    const std::string& city,
    const SendCallback& sendMessage
) const
{
    if (text == "🌤 Сейчас")
    {
        if (sendMessage)
            sendMessage(chatId, weatherService.getCurrent(city));

        return true;
    }

    if (text == "📅 Прогноз")
    {
        if (sendMessage)
            sendMessage(chatId, weatherService.getForecast(city));

        return true;
    }

    return false;
}
