#include "salonmanager.h"

#include "client.h"
#include "specialist.h"
#include "service.h"
#include "workplace.h"
#include "appointment.h"
#include "schedule.h"
#include "exceptions.h"

#include <QFile>
#include <QTextStream>
#include <QDateTime>

#include <algorithm>
#include <ctime>

namespace {

struct ValidatedWorkplaceInput {
    std::string typeStr;
    std::string specializationStr;
};

ValidatedWorkplaceInput validateWorkplaceFields(
    const std::vector<std::shared_ptr<Workplace>>& workplaces,
    int ignoreWorkplaceId,
    int cabinetNumber,
    const QString& type,
    const QString& specializationRequired,
    int maxSpecialists)
{
    if (cabinetNumber <= 0) {
        throw InvalidDataException("Номер кабинета должен быть положительным");
    }

    const std::string typeStr = type.trimmed().toStdString();
    const std::string specializationStr = specializationRequired.trimmed().toStdString();

    if (typeStr.empty()) {
        throw InvalidDataException("Тип рабочего места не может быть пустым");
    }

    if (maxSpecialists <= 0) {
        throw InvalidDataException("Максимальное число мастеров должно быть положительным");
    }

    for (const auto& workplace : workplaces) {
        if (workplace && workplace->getId() != ignoreWorkplaceId &&
            workplace->getCabinetNumber() == cabinetNumber) {
            throw InvalidDataException("Кабинет с таким номером уже существует");
        }
    }

    return {typeStr, specializationStr};
}

}

SalonManager::SalonManager(QObject *parent)
    : QObject(parent),
    engine(std::make_shared<BookingEngine>())
{
}

const SalonData& SalonManager::getData() const
{
    return data;
}

std::shared_ptr<Client> SalonManager::findClientById(int id) const
{
    for (const auto& client : data.clients) {
        if (client && client->getId() == id) {
            return client;
        }
    }
    return nullptr;
}

std::shared_ptr<Specialist> SalonManager::findSpecialistById(int id) const
{
    for (const auto& specialist : data.specialists) {
        if (specialist && specialist->getId() == id) {
            return specialist;
        }
    }
    return nullptr;
}

std::shared_ptr<Service> SalonManager::findServiceById(int id) const
{
    for (const auto& service : data.services) {
        if (service && service->getId() == id) {
            return service;
        }
    }
    return nullptr;
}

std::shared_ptr<Workplace> SalonManager::findWorkplaceById(int id) const
{
    for (const auto& workplace : data.workplaces) {
        if (workplace && workplace->getId() == id) {
            return workplace;
        }
    }
    return nullptr;
}

std::shared_ptr<Appointment> SalonManager::findAppointmentById(int id) const
{
    for (const auto& appointment : data.appointments) {
        if (appointment && appointment->getId() == id) {
            return appointment;
        }
    }
    return nullptr;
}

std::shared_ptr<Client> SalonManager::getClient(int id) const
{
    return findClientById(id);
}

std::shared_ptr<Specialist> SalonManager::getSpecialist(int id) const
{
    return findSpecialistById(id);
}

std::shared_ptr<Service> SalonManager::getService(int id) const
{
    return findServiceById(id);
}

std::shared_ptr<Workplace> SalonManager::getWorkplace(int id) const
{
    return findWorkplaceById(id);
}

std::shared_ptr<Appointment> SalonManager::getAppointment(int id) const
{
    return findAppointmentById(id);
}

std::shared_ptr<Client> SalonManager::addClient(
    const QString& name,
    const QString& phone,
    const QString& email)
{
    const std::string nameStr = name.trimmed().toStdString();
    const std::string phoneStr = phone.trimmed().toStdString();
    const std::string emailStr = email.trimmed().toStdString();

    if (nameStr.empty()) {
        throw InvalidDataException("Имя клиента не может быть пустым");
    }

    if (phoneStr.empty()) {
        throw InvalidDataException("Телефон клиента не может быть пустым");
    }

    auto client = std::make_shared<Client>(
        nextClientId++,
        nameStr,
        phoneStr,
        emailStr);

    data.clients.push_back(client);

    logAction(QString("Добавлен клиент: %1").arg(name.trimmed()));
    return client;
}

