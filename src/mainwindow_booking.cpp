#include "mainwindow.h"
#include "mainwindow_helpers.h"
#include "exceptions.h"
#include "schedule.h"

#include <QDate>
#include <QDateTime>
#include <QFont>
#include <QMessageBox>
#include <QStatusBar>
#include <QTime>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <memory>
#include <set>
#include <vector>

using namespace salon_ui;

void MainWindow::updateBonusSpinBoxRange() {
    if (!bonusSpinBox) return;

    int maxBonuses = 0;
    if (clientComboBox && clientComboBox->count() > 0) {
        const int clientId = clientComboBox->currentData().toInt();
        if (auto client = manager->getClient(clientId)) {
            maxBonuses = std::max(0, client->getBonusPoints());
        }
    }

    const int serviceId = selectedFinalServiceId();
    if (auto service = manager->getService(serviceId)) {
        const int serviceCostInt = std::max(0, static_cast<int>(std::floor(service->getPrice() + 1e-9)));
        maxBonuses = std::min(maxBonuses, serviceCostInt);
    }

    const bool oldBlock = bonusSpinBox->blockSignals(true);
    bonusSpinBox->setRange(0, maxBonuses);
    if (bonusSpinBox->value() > maxBonuses) {
        bonusSpinBox->setValue(maxBonuses);
    }
    bonusSpinBox->setEnabled(maxBonuses > 0);
    bonusSpinBox->blockSignals(oldBlock);
}

void MainWindow::resetBookingSecondStage() {
    serviceConfirmedForBudget = false;
    currentCandidates.clear();
    candidatesTable->setRowCount(0);

    if (confirmServiceBtn) {
        confirmServiceBtn->setEnabled(serviceComboBox && serviceComboBox->count() > 0);
        confirmServiceBtn->setText("Подтвердить процедуру");
    }
    if (budgetSpinBox) {
        budgetSpinBox->setEnabled(false);
    }
    if (serviceOptionComboBox) {
        const bool oldBlock = serviceOptionComboBox->blockSignals(true);
        serviceOptionComboBox->clear();
        serviceOptionComboBox->setEnabled(false);
        serviceOptionComboBox->blockSignals(oldBlock);
    }
    if (findCandidatesBtn) {
        findCandidatesBtn->setEnabled(false);
    }
    if (confirmBookingBtn) {
        confirmBookingBtn->setEnabled(false);
    }

    updateBonusSpinBoxRange();
}

