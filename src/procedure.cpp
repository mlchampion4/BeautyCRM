#include "procedure.h"
#include <iostream>

Procedure::Procedure(int id, const std::string& name, const std::string& category,
                     double price, int durationMinutes, const std::string& description,
                     int sessionsCount, bool needsConsultation, int intervalDays,
                     const std::string& contraindications)
    : Service(id, name, category, price, durationMinutes, description),
    sessionsCount(sessionsCount), needsConsultation(needsConsultation),
    intervalDays(intervalDays), contraindications(contraindications) {}

int Procedure::getSessionsCount() const { return sessionsCount; }

std::vector<std::string> Procedure::getMaterials() const { return materials; }

void Procedure::addMaterial(const std::string& mat) { materials.push_back(mat); }

bool Procedure::requiresConsultation() const { return needsConsultation; }

double Procedure::calculateCourseCost() const {
    return getPrice() * sessionsCount;
}

bool Procedure::hasMaterial(const std::string& mat) const {
    for (const auto& m : materials) if (m == mat) return true;
    return false;
}

void Procedure::displayInfo() const {
    std::cout << "Procedure: " << getName() << ", sessions: " << sessionsCount
              << ", course cost: " << calculateCourseCost() << "\n";
}