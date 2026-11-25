#include "storage.h"
#include "exceptions.h"

#include <sstream>
#include <iostream>
#include <ctime>

namespace {

std::tm safeLocalTime(std::time_t value) {
    std::tm result{};
#ifdef _WIN32
    localtime_s(&result, &value);
#else
    localtime_r(&value, &result);
#endif
    return result;
}

}

std::string StorageManager::trim(const std::string& str) {
    const size_t first = str.find_first_not_of(" \t\n\r");
    if (std::string::npos == first) return "";
    const size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, (last - first + 1));
}

std::vector<std::string> StorageManager::split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(str);
    while (std::getline(tokenStream, token, delimiter)) {
        tokens.push_back(trim(token));
    }
    if (!str.empty() && str.back() == delimiter) {
        tokens.push_back("");
    }
    return tokens;
}

int StorageManager::parseIndexOrThrow(const std::string& token, int limit, const std::string& entity) {
    int idx = std::stoi(token);
    if (idx < 0 || idx >= limit) {
        throw RelationException(entity + " ссылается на несуществующий индекс=" + token);
    }
    return idx;
}

int StorageManager::findClientIndex(const SalonData& data, int id) {
    for (size_t i = 0; i < data.clients.size(); ++i)
        if (data.clients[i] && data.clients[i]->getId() == id)
            return static_cast<int>(i);
    return -1;
}

int StorageManager::findSpecialistIndex(const SalonData& data, int id) {
    for (size_t i = 0; i < data.specialists.size(); ++i)
        if (data.specialists[i] && data.specialists[i]->getId() == id)
            return static_cast<int>(i);
    return -1;
}

int StorageManager::findServiceIndex(const SalonData& data, int id) {
    for (size_t i = 0; i < data.services.size(); ++i)
        if (data.services[i] && data.services[i]->getId() == id)
            return static_cast<int>(i);
    return -1;
}

int StorageManager::findWorkplaceIndex(const SalonData& data, int cabinetNumber) {
    for (size_t i = 0; i < data.workplaces.size(); ++i)
        if (data.workplaces[i] && data.workplaces[i]->getCabinetNumber() == cabinetNumber)
            return static_cast<int>(i);
    return -1;
}

void StorageManager::saveState(const std::string& filename, const SalonData& data) {
    std::ofstream ofs(filename);
    if (!ofs.is_open()) {
        throw SalonException("Не удалось открыть файл для записи: " + filename);
    }

    saveClients(ofs, data);
    saveSpecialists(ofs, data);
    saveServices(ofs, data);
    saveWorkplaces(ofs, data);
    saveAppointments(ofs, data);

    ofs.close();
}

void StorageManager::saveClients(std::ofstream& ofs, const SalonData& data) {
    ofs << SEC_CLIENTS << "\n";
    for (const auto& c : data.clients) {
        ofs << c->getId() << "|" << c->getName() << "|" << c->getPhone() << "|"
            << c->getEmail() << "|" << c->getBonusPoints() << "|"
            << c->getPreferredSpecialistId() << "\n";
    }
}

void StorageManager::saveSpecialists(std::ofstream& ofs, const SalonData& data) {
    ofs << SEC_SPECIALISTS << "\n";
    for (const auto& s : data.specialists) {
        ofs << s->getId() << "|" << s->getName() << "|" << s->getPhone() << "|"
            << s->getEmail() << "|" << s->getSpecialization() << "|"
            << s->getRating() << "|" << s->getReviewsCount() << "|"
            << (s->isActive() ? 1 : 0) << "\n";
    }
}

void StorageManager::saveServices(std::ofstream& ofs, const SalonData& data) {
    ofs << SEC_SERVICES << "\n";
    for (const auto& s : data.services) {
        ofs << s->getId() << "|" << s->getName() << "|" << s->getCategory() << "|"
            << s->getPrice() << "|" << s->getDuration() << "|"
            << s->getDescription() << "\n";
    }
}

void StorageManager::saveWorkplaces(std::ofstream& ofs, const SalonData& data) {
    ofs << SEC_WORKPLACES << "\n";
    for (const auto& w : data.workplaces) {
        ofs << w->getId() << "|" << w->getCabinetNumber() << "|"
            << w->getType() << "|" << w->getSpecializationRequired() << "\n";
    }
}

