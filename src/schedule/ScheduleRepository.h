#pragma once

#include <string>
#include <vector>

#include "ScheduleEvent.h"

class ScheduleRepository
{
public:
    explicit ScheduleRepository(
        const std::string& filePath = "data/schedule.json"
    );

    void load();
    bool save() const;

    bool add(ScheduleEvent event);
    bool remove(long long userId, int eventId);

    std::vector<ScheduleEvent> getByDate(
        long long userId,
        const std::string& date
    ) const;

    std::vector<ScheduleEvent> getByMonth(
        long long userId,
        int year,
        int month
    ) const;

    std::vector<ScheduleEvent> getAll(
        long long userId
    ) const;

private:
    std::string filePath;
    std::vector<ScheduleEvent> events;

    int getNextId() const;
};