void MainWindow::onUpdateServiceOptionsByBudget() {
    if (!serviceOptionComboBox) return;

    currentCandidates.clear();
    candidatesTable->setRowCount(0);
    if (confirmBookingBtn) {
        confirmBookingBtn->setEnabled(false);
    }

    const int prevOptionId = serviceOptionComboBox->currentData().toInt();
    const bool oldBlock = serviceOptionComboBox->blockSignals(true);
    serviceOptionComboBox->clear();

    if (!serviceConfirmedForBudget || !budgetSpinBox) {
        serviceOptionComboBox->setEnabled(false);
        if (findCandidatesBtn) findCandidatesBtn->setEnabled(false);
        serviceOptionComboBox->blockSignals(oldBlock);
        updateBonusSpinBoxRange();
        return;
    }

    const int baseServiceId = serviceComboBox->currentData().toInt();
    auto baseService = manager->getService(baseServiceId);
    const double maxBudget = budgetSpinBox->value();

    if (!baseService) {
        serviceOptionComboBox->setEnabled(false);
        if (findCandidatesBtn) findCandidatesBtn->setEnabled(false);
        serviceOptionComboBox->blockSignals(oldBlock);
        updateBonusSpinBoxRange();
        return;
    }

    const QString baseNameLower = QString::fromStdString(baseService->getName()).trimmed().toLower();
    std::vector<std::shared_ptr<Service>> matchingOptions;

    for (const auto& s : manager->getData().services) {
        if (!s || s->getPrice() > maxBudget + 1e-9) {
            continue;
        }
        const QString sNameLower = QString::fromStdString(s->getName()).trimmed().toLower();
        const bool sameService = (s->getId() == baseService->getId());
        const bool partialNameMatch = (!baseNameLower.isEmpty() && !sNameLower.isEmpty() &&
                                       (sNameLower.contains(baseNameLower) ||
                                        baseNameLower.contains(sNameLower)));
        if (sameService || partialNameMatch) {
            matchingOptions.push_back(s);
        }
    }

    std::sort(matchingOptions.begin(), matchingOptions.end(),
              [](const std::shared_ptr<Service>& a, const std::shared_ptr<Service>& b) {
                  if (!a || !b) return false;
                  if (a->getPrice() != b->getPrice()) return a->getPrice() < b->getPrice();
                  return a->getName() < b->getName();
              });

    for (const auto& opt : matchingOptions) {
        const QString label = QString("%1 — %2 BYN")
                                  .arg(QString::fromStdString(opt->getName()))
                                  .arg(opt->getPrice(), 0, 'f', 2);
        serviceOptionComboBox->addItem(label, opt->getId());
    }

    if (serviceOptionComboBox->count() > 0) {
        int idx = serviceOptionComboBox->findData(prevOptionId);
        if (idx < 0) {
            idx = serviceOptionComboBox->findData(baseService->getId());
        }
        if (idx < 0) {
            idx = serviceOptionComboBox->count() - 1;
        }
        serviceOptionComboBox->setCurrentIndex(idx);
        serviceOptionComboBox->setEnabled(true);
        if (findCandidatesBtn) {
            findCandidatesBtn->setEnabled(true);
        }
    } else {
        serviceOptionComboBox->addItem(
            QString("Нет вариантов до %1 BYN").arg(maxBudget, 0, 'f', 2), -1);
        serviceOptionComboBox->setEnabled(false);
        if (findCandidatesBtn) {
            findCandidatesBtn->setEnabled(false);
        }
    }

    serviceOptionComboBox->blockSignals(oldBlock);
    updateBonusSpinBoxRange();
}

int MainWindow::selectedFinalServiceId() const {
    if (serviceOptionComboBox && serviceOptionComboBox->isEnabled() &&
        serviceOptionComboBox->currentIndex() >= 0) {
        const int optId = serviceOptionComboBox->currentData().toInt();
        if (optId > 0) {
            return optId;
        }
    }
    return serviceComboBox ? serviceComboBox->currentData().toInt() : -1;
}

void MainWindow::onConfirmServiceStageClicked() {
    if (currentRole != UserRole::ADMIN && currentRole != UserRole::CLIENT) {
        QMessageBox::warning(this, "Доступ запрещён", "Оформлять запись могут только клиент и администратор.");
        return;
    }

    const int serviceId = serviceComboBox->currentData().toInt();
    auto service = manager->getService(serviceId);
    if (!service) {
        QMessageBox::warning(this, "Выбор процедуры", "Выберите процедуру из списка.");
        return;
    }

    serviceConfirmedForBudget = true;

    const double srvPrice = service->getPrice();
    const bool oldBlock = budgetSpinBox->blockSignals(true);
    budgetSpinBox->setMinimum(0.0);
    if (budgetSpinBox->maximum() < srvPrice) {
        budgetSpinBox->setMaximum(srvPrice);
    }
    budgetSpinBox->setValue(srvPrice);
    budgetSpinBox->blockSignals(oldBlock);

    budgetSpinBox->setEnabled(true);
    confirmServiceBtn->setText("Процедура выбрана ✓");

    onUpdateServiceOptionsByBudget();
    populateAvailableTimeSlots(false);
    statusBar()->showMessage(
        QString("Процедура «%1» выбрана. Укажите макс. цену, выберите вариант и нажмите «Подобрать свободные варианты»")
            .arg(QString::fromStdString(service->getName())),
        5000);
}