bool SalonManager::editClient(
    int id,
    const QString& name,
    const QString& phone,
    const QString& email,
    int bonusPoints)
{
    auto client = findClientById(id);
    if (!client) {
        return false;
    }

    const std::string nameStr = name.trimmed().toStdString();
    const std::string phoneStr = phone.trimmed().toStdString();
    const std::string emailStr = email.trimmed().toStdString();

    if (nameStr.empty()) {
        throw InvalidDataException("Имя клиента не может быть пустым");
    }
    if (phoneStr.empty()) {
        throw InvalidDataException("Телефон клиента не может быть пустым");
    }
    if (bonusPoints < 0) {
        throw InvalidDataException("Бонусы не могут быть отрицательными");
    }

    client->setName(nameStr);
    client->setPhone(phoneStr);
    client->setEmail(emailStr);

    const int currentBonus = client->getBonusPoints();
    if (bonusPoints > currentBonus) {
        client->addBonusPoints(bonusPoints - currentBonus);
    } else if (bonusPoints < currentBonus) {
        client->spendBonusPoints(currentBonus - bonusPoints);
    }

    logAction(QString("Изменён клиент ID=%1 (%2)").arg(id).arg(name.trimmed()));
    return true;
}

bool SalonManager::deleteClient(int id)
{
    auto it = std::find_if(data.clients.begin(), data.clients.end(),
                           [id](const auto& c) { return c && c->getId() == id; });
    if (it == data.clients.end()) {
        return false;
    }

    data.clients.erase(it);
    logAction(QString("Удалён клиент ID=%1").arg(id));
    return true;
}

std::shared_ptr<Specialist> SalonManager::addSpecialist(
    const QString& name,
    const QString& phone,
    const QString& email,
    const QString& specialization)
{
    const std::string nameStr = name.trimmed().toStdString();
    const std::string phoneStr = phone.trimmed().toStdString();
    const std::string emailStr = email.trimmed().toStdString();
    const std::string specializationStr = specialization.trimmed().toStdString();

    if (nameStr.empty()) {
        throw InvalidDataException("Имя специалиста не может быть пустым");
    }

    if (specializationStr.empty()) {
        throw InvalidDataException("Специализация не может быть пустой");
    }

    auto specialist = std::make_shared<Specialist>(
        nextSpecId++,
        nameStr,
        phoneStr,
        emailStr,
        specializationStr);

    data.specialists.push_back(specialist);
    engine->addSpecialist(specialist);

    logAction(QString("Добавлен специалист: %1 (%2)")
                  .arg(name.trimmed())
                  .arg(specialization.trimmed()));

    return specialist;
}

bool SalonManager::editSpecialist(
    int id,
    const QString& name,
    const QString& phone,
    const QString& email,
    const QString& specialization,
    bool active)
{
    auto oldSpec = findSpecialistById(id);
    if (!oldSpec) {
        return false;
    }

    const std::string nameStr = name.trimmed().toStdString();
    const std::string phoneStr = phone.trimmed().toStdString();
    const std::string emailStr = email.trimmed().toStdString();
    const std::string specializationStr = specialization.trimmed().toStdString();

    if (nameStr.empty()) {
        throw InvalidDataException("Имя специалиста не может быть пустым");
    }
    if (specializationStr.empty()) {
        throw InvalidDataException("Специализация не может быть пустой");
    }

    auto it = std::find_if(data.specialists.begin(), data.specialists.end(),
                           [id](const auto& s) { return s && s->getId() == id; });
    if (it == data.specialists.end()) {
        return false;
    }

    auto replacement = std::make_shared<Specialist>(
        id,
        nameStr,
        phoneStr,
        emailStr,
        specializationStr,
        oldSpec->getSalaryPercent());
    replacement->restoreRating(oldSpec->getRating(), oldSpec->getReviewsCount());
    replacement->setActive(active);
    for (const auto& cat : oldSpec->getCategories()) {
        replacement->addCategory(cat);
    }
    for (const auto& srv : oldSpec->getServices()) {
        replacement->addService(srv);
    }

    *it = replacement;
    rebuildEngine();
    restoreReservations();

    logAction(QString("Изменён специалист ID=%1 (%2)").arg(id).arg(name.trimmed()));
    return true;
}

bool SalonManager::deleteSpecialist(int id)
{
    auto it = std::find_if(data.specialists.begin(), data.specialists.end(),
                           [id](const auto& s) { return s && s->getId() == id; });
    if (it == data.specialists.end()) {
        return false;
    }

    data.specialists.erase(it);
    rebuildEngine();
    restoreReservations();

    logAction(QString("Удалён специалист ID=%1").arg(id));
    return true;
}