void StorageManager::saveAppointments(std::ofstream& ofs, const SalonData& data) {
    ofs << SEC_APPOINTMENTS << "\n";
    for (const auto& a : data.appointments) {
        int clientId  = a->getClient() ? a->getClient()->getId() : -1;
        int specId    = a->getSpecialist() ? a->getSpecialist()->getId() : -1;
        int serviceId = a->getService() ? a->getService()->getId() : -1;
        int cabNum    = a->getWorkplace() ? a->getWorkplace()->getCabinetNumber() : -1;

        ofs << a->getId() << "|" << clientId << "|" << specId << "|"
            << serviceId << "|" << cabNum << "|" << a->getDateTime() << "|"
            << static_cast<int>(a->getStatus()) << "|"
            << a->getUsedBonusPoints() << "|" << a->getComment() << "\n";
    }
}

void StorageManager::loadState(const std::string& filename, SalonData& data) {
    std::ifstream ifs(filename);
    if (!ifs.is_open()) {
        throw SalonException("Файл не открылся: " + filename);
    }

    data.clients.clear();
    data.specialists.clear();
    data.services.clear();
    data.workplaces.clear();
    data.appointments.clear();

    std::string line, currentSection;

    while (std::getline(ifs, line)) {
        line = trim(line);
        if (line.empty()) continue;
        if (line[0] == '[') {
            currentSection = line;
            continue;
        }

        const auto tokens = split(line, '|');

        try {
            if      (currentSection == SEC_CLIENTS)      loadClientLine(data, tokens);
            else if (currentSection == SEC_SPECIALISTS)  loadSpecialistLine(data, tokens);
            else if (currentSection == SEC_SERVICES)     loadServiceLine(data, tokens);
            else if (currentSection == SEC_WORKPLACES)   loadWorkplaceLine(data, tokens);
            else if (currentSection == SEC_APPOINTMENTS) loadAppointmentLine(data, tokens);
        } catch (const std::exception& e) {
            std::cerr << "Ошибка при загрузке строки: " << line
                      << "\nПричина: " << e.what() << std::endl;
            throw;
        }
    }
}

void StorageManager::loadClientLine(SalonData& data, const std::vector<std::string>& t) {
    if (t.size() < 6) throw SalonException("Некорректная строка клиента");
    auto client = std::make_shared<Client>(std::stoi(t[0]), t[1], t[2], t[3]);
    client->addBonusPoints(std::stoi(t[4]));
    client->setPreferredSpecialist(std::stoi(t[5]));
    data.clients.push_back(client);
}

void StorageManager::loadSpecialistLine(SalonData& data, const std::vector<std::string>& t) {
    if (t.size() < 6) throw SalonException("Некорректная строка мастера");
    auto spec = std::make_shared<Specialist>(std::stoi(t[0]), t[1], t[2], t[3], t[4]);
    if (t.size() >= 8) {
        spec->setActive(std::stoi(t[7]) != 0);
    }
    data.specialists.push_back(spec);
}

void StorageManager::loadServiceLine(SalonData& data, const std::vector<std::string>& t) {
    if (t.size() < 5) throw SalonException("Некорректная строка услуги");
    std::string desc = (t.size() >= 6) ? t[5] : "";
    auto service = std::make_shared<Service>(
        std::stoi(t[0]), t[1], t[2], std::stod(t[3]), std::stoi(t[4]), desc);
    data.services.push_back(service);
}

void StorageManager::loadWorkplaceLine(SalonData& data, const std::vector<std::string>& t) {
    if (t.size() < 4) {
        throw SalonException("Некорректная строка рабочего места");
    }
    auto wp = std::make_shared<Workplace>(
        std::stoi(t[0]), std::stoi(t[1]), t[2], t[3]);
    data.workplaces.push_back(wp);
}