void MainWindow::updateAppointmentsTable() {
    const auto& allAppts = manager->getData().appointments;
    std::vector<std::shared_ptr<Appointment>> visibleAppts;
    visibleAppts.reserve(allAppts.size());

    for (const auto& a : allAppts) {
        if (!a) continue;
        if (currentRole == UserRole::CLIENT && currentClientId > 0) {
            if (!a->getClient() || a->getClient()->getId() != currentClientId) {
                continue;
            }
        }
        visibleAppts.push_back(a);
    }

    appointmentsTable->setRowCount(static_cast<int>(visibleAppts.size()));

    for (int i = 0; i < static_cast<int>(visibleAppts.size()); ++i) {
        const auto& a = visibleAppts[i];
        auto *idItem = new QTableWidgetItem(QString::number(a->getId()));
        idItem->setData(Qt::UserRole, a->getId());
        idItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        QString dtStr = QDateTime::fromSecsSinceEpoch(a->getDateTime()).toString("dd.MM.yyyy HH:mm");
        QString clientStr = a->getClient() ? QString::fromStdString(a->getClient()->getName()) : "—";
        QString serviceStr = a->getService() ? QString::fromStdString(a->getService()->getName()) : "—";
        QString specStr = a->getSpecialist() ? QString::fromStdString(a->getSpecialist()->getName()) : "—";
        QString cabStr = a->getWorkplace()
                             ? QString("Каб. %1").arg(a->getWorkplace()->getCabinetNumber())
                             : "—";

        QString statusCost = QString("%1 | %2 BYN")
                                 .arg(statusToRussian(a->getStatus()))
                                 .arg(a->calculateFinalCost(), 0, 'f', 2);

        auto *statusItem = new QTableWidgetItem(statusCost);
        statusItem->setForeground(statusColor(a->getStatus()));
        statusItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        QFont f = statusItem->font();
        f.setBold(true);
        statusItem->setFont(f);

        appointmentsTable->setItem(i, 0, idItem);
        appointmentsTable->setItem(i, 1, new QTableWidgetItem(dtStr));
        appointmentsTable->setItem(i, 2, new QTableWidgetItem(clientStr));
        appointmentsTable->setItem(i, 3, new QTableWidgetItem(serviceStr));
        appointmentsTable->setItem(i, 4, new QTableWidgetItem(specStr));
        appointmentsTable->setItem(i, 5, new QTableWidgetItem(cabStr));
        appointmentsTable->setItem(i, 6, statusItem);
    }

    fitColumnsToTable(appointmentsTable, {55, 145, 175, 190, 155, 100, 230}, {0, 2, 3, 3, 2, 1, 2});
}

void MainWindow::updateBookingCombos() {
    int prevClientId = (currentRole == UserRole::CLIENT && currentClientId > 0)
    ? currentClientId
    : clientComboBox->currentData().toInt();
    int prevServiceId = serviceComboBox->currentData().toInt();

    const bool oldClientBlock = clientComboBox->blockSignals(true);
    clientComboBox->clear();
    for (const auto& c : manager->getData().clients) {
        clientComboBox->addItem(QString::fromStdString(c->getName()), c->getId());
    }
    int cIdx = clientComboBox->findData(prevClientId);
    if (cIdx >= 0) clientComboBox->setCurrentIndex(cIdx);
    clientComboBox->blockSignals(oldClientBlock);

    const bool oldServiceBlock = serviceComboBox->blockSignals(true);
    serviceComboBox->clear();
    for (const auto& s : manager->getData().services) {
        serviceComboBox->addItem(QString::fromStdString(s->getName()), s->getId());
    }
    int sIdx = serviceComboBox->findData(prevServiceId);
    if (sIdx >= 0) serviceComboBox->setCurrentIndex(sIdx);
    serviceComboBox->blockSignals(oldServiceBlock);
}