bool SalonManager::addSpecialistCategory(int specialistId, const QString& category)
{
    auto spec = findSpecialistById(specialistId);
    if (!spec) {
        throw NotFoundException("Специалист не найден");
    }

    const QString cleanCat = category.trimmed();
    if (cleanCat.isEmpty()) {
        throw InvalidDataException("Название категории не может быть пустым");
    }

    if (spec->hasCategory(cleanCat.toStdString())) {
        throw InvalidDataException("Такая категория уже существует у мастера");
    }

    const bool added = spec->addCategory(cleanCat.toStdString());
    if (added) {
        logAction(QString("Мастер ID=%1 создал категорию: %2").arg(specialistId).arg(cleanCat));
    }
    return added;
}

std::shared_ptr<Service> SalonManager::addService(
    const QString& name,
    const QString& category,
    double price,
    int durationMinutes,
    const QString& requiredSpecialization)
{
    const std::string nameStr = name.trimmed().toStdString();
    const std::string categoryStr = category.trimmed().toStdString();
    const std::string reqSpecStr = requiredSpecialization.trimmed().isEmpty()
                                       ? categoryStr
                                       : requiredSpecialization.trimmed().toStdString();

    if (nameStr.empty()) {
        throw InvalidDataException("Название услуги не может быть пустым");
    }

    if (categoryStr.empty()) {
        throw InvalidDataException("Категория услуги не может быть пустой");
    }

    if (price < 0.0) {
        throw InvalidDataException("Цена не может быть отрицательной");
    }

    if (durationMinutes <= 0) {
        throw InvalidDataException("Длительность должна быть больше нуля");
    }

    auto service = std::make_shared<Service>(
        nextServiceId++,
        nameStr,
        categoryStr,
        price,
        durationMinutes,
        "",
        reqSpecStr);

    data.services.push_back(service);

    logAction(QString("Добавлена услуга: %1 (%2)")
                  .arg(name.trimmed())
                  .arg(category.trimmed()));
    return service;
}

bool SalonManager::editService(
    int id,
    const QString& name,
    const QString& category,
    double price,
    int durationMinutes,
    int ownerSpecialistId,
    const QString& requiredSpecialization)
{
    auto oldSrv = findServiceById(id);
    if (!oldSrv) {
        return false;
    }

    const std::string nameStr = name.trimmed().toStdString();
    const std::string categoryStr = category.trimmed().toStdString();
    std::string reqSpecStr = requiredSpecialization.trimmed().toStdString();
    if (reqSpecStr.empty()) {
        reqSpecStr = oldSrv->getRequiredSpecialization().empty()
        ? categoryStr
        : oldSrv->getRequiredSpecialization();
    }

    if (nameStr.empty()) {
        throw InvalidDataException("Название услуги не может быть пустым");
    }
    if (categoryStr.empty()) {
        throw InvalidDataException("Категория услуги не может быть пустой");
    }
    if (price < 0.0) {
        throw InvalidDataException("Цена не может быть отрицательной");
    }
    if (durationMinutes <= 0) {
        throw InvalidDataException("Длительность должна быть больше нуля");
    }

    auto it = std::find_if(data.services.begin(), data.services.end(),
                           [id](const auto& s) { return s && s->getId() == id; });
    if (it == data.services.end()) {
        return false;
    }

    auto replacement = std::make_shared<Service>(
        id,
        nameStr,
        categoryStr,
        price,
        durationMinutes,
        oldSrv->getDescription(),
        reqSpecStr);

    *it = replacement;

    for (auto& spec : data.specialists) {
        if (!spec) continue;
        const bool hadService = spec->removeService(id);
        if (hadService || (ownerSpecialistId > 0 && spec->getId() == ownerSpecialistId)) {
            spec->addService(replacement);
        }
    }

    rebuildEngine();
    restoreReservations();

    logAction(QString("Изменена услуга ID=%1 (%2)").arg(id).arg(name.trimmed()));
    return true;
}

bool SalonManager::deleteService(int id)
{
    for (auto& spec : data.specialists) {
        if (spec) {
            spec->removeService(id);
        }
    }

    auto it = std::find_if(data.services.begin(), data.services.end(),
                           [id](const auto& s) { return s && s->getId() == id; });
    if (it == data.services.end()) {
        return false;
    }

    data.services.erase(it);
    rebuildEngine();
    restoreReservations();

    logAction(QString("Удалена услуга ID=%1").arg(id));
    return true;
}

bool SalonManager::specialistOwnsService(int specialistId, int serviceId) const
{
    if (specialistId <= 0 || serviceId <= 0) {
        return false;
    }

    auto spec = findSpecialistById(specialistId);
    if (!spec) {
        return false;
    }

    for (const auto& srv : spec->getServices()) {
        if (srv && srv->getId() == serviceId) {
            return true;
        }
    }

    return false;
}

