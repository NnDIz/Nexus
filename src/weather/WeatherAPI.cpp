#include "WeatherAPI.h"
#include "../utils/HttpClient.h"
#include "../utils/Logger.h"
#include <nlohmann/json.hpp>

#include <iomanip>
#include <sstream>

using json = nlohmann::json;


static std::string cond(int c)
{
    if (c == 0)  return "РЇСЃРЅРѕ";
    if (c <= 3)  return "РћР±Р»Р°С‡РЅРѕ";
    if (c <= 48) return "РўСѓРјР°РЅ";
    if (c <= 57) return "РњРѕСЂРѕСЃСЊ";
    if (c <= 67) return "Р”РѕР¶РґСЊ";
    if (c <= 77) return "РЎРЅРµРі";
    if (c <= 82) return "Р›РёРІРµРЅСЊ";
    if (c <= 99) return "Р“СЂРѕР·Р°";

    return "РќРµРёР·РІРµСЃС‚РЅРѕ";
}


static std::string icon(int c)
{
    if (c == 0)  return "вЂпёЏ";
    if (c <= 3)  return "в›…";
    if (c <= 48) return "рџЊ«пёЏ";
    if (c <= 67) return "рџЊ§пёЏ";
    if (c <= 77) return "вќ„пёЏ";
    if (c <= 82) return "рџЊ§пёЏ";
    if (c <= 99) return "в›€пёЏ";

    return "рџЊ¤пёЏ";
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

    std::string r =
        HttpClient::get(u);

    try
    {
        auto j =
            json::parse(r);

        if (
            !j.contains("results") ||
            j["results"].empty()
        )
        {
            return false;
        }

        lat =
            j["results"][0]["latitude"];

        lon =
            j["results"][0]["longitude"];

        name =
            j["results"][0]["name"];

        return true;
    }
    catch (...)
    {
        return false;
    }
}


std::string WeatherAPI::getWeather(
    const std::string& city)
{
    double lat, lon;
    std::string name;

    if (!locate(city, lat, lon, name))
    {
        return "вќЊ Р“РѕСЂРѕРґ РЅРµ РЅР°Р№РґРµРЅ: " + city;
    }

    std::string u =
        "https://api.open-meteo.com/v1/forecast?latitude=" +
        std::to_string(lat) +
        "&longitude=" +
        std::to_string(lon) +
        "&current=temperature_2m,relative_humidity_2m,apparent_temperature,wind_speed_10m,weather_code&timezone=auto";

    try
    {
        auto j =
            json::parse(
                HttpClient::get(u)
            );

        auto& c =
            j["current"];

        double t =
            c["temperature_2m"];

        double f =
            c["apparent_temperature"];

        double w =
            c["wind_speed_10m"];

        int h =
            c["relative_humidity_2m"];

        int code =
            c["weather_code"];

        std::ostringstream o;

        o
            << icon(code)
            << " "
            << name
            << "\n\n";

        o
            << "рџЊЎ РўРµРјРїРµСЂР°С‚СѓСЂР°: "
            << std::showpos
            << std::fixed
            << std::setprecision(1)
            << t
            << " В°C\n";

        o
            << "рџҐ¶ РћС‰СѓС‰Р°РµС‚СЃСЏ РєР°Рє: "
            << f
            << " В°C\n";

        o
            << "в›… РЎРѕСЃС‚РѕСЏРЅРёРµ: "
            << cond(code)
            << "\n";

        o
            << "рџ’§ Р’Р»Р°Р¶РЅРѕСЃС‚СЊ: "
            << std::noshowpos
            << h
            << "%\n";

        o
            << "рџ’Ё Р’РµС‚РµСЂ: "
            << w
            << " РєРј/С‡";

        return o.str();
    }
    catch (const std::exception& e)
    {
        Logger::error(std::string("Weather JSON error: ") + e.what());

        return
            "вќЊ РћС€РёР±РєР° РѕР±СЂР°Р±РѕС‚РєРё РґР°РЅРЅС‹С… Рѕ РїРѕРіРѕРґРµ.";
    }
}


std::string WeatherAPI::getForecast(
    const std::string& city)
{
    double lat, lon;
    std::string name;

    if (!locate(city, lat, lon, name))
    {
        return "вќЊ Р“РѕСЂРѕРґ РЅРµ РЅР°Р№РґРµРЅ: " + city;
    }

    std::string u =
        "https://api.open-meteo.com/v1/forecast?latitude=" +
        std::to_string(lat) +
        "&longitude=" +
        std::to_string(lon) +
        "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,wind_speed_10m_max&timezone=auto&forecast_days=5";

    try
    {
        auto j =
            json::parse(
                HttpClient::get(u)
            );

        auto& d =
            j["daily"];

        std::ostringstream o;

        o
            << "рџ“… РџСЂРѕРіРЅРѕР· вЂ” "
            << name
            << "\n\n";

        for (size_t i = 0;
             i < d["time"].size();
             ++i)
        {
            o
                << icon(
                    d["weather_code"][i]
                )
                << " "
                << d["time"][i]
                << " вЂ” "
                << cond(
                    d["weather_code"][i]
                )
                << "\n";

            o
                << "   рџЊЎ "
                << std::showpos
                << std::fixed
                << std::setprecision(1)
                << d["temperature_2m_min"][i].get<double>()
                << " ... "
                << d["temperature_2m_max"][i].get<double>()
                << " В°C\n";

            o
                << "   рџЊ§ РћСЃР°РґРєРё: "
                << std::noshowpos
                << d["precipitation_probability_max"][i]
                << "%\n";

            o
                << "   рџ’Ё Р’РµС‚РµСЂ РґРѕ: "
                << d["wind_speed_10m_max"][i]
                << " РєРј/С‡\n\n";
        }

        return o.str();
    }
    catch (const std::exception& e)
    {
        Logger::error(
            std::string("Forecast JSON error: ") + e.what()
        );

        return
            "вќЊ РћС€РёР±РєР° РѕР±СЂР°Р±РѕС‚РєРё РїСЂРѕРіРЅРѕР·Р°.";
    }
}