void MainWindow::populateAvailableTimeSlots(bool showEmptyWarning) {
    if (!timeSlotComboBox) return;

    const qint64 prevEpoch = timeSlotComboBox->currentData().toLongLong();
    const bool oldBlock = timeSlotComboBox->blockSignals(true);
    timeSlotComboBox->clear();
    currentCandidates.clear();
    candidatesTable->setRowCount(0);

    const int serviceId = selectedFinalServiceId();
    auto service = manager->getService(serviceId);
    const QDate chosenDate = bookingDateEdit->date();

    if (!service || !chosenDate.isValid()) {
        timeSlotComboBox->blockSignals(oldBlock);
        return;
    }

    const std::time_t dayRef = static_cast<std::time_t>(
        QDateTime(chosenDate, QTime(12, 0)).toSecsSinceEpoch());
    const qint64 durationSec = static_cast<qint64>(service->getDuration()) * 60;
    const qint64 stepSec = static_cast<qint64>(kSlotStepMinutes) * 60;
    const qint64 nowSec = QDateTime::currentDateTime().toSecsSinceEpoch();

    std::set<qint64> uniqueStartEpochs;

    for (const auto& spec : manager->getData().specialists) {
        if (!spec || !spec->isActive() || !spec->providesService(*service)) {
            continue;
        }

        auto schedule = spec->getSchedule();
        if (!schedule) {
            continue;
        }

        schedule->ensureDay(dayRef);

        for (const auto& freeSlot : schedule->getFreeSlots()) {
            const QDate slotDate = QDateTime::fromSecsSinceEpoch(
                                       static_cast<qint64>(freeSlot.start)).date();
            if (slotDate != chosenDate || !freeSlot.isValid()) {
                continue;
            }

            qint64 startCandidate = static_cast<qint64>(freeSlot.start);
            const qint64 slotEnd = static_cast<qint64>(freeSlot.end);

            if (startCandidate < nowSec) {
                const qint64 diff = nowSec - startCandidate;
                const qint64 steps = (diff + stepSec - 1) / stepSec;
                startCandidate += steps * stepSec;
            }

            while (startCandidate + durationSec <= slotEnd) {
                const qint64 endCandidate = startCandidate + durationSec;
                bool hasFreeWorkplace = false;

                for (const auto& wp : manager->getData().workplaces) {
                    if (wp &&
                        wp->matchesSpecialization(spec->getSpecialization()) &&
                        !wp->isOccupied(static_cast<std::time_t>(startCandidate),
                                        static_cast<std::time_t>(endCandidate))) {
                        hasFreeWorkplace = true;
                        break;
                    }
                }

                if (hasFreeWorkplace) {
                    uniqueStartEpochs.insert(startCandidate);
                }

                startCandidate += stepSec;
            }
        }
    }

    for (qint64 epoch : uniqueStartEpochs) {
        const QDateTime startDt = QDateTime::fromSecsSinceEpoch(epoch);
        timeSlotComboBox->addItem(startDt.toString("HH:mm"), epoch);
    }

    if (prevEpoch > 0) {
        const int idx = timeSlotComboBox->findData(prevEpoch);
        if (idx >= 0) {
            timeSlotComboBox->setCurrentIndex(idx);
        }
    }

    timeSlotComboBox->blockSignals(oldBlock);

    if (timeSlotComboBox->count() == 0 && showEmptyWarning) {
        QMessageBox::information(this, "Нет свободных таймслотов",
                                 "На выбранную дату нет свободного времени под выбранную услугу.");
    }
}

QDateTime MainWindow::selectedStartDateTime() const {
    if (!timeSlotComboBox || timeSlotComboBox->count() == 0 || timeSlotComboBox->currentIndex() < 0) {
        return QDateTime();
    }
    const qint64 epoch = timeSlotComboBox->currentData().toLongLong();
    if (epoch <= 0) {
        return QDateTime();
    }
    return QDateTime::fromSecsSinceEpoch(epoch);
}

void MainWindow::onRefreshTimeSlotsClicked() {
    populateAvailableTimeSlots(false);
}

