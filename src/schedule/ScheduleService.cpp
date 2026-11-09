
#include "ScheduleService.h"

#include <ctime>
#include <iomanip>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace
{
    std::tm getLocalTime()
    {
        const std::time_t now = std::time(nullptr);
        std::tm result{};

#ifdef _WIN32
        if (localtime_s(&result, &now) != 0)
            throw std::runtime_error("Failed to get local time");
#else
        if (localtime_r(&now, &result) == nullptr)
            throw std::runtime_error("Failed to get local time");
#endif

        return result;
    }

    const char* MONTH_NAMES[] =
    {
        "Январь", "Февраль", "Март", "Апрель",
        "Май", "Июнь", "Июль", "Август",
        "Сентябрь", "Октябрь", "Ноябрь", "Декабрь"
    };

    bool isLeapYear(int year)
    {
        return year % 400 == 0 ||
            (year % 4 == 0 && year % 100 != 0);
    }

    bool isValidDate(const std::string& date)
    {
        if (date.size() != 10 ||
            date[4] != '-' ||
            date[7] != '-')
        {
            return false;
        }

        for (std::size_t i = 0; i < date.size(); ++i)
        {
            if (i == 4 || i == 7)
                continue;

            if (date[i] < '0' || date[i] > '9')
                return false;
        }

        const int year = std::stoi(date.substr(0, 4));
        const int month = std::stoi(date.substr(5, 2));
        const int day = std::stoi(date.substr(8, 2));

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

    // Возвращает день недели: 0 — воскресенье, 1 — понедельник и т.д.
    int getWeekDay(int year, int month, int day)
    {
        static const int offsets[] =
        {
            0, 3, 2, 5, 0, 3,
            5, 1, 4, 6, 2, 4
        };

        if (month < 3)
            --year;

        return (
            year +
            year / 4 -
            year / 100 +
            year / 400 +
            offsets[month - 1] +
            day
        ) % 7;
    }
}

ScheduleService::ScheduleService(ScheduleRepository& repository)
    : repository(repository)
{
}

std::string ScheduleService::getTodayDate() const
{
    const std::tm now = getLocalTime();

    std::ostringstream result;
    result << std::put_time(&now, "%Y-%m-%d");

    return result.str();
}

int ScheduleService::getCurrentYear() const
{
    return getLocalTime().tm_year + 1900;
}

int ScheduleService::getCurrentMonth() const
{
    return getLocalTime().tm_mon + 1;
}

int ScheduleService::getDaysInMonth(int year, int month) const
{
    if (year < 1 || year > 9999)
        throw std::invalid_argument("Invalid year");

    if (month < 1 || month > 12)
        throw std::invalid_argument("Invalid month");

    static const int daysInMonths[] =
    {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    if (month == 2 && isLeapYear(year))
        return 29;

    return daysInMonths[month - 1];
}

std::string ScheduleService::getMonthCalendar(
    long long userId,
    int year,
    int month
) const
{
    if (year < 1 || year > 9999)
        return "❌ Некорректный год.";

    if (month < 1 || month > 12)
        return "❌ Некорректный месяц.";

    const int days = getDaysInMonth(year, month);

    // Переводим воскресенье (0) в последний день недели.
    const int offset =
        (getWeekDay(year, month, 1) + 6) % 7;

    const auto events =
        repository.getByMonth(userId, year, month);

    std::set<int> eventDays;

    for (const auto& event : events)
    {
        if (!isValidDate(event.date))
            continue;

        const int eventYear =
            std::stoi(event.date.substr(0, 4));

        const int eventMonth =
            std::stoi(event.date.substr(5, 2));

        const int eventDay =
            std::stoi(event.date.substr(8, 2));

        if (eventYear == year && eventMonth == month)
            eventDays.insert(eventDay);
    }

    std::ostringstream calendar;

    calendar << "📅 " << MONTH_NAMES[month - 1]
             << " " << year << "\n\n";

    calendar << "Пн  Вт  Ср  Чт  Пт  Сб  Вс\n";

    for (int i = 0; i < offset; ++i)
        calendar << "    ";

    for (int day = 1; day <= days; ++day)
    {
        calendar << std::setw(2) << day;
        calendar << (eventDays.count(day) ? "*" : " ");

        if ((offset + day) % 7 == 0)
            calendar << '\n';
        else
            calendar << ' ';
    }

    calendar << "\n\n* — есть события";

    return calendar.str();
}

std::vector<ScheduleEvent> ScheduleService::getEventsForDate(
    long long userId,
    const std::string& date
) const
{
    return repository.getByDate(userId, date);
}

std::vector<ScheduleEvent> ScheduleService::getEventsForMonth(
    long long userId,
    int year,
    int month
) const
{
    return repository.getByMonth(userId, year, month);
}

std::vector<ScheduleEvent> ScheduleService::getAllEvents(
    long long userId
) const
{
    return repository.getAll(userId);
}

bool ScheduleService::addEvent(ScheduleEvent event)
{
    return repository.add(std::move(event));
}

bool ScheduleService::removeEvent(
    long long userId,
    int eventId
)
{
    return repository.remove(userId, eventId);
}
