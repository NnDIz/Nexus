#include "UpdateHandler.h"
#include "../utils/Logger.h"
#include <nlohmann/json.hpp>

#include <exception>

using json = nlohmann::json;

void UpdateHandler::process(
    const std::string& response,
    long long& lastUpdateId,
    const MessageCallback& callback
)
{
    try
    {
        const auto data = json::parse(response);

        if (!data.is_object() ||
            !data.contains("ok") ||
            !data["ok"].is_boolean() ||
            !data["ok"].get<bool>() ||
            !data.contains("result") ||
            !data["result"].is_array())
        {
            Logger::error("Invalid Telegram updates response");
            return;
        }

        for (const auto& update : data["result"])
        {
            try
            {
                if (!update.is_object() ||
                    !update.contains("update_id") ||
                    !update["update_id"].is_number_integer())
                {
                    Logger::warning("Skipping malformed Telegram update");
                    continue;
                }

                const long long updateId = update["update_id"].get<long long>();
                if (updateId > lastUpdateId)
                    lastUpdateId = updateId;

                if (!update.contains("message") ||
                    !update["message"].is_object())
                    continue;

                const auto& message = update["message"];

                if (!message.contains("text") ||
                    !message["text"].is_string() ||
                    !message.contains("chat") ||
                    !message["chat"].is_object() ||
                    !message["chat"].contains("id") ||
                    !message["chat"]["id"].is_number_integer())
                    continue;

                const long long chatId = message["chat"]["id"].get<long long>();
                const std::string text = message["text"].get<std::string>();

                Logger::info("Incoming text message");

                if (callback)
                    callback(chatId, text);
            }
            catch (const std::exception& e)
            {
                Logger::error(
                    std::string("Failed to process one Telegram update: ") + e.what()
                );
            }
            catch (...)
            {
                Logger::error("Unknown error while processing Telegram update");
            }
        }
    }
    catch (const std::exception& e)
    {
        Logger::error(std::string("Failed to parse Telegram updates: ") + e.what());
    }
}