void MainWindow::onFindCandidatesClicked() {
    if (currentRole != UserRole::ADMIN && currentRole != UserRole::CLIENT) {
        QMessageBox::warning(this, "Доступ запрещён", "Подбирать запись могут только клиент и администратор.");
        return;
    }

    if (!serviceConfirmedForBudget) {
        QMessageBox::information(this, "Шаг 1: выбор процедуры",
                                 "Сначала выберите процедуру и нажмите «Подтвердить процедуру».");
        return;
    }

    const int serviceId = selectedFinalServiceId();
    if (clientComboBox->count() == 0 || serviceId <= 0) {
        QMessageBox::warning(this, "Внимание", "Добавьте хотя бы одного клиента и выберите вариант процедуры.");
        return;
    }

    if (timeSlotComboBox->count() == 0) {
        populateAvailableTimeSlots(false);
    }

    const QDateTime dt = selectedStartDateTime();
    if (!dt.isValid()) {
        QMessageBox::information(this, "Выбор времени",
                                 "На выбранную дату нет свободных таймслотов.");
        return;
    }

    int clientId = clientComboBox->currentData().toInt();
    double budget = budgetSpinBox->value();

    try {
        currentCandidates = manager->findBookingCandidates(clientId, serviceId, dt, budget);
        candidatesTable->setRowCount(static_cast<int>(currentCandidates.size()));

        for (int i = 0; i < static_cast<int>(currentCandidates.size()); ++i) {
            const auto& c = currentCandidates[i];
            auto *ratingItem = new QTableWidgetItem(QString::number(c.specialist->getRating(), 'f', 1));
            ratingItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

            auto *scoreItem = new QTableWidgetItem(QString::number(c.score, 'f', 1));
            scoreItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

            candidatesTable->setItem(i, 0, new QTableWidgetItem(
                                               QString::fromStdString(c.specialist->getName())));
            candidatesTable->setItem(i, 1, new QTableWidgetItem(
                                               QString::fromStdString(c.specialist->getSpecialization())));
            candidatesTable->setItem(i, 2, ratingItem);
            candidatesTable->setItem(i, 3, new QTableWidgetItem(
                                               QString("Кабинет %1").arg(c.workplace->getCabinetNumber())));
            candidatesTable->setItem(i, 4, scoreItem);
        }

        fitColumnsToTable(candidatesTable, {190, 170, 105, 130, 145}, {3, 3, 1, 2, 1});

        if (!currentCandidates.empty()) {
            candidatesTable->selectRow(0);
            confirmBookingBtn->setEnabled(true);
            statusBar()->showMessage(
                QString("Найдено вариантов по цене до %1 BYN: %2")
                    .arg(budget, 0, 'f', 2)
                    .arg(currentCandidates.size()),
                4000);
        } else {
            confirmBookingBtn->setEnabled(false);
            QMessageBox::information(this, "Нет свободных окон",
                                     "На выбранное время и максимальную цену не найдено свободных мастеров или кабинетов.");
        }
    } catch (const std::exception& e) {
        confirmBookingBtn->setEnabled(false);
        QMessageBox::warning(this, "Ошибка поиска", e.what());
    }
}

void MainWindow::onConfirmBookingClicked() {
    if (currentRole != UserRole::ADMIN && currentRole != UserRole::CLIENT) {
        QMessageBox::warning(this, "Доступ запрещён", "Совершать запись могут только клиент и администратор.");
        return;
    }

    if (!serviceConfirmedForBudget || currentCandidates.empty()) {
        QMessageBox::information(this, "Подбор вариантов",
                                 "Сначала подтвердите процедуру, задайте максимальную цену, выберите вариант и нажмите «Подобрать свободные варианты».");
        return;
    }

    int row = candidatesTable->currentRow();
    if (row < 0 || row >= static_cast<int>(currentCandidates.size())) {
        row = 0;
    }

    int clientId = clientComboBox->currentData().toInt();
    int serviceId = selectedFinalServiceId();
    double budget = budgetSpinBox->value();
    int bonusesToSpend = bonusSpinBox->value();

    try {
        auto client = manager->getClient(clientId);
        if (client && bonusesToSpend > client->getBonusPoints()) {
            bonusesToSpend = std::max(0, client->getBonusPoints());
        }

        auto appt = manager->bookAppointment(
            clientId, serviceId, currentCandidates[row], budget);

        if (bonusesToSpend > 0 && client) {
            if (!appt->applyBonusPoints(bonusesToSpend)) {
                throw InvalidDataException("Бонусы превышают стоимость услуги");
            }
            client->spendBonusPoints(bonusesToSpend);
        }

        if (!commentLineEdit->text().trimmed().isEmpty()) {
            appt->setComment(commentLineEdit->text().trimmed().toStdString());
        }

        commentLineEdit->clear();
        bonusSpinBox->setValue(0);

        refreshAllViews();
        QMessageBox::information(this, "Запись создана",
                                 QString("Запись №%1 успешно оформлена!\nИтоговая стоимость: %2 BYN")
                                     .arg(appt->getId())
                                     .arg(appt->calculateFinalCost(), 0, 'f', 2));
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка бронирования", e.what());
    }
}

