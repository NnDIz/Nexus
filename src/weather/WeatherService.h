#pragma once

#include <string>

class WeatherService
{
public:
    std::string getCurrent(const std::string& city) const;
    std::string getForecast(const std::string& city) const;
};  