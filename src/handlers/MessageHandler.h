#pragma once

#include <string>
#include <functional>

#include "CommandHandler.h"

class MessageHandler
{
public:
    using MessageCallback =
        std::function<void(long long, const std::string&)>;

    using KeyboardCallback =
        CommandHandler::KeyboardCallback;

    void process(
        long long chatId,
        const std::string& text,
        const KeyboardCallback& sendKeyboard,
        const MessageCallback& handleMessage
    ) const;

private:
    CommandHandler commandHandler;
};