std::shared_ptr<Workplace> SalonManager::addWorkplace(
    int cabinetNumber,
    const QString& type,
    const QString& specializationRequired,
    int maxSpecialists)
{
    const auto validated = validateWorkplaceFields(
        data.workplaces, -1, cabinetNumber, type, specializationRequired, maxSpecialists);

    auto workplace = std::make_shared<Workplace>(
        nextWorkplaceId++,
        cabinetNumber,
        validated.typeStr,
        validated.specializationStr,
        maxSpecialists);

    data.workplaces.push_back(workplace);
    engine->addWorkplace(workplace);

    logAction(QString("Добавлено рабочее место: кабинет %1 (макс. мастеров: %2)")
                  .arg(cabinetNumber)
                  .arg(maxSpecialists));
    return workplace;
}

bool SalonManager::editWorkplace(
    int id,
    int cabinetNumber,
    const QString& type,
    const QString& specializationRequired,
    int maxSpecialists)
{
    const auto validated = validateWorkplaceFields(
        data.workplaces, id, cabinetNumber, type, specializationRequired, maxSpecialists);

    auto it = std::find_if(data.workplaces.begin(), data.workplaces.end(),
                           [id](const auto& w) { return w && w->getId() == id; });
    if (it == data.workplaces.end()) {
        return false;
    }

    auto replacement = std::make_shared<Workplace>(
        id,
        cabinetNumber,
        validated.typeStr,
        validated.specializationStr,
        maxSpecialists);

    *it = replacement;
    rebuildEngine();
    restoreReservations();

    logAction(QString("Изменён кабинет ID=%1 (№%2, макс. мастеров: %3)")
                  .arg(id)
                  .arg(cabinetNumber)
                  .arg(maxSpecialists));
    return true;
}

bool SalonManager::deleteWorkplace(int id)
{
    auto it = std::find_if(data.workplaces.begin(), data.workplaces.end(),
                           [id](const auto& w) { return w && w->getId() == id; });
    if (it == data.workplaces.end()) {
        return false;
    }

    data.workplaces.erase(it);
    rebuildEngine();
    restoreReservations();

    logAction(QString("Удалён кабинет ID=%1").arg(id));
    return true;
}

std::vector<BookingCandidate> SalonManager::findBookingCandidates(
    int clientId,
    int serviceId,
    const QDateTime& dateTime,
    double maxBudget)
{
    auto client = findClientById(clientId);
    auto service = findServiceById(serviceId);

    if (!client) {
        throw NotFoundException("Клиент не найден");
    }

    if (!service) {
        throw NotFoundException("Услуга не найдена");
    }

    if (!dateTime.isValid()) {
        throw InvalidDataException("Некорректная дата и время");
    }

    if (dateTime <= QDateTime::currentDateTime()) {
        throw InvalidDataException("Нельзя записаться на прошедшее время");
    }

    if (maxBudget < 0.0) {
        throw InvalidDataException("Бюджет не может быть отрицательным");
    }

    const std::time_t startTime = static_cast<std::time_t>(dateTime.toSecsSinceEpoch());

    return engine->findCandidates(client, service, startTime, maxBudget);
}

std::shared_ptr<Appointment> SalonManager::bookAppointment(
    int clientId,
    int serviceId,
    const BookingCandidate& candidate,
    double maxBudget)
{
    auto client = findClientById(clientId);
    auto service = findServiceById(serviceId);

    if (!client) {
        throw NotFoundException("Клиент не найден");
    }

    if (!service) {
        throw NotFoundException("Услуга не найдена");
    }

    if (!candidate.specialist) {
        throw BookingException("Специалист не выбран");
    }

    if (!candidate.workplace) {
        throw BookingException("Рабочее место не выбрано");
    }

    auto appointment = engine->book(
        nextApptId,
        client,
        service,
        candidate,
        maxBudget);

    if (!appointment) {
        throw BookingException("Не удалось создать запись");
    }

    ++nextApptId;
    data.appointments.push_back(appointment);
    client->addVisit(appointment);

    logAction(QString("Создана запись №%1 для клиента %2")
                  .arg(appointment->getId())
                  .arg(QString::fromStdString(client->getName())));

    return appointment;
}

bool SalonManager::confirmAppointment(int appointmentId)
{
    auto appointment = findAppointmentById(appointmentId);
    if (!appointment) {
        throw NotFoundException("Запись не найдена");
    }

    const bool result = appointment->confirm();
    if (result) {
        logAction(QString("Подтверждена запись №%1").arg(appointmentId));
    }
    return result;
}

