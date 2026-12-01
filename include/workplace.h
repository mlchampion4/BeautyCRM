#pragma once

#include <string>
#include <vector>
#include <ctime>

#include "timeslot.h"

class Workplace {
private:
    int id;
    int cabinetNumber;

    std::string type;
    std::vector<std::string> equipment;

    std::vector<TimeSlot> reservations;

    std::string specializationRequired;
    int maxSpecialists = 1;

public:
    Workplace(int id,
              int cabinetNumber,
              const std::string& type,
              const std::string& specRequired,
              int maxSpecialists = 1);

    int getId() const;
    int getCabinetNumber() const;

    std::string getType() const;
    std::string getSpecializationRequired() const;

    int getMaxSpecialists() const;
    void setMaxSpecialists(int maxSpecs);

    std::vector<std::string> getEquipment() const;

    void addEquipment(const std::string& item);
    void removeEquipment(const std::string& item);

    bool isOccupied(std::time_t start,
                    std::time_t end) const;

    bool occupy(std::time_t start,
                std::time_t end);

    bool release(std::time_t start,
                 std::time_t end);

    bool matchesSpecialization(
        const std::string& spec) const;

    const std::vector<TimeSlot>& getReservations() const;

    void clearReservations();

    void displayInfo() const;
};