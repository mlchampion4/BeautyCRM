#include "service.h"
#include <iostream>

Service::Service(int id, const std::string& name, const std::string& category,
                 double price, int durationMinutes, const std::string& description)
    : id(id), name(name), category(category), price(price),
    durationMinutes(durationMinutes), description(description) {}

int Service::getId() const { return id; }
std::string Service::getName() const { return name; }
double Service::getPrice() const { return price; }
int Service::getDuration() const { return durationMinutes; }
std::string Service::getCategory() const { return category; }
std::string Service::getDescription() const { return description; }

void Service::setName(const std::string& name) { this->name = name; }
void Service::setPrice(double price) { this->price = price; }
void Service::setDescription(const std::string& description) { this->description = description; }

double Service::calculateCost(int discountPercent) const {
    return price * (1.0 - discountPercent / 100.0);
}

void Service::displayInfo() const {
    std::cout << "Service #" << id << ": " << name
              << " (" << category << "), price: " << price
              << ", duration: " << durationMinutes << " min\n";
}