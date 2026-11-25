#include "bookingengine.h"

#include "specialist.h"
#include "workplace.h"
#include "client.h"
#include "service.h"
#include "schedule.h"

#include <algorithm>
#include <stdexcept>

void BookingEngine::addSpecialist(
    const std::shared_ptr<Specialist>& specialist)
{
    if (!specialist)
        return;

    for (const auto& existing : specialists)
    {
        if (existing && existing->getId() == specialist->getId())
            return;
    }

    specialists.push_back(specialist);
}

void BookingEngine::addWorkplace(
    const std::shared_ptr<Workplace>& workplace)
{
    if (!workplace)
        return;

    for (const auto& existing : workplaces)
    {
        if (existing && existing->getId() == workplace->getId())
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
    const std::shared_ptr<Client>& client,
    const std::shared_ptr<Service>& service,
    std::time_t start,
    std::time_t end) const
{
    if (!specialist || !workplace || !client || !service)
        return false;

    if (!specialist->isActive())
        return false;

    if (service->getDuration() <= 0 || service->getPrice() < 0)
        return false;

    if (!specialist->providesService(*service))
        return false;

    if (!workplace->matchesSpecialization(specialist->getSpecialization()))
        return false;

    auto schedule = specialist->getSchedule();
    if (!schedule)
        return false;

    schedule->ensureDay(start);

    if (!schedule->isAvailable(start, end))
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

    score += specialist->getRating() * 10.0;

    if (client->getPreferredSpecialistId() == specialist->getId())
        score += 30.0;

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
    std::vector<BookingCandidate> results;

    if (!client || !service)
        return results;

    if (service->getDuration() <= 0 || service->getPrice() < 0 || maxBudget < 0)
        return results;

    if (service->getPrice() > maxBudget)
        return results;

    const std::time_t start = desiredDateTime;
    const std::time_t end = start + static_cast<std::time_t>(service->getDuration()) * 60;

    for (const auto& specialist : specialists)
    {
        if (!specialist)
            continue;

        for (const auto& workplace : workplaces)
        {
            if (!workplace)
                continue;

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
    if (appointmentId <= 0)
        throw std::invalid_argument("Некорректный ID записи");

    if (!client || !service || !candidate.specialist || !candidate.workplace)
        throw std::invalid_argument("Не все данные бронирования заполнены");

    if (service->getPrice() > maxBudget)
        throw std::runtime_error("Стоимость услуги превышает бюджет клиента");

    const std::time_t start = candidate.startTime;
    const std::time_t end = candidate.endTime;

    if (end <= start)
        throw std::runtime_error("Некорректный интервал бронирования");

    const std::time_t expectedEnd =
        start + static_cast<std::time_t>(service->getDuration()) * 60;

    if (end != expectedEnd)
        throw std::runtime_error("Продолжительность бронирования не соответствует услуге");

    if (!passesFilters(candidate.specialist, candidate.workplace, client, service, start, end))
        throw std::runtime_error("Выбранное время уже недоступно");

    auto schedule = candidate.specialist->getSchedule();

    if (!schedule->bookSlot(start, end))
        throw std::runtime_error("Не удалось зарезервировать время специалиста");

    if (!candidate.workplace->occupy(start, end))
    {
        schedule->freeSlot(start, end);
        throw std::runtime_error("Не удалось зарезервировать рабочее место");
    }

    try
    {
        return std::make_shared<Appointment>(
            appointmentId,
            client.get(),
            candidate.specialist.get(),
            service.get(),
            candidate.workplace.get(),
            start);
    }
    catch (...)
    {
        schedule->freeSlot(start, end);
        candidate.workplace->release(start, end);
        throw;
    }
}

bool BookingEngine::releaseAppointment(
    const std::shared_ptr<Appointment>& appointment)
{
    if (!appointment)
        return false;

    auto specialist = appointment->getSpecialist();
    auto workplace = appointment->getWorkplace();

    if (!specialist || !workplace)
        return false;

    auto schedule = specialist->getSchedule();
    if (!schedule)
        return false;

    const std::time_t start = appointment->getDateTime();
    const std::time_t end = appointment->getEndDateTime();

    const bool scheduleReleased = schedule->freeSlot(start, end);
    const bool workplaceReleased = workplace->release(start, end);

    return scheduleReleased || workplaceReleased;
}