#include "client.h"
#include "exceptions.h"
#include <iostream>

Client::Client(int id, const std::string& name, const std::string& phone,
               const std::string& email)
    : Person(id, name, phone, email), bonusPoints(0), preferredSpecialistId(-1) {}

void Client::addVisit(std::shared_ptr<Appointment> appointment) {
    visitHistory.push_back(appointment);
}

std::vector<std::shared_ptr<Appointment>> Client::getVisitHistory() const {
    return visitHistory;
}

int Client::addBonusPoints(int points) {
    if (points < 0) throw InvalidDataException("Bonus points must be non-negative");
    bonusPoints += points;
    return bonusPoints;
}

int Client::spendBonusPoints(int points) {
    if (points < 0) throw InvalidDataException("Bonus points must be non-negative");
    if (points > bonusPoints) throw InsufficientBonusException("Not enough points");
    bonusPoints -= points;
    return bonusPoints;
}

int Client::getBonusPoints() const { return bonusPoints; }

void Client::setPreferredSpecialist(int prefSpecId) {
    preferredSpecialistId = prefSpecId;
}

int Client::getPreferredSpecialistId() const { return preferredSpecialistId; }

void Client::addAllergy(const std::string& allergy) {
    allergies.push_back(allergy);
}

bool Client::hasAllergy(const std::string& allergy) const {
    for (const auto& a : allergies)
        if (a == allergy) return true;
    return false;
}

std::string Client::getNotes() const { return notes; }
void Client::setNotes(const std::string& notes) { this->notes = notes; }

std::string Client::getRole() const { return "Client"; }

void Client::displayInfo() const {
    std::cout << "Client #" << id << ": " << name
              << ", phone: " << phone << ", bonuses: " << bonusPoints << "\n";
}