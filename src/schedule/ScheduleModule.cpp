
#include "ScheduleModule.h"

#include <cctype>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>

namespace
{
    bool isUnicodeWhitespace(unsigned int codePoint)
    {
        return
            (codePoint >= 0x09 && codePoint <= 0x0D) ||
            codePoint == 0x20 ||
            codePoint == 0xA0 ||
            codePoint == 0x1680 ||
            (codePoint >= 0x2000 && codePoint <= 0x200A) ||
            codePoint == 0x2028 ||
            codePoint == 0x2029 ||
            codePoint == 0x202F ||
            codePoint == 0x205F ||
            codePoint == 0x3000;
    }

    bool analyzeUtf8(
        const std::string& value,
        std::size_t& characterCount,
        bool& onlyWhitespace
    )
    {
        characterCount = 0;
        onlyWhitespace = true;

        for (std::size_t i = 0; i < value.size();)
        {
            const unsigned char first =
                static_cast<unsigned char>(value[i]);

            unsigned int codePoint = 0;
            std::size_t length = 0;

            if (first <= 0x7F)
            {
                codePoint = first;
                length = 1;
            }
            else if (first >= 0xC2 && first <= 0xDF)
            {
                codePoint = first & 0x1F;
                length = 2;
            }
            else if (first >= 0xE0 && first <= 0xEF)
            {
                codePoint = first & 0x0F;
                length = 3;
            }
            else if (first >= 0xF0 && first <= 0xF4)
            {
                codePoint = first & 0x07;
                length = 4;
            }
            else
            {
                return false;
            }

            if (i + length > value.size())
                return false;

            for (std::size_t j = 1; j < length; ++j)
            {
                const unsigned char next =
                    static_cast<unsigned char>(value[i + j]);

                if ((next & 0xC0) != 0x80)
                    return false;

                codePoint = (codePoint << 6) | (next & 0x3F);
            }

            // Запрещаем некорректные и избыточные UTF-8 последовательности.
            if ((length == 2 && codePoint < 0x80) ||
                (length == 3 && codePoint < 0x800) ||
                (length == 4 && codePoint < 0x10000) ||
                (codePoint >= 0xD800 && codePoint <= 0xDFFF) ||
                codePoint > 0x10FFFF)
            {
                return false;
            }

            if (!isUnicodeWhitespace(codePoint))
                onlyWhitespace = false;

            ++characterCount;
            i += length;
        }

        return true;
    }

    std::string trimAsciiWhitespace(const std::string& value)
    {
        const std::string whitespace = " \t\n\r\f\v";

        const std::size_t first = value.find_first_not_of(whitespace);

        if (first == std::string::npos)
            return {};

        const std::size_t last = value.find_last_not_of(whitespace);

        return value.substr(first, last - first + 1);
    }
}

ScheduleModule::ScheduleModule(ScheduleService& service)
    : service(service)
{
}

void ScheduleModule::cancel(long long userId)
{
    states.erase(userId);
    pendingEvents.erase(userId);
}

bool ScheduleModule::isValidDate(const std::string& date) const
{
    if (date.size() != 10 ||
        date[4] != '-' ||
        date[7] != '-')
    {
        return false;
    }

    std::tm value = {};
    std::istringstream stream(date);

    stream >> std::get_time(&value, "%Y-%m-%d");

    if (stream.fail())
        return false;

    value.tm_isdst = -1;

    if (std::mktime(&value) == static_cast<std::time_t>(-1))
        return false;

    std::ostringstream result;
    result << std::put_time(&value, "%Y-%m-%d");

    return result.str() == date;
}

bool ScheduleModule::isValidTime(const std::string& time) const
{
    if (time.size() != 5 || time[2] != ':')
        return false;

    for (int i : {0, 1, 3, 4})
    {
        if (!std::isdigit(static_cast<unsigned char>(time[i])))
            return false;
    }

    const int hours = std::stoi(time.substr(0, 2));
    const int minutes = std::stoi(time.substr(3, 2));

    return hours >= 0 && hours <= 23 &&
           minutes >= 0 && minutes <= 59;
}

std::string ScheduleModule::formatEvents(
    long long userId,
    const std::string& date
) const
{
    const auto events = service.getEventsForDate(userId, date);

    std::ostringstream result;
    result << "📅 Расписание на " << date << "\n\n";

    if (events.empty())
    {
        result << "На этот день событий пока нет.";
        return result.str();
    }

    for (const auto& event : events)
    {
        result << "⏰ " << event.time
               << " — " << event.title << "\n";

        if (!event.description.empty())
            result << event.description << "\n";

        result << "\n";
    }

    return result.str();
}

bool ScheduleModule::handle(
    long long userId,
    const std::string& text,
    const std::function<void(long long, const std::string&)>& send
)
{
    const InputState state = states[userId];

    if (text == "📆 Календарь месяца")
    {
        cancel(userId);
        states[userId] = InputState::ViewDate;

        send(
            userId,
            service.getMonthCalendar(
                userId,
                service.getCurrentYear(),
                service.getCurrentMonth()
            ) +
            "\n\nВведи дату для просмотра в формате ГГГГ-ММ-ДД."
        );

        return true;
    }

    if (text == "📅 Сегодня")
    {
        cancel(userId);

        send(userId, formatEvents(userId, service.getTodayDate()));
        return true;
    }

    if (text == "🗓 Неделя")
    {
        cancel(userId);

        send(userId, "🗓 Просмотр недели добавим следующим этапом.");
        return true;
    }

    if (text == "➕ Добавить событие")
    {
        cancel(userId);

        pendingEvents[userId] = {};
        states[userId] = InputState::EventDate;

        send(userId, "📅 Введи дату события в формате ГГГГ-ММ-ДД:");
        return true;
    }

    if (state == InputState::ViewDate ||
        state == InputState::EventDate)
    {
        if (!isValidDate(text))
        {
            send(userId, "❌ Неверная дата. Пример: 2026-11-15");
            return true;
        }

        if (state == InputState::ViewDate)
        {
            cancel(userId);

            send(userId, formatEvents(userId, text));
            return true;
        }

        pendingEvents[userId].date = text;
        states[userId] = InputState::EventTime;

        send(userId, "⏰ Введи время события в формате ЧЧ:ММ:");
        return true;
    }

    if (state == InputState::EventTime)
    {
        if (!isValidTime(text))
        {
            send(userId, "❌ Неверное время. Пример: 18:30");
            return true;
        }

        pendingEvents[userId].time = text;
        states[userId] = InputState::EventTitle;

        send(userId, "📝 Введи название события:");
        return true;
    }

    if (state == InputState::EventTitle)
    {
        const std::string title = trimAsciiWhitespace(text);

        std::size_t characterCount = 0;
        bool onlyWhitespace = false;

        const bool validUtf8 =
            analyzeUtf8(title, characterCount, onlyWhitespace);

        if (!validUtf8 || onlyWhitespace ||
            characterCount == 0 || characterCount > 100)
        {
            send(
                userId,
                "❌ Название должно содержать от 1 до 100 символов."
            );
            return true;
        }

        ScheduleEvent event;
        event.userId = userId;
        event.date = pendingEvents[userId].date;
        event.time = pendingEvents[userId].time;
        event.title = title;

        const bool saved = service.addEvent(event);

        cancel(userId);

        if (saved)
        {
            send(
                userId,
                "✅ Событие сохранено!\n\n" +
                formatEvents(userId, event.date)
            );
        }
        else
        {
            send(userId, "❌ Не удалось сохранить событие.");
        }

        return true;
    }

    return false;
}
