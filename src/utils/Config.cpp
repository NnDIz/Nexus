#include "Config.h"

#include <cstdlib>
#include <fstream>
#include <string>

namespace
{
    std::string getEnvironmentVariable(const char* name)
    {
        const char* value = std::getenv(name);

        if (value == nullptr)
            return "";

        return value;
    }
}

std::string Config::loadToken()
{
    std::string token = getEnvironmentVariable("BOT_TOKEN");

    if (!token.empty())
        return token;

    std::ifstream file("data/config.txt");

    if (!file.is_open())
        return "";

    std::string line;

    if (!std::getline(file, line))
        return "";

    const auto separator = line.find('=');

    if (separator == std::string::npos)
        return "";

    token = line.substr(separator + 1);

    if (!token.empty() && token.back() == '\r')
        token.pop_back();

    return token;
}

std::string Config::loadProxyUrl()
{
    return getEnvironmentVariable("PROXY_URL");
}

std::string Config::loadProxySecret()
{
    return getEnvironmentVariable("PROXY_SECRET");
}
