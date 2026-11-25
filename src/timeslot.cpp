#include "timeslot.h"

TimeSlot::TimeSlot(std::time_t start,
                   std::time_t end,
                   bool booked)
    : start(start),
    end(end),
    booked(booked)
{
}

bool TimeSlot::isAvailable() const
{
    return !booked && isValid();
}

bool TimeSlot::isValid() const
{
    return start < end;
}

bool TimeSlot::overlaps(std::time_t otherStart,
                        std::time_t otherEnd) const
{
    if (otherStart >= otherEnd)
        return false;

    return start < otherEnd && otherStart < end;
}

bool TimeSlot::contains(std::time_t otherStart,
                        std::time_t otherEnd) const
{
    return start <= otherStart && otherEnd <= end;
}

int TimeSlot::durationMinutes() const
{
    if (!isValid())
        return 0;

    return static_cast<int>((end - start) / 60);
}