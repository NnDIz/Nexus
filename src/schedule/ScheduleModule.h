#pragma once

#include <functional>
#include <map>
#include <string>

#include "ScheduleService.h"

class ScheduleModule
{
public:
    explicit ScheduleModule(ScheduleService& service);

    bool handle(
        long long userId,
        const std::string& text,
        const std::function<void(long long, const std::string&)>& send
    );

    void cancel(long long userId);

private:
    enum class InputState
    {
        None,
        ViewDate,
        EventDate,
        EventTime,
        EventTitle
    };

    struct PendingEvent
    {
        std::string date;
        std::string time;
    };

    ScheduleService& service;

    std::map<long long, InputState> states;
    std::map<long long, PendingEvent> pendingEvents;

    bool isValidDate(const std::string& date) const;
    bool isValidTime(const std::string& time) const;

    std::string formatEvents(
        long long userId,
        const std::string& date
    ) const;
};