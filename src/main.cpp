#include <string>
#include "app/Application.h"
#include "utils/Config.h"
#include "utils/Logger.h"

int main()
{
    std::string token = Config::loadToken();

    if (token.empty())
    {
        Logger::error("BOT_TOKEN was not found");
        return 1;
    }

    Application app(token);
    app.run();

    return 0;
}

