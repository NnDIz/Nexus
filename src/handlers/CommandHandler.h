#pragma once

#include <string>
#include <functional>

class CommandHandler
{
public:
    using KeyboardCallback =
        std::function<void(long long, const std::string&, const std::string&)>;

    bool handle(
        long long chatId,
        const std::string& text,
        const KeyboardCallback& sendKeyboard
    ) const;
};