void StorageManager::loadAppointmentLine(SalonData& data, const std::vector<std::string>& t) {
    if (t.size() < 8) throw SalonException("Некорректная строка записи");

    int id        = std::stoi(t[0]);
    int clientId  = std::stoi(t[1]);
    int specId    = std::stoi(t[2]);
    int serviceId = std::stoi(t[3]);
    int cabNum    = std::stoi(t[4]);
    std::time_t dt = static_cast<std::time_t>(std::stoll(t[5]));
    Status status = static_cast<Status>(std::stoi(t[6]));

    int clientIdx  = findClientIndex(data, clientId);
    int specIdx    = findSpecialistIndex(data, specId);
    int serviceIdx = findServiceIndex(data, serviceId);
    int wpIdx      = findWorkplaceIndex(data, cabNum);

    if (clientIdx < 0)
        throw RelationException("Запись ссылается на несуществующего клиента ID=" + t[1]);
    if (specIdx < 0)
        throw RelationException("Запись ссылается на несуществующего мастера ID=" + t[2]);
    if (serviceIdx < 0)
        throw RelationException("Запись ссылается на несуществующую услугу ID=" + t[3]);
    if (wpIdx < 0)
        throw RelationException("Запись ссылается на несуществующий кабинет №" + t[4]);

    auto client  = data.clients[clientIdx];
    auto spec    = data.specialists[specIdx];
    auto service = data.services[serviceIdx];
    auto wp      = data.workplaces[wpIdx];

    auto appt = std::make_shared<Appointment>(
        id, client.get(), spec.get(), service.get(), wp.get(), dt);

    if (t.size() >= 9) {
        int usedBonus = std::stoi(t[7]);
        if (usedBonus > 0) {
            client->addBonusPoints(usedBonus);
            appt->applyBonusPoints(usedBonus);
            client->spendBonusPoints(usedBonus);
        }
        appt->setComment(t[8]);
    }

    if (status == Status::CONFIRMED) {
        appt->confirm();
    } else if (status == Status::COMPLETED) {
        appt->confirm();
        appt->complete();
    } else if (status == Status::CANCELLED) {
        appt->cancel();
    }

    data.appointments.push_back(appt);
    client->addVisit(appt);
}

void StorageManager::logAction(const std::string& logFilename, const std::string& action) {
    std::ofstream ofs(logFilename, std::ios::app);
    if (!ofs.is_open()) {
        throw SalonException("Не удалось открыть файл журнала: " + logFilename);
    }

    std::time_t now = std::time(nullptr);
    std::tm timeInfo = safeLocalTime(now);
    char buf[100];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &timeInfo);

    ofs << "[" << buf << "] " << action << "\n";
}

void StorageManager::generateReport(const std::string& reportFilename, const SalonData& data) {
    std::ofstream ofs(reportFilename);
    if (!ofs.is_open()) {
        throw SalonException("Не удалось создать файл отчёта: " + reportFilename);
    }

    ofs << "=== ОТЧЁТ О СОСТОЯНИИ САЛОНА КРАСОТЫ ===\n\n";

    reportClients(ofs, data);
    reportSpecialists(ofs, data);
    reportServices(ofs, data);
    reportAppointments(ofs, data);

    ofs.close();
}

void StorageManager::reportClients(std::ofstream& ofs, const SalonData& data) {
    ofs << "--- КЛИЕНТЫ ---\n";
    for (const auto& c : data.clients) {
        ofs << "Клиент #" << c->getId() << ": " << c->getName()
            << " | Тел: " << c->getPhone()
            << " | Бонусы: " << c->getBonusPoints() << "\n";
    }
    ofs << "\n";
}

void StorageManager::reportSpecialists(std::ofstream& ofs, const SalonData& data) {
    ofs << "--- СПЕЦИАЛИСТЫ ---\n";
    for (const auto& s : data.specialists) {
        ofs << "Мастер #" << s->getId() << ": " << s->getName()
            << " | Специализация: " << s->getSpecialization()
            << " | Рейтинг: " << s->getRating() << "\n";
    }
    ofs << "\n";
}

void StorageManager::reportServices(std::ofstream& ofs, const SalonData& data) {
    ofs << "--- УСЛУГИ ---\n";
    for (const auto& s : data.services) {
        ofs << "Услуга #" << s->getId() << ": " << s->getName()
            << " | Категория: " << s->getCategory()
            << " | Цена: " << s->getPrice() << " BYN"
            << " | Длительность: " << s->getDuration() << " мин\n";
    }
    ofs << "\n";
}

void StorageManager::reportAppointments(std::ofstream& ofs, const SalonData& data) {
    ofs << "--- ЗАПИСИ ---\n";
    for (const auto& a : data.appointments) {
        ofs << "Запись #" << a->getId()
            << " | Клиент: " << (a->getClient() ? a->getClient()->getName() : "Нет")
            << " | Услуга: " << (a->getService() ? a->getService()->getName() : "Нет")
            << " | Мастер: " << (a->getSpecialist() ? a->getSpecialist()->getName() : "Нет")
            << " | Статус: " << static_cast<int>(a->getStatus())
            << " | Стоимость: " << a->calculateFinalCost() << " BYN\n";
    }
    ofs << "\n";
}