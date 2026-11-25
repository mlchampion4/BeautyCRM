#pragma once
#include "service.h"
#include <vector>
#include <string>

class Procedure : public Service {
private:
    int sessionsCount;
    std::vector<std::string> materials;
    bool needsConsultation;
    int intervalDays;
    std::string contraindications;

public:
    Procedure(int id, const std::string& name, const std::string& category,
              double price, int durationMinutes, const std::string& description,
              int sessionsCount, bool needsConsultation, int intervalDays,
              const std::string& contraindications);

    int getSessionsCount() const;
    std::vector<std::string> getMaterials() const;
    void addMaterial(const std::string& mat);
    bool requiresConsultation() const;
    double calculateCourseCost() const;
    bool hasMaterial(const std::string& mat) const;
    void displayInfo() const override;
};