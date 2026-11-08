#include "MessageHandler.h"

void MessageHandler::process(long long chatId, const std::string& text, const KeyboardCallback& sendKeyboard, const MessageCallback& handleMessage) const
{
    if (commandHandler.handle(chatId, text, sendKeyboard))
        return;

    if (handleMessage)
        handleMessage(chatId, text);
}