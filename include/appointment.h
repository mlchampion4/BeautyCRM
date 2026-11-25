#pragma once

#include <ctime>
#include <string>

#include "status.h"

class Client;
class Specialist;
class Service;
class Workplace;

class Appointment {
private:
    int id;

    Client* client;
    Specialist* specialist;
    Service* service;
    Workplace* workplace;

    std::time_t dateTime;
    std::time_t endDateTime;

    Status status;

    double finalCost;
    int usedBonusPoints;

    std::string comment;

public:
    Appointment(int id,
                Client* client,
                Specialist* specialist,
                Service* service,
                Workplace* workplace,
                std::time_t dateTime);

    int getId() const;

    Client* getClient() const;
    Specialist* getSpecialist() const;
    Service* getService() const;
    Workplace* getWorkplace() const;

    std::time_t getDateTime() const;
    std::time_t getEndDateTime() const;

    int getDurationMinutes() const;

    Status getStatus() const;

    bool confirm();
    bool cancel();
    bool complete();

    bool applyBonusPoints(int points);

    int getUsedBonusPoints() const;

    double calculateFinalCost() const;

    std::string getComment() const;
    void setComment(const std::string& comment);

    void displayInfo() const;
};