#pragma once

#include <vector>
#include <ctime>

#include "timeslot.h"

class Specialist;

class Schedule {
private:
    std::vector<TimeSlot> timeSlots;

    Specialist* owner;

    int workdayStartHour;
    int workdayEndHour;

    static std::time_t getDayStart(std::time_t time);
    static bool isSameDay(std::time_t first,
                          std::time_t second);

    void sortSlots();
    void mergeFreeSlots();

public:
    explicit Schedule(Specialist* owner,
                      int startHour = 9,
                      int endHour = 20);

    ~Schedule() = default;

    void addSlot(std::time_t start,
                 std::time_t end);

    void ensureDay(std::time_t date);

    bool isAvailable(std::time_t start,
                     std::time_t end) const;

    bool bookSlot(std::time_t start,
                  std::time_t end);

    bool freeSlot(std::time_t start,
                  std::time_t end);

    std::vector<TimeSlot> getFreeSlots() const;

    const std::vector<TimeSlot>& getSlots() const;

    void removeDay(std::time_t date);

    void clear();

    void displaySchedule() const;
};