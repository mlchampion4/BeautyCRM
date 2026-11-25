#pragma once
#include "person.h"
#include <vector>
#include <memory>

class Specialist;

class Admin : public Person {
private:
    std::string login;
    std::string passwordHash;
    int accessLevel;
    std::vector<std::shared_ptr<Specialist>> managedSpecialists;
    std::vector<std::string> actionLog;

public:
    Admin(int id, const std::string& name, const std::string& phone,
          const std::string& email, const std::string& login,
          const std::string& passwordHash, int accessLevel);

    bool loginUser(const std::string& login, const std::string& password);
    void addSpecialist(std::shared_ptr<Specialist> specialist);
    void removeSpecialist(int id);
    void generateReport() const;
    void logAction(const std::string& action);

    std::string getRole() const override;
    void displayInfo() const override;
};