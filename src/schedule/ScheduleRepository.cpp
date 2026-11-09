
#include "ScheduleRepository.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <cstddef>
#include <sstream>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using json = nlohmann::json;

namespace
{
    bool isLeapYear(int year)
    {
        return year % 400 == 0 ||
            (year % 4 == 0 && year % 100 != 0);
    }

    bool isDigitString(const std::string& value)
    {
        if (value.empty())
            return false;

        for (unsigned char c : value)
        {
            if (c < '0' || c > '9')
                return false;
        }

        return true;
    }

    int parseDigits(const std::string& value)
    {
        int result = 0;

        for (unsigned char c : value)
            result = result * 10 + (c - '0');

        return result;
    }

    bool isValidDate(const std::string& date)
    {
        if (date.size() != 10 ||
            date[4] != '-' ||
            date[7] != '-')
        {
            return false;
        }

        const std::string yearText = date.substr(0, 4);
        const std::string monthText = date.substr(5, 2);
        const std::string dayText = date.substr(8, 2);

        if (!isDigitString(yearText) ||
            !isDigitString(monthText) ||
            !isDigitString(dayText))
        {
            return false;
        }

        const int year = parseDigits(yearText);
        const int month = parseDigits(monthText);
        const int day = parseDigits(dayText);

        if (year < 1 || year > 9999 ||
            month < 1 || month > 12)
        {
            return false;
        }

        static const int daysInMonths[] =
        {
            31, 28, 31, 30, 31, 30,
            31, 31, 30, 31, 30, 31
        };

        int maxDay = daysInMonths[month - 1];

        if (month == 2 && isLeapYear(year))
            maxDay = 29;

        return day >= 1 && day <= maxDay;
    }

    bool isValidTime(const std::string& time)
    {
        if (time.size() != 5 || time[2] != ':')
            return false;

        if (!isDigitString(time.substr(0, 2)) ||
            !isDigitString(time.substr(3, 2)))
        {
            return false;
        }

        const int hours = parseDigits(time.substr(0, 2));
        const int minutes = parseDigits(time.substr(3, 2));

        return hours <= 23 && minutes <= 59;
    }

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

    bool isValidUtf8(
        const std::string& value,
        std::size_t* characterCount = nullptr,
        bool* onlyWhitespace = nullptr
    )
    {
        std::size_t count = 0;
        bool whitespaceOnly = true;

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

                codePoint =
                    (codePoint << 6) | (next & 0x3F);
            }

            if ((length == 2 && codePoint < 0x80) ||
                (length == 3 && codePoint < 0x800) ||
                (length == 4 && codePoint < 0x10000) ||
                (codePoint >= 0xD800 && codePoint <= 0xDFFF) ||
                codePoint > 0x10FFFF)
            {
                return false;
            }

            if (!isUnicodeWhitespace(codePoint))
                whitespaceOnly = false;

            ++count;
            i += length;
        }

        if (characterCount)
            *characterCount = count;

        if (onlyWhitespace)
            *onlyWhitespace = whitespaceOnly;

        return true;
    }

    bool isValidEvent(const ScheduleEvent& event)
    {
        std::size_t titleLength = 0;
        bool titleWhitespaceOnly = false;

        if (event.id <= 0 || event.userId <= 0)
            return false;

        if (!isValidDate(event.date) ||
            !isValidTime(event.time))
        {
            return false;
        }

        if (!isValidUtf8(
            event.title,
            &titleLength,
            &titleWhitespaceOnly))
        {
            return false;
        }

        if (titleLength == 0 ||
            titleLength > 100 ||
            titleWhitespaceOnly)
        {
            return false;
        }

        if (!isValidUtf8(event.description))
            return false;

        return true;
    }
}

ScheduleRepository::ScheduleRepository(
    const std::string& filePath
)
    : filePath(filePath)
{
}

void ScheduleRepository::load()
{
    std::ifstream file(filePath);

    if (!file.is_open())
    {
        // Отсутствующий файл означает пустое расписание.
        // Если файл существует, но не открывается, это ошибка.
        std::ifstream check(filePath, std::ios::binary);

        if (check.good())
        {
            throw std::runtime_error(
                "Cannot open schedule file: " + filePath
            );
        }

        events.clear();
        return;
    }

    json data;

    try
    {
        file >> data;
    }
    catch (const std::exception& e)
    {
        throw std::runtime_error(
            "Cannot parse schedule file: " +
            filePath + ". " + e.what()
        );
    }

    if (!data.is_array())
    {
        throw std::runtime_error(
            "Schedule data must be a JSON array: " + filePath
        );
    }

    std::vector<ScheduleEvent> loadedEvents;
    std::set<int> usedIds;

    try
    {
        for (const auto& item : data)
        {
            if (!item.is_object())
                throw std::runtime_error("Entry must be an object");

            ScheduleEvent event;

            event.id = item.at("id").get<int>();
            event.userId = item.at("userId").get<long long>();
            event.date = item.at("date").get<std::string>();
            event.time = item.at("time").get<std::string>();
            event.title = item.at("title").get<std::string>();

            const auto description = item.find("description");

            if (description != item.end())
            {
                if (!description->is_string())
                {
                    throw std::runtime_error(
                        "Description must be a string"
                    );
                }

                event.description =
                    description->get<std::string>();
            }

            if (!isValidEvent(event))
            {
                throw std::runtime_error(
                    "Entry contains invalid event data"
                );
            }

            if (!usedIds.insert(event.id).second)
            {
                throw std::runtime_error(
                    "Duplicate event ID: " +
                    std::to_string(event.id)
                );
            }

            loadedEvents.push_back(std::move(event));
        }
    }
    catch (const std::exception& e)
    {
        throw std::runtime_error(
            "Invalid schedule entry in " +
            filePath + ". " + e.what()
        );
    }

    // Заменяем текущее состояние только после полной проверки.
    events = std::move(loadedEvents);
}

