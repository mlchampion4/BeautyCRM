#pragma once
#include <stdexcept>
#include <string>

class SalonException : public std::runtime_error {
public:
    explicit SalonException(const std::string& msg) : std::runtime_error(msg) {}
};

class InvalidDataException : public SalonException {
public:
    explicit InvalidDataException(const std::string& msg) : SalonException("Invalid data: " + msg) {}
};

class NotFoundException : public SalonException {
public:
    explicit NotFoundException(const std::string& msg) : SalonException("Not found: " + msg) {}
};

class BookingException : public SalonException {
public:
    explicit BookingException(const std::string& msg) : SalonException("Booking error: " + msg) {}
};

class InsufficientBonusException : public SalonException {
public:
    explicit InsufficientBonusException(const std::string& msg) : SalonException("Insufficient bonus points: " + msg) {}
};

class TimeSlotUnavailableException : public SalonException {
public:
    explicit TimeSlotUnavailableException(const std::string& msg) : SalonException("Time slot unavailable: " + msg) {}
};

class RelationException : public SalonException {
public:
    explicit RelationException(const std::string& msg) : SalonException("Relation error: " + msg) {}
};
