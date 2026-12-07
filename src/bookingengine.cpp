#include "bookingengine.h"

#include "client.h"
#include "specialist.h"
#include "service.h"
#include "workplace.h"
#include "schedule.h"
#include "exceptions.h"

#include <algorithm>

void BookingEngine::addSpecialist(const std::shared_ptr<Specialist>& specialist)
{
    if (!specialist)
        return;

    for (const auto& current : specialists)
    {
        if (current && current->getId() == specialist->getId())
            return;
    }

    specialists.push_back(specialist);
}

void BookingEngine::addWorkplace(const std::shared_ptr<Workplace>& workplace)
{
    if (!workplace)
        return;

    for (const auto& current : workplaces)
    {
        if (current && current->getId() == workplace->getId())
            return;
    }

    workplaces.push_back(workplace);
}

void BookingEngine::clear()
{
    specialists.clear();
    workplaces.clear();
}

bool BookingEngine::passesFilters(
    const std::shared_ptr<Specialist>& specialist,
    const std::shared_ptr<Workplace>& workplace,
    const std::shared_ptr<Client>&,
    const std::shared_ptr<Service>& service,
    std::time_t start,
    std::time_t end) const
{
    if (!specialist || !workplace || !service)
        return false;

    if (!specialist->isActive())
        return false;

    if (!specialist->providesService(*service))
        return false;

    auto schedule = specialist->getSchedule();
    if (!schedule)
        return false;

    schedule->ensureDay(start);

    if (!schedule->isAvailable(start, end))
        return false;

    if (!workplace->matchesSpecialization(specialist->getSpecialization()))
        return false;

    if (workplace->isOccupied(start, end))
        return false;

    return true;
}

double BookingEngine::scoreCandidate(
    const std::shared_ptr<Specialist>& specialist,
    const std::shared_ptr<Workplace>& workplace,
    const std::shared_ptr<Client>& client,
    const std::shared_ptr<Service>& service) const
{
    if (!specialist || !workplace || !client || !service)
        return 0.0;

    double score = 0.0;

    score += specialist->getRating() * 15.0;

    if (client->getPreferredSpecialistId() == specialist->getId())
        score += 35.0;

    if (!workplace->getSpecializationRequired().empty() &&
        workplace->matchesSpecialization(specialist->getSpecialization()))
    {
        score += 20.0;
    }
    else if (workplace->matchesSpecialization(specialist->getSpecialization()))
    {
        score += 10.0;
    }

    return score;
}

std::vector<BookingCandidate> BookingEngine::findCandidates(
    const std::shared_ptr<Client>& client,
    const std::shared_ptr<Service>& service,
    std::time_t desiredDateTime,
    double maxBudget)
{
    if (!client)
        throw InvalidDataException("Клиент не задан");

    if (!service)
        throw InvalidDataException("Услуга не задана");

    if (service->getPrice() > maxBudget)
        return {};

    const int durationSeconds = service->getDuration() * 60;
    if (durationSeconds <= 0)
        throw InvalidDataException("Некорректная длительность услуги");

    const std::time_t start = desiredDateTime;
    const std::time_t end = start + durationSeconds;

    std::vector<BookingCandidate> results;

    for (const auto& specialist : specialists)
    {
        if (!specialist || !specialist->isActive())
            continue;

        if (!specialist->providesService(*service))
            continue;

        auto schedule = specialist->getSchedule();
        if (!schedule)
            continue;

        schedule->ensureDay(start);
        if (!schedule->isAvailable(start, end))
            continue;

        for (const auto& workplace : workplaces)
        {
            if (!passesFilters(specialist, workplace, client, service, start, end))
                continue;

            BookingCandidate candidate;
            candidate.specialist = specialist;
            candidate.workplace = workplace;
            candidate.startTime = start;
            candidate.endTime = end;
            candidate.score = scoreCandidate(specialist, workplace, client, service);

            results.push_back(candidate);
        }
    }

    std::sort(
        results.begin(),
        results.end(),
        [](const BookingCandidate& a, const BookingCandidate& b)
        {
            if (a.score != b.score)
                return a.score > b.score;
            const double ra = a.specialist ? a.specialist->getRating() : 0.0;
            const double rb = b.specialist ? b.specialist->getRating() : 0.0;
            if (ra != rb)
                return ra > rb;
            if (a.specialist->getId() != b.specialist->getId())
                return a.specialist->getId() < b.specialist->getId();
            return a.workplace->getCabinetNumber() < b.workplace->getCabinetNumber();
        });

    return results;
}

std::shared_ptr<Appointment> BookingEngine::book(
    int appointmentId,
    const std::shared_ptr<Client>& client,
    const std::shared_ptr<Service>& service,
    const BookingCandidate& candidate,
    double maxBudget)
{
    if (!client)
        throw InvalidDataException("Клиент не задан");

    if (!service)
        throw InvalidDataException("Услуга не задана");

    if (!candidate.specialist)
        throw BookingException("Специалист не выбран");

    if (!candidate.workplace)
        throw BookingException("Рабочее место не выбрано");

    if (service->getPrice() > maxBudget)
        throw BookingException("Стоимость услуги превышает бюджет");

    const std::time_t start = candidate.startTime;
    const std::time_t end = (candidate.endTime > candidate.startTime)
                                ? candidate.endTime
                                : (start + service->getDuration() * 60);

    if (!passesFilters(candidate.specialist, candidate.workplace, client, service, start, end))
        throw TimeSlotUnavailableException("Выбранное время или кабинет уже заняты");

    auto schedule = candidate.specialist->getSchedule();
    if (!schedule || !schedule->bookSlot(start, end))
        throw BookingException("Не удалось забронировать слот у специалиста");

    if (!candidate.workplace->occupy(start, end))
    {
        schedule->freeSlot(start, end);
        throw BookingException("Не удалось занять рабочее место");
    }

    auto appointment = std::make_shared<Appointment>(
        appointmentId,
        client.get(),
        candidate.specialist.get(),
        service.get(),
        candidate.workplace.get(),
        start);

    return appointment;
}

bool BookingEngine::releaseAppointment(const std::shared_ptr<Appointment>& appointment)
{
    if (!appointment)
        return false;

    bool released = false;

    if (appointment->getSpecialist())
    {
        auto schedule = appointment->getSpecialist()->getSchedule();
        if (schedule)
        {
            released = schedule->freeSlot(
                           appointment->getDateTime(),
                           appointment->getEndDateTime()) || released;
        }
    }

    if (appointment->getWorkplace())
    {
        released = appointment->getWorkplace()->release(
                       appointment->getDateTime(),
                       appointment->getEndDateTime()) || released;
    }

    return released;
}