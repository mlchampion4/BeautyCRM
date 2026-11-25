#include "appointment.h"

#include "client.h"
#include "specialist.h"
#include "service.h"
#include "workplace.h"

#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <cmath>

Appointment::Appointment(
    int id,
    Client* client,
    Specialist* specialist,
    Service* service,
    Workplace* workplace,
    std::time_t dateTime)
    : id(id),
    client(client),
    specialist(specialist),
    service(service),
    workplace(workplace),
    dateTime(dateTime),
    endDateTime(dateTime),
    status(Status::PENDING),
    finalCost(0.0),
    usedBonusPoints(0),
    comment("")
{
    if (id <= 0)
    {
        throw std::invalid_argument(
            "ID записи должен быть положительным");
    }

    if (!client || !specialist || !service || !workplace)
    {
        throw std::invalid_argument(
            "Запись содержит пустую связь с объектом");
    }

    if (service->getDuration() <= 0)
    {
        throw std::invalid_argument(
            "Продолжительность услуги должна быть положительной");
    }

    endDateTime =
        dateTime +
        static_cast<std::time_t>(service->getDuration()) * 60;

    finalCost = service->getPrice();
}

int Appointment::getId() const
{
    return id;
}

Client* Appointment::getClient() const
{
    return client;
}

Specialist* Appointment::getSpecialist() const
{
    return specialist;
}

Service* Appointment::getService() const
{
    return service;
}

Workplace* Appointment::getWorkplace() const
{
    return workplace;
}

std::time_t Appointment::getDateTime() const
{
    return dateTime;
}

std::time_t Appointment::getEndDateTime() const
{
    return endDateTime;
}

int Appointment::getDurationMinutes() const
{
    return service ? service->getDuration() : 0;
}

Status Appointment::getStatus() const
{
    return status;
}

bool Appointment::confirm()
{
    if (status != Status::PENDING)
        return false;

    status = Status::CONFIRMED;

    return true;
}

bool Appointment::cancel()
{
    if (status == Status::CANCELLED ||
        status == Status::COMPLETED)
    {
        return false;
    }

    status = Status::CANCELLED;

    return true;
}

bool Appointment::complete()
{
    if (status != Status::CONFIRMED)
        return false;

    status = Status::COMPLETED;

    return true;
}

bool Appointment::applyBonusPoints(int points)
{
    if (!client || !service)
        return false;

    if (points < 0)
        return false;

    if (points > client->getBonusPoints())
        return false;

    if (points > service->getPrice())
        return false;

    usedBonusPoints = points;

    finalCost =
        service->getPrice() - usedBonusPoints;

    return true;
}

int Appointment::getUsedBonusPoints() const
{
    return usedBonusPoints;
}

double Appointment::calculateFinalCost() const
{
    if (!service)
        return 0.0;

    const double cost =
        service->getPrice() - usedBonusPoints;

    return std::max(0.0, cost);
}

std::string Appointment::getComment() const
{
    return comment;
}

void Appointment::setComment(const std::string& comment)
{
    this->comment = comment;
}

void Appointment::displayInfo() const
{
    std::cout
        << "Appointment #" << id
        << ", status: " << static_cast<int>(status)
        << ", duration: " << getDurationMinutes()
        << " minutes"
        << ", cost: " << calculateFinalCost()
        << '\n';
}