bool ScheduleRepository::save() const
{
    try
    {
        json data = json::array();

        for (const auto& event : events)
        {
            data.push_back({
                {"id", event.id},
                {"userId", event.userId},
                {"date", event.date},
                {"time", event.time},
                {"title", event.title},
                {"description", event.description}
            });
        }

        const std::string temporaryPath = filePath + ".tmp";

        {
            std::ofstream file(
                temporaryPath,
                std::ios::out | std::ios::trunc
            );

            if (!file.is_open())
                return false;

            file << data.dump(4);
            file.flush();

            if (!file.good())
            {
                file.close();
                std::remove(temporaryPath.c_str());
                return false;
            }
        }

#ifdef _WIN32
        const BOOL replaced = MoveFileExA(
            temporaryPath.c_str(),
            filePath.c_str(),
            MOVEFILE_REPLACE_EXISTING |
            MOVEFILE_WRITE_THROUGH
        );

        if (!replaced)
        {
            std::remove(temporaryPath.c_str());
            return false;
        }
#else
        if (std::rename(
            temporaryPath.c_str(),
            filePath.c_str()
        ) != 0)
        {
            std::remove(temporaryPath.c_str());
            return false;
        }
#endif

        return true;
    }
    catch (const std::exception&)
    {
        return false;
    }
}

int ScheduleRepository::getNextId() const
{
    int maxId = 0;

    for (const auto& event : events)
    {
        if (event.id > maxId)
            maxId = event.id;
    }

    if (maxId == std::numeric_limits<int>::max())
    {
        throw std::overflow_error(
            "Schedule event ID limit reached"
        );
    }

    return maxId + 1;
}

bool ScheduleRepository::add(ScheduleEvent event)
{
    event.id = getNextId();

    if (!isValidEvent(event))
        return false;

    events.push_back(std::move(event));

    if (!save())
    {
        events.pop_back();
        return false;
    }

    return true;
}

bool ScheduleRepository::remove(
    long long userId,
    int eventId
)
{
    const auto it = std::find_if(
        events.begin(),
        events.end(),
        [userId, eventId](const ScheduleEvent& event)
        {
            return event.userId == userId &&
                   event.id == eventId;
        }
    );

    if (it == events.end())
        return false;

    const auto index =
        static_cast<std::size_t>(
            std::distance(events.begin(), it)
        );

    const ScheduleEvent removedEvent = *it;

    events.erase(it);

    if (!save())
    {
        events.insert(
            events.begin() + static_cast<std::ptrdiff_t>(index),
            removedEvent
        );

        return false;
    }

    return true;
}

std::vector<ScheduleEvent> ScheduleRepository::getByDate(
    long long userId,
    const std::string& date
) const
{
    std::vector<ScheduleEvent> result;

    for (const auto& event : events)
    {
        if (event.userId == userId && event.date == date)
            result.push_back(event);
    }

    std::sort(
        result.begin(),
        result.end(),
        [](const ScheduleEvent& a, const ScheduleEvent& b)
        {
            return a.time < b.time;
        }
    );

    return result;
}

std::vector<ScheduleEvent> ScheduleRepository::getByMonth(
    long long userId,
    int year,
    int month
) const
{
    if (year < 1 || year > 9999 ||
        month < 1 || month > 12)
    {
        return {};
    }

    std::ostringstream prefixStream;
    prefixStream << std::setfill('0')
                 << std::setw(4) << year << '-'
                 << std::setw(2) << month;

    const std::string prefix = prefixStream.str();

    std::vector<ScheduleEvent> result;

    for (const auto& event : events)
    {
        if (event.userId == userId &&
            event.date.compare(0, prefix.size(), prefix) == 0)
        {
            result.push_back(event);
        }
    }

    std::sort(
        result.begin(),
        result.end(),
        [](const ScheduleEvent& a, const ScheduleEvent& b)
        {
            if (a.date != b.date)
                return a.date < b.date;

            return a.time < b.time;
        }
    );

    return result;
}

std::vector<ScheduleEvent> ScheduleRepository::getAll(
    long long userId
) const
{
    std::vector<ScheduleEvent> result;

    for (const auto& event : events)
    {
        if (event.userId == userId)
            result.push_back(event);
    }

    std::sort(
        result.begin(),
        result.end(),
        [](const ScheduleEvent& a, const ScheduleEvent& b)
        {
            if (a.date != b.date)
                return a.date < b.date;

            return a.time < b.time;
        }
    );

    return result;
}
