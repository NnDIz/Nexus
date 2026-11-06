
#include "Config.h"

#include <cstdlib>
#include <fstream>
#include <string>

std::string Config::loadToken()
{
    // Сначала проверяем переменную окружения сервера
    const char* envToken = std::getenv("BOT_TOKEN");

    if (envToken != nullptr && envToken[0] != '\0')
    {
        return envToken;
    }

    // Если переменной нет — используем локальный config.txt
    std::ifstream f("data/config.txt");
    std::string line;

    if (std::getline(f, line))
    {
        auto p = line.find('=');

        if (p != std::string::npos)
        {
            return line.substr(p + 1);
        }
    }

    return "";
}
