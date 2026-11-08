#pragma once

#include <string>

class Config
{
public:
    static std::string loadToken();
    static std::string loadProxyUrl();
    static std::string loadProxySecret();
};
