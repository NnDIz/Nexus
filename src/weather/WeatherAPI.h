#pragma once
#include <string>
class WeatherAPI{public:static std::string getWeather(const std::string& city);static std::string getForecast(const std::string& city);};
