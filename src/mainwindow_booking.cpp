#include "mainwindow.h"
#include "mainwindow_helpers.h"
#include "exceptions.h"
#include "schedule.h"

#include <QDate>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFont>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QTime>
#include <QWidget>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <memory>
#include <set>
#include <vector>

using namespace salon_ui;

namespace {

int workplaceCapacity(const std::shared_ptr<Workplace>& wp) {
    if (!wp) return 0;
    return std::max(1, wp->getMaxSpecialists());
}

int occupiedSlotsInWorkplace(const std::shared_ptr<Workplace>& wp,
                             const SalonManager *manager,
                             qint64 startSec,
                             qint64 endSec) {
    if (!wp) return 0;

    int count = 0;
    if (manager) {
        const std::time_t s = static_cast<std::time_t>(startSec);
        const std::time_t e = static_cast<std::time_t>(endSec);
        for (const auto& appt : manager->getData().appointments) {
            if (!appt || appt->getStatus() == Status::CANCELLED) continue;
            if (!appt->getWorkplace() || appt->getWorkplace()->getId() != wp->getId()) continue;

            const qint64 aStart = static_cast<qint64>(appt->getDateTime());
            const int durMin = appt->getService() ? std::max(1, appt->getService()->getDuration()) : 30;
            const qint64 aEnd = aStart + static_cast<qint64>(durMin) * 60;

            if (aStart < static_cast<qint64>(e) && aEnd > static_cast<qint64>(s)) {
                ++count;
            }
        }
    }

    if (count == 0 && wp->isOccupied(static_cast<std::time_t>(startSec),
                                     static_cast<std::time_t>(endSec))) {
        return workplaceCapacity(wp);
    }

    return count;
}

bool hasCapacityInMatchingWorkplace(const SalonManager *manager,
                                    const std::shared_ptr<Specialist>& spec,
                                    qint64 startSec,
                                    qint64 endSec) {
    if (!manager || !spec) return false;

    for (const auto& wp : manager->getData().workplaces) {
        if (!wp || !wp->matchesSpecialization(spec->getSpecialization())) {
            continue;
        }
        const int cap = workplaceCapacity(wp);
        const int busy = occupiedSlotsInWorkplace(wp, manager, startSec, endSec);
        if (busy < cap) {
            return true;
        }
    }

    return false;
}

std::vector<std::shared_ptr<Service>> servicesInCategory(const SalonManager *manager,
                                                         const QString& category) {
    std::vector<std::shared_ptr<Service>> res;
    if (!manager) return res;
    const QString cleanCat = category.trimmed();
    if (cleanCat.isEmpty()) return res;

    for (const auto& s : manager->getData().services) {
        if (!s) continue;
        if (QString::fromStdString(s->getCategory()).trimmed().compare(cleanCat, Qt::CaseInsensitive) == 0) {
            res.push_back(s);
        }
    }
    return res;
}

}

