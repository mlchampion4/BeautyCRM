#include "admin.h"
#include "specialist.h"
#include <iostream>

Admin::Admin(int id, const std::string& name, const std::string& phone,
             const std::string& email, const std::string& login,
             const std::string& passwordHash, int accessLevel)
    : Person(id, name, phone, email), login(login),
    passwordHash(passwordHash), accessLevel(accessLevel) {}

bool Admin::loginUser(const std::string& l, const std::string& p) {
    if (l == login && p == passwordHash) {
        logAction("Login success");
        return true;
    }
    logAction("Login failed");
    return false;
}

void Admin::addSpecialist(std::shared_ptr<Specialist> specialist) {
    managedSpecialists.push_back(specialist);
    logAction("Added specialist #" + std::to_string(specialist->getId()));
}

void Admin::removeSpecialist(int id) {
    for (auto it = managedSpecialists.begin(); it != managedSpecialists.end(); ++it) {
        if ((*it)->getId() == id) {
            managedSpecialists.erase(it);
            logAction("Removed specialist #" + std::to_string(id));
            return;
        }
    }
}

void Admin::generateReport() const {
    std::cout << "=== Report ===\n";
    std::cout << "Managed specialists: " << managedSpecialists.size() << "\n";
    for (const auto& s : managedSpecialists)
        s->displayInfo();
}

void Admin::logAction(const std::string& action) {
    actionLog.push_back(action);
}

std::string Admin::getRole() const { return "Admin"; }

void Admin::displayInfo() const {
    std::cout << "Admin #" << id << ": " << name << ", access level: " << accessLevel << "\n";
}