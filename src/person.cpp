#include "person.h"

Person::Person(int id, const std::string& name, const std::string& phone, const std::string& email)
    : id(id), name(name), phone(phone), email(email) {}

int Person::getId() const { return id; }
std::string Person::getName() const { return name; }
void Person::setName(const std::string& name) { this->name = name; }
std::string Person::getPhone() const { return phone; }
void Person::setPhone(const std::string& phone) { this->phone = phone; }
std::string Person::getEmail() const { return email; }
void Person::setEmail(const std::string& email) { this->email = email; }