#include "WeatherService.h"
#include "WeatherAPI.h"

std::string WeatherService::getCurrent(const std::string& city) const
{
    return WeatherAPI::getWeather(city);
}

std::string WeatherService::getForecast(const std::string& city) const
{
    return WeatherAPI::getForecast(city);
}