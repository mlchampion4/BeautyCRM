#pragma once

#include <string>
#include <vector>
#include <memory>
#include <fstream>

#include "client.h"
#include "specialist.h"
#include "service.h"
#include "workplace.h"
#include "appointment.h"

struct SalonData {
    std::vector<std::shared_ptr<Client>> clients;
    std::vector<std::shared_ptr<Specialist>> specialists;
    std::vector<std::shared_ptr<Service>> services;
    std::vector<std::shared_ptr<Workplace>> workplaces;
    std::vector<std::shared_ptr<Appointment>> appointments;
};

class StorageManager {
public:
    static void saveState(const std::string& filename, const SalonData& data);
    static void loadState(const std::string& filename, SalonData& data);
    static void logAction(const std::string& logFilename, const std::string& action);
    static void generateReport(const std::string& reportFilename, const SalonData& data);

private:
    static constexpr const char* SEC_CLIENTS      = "[CLIENTS]";
    static constexpr const char* SEC_SPECIALISTS  = "[SPECIALISTS]";
    static constexpr const char* SEC_SERVICES     = "[SERVICES]";
    static constexpr const char* SEC_WORKPLACES   = "[WORKPLACES]";
    static constexpr const char* SEC_APPOINTMENTS = "[APPOINTMENTS]";

    static std::vector<std::string> split(const std::string& str, char delimiter);
    static std::string trim(const std::string& str);
    static int parseIndexOrThrow(const std::string& token, int limit, const std::string& entity);

    static void saveClients(std::ofstream& ofs, const SalonData& data);
    static void saveSpecialists(std::ofstream& ofs, const SalonData& data);
    static void saveServices(std::ofstream& ofs, const SalonData& data);
    static void saveWorkplaces(std::ofstream& ofs, const SalonData& data);
    static void saveAppointments(std::ofstream& ofs, const SalonData& data);

    static void loadClientLine(SalonData& data, const std::vector<std::string>& tokens);
    static void loadSpecialistLine(SalonData& data, const std::vector<std::string>& tokens);
    static void loadServiceLine(SalonData& data, const std::vector<std::string>& tokens);
    static void loadWorkplaceLine(SalonData& data, const std::vector<std::string>& tokens);
    static void loadAppointmentLine(SalonData& data, const std::vector<std::string>& tokens);

    static int findClientIndex(const SalonData& data, int id);
    static int findSpecialistIndex(const SalonData& data, int id);
    static int findServiceIndex(const SalonData& data, int id);
    static int findWorkplaceIndex(const SalonData& data, int id);

    static void reportClients(std::ofstream& ofs, const SalonData& data);
    static void reportSpecialists(std::ofstream& ofs, const SalonData& data);
    static void reportServices(std::ofstream& ofs, const SalonData& data);
    static void reportAppointments(std::ofstream& ofs, const SalonData& data);
};