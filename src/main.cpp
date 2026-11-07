

#include <iostream>
#include "telegram/TelegramBot.h"
#include "utils/Config.h"

int main()
{     
        std::cout << std::unitbuf;

    std::string token = Config::loadToken();

    if (token.empty())
    {
        std::cout << "Token not found!" << std::endl;
        return 1;
    }

    TelegramBot bot(token);
    bot.start();

    return 0;
}
