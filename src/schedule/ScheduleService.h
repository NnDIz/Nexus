#pragma once

#include <string>
#include <vector>

#include "ScheduleRepository.h"

class ScheduleService
{
public:
    explicit ScheduleService(ScheduleRepository& repository);

    std::string getTodayDate() const;

    int getCurrentYear() const;
    int getCurrentMonth() const;

    int getDaysInMonth(int year, int month) const;

    std::string getMonthCalendar(
        long long userId,
        int year,
        int month
    ) const;

    std::vector<ScheduleEvent> getEventsForDate(
        long long userId,
        const std::string& date
    ) const;

    std::vector<ScheduleEvent> getEventsForMonth(
        long long userId,
        int year,
        int month
    ) const;

    std::vector<ScheduleEvent> getAllEvents(
        long long userId
    ) const;

    bool addEvent(ScheduleEvent event);

    bool removeEvent(long long userId, int eventId);

private:
    ScheduleRepository& repository;
};