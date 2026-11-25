#include "workplace.h"

#include <iostream>
#include <algorithm>
#include <stdexcept>

Workplace::Workplace(int id,
                     int cabinetNumber,
                     const std::string& type,
                     const std::string& specRequired)
    : id(id),
    cabinetNumber(cabinetNumber),
    type(type),
    specializationRequired(specRequired)
{
    if (cabinetNumber <= 0)
    {
        throw std::invalid_argument(
            "Номер кабинета должен быть положительным");
    }
}

int Workplace::getId() const
{
    return id;
}

int Workplace::getCabinetNumber() const
{
    return cabinetNumber;
}

std::string Workplace::getType() const
{
    return type;
}

std::string Workplace::getSpecializationRequired() const
{
    return specializationRequired;
}

std::vector<std::string> Workplace::getEquipment() const
{
    return equipment;
}

void Workplace::addEquipment(const std::string& item)
{
    if (item.empty())
        return;

    if (std::find(
            equipment.begin(),
            equipment.end(),
            item) != equipment.end())
    {
        return;
    }

    equipment.push_back(item);
}

void Workplace::removeEquipment(const std::string& item)
{
    equipment.erase(
        std::remove(
            equipment.begin(),
            equipment.end(),
            item),
        equipment.end());
}

bool Workplace::isOccupied(std::time_t start,
                           std::time_t end) const
{
    if (start >= end)
        return true;

    for (const auto& reservation : reservations)
    {
        if (reservation.overlaps(start, end))
            return true;
    }

    return false;
}

bool Workplace::occupy(std::time_t start,
                       std::time_t end)
{
    if (start >= end)
        return false;

    if (isOccupied(start, end))
        return false;

    reservations.emplace_back(start, end, true);

    std::sort(
        reservations.begin(),
        reservations.end(),
        [](const TimeSlot& a, const TimeSlot& b)
        {
            return a.start < b.start;
        });

    return true;
}

bool Workplace::release(std::time_t start,
                        std::time_t end)
{
    auto it = std::find_if(
        reservations.begin(),
        reservations.end(),
        [start, end](const TimeSlot& slot)
        {
            return slot.start == start &&
                   slot.end == end;
        });

    if (it == reservations.end())
        return false;

    reservations.erase(it);

    return true;
}

bool Workplace::matchesSpecialization(
    const std::string& spec) const
{
    return specializationRequired.empty() ||
           specializationRequired == spec;
}

const std::vector<TimeSlot>&
Workplace::getReservations() const
{
    return reservations;
}

void Workplace::clearReservations()
{
    reservations.clear();
}

void Workplace::displayInfo() const
{
    std::cout
        << "Workplace #" << id
        << " | Cabinet: " << cabinetNumber
        << " | Type: " << type
        << '\n';

    std::cout
        << "  Required specialization: "
        << specializationRequired
        << '\n';

    std::cout << "  Equipment: ";

    for (const auto& item : equipment)
    {
        std::cout << item << " ";
    }

    std::cout << '\n';
}