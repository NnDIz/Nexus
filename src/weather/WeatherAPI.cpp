#include "WeatherAPI.h"
#include "../utils/HttpClient.h"
#include "../utils/Logger.h"
#include <nlohmann/json.hpp>

#include <iomanip>
#include <sstream>

using json = nlohmann::json;

static std::string cond(int c)
{
    if (c == 0) return "Ясно";
    if (c >= 1 && c <= 3) return "Облачно";
    if (c == 45 || c == 48) return "Туман";
    if (c >= 51 && c <= 55) return "Морось";
    if (c == 56 || c == 57) return "Переохлаждённая морось";
    if (c >= 61 && c <= 65) return "Дождь";
    if (c == 66 || c == 67) return "Переохлаждённый дождь";
    if (c >= 71 && c <= 75) return "Снег";
    if (c == 77) return "Снежная крупа";
    if (c >= 80 && c <= 82) return "Ливень";
    if (c == 85 || c == 86) return "Снегопад";
    if (c == 95 || c == 96 || c == 99) return "Гроза";

    return "Неизвестно";
}

static std::string icon(int c)
{
    if (c == 0) return "☀️";
    if (c == 1 || c == 2) return "🌤";
    if (c == 3) return "☁️";
    if (c == 45 || c == 48) return "🌫️";
    if (c >= 51 && c <= 57) return "🌦️";
    if (c >= 61 && c <= 67) return "🌧️";
    if (c >= 71 && c <= 77) return "❄️";
    if (c >= 80 && c <= 82) return "🌧️";
    if (c == 85 || c == 86) return "🌨️";
    if (c == 95 || c == 96 || c == 99) return "⛈️";

    return "🌡️";
}

static bool locate(
    const std::string& city,
    double& lat,
    double& lon,
    std::string& name)
{
    std::string u =
        "https://geocoding-api.open-meteo.com/v1/search?name=" +
        urlEncode(city) +
        "&count=1&language=ru&format=json";

    std::string r = HttpClient::get(u);

    try
    {
        auto j = json::parse(r);

        if (!j.contains("results") || j["results"].empty())
            return false;

        lat = j["results"][0]["latitude"];
        lon = j["results"][0]["longitude"];
        name = j["results"][0]["name"];

        return true;
    }
    catch (...)
    {
        return false;
    }
}

std::string WeatherAPI::getWeather(const std::string& city)
{
    double lat, lon;
    std::string name;

    if (!locate(city, lat, lon, name))
        return "❌ Город не найден: " + city;

    std::string u =
        "https://api.open-meteo.com/v1/forecast?latitude=" +
        std::to_string(lat) +
        "&longitude=" +
        std::to_string(lon) +
        "&current=temperature_2m,relative_humidity_2m,apparent_temperature,wind_speed_10m,weather_code&timezone=auto";

    try
    {
        auto j = json::parse(HttpClient::get(u));
        auto& c = j["current"];

        double t = c["temperature_2m"];
        double f = c["apparent_temperature"];
        double w = c["wind_speed_10m"];
        int h = c["relative_humidity_2m"];
        int code = c["weather_code"];

        std::ostringstream o;

        o << icon(code) << " " << name << "\n\n";

        o << "🌡️ Температура: "
          << std::showpos << std::fixed << std::setprecision(1)
          << t << " °C\n";

        o << "🥶 Ощущается как: "
          << f << " °C\n";

        o << "🌥️ Состояние: "
          << cond(code) << "\n";

        o << "💧 Влажность: "
          << std::noshowpos << h << "%\n";

        o << "💨 Ветер: "
          << w << " км/ч";

        return o.str();
    }
    catch (const std::exception& e)
    {
        Logger::error(std::string("Weather JSON error: ") + e.what());
        return "❌ Ошибка обработки данных о погоде.";
    }
}

std::string WeatherAPI::getForecast(const std::string& city)
{
    double lat, lon;
    std::string name;

    if (!locate(city, lat, lon, name))
        return "❌ Город не найден: " + city;

    std::string u =
        "https://api.open-meteo.com/v1/forecast?latitude=" +
        std::to_string(lat) +
        "&longitude=" +
        std::to_string(lon) +
        "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,wind_speed_10m_max&timezone=auto&forecast_days=5";

    try
    {
        auto j = json::parse(HttpClient::get(u));
        auto& d = j["daily"];

        std::ostringstream o;

        o << "📅 Прогноз — " << name << "\n\n";

        for (size_t i = 0; i < d["time"].size(); ++i)
        {
            o << icon(d["weather_code"][i]) << " "
              << d["time"][i] << " — "
              << cond(d["weather_code"][i]) << "\n";

            o << "   🌡️ "
              << std::showpos << std::fixed << std::setprecision(1)
              << d["temperature_2m_min"][i].get<double>()
              << " ... "
              << d["temperature_2m_max"][i].get<double>()
              << " °C\n";

            o << "   🌧️ Осадки: "
              << std::noshowpos
              << d["precipitation_probability_max"][i]
              << "%\n";

            o << "   💨 Ветер до: "
              << d["wind_speed_10m_max"][i]
              << " км/ч\n\n";
        }

        return o.str();
    }
    catch (const std::exception& e)
    {
        Logger::error(std::string("Forecast JSON error: ") + e.what());
        return "❌ Ошибка обработки прогноза.";
    }
}
