#pragma once

#include "person.h"
#include "service.h"

#include <vector>
#include <memory>
#include <string>

class Schedule;

class Specialist : public Person {
private:
    std::string specialization;

    double rating;
    int reviewsCount;

    std::vector<std::string> categories;
    std::vector<std::shared_ptr<Service>> services;

    std::shared_ptr<Schedule> schedule;

    double salaryPercent;
    bool active;

public:
    Specialist(int id,
               const std::string& name,
               const std::string& phone,
               const std::string& email,
               const std::string& specialization,
               double salaryPercent = 0.3);

    std::string getSpecialization() const;

    bool addCategory(const std::string& category);
    bool hasCategory(const std::string& category) const;
    std::vector<std::string> getCategories() const;

    void addService(std::shared_ptr<Service> service);
    bool removeService(int serviceId);

    std::vector<std::shared_ptr<Service>> getServices() const;

    bool providesService(const Service& service) const;

    double updateRating(int score);
    void restoreRating(double ratingValue, int reviewsTotal);
    double getRating() const;
    int getReviewsCount() const;

    std::shared_ptr<Schedule> getSchedule() const;

    void setActive(bool active);
    bool isActive() const;

    double getSalaryPercent() const;
    void setSalaryPercent(double percent);

    std::string getRole() const override;
    void displayInfo() const override;
};