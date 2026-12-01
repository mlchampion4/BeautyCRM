#include "workplace.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>

Workplace::Workplace(int id,
                     int cabinetNumber,
                     const std::string& type,
                     const std::string& specRequired,
                     int maxSpecialists)
    : id(id),
    cabinetNumber(cabinetNumber),
    type(type),
    specializationRequired(specRequired),
    maxSpecialists(std::max(1, maxSpecialists)) {
    if (id <= 0) {
        throw std::invalid_argument("ID кабинета должен быть положительным");
    }
    if (cabinetNumber <= 0) {
        throw std::invalid_argument("Номер кабинета должен быть положительным");
    }
    if (type.empty()) {
        throw std::invalid_argument("Тип помещения не может быть пустым");
    }
}

int Workplace::getId() const {
    return id;
}

int Workplace::getCabinetNumber() const {
    return cabinetNumber;
}

std::string Workplace::getType() const {
    return type;
}

std::string Workplace::getSpecializationRequired() const {
    return specializationRequired;
}

int Workplace::getMaxSpecialists() const {
    return std::max(1, maxSpecialists);
}

void Workplace::setMaxSpecialists(int maxSpecs) {
    maxSpecialists = std::max(1, maxSpecs);
}

std::vector<std::string> Workplace::getEquipment() const {
    return equipment;
}

void Workplace::addEquipment(const std::string& item) {
    if (item.empty()) {
        return;
    }
    if (std::find(equipment.begin(), equipment.end(), item) == equipment.end()) {
        equipment.push_back(item);
    }
}

void Workplace::removeEquipment(const std::string& item) {
    equipment.erase(std::remove(equipment.begin(), equipment.end(), item), equipment.end());
}

bool Workplace::isOccupied(std::time_t start, std::time_t end) const {
    if (start >= end) {
        return true;
    }

    int overlappingCount = 0;
    for (const auto& slot : reservations) {
        if (slot.overlaps(start, end)) {
            ++overlappingCount;
            if (overlappingCount >= getMaxSpecialists()) {
                return true;
            }
        }
    }

    return false;
}

bool Workplace::occupy(std::time_t start, std::time_t end) {
    if (start >= end) {
        return false;
    }

    int overlappingCount = 0;
    for (const auto& slot : reservations) {
        if (slot.overlaps(start, end)) {
            ++overlappingCount;
        }
    }

    if (overlappingCount >= getMaxSpecialists()) {
        return false;
    }

    reservations.emplace_back(start, end, true);
    return true;
}

bool Workplace::release(std::time_t start, std::time_t end) {
    for (auto it = reservations.begin(); it != reservations.end(); ++it) {
        if (it->start == start && it->end == end) {
            reservations.erase(it);
            return true;
        }
    }
    return false;
}

bool Workplace::matchesSpecialization(const std::string& spec) const {
    if (specializationRequired.empty()) {
        return true;
    }
    return specializationRequired == spec;
}

const std::vector<TimeSlot>& Workplace::getReservations() const {
    return reservations;
}

void Workplace::clearReservations() {
    reservations.clear();
}

void Workplace::displayInfo() const {
    std::cout << "Workplace #" << id
              << " (Cabinet " << cabinetNumber << "): "
              << type
              << ", spec: " << (specializationRequired.empty() ? "Universal" : specializationRequired)
              << ", max specialists: " << getMaxSpecialists()
              << ", active reservations: " << reservations.size() << "\n";
}