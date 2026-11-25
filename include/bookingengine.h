#pragma once

#include <memory>
#include <vector>
#include <ctime>

#include "appointment.h"

class Client;
class Specialist;
class Service;
class Workplace;

struct BookingCandidate {
    std::shared_ptr<Specialist> specialist;
    std::shared_ptr<Workplace> workplace;
    std::time_t startTime = 0;
    std::time_t endTime = 0;
    double score = 0.0;
};

class BookingEngine {
private:
    std::vector<std::shared_ptr<Specialist>> specialists;
    std::vector<std::shared_ptr<Workplace>> workplaces;

    bool passesFilters(
        const std::shared_ptr<Specialist>& specialist,
        const std::shared_ptr<Workplace>& workplace,
        const std::shared_ptr<Client>& client,
        const std::shared_ptr<Service>& service,
        std::time_t start,
        std::time_t end) const;

    double scoreCandidate(
        const std::shared_ptr<Specialist>& specialist,
        const std::shared_ptr<Workplace>& workplace,
        const std::shared_ptr<Client>& client,
        const std::shared_ptr<Service>& service) const;

public:
    BookingEngine() = default;
    ~BookingEngine() = default;

    void addSpecialist(const std::shared_ptr<Specialist>& specialist);
    void addWorkplace(const std::shared_ptr<Workplace>& workplace);
    void clear();

    std::vector<BookingCandidate> findCandidates(
        const std::shared_ptr<Client>& client,
        const std::shared_ptr<Service>& service,
        std::time_t desiredDateTime,
        double maxBudget);

    std::shared_ptr<Appointment> book(
        int appointmentId,
        const std::shared_ptr<Client>& client,
        const std::shared_ptr<Service>& service,
        const BookingCandidate& candidate,
        double maxBudget);

    bool releaseAppointment(const std::shared_ptr<Appointment>& appointment);
};