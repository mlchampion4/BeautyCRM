#pragma once

#include <QObject>
#include <QString>
#include <QDateTime>
#include <memory>
#include <vector>

#include "bookingengine.h"
#include "storage.h"

class SalonManager : public QObject {
    Q_OBJECT

private:
    std::shared_ptr<BookingEngine> engine;
    SalonData data;

    int nextClientId = 1;
    int nextSpecId = 1;
    int nextServiceId = 1;
    int nextWorkplaceId = 1;
    int nextApptId = 1;

    std::shared_ptr<Client> findClientById(int id) const;
    std::shared_ptr<Specialist> findSpecialistById(int id) const;
    std::shared_ptr<Service> findServiceById(int id) const;
    std::shared_ptr<Workplace> findWorkplaceById(int id) const;
    std::shared_ptr<Appointment> findAppointmentById(int id) const;

    void rebuildEngine();
    void updateIdCounters();
    void restoreReservations();

public:
    explicit SalonManager(QObject *parent = nullptr);

    const SalonData& getData() const;

    std::shared_ptr<Client> addClient(
        const QString& name,
        const QString& phone,
        const QString& email
        );

    bool editClient(
        int id,
        const QString& name,
        const QString& phone,
        const QString& email,
        int bonusPoints
        );

    bool deleteClient(int id);

    std::shared_ptr<Specialist> addSpecialist(
        const QString& name,
        const QString& phone,
        const QString& email,
        const QString& specialization
        );

    bool editSpecialist(
        int id,
        const QString& name,
        const QString& phone,
        const QString& email,
        const QString& specialization,
        bool active
        );

    bool deleteSpecialist(int id);

    bool addSpecialistCategory(int specialistId, const QString& category);

    std::shared_ptr<Service> addService(
        const QString& name,
        const QString& category,
        double price,
        int durationMinutes,
        const QString& requiredSpecialization = QString()
        );

    bool editService(
        int id,
        const QString& name,
        const QString& category,
        double price,
        int durationMinutes,
        int ownerSpecialistId = -1,
        const QString& requiredSpecialization = QString()
        );

    bool deleteService(int id);

    bool specialistOwnsService(int specialistId, int serviceId) const;

    std::shared_ptr<Workplace> addWorkplace(
        int cabinetNumber,
        const QString& type,
        const QString& specializationRequired,
        int maxSpecialists = 1
        );

    bool editWorkplace(
        int id,
        int cabinetNumber,
        const QString& type,
        const QString& specializationRequired,
        int maxSpecialists = 1
        );

    bool deleteWorkplace(int id);

    std::vector<BookingCandidate> findBookingCandidates(
        int clientId,
        int serviceId,
        const QDateTime& dateTime,
        double maxBudget
        );

    std::shared_ptr<Appointment> bookAppointment(
        int clientId,
        int serviceId,
        const BookingCandidate& candidate,
        double maxBudget
        );

    bool confirmAppointment(int appointmentId);
    bool cancelAppointment(int appointmentId);
    bool completeAppointment(int appointmentId);

    void saveToFile(const QString& filename);
    void loadFromFile(const QString& filename);
    void generateReport(const QString& filename);

    void logAction(const QString& action);

    std::shared_ptr<Client> getClient(int id) const;
    std::shared_ptr<Specialist> getSpecialist(int id) const;
    std::shared_ptr<Service> getService(int id) const;
    std::shared_ptr<Workplace> getWorkplace(int id) const;
    std::shared_ptr<Appointment> getAppointment(int id) const;
};