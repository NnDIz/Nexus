#pragma once

#include <string>

class TelegramAPI 
{
    public:
        explicit TelegramAPI(const std::string& botToken);

        std::string getUpdates(long long offset, int timeoutSeconds = 5);
        std::string sendMessage(long long chatId, const std::string& text);
        std::string sendKeyboard(long long chatId, const std::string& text, const std::string& keyboardJson);
    private:
        std::string token;
        std::string buildMethodUrl(const std::string& method);
};