void MainWindow::resetBookingSecondStage() {
    categoryConfirmedForBudget = false;
    currentCandidates.clear();
    if (candidatesTable) {
        candidatesTable->setRowCount(0);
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
}

void MainWindow::onUpdateServiceOptionsByBudget() {
    if (!serviceOptionComboBox) return;

    currentCandidates.clear();
    candidatesTable->setRowCount(0);

    const int prevOptionId = serviceOptionComboBox->currentData().toInt();
    const bool oldBlock = serviceOptionComboBox->blockSignals(true);
    serviceOptionComboBox->clear();

    if (!categoryConfirmedForBudget || !budgetSpinBox || !categoryComboBox) {
        serviceOptionComboBox->setEnabled(false);
        if (findCandidatesBtn) findCandidatesBtn->setEnabled(false);
        serviceOptionComboBox->blockSignals(oldBlock);
        return;
    }

    const QString chosenCategory = categoryComboBox->currentData().toString().trimmed();
    const double maxBudget = budgetSpinBox->value();

    if (chosenCategory.isEmpty()) {
        serviceOptionComboBox->setEnabled(false);
        if (findCandidatesBtn) findCandidatesBtn->setEnabled(false);
        serviceOptionComboBox->blockSignals(oldBlock);
        return;
    }

    const auto inCat = servicesInCategory(manager, chosenCategory);
    std::vector<std::shared_ptr<Service>> matchingOptions;
    for (const auto& s : inCat) {
        if (s && s->getPrice() <= maxBudget + 1e-9) {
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
}

int MainWindow::selectedFinalServiceId() const {
    if (serviceOptionComboBox && serviceOptionComboBox->isEnabled() &&
        serviceOptionComboBox->currentIndex() >= 0) {
        const int optId = serviceOptionComboBox->currentData().toInt();
        if (optId > 0) {
            return optId;
        }
    }
    return -1;
}

void MainWindow::onCategorySelectionChanged() {
    if (currentRole != UserRole::ADMIN && currentRole != UserRole::CLIENT) {
        resetBookingSecondStage();
        populateAvailableTimeSlots(false);
        return;
    }

    const QString chosenCategory = categoryComboBox ? categoryComboBox->currentData().toString().trimmed() : QString();
    const auto inCat = servicesInCategory(manager, chosenCategory);
    if (chosenCategory.isEmpty() || inCat.empty()) {
        resetBookingSecondStage();
        populateAvailableTimeSlots(false);
        return;
    }

    categoryConfirmedForBudget = true;

    double maxSrvPrice = 0.0;
    for (const auto& s : inCat) {
        if (s) {
            maxSrvPrice = std::max(maxSrvPrice, s->getPrice());
        }
    }

    const bool oldBlock = budgetSpinBox->blockSignals(true);
    budgetSpinBox->setMinimum(0.0);
    if (budgetSpinBox->maximum() < maxSrvPrice) {
        budgetSpinBox->setMaximum(maxSrvPrice);
    }
    budgetSpinBox->setValue(maxSrvPrice);
    budgetSpinBox->blockSignals(oldBlock);

    budgetSpinBox->setEnabled(true);
    onUpdateServiceOptionsByBudget();
    populateAvailableTimeSlots(false);
}

void MainWindow::updateAppointmentsTable() {
    if (!appointmentsTable) return;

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

    appointmentsTable->setRowCount(0);
    appointmentsTable->setRowCount(static_cast<int>(visibleAppts.size()));

    for (int i = 0; i < static_cast<int>(visibleAppts.size()); ++i) {
        const auto& a = visibleAppts[i];
        const int apptId = a->getId();

        auto *idItem = new QTableWidgetItem(QString::number(apptId));
        idItem->setData(Qt::UserRole, apptId);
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

        auto *actionsWidget = new QWidget(appointmentsTable);
        auto *actionsLayout = new QHBoxLayout(actionsWidget);
        actionsLayout->setContentsMargins(2, 2, 2, 2);
        actionsLayout->setSpacing(4);

        const Status st = a->getStatus();

        if (currentRole == UserRole::ADMIN) {
            if (st == Status::PENDING) {
                auto *btnConfirm = new QPushButton("Подтвердить", actionsWidget);
                btnConfirm->setObjectName("primaryBtn");
                btnConfirm->setCursor(Qt::PointingHandCursor);
                connect(btnConfirm, &QPushButton::clicked, this, [this, apptId]() {
                    onConfirmAppointmentById(apptId);
                });
                actionsLayout->addWidget(btnConfirm);
            }
            if (st == Status::CONFIRMED) {
                auto *btnComplete = new QPushButton("Завершить", actionsWidget);
                btnComplete->setObjectName("successBtn");
                btnComplete->setCursor(Qt::PointingHandCursor);
                connect(btnComplete, &QPushButton::clicked, this, [this, apptId]() {
                    onCompleteAppointmentById(apptId);
                });
                actionsLayout->addWidget(btnComplete);
            }
            if (st != Status::COMPLETED && st != Status::CANCELLED) {
                auto *btnCancel = new QPushButton("Отменить", actionsWidget);
                btnCancel->setObjectName("dangerBtn");
                btnCancel->setCursor(Qt::PointingHandCursor);
                connect(btnCancel, &QPushButton::clicked, this, [this, apptId]() {
                    onCancelAppointmentById(apptId);
                });
                actionsLayout->addWidget(btnCancel);
            }
        } else if (currentRole == UserRole::CLIENT) {
            if (st != Status::COMPLETED && st != Status::CANCELLED) {
                auto *btnCancel = new QPushButton("Отменить", actionsWidget);
                btnCancel->setObjectName("dangerBtn");
                btnCancel->setCursor(Qt::PointingHandCursor);
                connect(btnCancel, &QPushButton::clicked, this, [this, apptId]() {
                    onCancelAppointmentById(apptId);
                });
                actionsLayout->addWidget(btnCancel);
            }
        }

        actionsLayout->addStretch();
        appointmentsTable->setCellWidget(i, 7, actionsWidget);
    }

    fitColumnsToTable(appointmentsTable, {42, 115, 120, 130, 120, 72, 135, 165}, {1, 2, 2, 2, 2, 1, 2, 2});
}

void MainWindow::updateBookingCategories() {
    if (!clientComboBox || !categoryComboBox) return;

    int prevClientId = (currentRole == UserRole::CLIENT && currentClientId > 0)
                           ? currentClientId
                           : clientComboBox->currentData().toInt();
    const QString prevCategory = categoryComboBox->currentData().toString();

    const bool oldClientBlock = clientComboBox->blockSignals(true);
    clientComboBox->clear();
    for (const auto& c : manager->getData().clients) {
        if (c) {
            clientComboBox->addItem(QString::fromStdString(c->getName()), c->getId());
        }
    }
    int cIdx = clientComboBox->findData(prevClientId);
    if (cIdx >= 0) clientComboBox->setCurrentIndex(cIdx);
    clientComboBox->blockSignals(oldClientBlock);

    const QStringList categories = allSpecialistCreatedCategories();
    const bool oldCatBlock = categoryComboBox->blockSignals(true);
    categoryComboBox->clear();
    for (const QString& cat : categories) {
        categoryComboBox->addItem(cat, cat);
    }
    int catIdx = -1;
    if (!prevCategory.isEmpty()) {
        for (int i = 0; i < categoryComboBox->count(); ++i) {
            if (categoryComboBox->itemData(i).toString().compare(prevCategory, Qt::CaseInsensitive) == 0) {
                catIdx = i;
                break;
            }
        }
    }
    if (catIdx >= 0) {
        categoryComboBox->setCurrentIndex(catIdx);
    } else if (categoryComboBox->count() > 0) {
        categoryComboBox->setCurrentIndex(0);
    }
    categoryComboBox->blockSignals(oldCatBlock);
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
    const qint64 durationSec = static_cast<qint64>(std::max(1, service->getDuration())) * 60;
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

                if (hasCapacityInMatchingWorkplace(manager, spec, startCandidate, endCandidate)) {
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

    if (!categoryConfirmedForBudget) {
        QMessageBox::information(this, "Выбор категории",
                                 "Выберите категорию услуг из списка.");
        return;
    }

    const int serviceId = selectedFinalServiceId();
    if (clientComboBox->count() == 0 || serviceId <= 0) {
        QMessageBox::warning(this, "Внимание", "Добавьте хотя бы одного клиента и выберите вариант процедуры по бюджету.");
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
        candidatesTable->setRowCount(0);
        candidatesTable->setRowCount(static_cast<int>(currentCandidates.size()));

        for (int i = 0; i < static_cast<int>(currentCandidates.size()); ++i) {
            const auto& c = currentCandidates[i];
            if (!c.specialist || !c.workplace) continue;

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

            auto *actionsWidget = new QWidget(candidatesTable);
            auto *actionsLayout = new QHBoxLayout(actionsWidget);
            actionsLayout->setContentsMargins(4, 2, 4, 2);
            actionsLayout->setSpacing(6);

            auto *btnBook = new QPushButton("Забронировать", actionsWidget);
            btnBook->setObjectName("successBtn");
            btnBook->setCursor(Qt::PointingHandCursor);
            const int targetRow = i;
            connect(btnBook, &QPushButton::clicked, this, [this, targetRow]() {
                onBookCandidateAtRow(targetRow);
            });

            actionsLayout->addWidget(btnBook);
            actionsLayout->addStretch();
            candidatesTable->setCellWidget(i, 5, actionsWidget);
        }

        fitColumnsToTable(candidatesTable, {140, 130, 80, 95, 100, 130}, {2, 2, 1, 1, 1, 2});

        if (!currentCandidates.empty()) {
            candidatesTable->selectRow(0);
            statusBar()->showMessage(
                QString("Найдено вариантов по цене до %1 BYN: %2")
                    .arg(budget, 0, 'f', 2)
                    .arg(currentCandidates.size()),
                4000);
        } else {
            QMessageBox::information(this, "Нет свободных окон",
                                     "На выбранное время и максимальную цену не найдено свободных мастеров или кабинетов.");
        }
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка поиска", QString::fromUtf8(e.what()));
    }
}

void MainWindow::onBookCandidateAtRow(int row) {
    if (currentRole != UserRole::ADMIN && currentRole != UserRole::CLIENT) {
        QMessageBox::warning(this, "Доступ запрещён", "Совершать запись могут только клиент и администратор.");
        return;
    }

    if (!categoryConfirmedForBudget || row < 0 || row >= static_cast<int>(currentCandidates.size())) {
        QMessageBox::information(this, "Подбор вариантов",
                                 "Выберите категорию, задайте максимальную цену, выберите вариант процедуры и нажмите «Подобрать свободные варианты».");
        return;
    }

    const BookingCandidate chosenCandidate = currentCandidates[row];
    if (!chosenCandidate.specialist || !chosenCandidate.workplace) {
        QMessageBox::warning(this, "Ошибка", "Некорректные данные выбранного варианта.");
        return;
    }

    const int clientId = clientComboBox->currentData().toInt();
    const int serviceId = selectedFinalServiceId();
    const double budget = budgetSpinBox->value();

    auto client = manager->getClient(clientId);
    auto service = manager->getService(serviceId);
    if (!client || !service) {
        QMessageBox::warning(this, "Ошибка", "Не выбран клиент или вариант услуги.");
        return;
    }

    int maxBonuses = std::max(0, client->getBonusPoints());
    const int serviceCostInt = std::max(0, static_cast<int>(std::floor(service->getPrice() + 1e-9)));
    maxBonuses = std::min(maxBonuses, serviceCostInt);

    QDialog dlg(this);
    dlg.setWindowTitle("Оформление записи — Бонусы и комментарий");
    dlg.setModal(true);
    QFormLayout form(&dlg);
    configureModalDialog(dlg, 460, 260);

    auto *masterInfoLabel = new QLabel(
        QString("%1 (Каб. %2)")
            .arg(QString::fromStdString(chosenCandidate.specialist->getName()))
            .arg(chosenCandidate.workplace->getCabinetNumber()),
        &dlg);

    auto *priceInfoLabel = new QLabel(
        QString("%1 BYN (доступно бонусов: %2)")
            .arg(service->getPrice(), 0, 'f', 2)
            .arg(client->getBonusPoints()),
        &dlg);

    auto *dlgBonusSpin = new QSpinBox(&dlg);
    dlgBonusSpin->setRange(0, maxBonuses);
    dlgBonusSpin->setValue(0);
    dlgBonusSpin->setSuffix(" б.");
    dlgBonusSpin->setEnabled(maxBonuses > 0);

    auto *dlgCommentEdit = new QLineEdit(&dlg);
    dlgCommentEdit->setPlaceholderText("Пожелания клиента (необязательно)...");

    form.addRow("Мастер и кабинет:", masterInfoLabel);
    form.addRow("Стоимость:", priceInfoLabel);
    form.addRow("Списать бонусы:", dlgBonusSpin);
    form.addRow("Комментарий:", dlgCommentEdit);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    if (auto *okBtn = buttons.button(QDialogButtonBox::Ok)) {
        okBtn->setText("Забронировать");
        okBtn->setObjectName("primaryBtn");
    }
    form.addRow(&buttons);

    connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);

    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    int bonusesToSpend = dlgBonusSpin->value();
    const QString commentText = dlgCommentEdit->text().trimmed();

    try {
        if (bonusesToSpend > client->getBonusPoints()) {
            bonusesToSpend = std::max(0, client->getBonusPoints());
        }

        auto appt = manager->bookAppointment(
            clientId, serviceId, chosenCandidate, budget);

        if (bonusesToSpend > 0) {
            if (!appt->applyBonusPoints(bonusesToSpend)) {
                throw InvalidDataException("Бонусы превышают стоимость услуги");
            }
            client->spendBonusPoints(bonusesToSpend);
        }

        if (!commentText.isEmpty()) {
            appt->setComment(commentText.toStdString());
        }

        saveAutoSave();
        refreshAllViews();
        QMessageBox::information(this, "Запись создана",
                                 QString("Запись №%1 успешно оформлена!\nИтоговая стоимость: %2 BYN")
                                     .arg(appt->getId())
                                     .arg(appt->calculateFinalCost(), 0, 'f', 2));
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка бронирования", QString::fromUtf8(e.what()));
    }
}

void MainWindow::onConfirmAppointmentById(int appointmentId) {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Подтверждать записи может только администратор.");
        return;
    }

    if (appointmentId <= 0) {
        return;
    }

    try {
        if (manager->confirmAppointment(appointmentId)) {
            saveAutoSave();
            refreshAllViews();
            statusBar()->showMessage(QString("Запись №%1 подтверждена").arg(appointmentId), 4000);
        } else {
            QMessageBox::warning(this, "Невозможно", "Подтвердить можно только запись в статусе «Ожидает».");
        }
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(e.what()));
    }
}

void MainWindow::onCompleteAppointmentById(int appointmentId) {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Завершать записи может только администратор.");
        return;
    }

    if (appointmentId <= 0) {
        return;
    }

    try {
        auto appt = manager->getAppointment(appointmentId);
        if (!appt) {
            QMessageBox::warning(this, "Ошибка", "Запись не найдена.");
            return;
        }
        if (appt->getStatus() != Status::CONFIRMED) {
            QMessageBox::warning(this, "Невозможно",
                                 "Завершить можно только предварительно подтверждённую запись.");
            return;
        }

        int ratingScore = 5;
        QDialog rateDlg(this);
        rateDlg.setWindowTitle("Оценка работы мастера");
        rateDlg.setModal(true);
        QFormLayout form(&rateDlg);
        configureModalDialog(rateDlg, 420, 180);

        auto *specLabel = new QLabel(
            appt->getSpecialist() ? QString::fromStdString(appt->getSpecialist()->getName()) : QStringLiteral("Мастер"),
            &rateDlg);
        auto *rateSpin = new QSpinBox(&rateDlg);
        rateSpin->setRange(1, 5);
        rateSpin->setValue(5);
        rateSpin->setSuffix(" / 5");

        form.addRow("Мастер:", specLabel);
        form.addRow("Оценка клиента *:", rateSpin);

        QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &rateDlg);
        form.addRow(&buttons);
        connect(&buttons, &QDialogButtonBox::rejected, &rateDlg, &QDialog::reject);
        connect(&buttons, &QDialogButtonBox::accepted, &rateDlg, [&]() {
            ratingScore = rateSpin->value();
            rateDlg.accept();
        });

        if (rateDlg.exec() != QDialog::Accepted) {
            return;
        }

        const double finalCost = appt->calculateFinalCost();
        const int targetClientId = appt->getClient() ? appt->getClient()->getId() : -1;
        const int targetSpecId = appt->getSpecialist() ? appt->getSpecialist()->getId() : -1;

        if (manager->completeAppointment(appointmentId)) {
            if (targetSpecId > 0) {
                if (auto spec = manager->getSpecialist(targetSpecId)) {
                    spec->updateRating(ratingScore);
                }
            } else if (appt->getSpecialist()) {
                appt->getSpecialist()->updateRating(ratingScore);
            }

            int earned = 0;
            if (finalCost > 0.0) {
                earned = std::max(1, static_cast<int>(std::floor(finalCost * 0.05 + 1e-9)));
                if (targetClientId > 0) {
                    if (auto client = manager->getClient(targetClientId)) {
                        client->addBonusPoints(earned);
                    }
                } else if (appt->getClient()) {
                    appt->getClient()->addBonusPoints(earned);
                }
            }

            saveAutoSave();
            refreshAllViews();
            statusBar()->showMessage(
                earned > 0
                    ? QString("Запись №%1 завершена, оценка %2/5, бонусов: +%3").arg(appointmentId).arg(ratingScore).arg(earned)
                    : QString("Запись №%1 завершена, оценка %2/5").arg(appointmentId).arg(ratingScore),
                4000);
        }
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(e.what()));
    }
}

void MainWindow::onCancelAppointmentById(int appointmentId) {
    if (currentRole != UserRole::ADMIN && currentRole != UserRole::CLIENT) {
        QMessageBox::warning(this, "Доступ запрещён", "Отменять записи могут только клиент и администратор.");
        return;
    }

    if (appointmentId <= 0) {
        return;
    }

    try {
        auto appt = manager->getAppointment(appointmentId);
        if (currentRole == UserRole::CLIENT && currentClientId > 0 && appt && appt->getClient() &&
            appt->getClient()->getId() != currentClientId) {
            QMessageBox::warning(this, "Доступ запрещён", "Клиент может отменять только свои записи.");
            return;
        }

        if (manager->cancelAppointment(appointmentId)) {
            saveAutoSave();
            refreshAllViews();
            statusBar()->showMessage(QString("Запись №%1 отменена, время освобождено").arg(appointmentId), 4000);
        } else {
            QMessageBox::warning(this, "Невозможно", "Эта запись уже завершена или отменена.");
        }
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка", QString::fromUtf8(e.what()));
    }
}