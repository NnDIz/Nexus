#include "UpdateHandler.h"
#include "../utils/Logger.h"
#include <nlohmann/json.hpp>

#include <exception>

using json = nlohmann::json;

void UpdateHandler::process(const std::string& response, long long& lastUpdateId, const MessageCallback& callback
)
{
    try
    {
        auto data = json::parse(response);

        if (!data.contains("ok") || !data["ok"].get<bool>())
            return;

        for (const auto& update : data["result"])
        {
            lastUpdateId = update["update_id"];

            if (!update.contains("message") || !update["message"].contains("text")
            )
                continue;

            const auto& message = update["message"];

            long long chatId = message["chat"]["id"];
            std::string text = message["text"];

            Logger::info("Incoming text message");

            if (callback)
                callback(chatId, text);
        }
    }
    catch (const std::exception& e)
    {
        Logger::error(std::string("Failed to parse Telegram updates: ") + e.what());
    }
}
