#pragma once

#include <ctime>

class TimeSlot {
public:
    std::time_t start;
    std::time_t end;
    bool booked;

    TimeSlot(std::time_t start,
             std::time_t end,
             bool booked = false);

    bool isAvailable() const;
    bool isValid() const;
    bool overlaps(std::time_t otherStart,
                  std::time_t otherEnd) const;
    bool contains(std::time_t otherStart,
                  std::time_t otherEnd) const;
    int durationMinutes() const;
};