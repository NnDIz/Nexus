#include "TelegramAPI.h"

#include "../utils/HttpClient.h"

TelegramAPI::TelegramAPI(const std::string& botToken) : token(botToken)
{

}

std::string TelegramAPI::buildMethodUrl(const std::string& method)
{
    return "https://api.telegram.org/bot" + token + "/" + method;
}

std::string TelegramAPI::getUpdates(long long offset, int timeoutSeconds)
{
    std::string url = buildMethodUrl("getUpdates");
    url += "?offset=" + std::to_string(offset);
    url += "&timeout=" + std::to_string(timeoutSeconds);

    return HttpClient::get(url);
}

std::string TelegramAPI::sendMessage(long long chatId, const std::string& text)
{
    std::string url = buildMethodUrl("sendMessage");

    std::string data =
        "chat_id=" + std::to_string(chatId) +
        "&text=" + urlEncode(text);

    return HttpClient::post(url, data);
}

std::string TelegramAPI::sendKeyboard(long long chatId, const std::string& text, const std::string& keyboardJson)
{
    std::string url = buildMethodUrl("sendMessage");

    std::string data =
        "chat_id=" + std::to_string(chatId) +
        "&text=" + urlEncode(text) +
        "&reply_markup=" + urlEncode(keyboardJson);

    return HttpClient::post(url, data);
}