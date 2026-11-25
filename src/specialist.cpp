#include "specialist.h"
#include "schedule.h"

#include <iostream>
#include <stdexcept>
#include <algorithm>

Specialist::Specialist(
    int id,
    const std::string& name,
    const std::string& phone,
    const std::string& email,
    const std::string& specialization,
    double salaryPercent)
    : Person(id, name, phone, email),
    specialization(specialization),
    rating(0.0),
    reviewsCount(0),
    salaryPercent(salaryPercent),
    active(true)
{
    if (specialization.empty())
    {
        throw std::invalid_argument(
            "Специализация специалиста не может быть пустой");
    }

    if (salaryPercent < 0.0 || salaryPercent > 1.0)
    {
        throw std::invalid_argument(
            "Процент зарплаты должен находиться от 0 до 1");
    }

    // Расписание создаётся пустым.
    // Рабочие дни будут добавляться по необходимости.
    schedule = std::make_shared<Schedule>(this);
}

std::string Specialist::getSpecialization() const
{
    return specialization;
}

void Specialist::addService(std::shared_ptr<Service> service)
{
    if (!service)
        return;

    for (const auto& existing : services)
    {
        if (existing &&
            existing->getId() == service->getId())
        {
            return;
        }
    }

    services.push_back(service);
}

bool Specialist::removeService(int serviceId)
{
    auto it = std::remove_if(
        services.begin(),
        services.end(),
        [serviceId](const std::shared_ptr<Service>& service)
        {
            return service &&
                   service->getId() == serviceId;
        });

    if (it == services.end())
        return false;

    services.erase(it, services.end());

    return true;
}

std::vector<std::shared_ptr<Service>>
Specialist::getServices() const
{
    return services;
}

bool Specialist::providesService(const Service& service) const
{
    // Основное правило — совпадение специализации.
    if (specialization != service.getCategory())
        return false;

    // Если мастер имеет список назначенных услуг,
    // услуга должна находиться в этом списке.
    //
    // Если список пуст, разрешаем услуги своей
    // специализации. Это удобно для старых данных.
    if (services.empty())
        return true;

    for (const auto& current : services)
    {
        if (current &&
            current->getId() == service.getId())
        {
            return true;
        }
    }

    return false;
}

double Specialist::updateRating(int score)
{
    if (score < 1 || score > 5)
    {
        throw std::invalid_argument(
            "Оценка должна быть от 1 до 5");
    }

    rating =
        (rating * reviewsCount + score) /
        (reviewsCount + 1);

    ++reviewsCount;

    return rating;
}

double Specialist::getRating() const
{
    return rating;
}

int Specialist::getReviewsCount() const
{
    return reviewsCount;
}

std::shared_ptr<Schedule> Specialist::getSchedule() const
{
    return schedule;
}

void Specialist::setActive(bool active)
{
    this->active = active;
}

bool Specialist::isActive() const
{
    return active;
}

double Specialist::getSalaryPercent() const
{
    return salaryPercent;
}

void Specialist::setSalaryPercent(double percent)
{
    if (percent < 0.0 || percent > 1.0)
    {
        throw std::invalid_argument(
            "Процент зарплаты должен находиться от 0 до 1");
    }

    salaryPercent = percent;
}

std::string Specialist::getRole() const
{
    return "Specialist";
}

void Specialist::displayInfo() const
{
    std::cout
        << "Specialist #" << id
        << ": " << name
        << ", specialization: " << specialization
        << ", rating: " << rating
        << ", reviews: " << reviewsCount
        << ", active: " << (active ? "yes" : "no")
        << '\n';
}