#pragma once
#include "person.h"
#include "appointment.h"
#include <vector>
#include <memory>

class Specialist;

class Client : public Person {
private:
    std::vector<std::shared_ptr<Appointment>> visitHistory;
    int bonusPoints;
    int preferredSpecialistId;
    std::vector<std::string> allergies;
    std::string notes;

public:
    Client(int id, const std::string& name, const std::string& phone,
           const std::string& email);

    void addVisit(std::shared_ptr<Appointment> appointment);
    std::vector<std::shared_ptr<Appointment>> getVisitHistory() const;
    int addBonusPoints(int points);
    int spendBonusPoints(int points);
    int getBonusPoints() const;
    void setPreferredSpecialist(int prefSpecId);
    int getPreferredSpecialistId() const;
    void addAllergy(const std::string& allergy);
    bool hasAllergy(const std::string& allergy) const;
    std::string getNotes() const;
    void setNotes(const std::string& notes);

    std::string getRole() const override;
    void displayInfo() const override;
};