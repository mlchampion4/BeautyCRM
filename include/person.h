#pragma once
#include <string>

class Person {
protected:
    int id;
    std::string name;
    std::string phone;
    std::string email;

public:
    Person(int id, const std::string& name, const std::string& phone, const std::string& email);
    virtual ~Person() = default;

    int getId() const;
    std::string getName() const;
    void setName(const std::string& name);
    std::string getPhone() const;
    void setPhone(const std::string& phone);
    std::string getEmail() const;
    void setEmail(const std::string& email);

    virtual std::string getRole() const = 0;
    virtual void displayInfo() const = 0;
};