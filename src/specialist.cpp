#include "specialist.h"
#include "schedule.h"

#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <cctype>

namespace {

std::string trimCopy(const std::string& s) {
    const size_t first = s.find_first_not_of(" \t\n\r");
    if (first == std::string::npos) return std::string();
    const size_t last = s.find_last_not_of(" \t\n\r");
    return s.substr(first, last - first + 1);
}

bool equalsIgnoreCaseAsciiOrUtf8(const std::string& a, const std::string& b) {
    const std::string ta = trimCopy(a);
    const std::string tb = trimCopy(b);
    if (ta.size() != tb.size()) return false;
    for (size_t i = 0; i < ta.size(); ++i) {
        unsigned char ca = static_cast<unsigned char>(ta[i]);
        unsigned char cb = static_cast<unsigned char>(tb[i]);
        if (std::tolower(ca) != std::tolower(cb)) return false;
    }
    return true;
}

}

Specialist::Specialist(
    int id,
    const std::string& name,
    const std::string& phone,
    const std::string& email,
    const std::string& specialization,
    double salaryPercent)
    : Person(id, name, phone, email),
    specialization(trimCopy(specialization)),
    rating(0.0),
    reviewsCount(0),
    salaryPercent(salaryPercent),
    active(true)
{
    if (this->specialization.empty())
    {
        throw std::invalid_argument(
            "Специализация специалиста не может быть пустой");
    }

    if (salaryPercent < 0.0 || salaryPercent > 1.0)
    {
        throw std::invalid_argument(
            "Процент зарплаты должен находиться от 0 до 1");
    }

    schedule = std::make_shared<Schedule>(this);
}

std::string Specialist::getSpecialization() const
{
    return specialization;
}

bool Specialist::addCategory(const std::string& category)
{
    const std::string clean = trimCopy(category);
    if (clean.empty())
        return false;

    for (const auto& existing : categories)
    {
        if (equalsIgnoreCaseAsciiOrUtf8(existing, clean))
            return false;
    }

    categories.push_back(clean);
    return true;
}

bool Specialist::hasCategory(const std::string& category) const
{
    const std::string clean = trimCopy(category);
    if (clean.empty())
        return false;

    for (const auto& existing : categories)
    {
        if (equalsIgnoreCaseAsciiOrUtf8(existing, clean))
            return true;
    }

    return false;
}

std::vector<std::string> Specialist::getCategories() const
{
    return categories;
}

void Specialist::addService(std::shared_ptr<Service> service)
{
    if (!service)
        return;

    if (!service->getCategory().empty())
    {
        addCategory(service->getCategory());
    }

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
    std::vector<std::shared_ptr<Service>> result;
    result.reserve(services.size());
    for (const auto& service : services)
    {
        if (service)
            result.push_back(service);
    }
    return result;
}

bool Specialist::providesService(const Service& service) const
{
    const std::string reqSpec = trimCopy(service.getRequiredSpecialization());
    if (!reqSpec.empty() && !equalsIgnoreCaseAsciiOrUtf8(specialization, reqSpec))
        return false;

    for (const auto& current : services)
    {
        if (current &&
            current->getId() == service.getId())
        {
            return true;
        }
    }

    if (services.empty())
    {
        if (!reqSpec.empty())
            return equalsIgnoreCaseAsciiOrUtf8(specialization, reqSpec);
        return equalsIgnoreCaseAsciiOrUtf8(specialization, service.getCategory());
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

void Specialist::restoreRating(double ratingValue, int reviewsTotal)
{
    if (reviewsTotal <= 0 || ratingValue <= 0.0)
    {
        rating = 0.0;
        reviewsCount = 0;
        return;
    }

    if (ratingValue < 1.0) ratingValue = 1.0;
    if (ratingValue > 5.0) ratingValue = 5.0;

    rating = ratingValue;
    reviewsCount = reviewsTotal;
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