bool SalonManager::cancelAppointment(int appointmentId)
{
    auto appointment = findAppointmentById(appointmentId);
    if (!appointment) {
        throw NotFoundException("Запись не найдена");
    }

    if (!appointment->cancel()) {
        return false;
    }

    engine->releaseAppointment(appointment);
    logAction(QString("Отменена запись №%1").arg(appointmentId));
    return true;
}

bool SalonManager::completeAppointment(int appointmentId)
{
    auto appointment = findAppointmentById(appointmentId);
    if (!appointment) {
        throw NotFoundException("Запись не найдена");
    }

    const bool result = appointment->complete();
    if (result) {
        engine->releaseAppointment(appointment);
        logAction(QString("Завершена запись №%1").arg(appointmentId));
    }
    return result;
}

void SalonManager::rebuildEngine()
{
    engine = std::make_shared<BookingEngine>();

    for (const auto& specialist : data.specialists) {
        if (specialist) {
            engine->addSpecialist(specialist);
        }
    }

    for (const auto& workplace : data.workplaces) {
        if (workplace) {
            engine->addWorkplace(workplace);
        }
    }
}

void SalonManager::restoreReservations()
{
    for (const auto& appointment : data.appointments) {
        if (!appointment) {
            continue;
        }

        const Status status = appointment->getStatus();
        if (status == Status::CANCELLED || status == Status::COMPLETED) {
            continue;
        }

        auto specialist = appointment->getSpecialist();
        auto workplace = appointment->getWorkplace();

        if (!specialist || !workplace) {
            throw RelationException("У записи отсутствует специалист или рабочее место");
        }

        auto schedule = specialist->getSchedule();
        if (!schedule) {
            throw RelationException("У специалиста отсутствует расписание");
        }

        const std::time_t start = appointment->getDateTime();
        const std::time_t end = appointment->getEndDateTime();

        schedule->ensureDay(start);

        if (!schedule->bookSlot(start, end)) {
            throw BookingException("Обнаружено пересечение записей специалиста");
        }

        if (!workplace->occupy(start, end)) {
            schedule->freeSlot(start, end);
            throw BookingException("Обнаружено пересечение записей рабочего места");
        }
    }
}

void SalonManager::updateIdCounters()
{
    nextClientId = 1;
    nextSpecId = 1;
    nextServiceId = 1;
    nextWorkplaceId = 1;
    nextApptId = 1;

    for (const auto& client : data.clients) {
        if (client) {
            nextClientId = std::max(nextClientId, client->getId() + 1);
        }
    }

    for (const auto& specialist : data.specialists) {
        if (specialist) {
            nextSpecId = std::max(nextSpecId, specialist->getId() + 1);
        }
    }

    for (const auto& service : data.services) {
        if (service) {
            nextServiceId = std::max(nextServiceId, service->getId() + 1);
        }
    }

    for (const auto& workplace : data.workplaces) {
        if (workplace) {
            nextWorkplaceId = std::max(nextWorkplaceId, workplace->getId() + 1);
        }
    }

    for (const auto& appointment : data.appointments) {
        if (appointment) {
            nextApptId = std::max(nextApptId, appointment->getId() + 1);
        }
    }
}

void SalonManager::saveToFile(const QString& filename)
{
    if (filename.trimmed().isEmpty()) {
        throw InvalidDataException("Имя файла для сохранения не указано");
    }

    StorageManager::saveState(filename.toStdString(), data);
    logAction(QString("Сохранены данные в файл: %1").arg(filename));
}

void SalonManager::loadFromFile(const QString& filename)
{
    if (filename.trimmed().isEmpty()) {
        throw InvalidDataException("Имя файла для загрузки не указано");
    }

    SalonData loadedData;
    StorageManager::loadState(filename.toStdString(), loadedData);

    data = std::move(loadedData);
    rebuildEngine();
    restoreReservations();
    updateIdCounters();

    logAction(QString("Загружены данные из файла: %1").arg(filename));
}

void SalonManager::generateReport(const QString& filename)
{
    if (filename.trimmed().isEmpty()) {
        throw InvalidDataException("Имя файла отчёта не указано");
    }

    StorageManager::generateReport(filename.toStdString(), data);
    logAction(QString("Создан отчёт: %1").arg(filename));
}

void SalonManager::logAction(const QString& action)
{
    QFile file("salon_log.txt");
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        return;
    }

    QTextStream stream(&file);
    stream << QDateTime::currentDateTime().toString("dd.MM.yyyy HH:mm:ss")
           << " | " << action << '\n';
}