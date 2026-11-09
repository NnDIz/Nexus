#pragma once

#include <string>

struct ScheduleEvent
{
    int id = 0;
    long long userId = 0;

    std::string date;
    std::string time;
    std::string title;
    std::string description;
};