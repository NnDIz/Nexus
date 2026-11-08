#include "CommandHandler.h"

bool CommandHandler::handle(long long chatId, const std::string& text, const KeyboardCallback& sendKeyboard) const
{
    if (text == "/start")
    {
        const std::string keyboard = R"([["🌤 Сейчас","📅 Прогноз"],["📍 Выбрать город","🔔 Уведомления"],["⚙️ Настройки","ℹ️ Помощь"]])";

        if (sendKeyboard)
        {
            sendKeyboard(chatId, "🌤 Weather Assistant\n\nВыбери действие:", keyboard);
        }

        return true;
    }

    if (text == "/help")
    {
        if (sendKeyboard)
        {
            sendKeyboard(chatId, "ℹ️ Доступные команды:\n/start — главное меню\n/help — помощь", R"([["🌤 Сейчас","📅 Прогноз"],["📍 Выбрать город","🔔 Уведомления"]])");
        }

        return true;
    }

    return false;
}