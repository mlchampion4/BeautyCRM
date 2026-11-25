#pragma once
#include <string>

class Service {
protected:
    int id;
    std::string name;
    std::string category;
    double price;
    int durationMinutes;
    std::string description;

public:
    Service(int id, const std::string& name, const std::string& category,
            double price, int durationMinutes, const std::string& description);
    virtual ~Service() = default;

    int getId() const;
    std::string getName() const;
    double getPrice() const;
    int getDuration() const;
    std::string getCategory() const;
    std::string getDescription() const;

    void setName(const std::string& name);
    void setPrice(double price);
    void setDescription(const std::string& desc);

    virtual double calculateCost(int discountPercent) const;
    virtual void displayInfo() const;
};