int MainWindow::selectedAppointmentId() const {
    return selectedRowId(appointmentsTable);
}

void MainWindow::onConfirmAppointmentClicked() {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Подтверждать записи может только администратор.");
        return;
    }

    int id = selectedAppointmentId();
    if (id <= 0) {
        QMessageBox::information(this, "Выбор записи", "Выберите запись в таблице.");
        return;
    }

    try {
        if (manager->confirmAppointment(id)) {
            refreshAllViews();
            statusBar()->showMessage(QString("Запись №%1 подтверждена").arg(id), 4000);
        } else {
            QMessageBox::warning(this, "Невозможно", "Подтвердить можно только запись в статусе «Ожидает».");
        }
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка", e.what());
    }
}

void MainWindow::onCompleteAppointmentClicked() {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Завершать записи может только администратор.");
        return;
    }

    int id = selectedAppointmentId();
    if (id <= 0) {
        QMessageBox::information(this, "Выбор записи", "Выберите запись в таблице.");
        return;
    }

    try {
        auto appt = manager->getAppointment(id);
        const double finalCost = appt ? appt->calculateFinalCost() : 0.0;
        const int targetClientId = (appt && appt->getClient()) ? appt->getClient()->getId() : -1;

        if (manager->completeAppointment(id)) {
            int earned = 0;
            if (finalCost > 0.0) {
                earned = std::max(1, static_cast<int>(std::floor(finalCost * 0.05 + 1e-9)));
                if (targetClientId > 0) {
                    if (auto client = manager->getClient(targetClientId)) {
                        client->addBonusPoints(earned);
                    }
                } else if (appt && appt->getClient()) {
                    appt->getClient()->addBonusPoints(earned);
                }
            }

            refreshAllViews();
            statusBar()->showMessage(
                earned > 0
                    ? QString("Запись №%1 завершена, начислено бонусов: +%2").arg(id).arg(earned)
                    : QString("Запись №%1 завершена").arg(id),
                4000);
        } else {
            QMessageBox::warning(this, "Невозможно",
                                 "Завершить можно только предварительно подтверждённую запись.");
        }
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка", e.what());
    }
}

void MainWindow::onCancelAppointmentClicked() {
    if (currentRole != UserRole::ADMIN && currentRole != UserRole::CLIENT) {
        QMessageBox::warning(this, "Доступ запрещён", "Отменять записи могут только клиент и администратор.");
        return;
    }

    int id = selectedAppointmentId();
    if (id <= 0) {
        QMessageBox::information(this, "Выбор записи", "Выберите запись в таблице.");
        return;
    }

    try {
        auto appt = manager->getAppointment(id);
        if (currentRole == UserRole::CLIENT && currentClientId > 0 && appt && appt->getClient() &&
            appt->getClient()->getId() != currentClientId) {
            QMessageBox::warning(this, "Доступ запрещён", "Клиент может отменять только свои записи.");
            return;
        }

        if (manager->cancelAppointment(id)) {
            refreshAllViews();
            statusBar()->showMessage(QString("Запись №%1 отменена, время освобождено").arg(id), 4000);
        } else {
            QMessageBox::warning(this, "Невозможно", "Эта запись уже завершена или отменена.");
        }
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка", e.what());
    }
}