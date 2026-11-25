#include "schedule.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace {

std::tm safeLocalTime(std::time_t value)
{
    std::tm result{};

#ifdef _WIN32
    localtime_s(&result, &value);
#else
    localtime_r(&value, &result);
#endif

    return result;
}

std::time_t makeLocalTime(std::tm value)
{
    return std::mktime(&value);
}

}

Schedule::Schedule(Specialist* owner,
                   int startHour,
                   int endHour)
    : owner(owner),
    workdayStartHour(startHour),
    workdayEndHour(endHour)
{
    if (startHour < 0 || startHour > 23 ||
        endHour < 1 || endHour > 24 ||
        startHour >= endHour)
    {
        throw std::invalid_argument(
            "Некорректное рабочее время");
    }
}

std::time_t Schedule::getDayStart(std::time_t time)
{
    std::tm tmValue = safeLocalTime(time);

    tmValue.tm_hour = 0;
    tmValue.tm_min = 0;
    tmValue.tm_sec = 0;

    return makeLocalTime(tmValue);
}

bool Schedule::isSameDay(std::time_t first,
                         std::time_t second)
{
    return getDayStart(first) == getDayStart(second);
}

void Schedule::sortSlots()
{
    std::sort(
        timeSlots.begin(),
        timeSlots.end(),
        [](const TimeSlot& a, const TimeSlot& b)
        {
            return a.start < b.start;
        });
}

void Schedule::mergeFreeSlots()
{
    sortSlots();

    if (timeSlots.empty())
        return;

    std::vector<TimeSlot> merged;
    merged.reserve(timeSlots.size());

    for (const auto& slot : timeSlots)
    {
        if (!slot.isValid())
            continue;

        if (!merged.empty())
        {
            TimeSlot& previous = merged.back();

            if (!previous.booked &&
                !slot.booked &&
                previous.end == slot.start &&
                isSameDay(previous.start, slot.start))
            {
                previous.end = slot.end;
                continue;
            }
        }

        merged.push_back(slot);
    }

    timeSlots = std::move(merged);
}

void Schedule::addSlot(std::time_t start,
                       std::time_t end)
{
    if (start >= end)
        throw std::invalid_argument(
            "Начало интервала должно быть раньше конца");

    for (const auto& existing : timeSlots)
    {
        if (existing.overlaps(start, end))
        {
            throw std::invalid_argument(
                "Интервалы расписания пересекаются");
        }
    }

    timeSlots.emplace_back(start, end, false);

    sortSlots();
}

void Schedule::ensureDay(std::time_t date)
{
    const std::time_t dayStart = getDayStart(date);

    for (const auto& slot : timeSlots)
    {
        if (isSameDay(slot.start, dayStart))
            return;
    }

    std::tm tmStart = safeLocalTime(dayStart);

    tmStart.tm_hour = workdayStartHour;
    tmStart.tm_min = 0;
    tmStart.tm_sec = 0;

    std::tm tmEnd = safeLocalTime(dayStart);

    tmEnd.tm_hour = workdayEndHour;
    tmEnd.tm_min = 0;
    tmEnd.tm_sec = 0;

    const std::time_t start = makeLocalTime(tmStart);
    const std::time_t end = makeLocalTime(tmEnd);

    if (start >= end)
        return;

    timeSlots.emplace_back(start, end, false);

    sortSlots();
}

bool Schedule::isAvailable(std::time_t start,
                           std::time_t end) const
{
    if (start >= end)
        return false;

    for (const auto& slot : timeSlots)
    {
        if (!slot.booked &&
            slot.contains(start, end))
        {
            return true;
        }
    }

    return false;
}

bool Schedule::bookSlot(std::time_t start,
                        std::time_t end)
{
    if (start >= end)
        return false;

    for (size_t i = 0; i < timeSlots.size(); ++i)
    {
        TimeSlot current = timeSlots[i];

        if (current.booked ||
            !current.contains(start, end))
        {
            continue;
        }

        std::vector<TimeSlot> replacement;

        if (current.start < start)
        {
            replacement.emplace_back(
                current.start,
                start,
                false);
        }

        replacement.emplace_back(
            start,
            end,
            true);

        if (end < current.end)
        {
            replacement.emplace_back(
                end,
                current.end,
                false);
        }

        timeSlots.erase(timeSlots.begin() + i);

        timeSlots.insert(
            timeSlots.begin() + i,
            replacement.begin(),
            replacement.end());

        sortSlots();

        return true;
    }

    return false;
}

bool Schedule::freeSlot(std::time_t start,
                        std::time_t end)
{
    bool found = false;

    for (auto& slot : timeSlots)
    {
        if (slot.booked &&
            slot.start == start &&
            slot.end == end)
        {
            slot.booked = false;
            found = true;
            break;
        }
    }

    if (found)
        mergeFreeSlots();

    return found;
}

std::vector<TimeSlot> Schedule::getFreeSlots() const
{
    std::vector<TimeSlot> result;

    for (const auto& slot : timeSlots)
    {
        if (!slot.booked)
            result.push_back(slot);
    }

    return result;
}

const std::vector<TimeSlot>& Schedule::getSlots() const
{
    return timeSlots;
}

void Schedule::removeDay(std::time_t date)
{
    const std::time_t dayStart = getDayStart(date);

    timeSlots.erase(
        std::remove_if(
            timeSlots.begin(),
            timeSlots.end(),
            [dayStart](const TimeSlot& slot)
            {
                return getDayStart(slot.start) == dayStart;
            }),
        timeSlots.end());
}

void Schedule::clear()
{
    timeSlots.clear();
}

void Schedule::displaySchedule() const
{
    std::cout << "Schedule of specialist:\n";

    for (const auto& slot : timeSlots)
    {
        std::tm startTm = safeLocalTime(slot.start);
        std::tm endTm = safeLocalTime(slot.end);

        char startBuffer[32]{};
        char endBuffer[32]{};

        std::strftime(
            startBuffer,
            sizeof(startBuffer),
            "%d.%m.%Y %H:%M",
            &startTm);

        std::strftime(
            endBuffer,
            sizeof(endBuffer),
            "%d.%m.%Y %H:%M",
            &endTm);

        std::cout
            << "  "
            << startBuffer
            << " - "
            << endBuffer
            << " | "
            << (slot.booked ? "Занято" : "Свободно")
            << '\n';
    }
}