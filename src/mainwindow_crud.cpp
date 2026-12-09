#include "mainwindow.h"
#include "mainwindow_helpers.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QWidget>
#include <QtGlobal>
#include <algorithm>
#include <exception>
#include <functional>
#include <memory>

using namespace salon_ui;

namespace {

bool runWorkplaceDialog(
    QWidget *parent,
    const QString& title,
    int initialCab,
    const QString& initialType,
    const QString& initialSpec,
    int initialMaxSpecs,
    const std::function<bool(int cab, const QString& type, const QString& spec, int maxSpecs, QDialog& dlg)>& onSubmit)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(title);
    QFormLayout form(&dlg);
    configureModalDialog(dlg, 450, 260);

    QSpinBox cabSpin(&dlg);
    cabSpin.setRange(1, 999);
    cabSpin.setValue(initialCab);

    QLineEdit typeEdit(initialType, &dlg);
    QLineEdit specEdit(initialSpec, &dlg);
    specEdit.setPlaceholderText("Оставьте пустым для универсального");

    QSpinBox maxSpecSpin(&dlg);
    maxSpecSpin.setRange(1, 20);
    maxSpecSpin.setValue(initialMaxSpecs);

    form.addRow("Номер кабинета *:", &cabSpin);
    form.addRow("Тип помещения *:", &typeEdit);
    form.addRow("Специализация:", &specEdit);
    form.addRow("Макс. мастеров *:", &maxSpecSpin);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&buttons);
    QObject::connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    QObject::connect(&buttons, &QDialogButtonBox::accepted, &dlg, [&]() {
        const int cab = cabSpin.value();
        const QString type = typeEdit.text().trimmed();
        const QString spec = specEdit.text().trimmed();
        const int maxSpecs = maxSpecSpin.value();

        if (type.isEmpty()) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Укажите тип помещения.");
            return;
        }

        if (onSubmit(cab, type, spec, maxSpecs, dlg)) {
            dlg.accept();
        }
    });

    return dlg.exec() == QDialog::Accepted;
}

bool findCategorySpecialization(const SalonManager *manager, const QString& category, QString& outSpec) {
    if (!manager) return false;
    for (const auto& s : manager->getData().specialists) {
        if (!s) continue;
        for (const auto& c : s->getCategories()) {
            if (QString::fromStdString(c).trimmed().compare(category, Qt::CaseInsensitive) == 0) {
                if (outSpec.isEmpty()) {
                    outSpec = QString::fromStdString(s->getSpecialization()).trimmed();
                }
                return true;
            }
        }
    }
    return false;
}

void ensureSpecialistServiceAndCategory(const SalonManager *manager,
                                        int specialistId,
                                        const QString& category,
                                        const std::shared_ptr<Service>& service) {
    if (!manager || specialistId <= 0) return;
    auto spec = manager->getSpecialist(specialistId);
    if (!spec) return;
    spec->addCategory(category.toStdString());
    if (service) {
        spec->addService(service);
    }
}

} // namespace

void MainWindow::updateClientsTable() {
    if (!clientsTable) return;

    const auto& clients = manager->getData().clients;
    clientsTable->setRowCount(0);
    clientsTable->setRowCount(static_cast<int>(clients.size()));

    for (int i = 0; i < static_cast<int>(clients.size()); ++i) {
        const auto& c = clients[i];
        if (!c) continue;
        const int clientId = c->getId();

        auto *idItem = new QTableWidgetItem(QString::number(clientId));
        idItem->setData(Qt::UserRole, clientId);
        idItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        auto *nameItem = new QTableWidgetItem(QString::fromStdString(c->getName()));
        nameItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        auto *phoneItem = new QTableWidgetItem(QString::fromStdString(c->getPhone()));
        phoneItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        auto *emailItem = new QTableWidgetItem(QString::fromStdString(c->getEmail()));
        emailItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        auto *bonusItem = new QTableWidgetItem(QString::number(c->getBonusPoints()));
        bonusItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        auto *visitsItem = new QTableWidgetItem(QString::number(c->getVisitHistory().size()));
        visitsItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        clientsTable->setItem(i, 0, idItem);
        clientsTable->setItem(i, 1, nameItem);
        clientsTable->setItem(i, 2, phoneItem);
        clientsTable->setItem(i, 3, emailItem);
        clientsTable->setItem(i, 4, bonusItem);
        clientsTable->setItem(i, 5, visitsItem);

        auto *actionsWidget = new QWidget(clientsTable);
        auto *actionsLayout = new QHBoxLayout(actionsWidget);
        actionsLayout->setContentsMargins(4, 2, 4, 2);
        actionsLayout->setSpacing(6);

        if (currentRole == UserRole::ADMIN) {
            auto *btnEdit = new QPushButton("Редактировать", actionsWidget);
            btnEdit->setObjectName("primaryBtn");
            btnEdit->setCursor(Qt::PointingHandCursor);
            connect(btnEdit, &QPushButton::clicked, this, [this, clientId]() {
                onEditClientById(clientId);
            });

            auto *btnDelete = new QPushButton("Удалить", actionsWidget);
            btnDelete->setObjectName("dangerBtn");
            btnDelete->setCursor(Qt::PointingHandCursor);
            connect(btnDelete, &QPushButton::clicked, this, [this, clientId]() {
                onDeleteClientById(clientId);
            });

            actionsLayout->addWidget(btnEdit);
            actionsLayout->addWidget(btnDelete);
        }

        actionsLayout->addStretch();
        clientsTable->setCellWidget(i, 6, actionsWidget);
    }

    fitColumnsToTable(clientsTable, {55, 190, 165, 200, 90, 110, 210}, {0, 3, 2, 3, 1, 1, 2});
}

void MainWindow::onAddClientClicked() {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Добавлять клиентов может только администратор.");
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle("Новый клиент");
    QFormLayout form(&dlg);
    configureModalDialog(dlg, 430, 220);

    QLineEdit nameEdit, phoneEdit, emailEdit;
    phoneEdit.setPlaceholderText("+375 (29) 000-00-00");
    emailEdit.setPlaceholderText("client@example.by");

    form.addRow("ФИО *:", &nameEdit);
    form.addRow("Телефон *:", &phoneEdit);
    form.addRow("Email:", &emailEdit);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &dlg, [&]() {
        const QString name = nameEdit.text().trimmed();
        const QString phone = phoneEdit.text().trimmed();
        const QString email = emailEdit.text().trimmed().isEmpty() ? "no@email.by" : emailEdit.text().trimmed();

        if (name.isEmpty()) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Укажите ФИО клиента.");
            return;
        }
        if (!isValidPhone(phone)) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Телефон должен быть в формате +375 (29|44|25) 000-00-00.");
            return;
        }
        if (!isValidEmail(email)) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Email должен быть в формате client@example.by.");
            return;
        }

        try {
            manager->addClient(name, phone, email);
            dlg.accept();
        } catch (const std::exception& e) {
            QMessageBox::warning(&dlg, "Ошибка добавления клиента", QString::fromUtf8(e.what()));
        }
    });

    if (dlg.exec() != QDialog::Accepted) return;

    refreshAllViews();
    statusBar()->showMessage("Клиент успешно добавлен", 4000);
}

void MainWindow::onEditClientById(int clientId) {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Редактировать клиентов может только администратор.");
        return;
    }

    if (clientId <= 0) {
        return;
    }

    auto client = manager->getClient(clientId);
    if (!client) {
        QMessageBox::warning(this, "Ошибка", "Клиент не найден.");
        return;
    }

    const QString origName = QString::fromStdString(client->getName());
    const QString origPhone = QString::fromStdString(client->getPhone());
    const QString origEmail = QString::fromStdString(client->getEmail());
    const int origBonus = client->getBonusPoints();

    QDialog dlg(this);
    dlg.setWindowTitle("Редактирование клиента");
    QFormLayout form(&dlg);
    configureModalDialog(dlg, 440, 260);

    QLineEdit nameEdit(origName, &dlg);
    QLineEdit phoneEdit(origPhone, &dlg);
    QLineEdit emailEdit(origEmail, &dlg);
    QSpinBox bonusSpin(&dlg);
    bonusSpin.setRange(0, 100000);
    bonusSpin.setValue(origBonus);

    form.addRow("ФИО *:", &nameEdit);
    form.addRow("Телефон *:", &phoneEdit);
    form.addRow("Email *:", &emailEdit);
    form.addRow("Бонусы:", &bonusSpin);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &dlg, [&]() {
        const QString name = nameEdit.text().trimmed();
        const QString phone = phoneEdit.text().trimmed();
        const QString email = emailEdit.text().trimmed();
        const int bonus = bonusSpin.value();

        if (name.isEmpty()) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Укажите ФИО клиента.");
            return;
        }
        if (!isValidPhone(phone)) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Телефон должен быть в формате +375 (29|44|25) 000-00-00.");
            return;
        }
        if (!isValidEmail(email)) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Email должен быть в формате client@example.by.");
            return;
        }

        const bool unchanged = (name == origName &&
                                phone == origPhone &&
                                email == origEmail &&
                                bonus == origBonus);

        bool updated = false;
        try {
            updated = manager->editClient(clientId, name, phone, email, bonus);
        } catch (const std::exception& e) {
            if (unchanged || isNoChangeOrSelfConflictMessage(QString::fromUtf8(e.what()))) {
                updated = true;
            } else {
                QMessageBox::warning(&dlg, "Ошибка сохранения", QString::fromUtf8(e.what()));
                return;
            }
        }

        if (!updated && !unchanged) {
            QMessageBox::warning(&dlg, "Ошибка", "Не удалось обновить клиента.");
            return;
        }

        for (auto& acc : registeredAccounts) {
            if (acc.role == UserRole::CLIENT && acc.linkedEntityId == clientId) {
                acc.fullName = name;
                acc.phone = phone;
            }
        }
        saveUsersToFile();
        dlg.accept();
    });

    if (dlg.exec() != QDialog::Accepted) return;

    refreshAllViews();
    statusBar()->showMessage(QString("Клиент №%1 обновлён").arg(clientId), 4000);
}

void MainWindow::onDeleteClientById(int clientId) {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Удалять клиентов может только администратор.");
        return;
    }

    if (clientId <= 0) {
        return;
    }

    if (QMessageBox::question(this, "Подтверждение удаления",
                              QString("Удалить клиента №%1?").arg(clientId)) != QMessageBox::Yes) {
        return;
    }

    if (!manager->deleteClient(clientId)) {
        QMessageBox::warning(this, "Ошибка", "Клиент не найден.");
        return;
    }

    registeredAccounts.erase(
        std::remove_if(registeredAccounts.begin(), registeredAccounts.end(),
                       [clientId](const AuthAccount& acc) {
                           return acc.role == UserRole::CLIENT && acc.linkedEntityId == clientId;
                       }),
        registeredAccounts.end());
    saveUsersToFile();
    refreshAllViews();
    statusBar()->showMessage(QString("Клиент №%1 удалён").arg(clientId), 4000);
}

void MainWindow::updateSpecialistsTable() {
    if (!specialistsTable) return;

    const auto& specs = manager->getData().specialists;
    specialistsTable->setRowCount(0);
    specialistsTable->setRowCount(static_cast<int>(specs.size()));

    for (int i = 0; i < static_cast<int>(specs.size()); ++i) {
        const auto& s = specs[i];
        if (!s) continue;
        const int specId = s->getId();

        auto *idItem = new QTableWidgetItem(QString::number(specId));
        idItem->setData(Qt::UserRole, specId);
        idItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        auto *ratingItem = new QTableWidgetItem(QString::number(s->getRating(), 'f', 1));
        ratingItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        bool pendingApproval = false;
        for (const auto &acc : registeredAccounts) {
            if (acc.role == UserRole::SPECIALIST && acc.linkedEntityId == specId) {
                pendingApproval = !acc.isApproved;
                break;
            }
        }

        const QString statusText = pendingApproval
                                       ? QStringLiteral("Ожидает подтверждения")
                                       : (s->isActive() ? QStringLiteral("Активен") : QStringLiteral("Неактивен"));

        specialistsTable->setItem(i, 0, idItem);
        specialistsTable->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(s->getName())));
        specialistsTable->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(s->getSpecialization())));
        specialistsTable->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(s->getPhone())));
        specialistsTable->setItem(i, 4, ratingItem);
        specialistsTable->setItem(i, 5, new QTableWidgetItem(statusText));

        auto *actionsWidget = new QWidget(specialistsTable);
        auto *actionsLayout = new QHBoxLayout(actionsWidget);
        actionsLayout->setContentsMargins(4, 2, 4, 2);
        actionsLayout->setSpacing(6);

        if (currentRole == UserRole::ADMIN) {
            if (pendingApproval || !s->isActive()) {
                auto *btnApprove = new QPushButton("Подтвердить", actionsWidget);
                btnApprove->setObjectName("successBtn");
                btnApprove->setCursor(Qt::PointingHandCursor);
                connect(btnApprove, &QPushButton::clicked, this, [this, specId]() {
                    onApproveSpecialistById(specId);
                });
                actionsLayout->addWidget(btnApprove);
            }

            auto *btnEdit = new QPushButton("Редактировать", actionsWidget);
            btnEdit->setObjectName("primaryBtn");
            btnEdit->setCursor(Qt::PointingHandCursor);
            connect(btnEdit, &QPushButton::clicked, this, [this, specId]() {
                onEditSpecialistById(specId);
            });

            auto *btnDelete = new QPushButton("Удалить", actionsWidget);
            btnDelete->setObjectName("dangerBtn");
            btnDelete->setCursor(Qt::PointingHandCursor);
            connect(btnDelete, &QPushButton::clicked, this, [this, specId]() {
                onDeleteSpecialistById(specId);
            });

            actionsLayout->addWidget(btnEdit);
            actionsLayout->addWidget(btnDelete);
        }

        actionsLayout->addStretch();
        specialistsTable->setCellWidget(i, 6, actionsWidget);
    }

    fitColumnsToTable(specialistsTable, {55, 180, 160, 165, 90, 155, 270}, {0, 3, 3, 2, 1, 1, 3});
}

void MainWindow::onApproveSpecialistById(int specId) {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Подтверждать мастеров может только администратор.");
        return;
    }

    if (specId <= 0) {
        return;
    }

    auto spec = manager->getSpecialist(specId);
    if (!spec) {
        QMessageBox::warning(this, "Ошибка", "Мастер не найден.");
        return;
    }

    bool updatedAcc = false;
    for (auto &acc : registeredAccounts) {
        if (acc.role == UserRole::SPECIALIST && acc.linkedEntityId == specId) {
            acc.isApproved = true;
            updatedAcc = true;
        }
    }

    spec->setActive(true);
    if (updatedAcc) {
        saveUsersToFile();
    }
    manager->logAction(QString("Подтверждена регистрация мастера ID=%1").arg(specId));
    refreshAllViews();
    statusBar()->showMessage(QString("Регистрация мастера №%1 подтверждена").arg(specId), 4000);
}

void MainWindow::onAddSpecialistClicked() {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Добавлять мастеров может только администратор.");
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle("Новый мастер");
    QFormLayout form(&dlg);
    configureModalDialog(dlg, 450, 260);

    QLineEdit nameEdit, phoneEdit, emailEdit, specEdit;
    phoneEdit.setPlaceholderText("+375 (29) 000-00-00");
    emailEdit.setPlaceholderText("master@salon.by");
    specEdit.setPlaceholderText("Например: Парикмахер");

    form.addRow("ФИО *:", &nameEdit);
    form.addRow("Специализация *:", &specEdit);
    form.addRow("Телефон *:", &phoneEdit);
    form.addRow("Email *:", &emailEdit);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &dlg, [&]() {
        const QString name = nameEdit.text().trimmed();
        const QString spec = specEdit.text().trimmed();
        const QString phone = phoneEdit.text().trimmed();
        const QString email = emailEdit.text().trimmed();

        if (name.isEmpty()) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Укажите ФИО мастера.");
            return;
        }
        if (spec.isEmpty()) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Укажите специализацию мастера.");
            return;
        }
        if (!isValidPhone(phone)) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Телефон должен быть в формате +375 (29|44|25) 000-00-00.");
            return;
        }
        if (!isValidEmail(email)) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Email должен быть в формате master@salon.by.");
            return;
        }

        try {
            manager->addSpecialist(name, phone, email, spec);
            dlg.accept();
        } catch (const std::exception& e) {
            QMessageBox::warning(&dlg, "Ошибка добавления мастера", QString::fromUtf8(e.what()));
        }
    });

    if (dlg.exec() != QDialog::Accepted) return;

    refreshAllViews();
    statusBar()->showMessage("Мастер успешно добавлен", 4000);
}

void MainWindow::onEditSpecialistById(int specId) {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Редактировать мастеров может только администратор.");
        return;
    }

    if (specId <= 0) {
        return;
    }

    auto spec = manager->getSpecialist(specId);
    if (!spec) {
        QMessageBox::warning(this, "Ошибка", "Мастер не найден.");
        return;
    }

    const QString origName = QString::fromStdString(spec->getName());
    const QString origSpec = QString::fromStdString(spec->getSpecialization());
    const QString origPhone = QString::fromStdString(spec->getPhone());
    const QString origEmail = QString::fromStdString(spec->getEmail());
    const bool origActive = spec->isActive();

    QDialog dlg(this);
    dlg.setWindowTitle("Редактирование мастера");
    QFormLayout form(&dlg);
    configureModalDialog(dlg, 450, 290);

    QLineEdit nameEdit(origName, &dlg);
    QLineEdit specEdit(origSpec, &dlg);
    QLineEdit phoneEdit(origPhone, &dlg);
    QLineEdit emailEdit(origEmail, &dlg);
    QCheckBox activeCheck("Активен (подтверждён)", &dlg);
    activeCheck.setChecked(origActive);

    form.addRow("ФИО *:", &nameEdit);
    form.addRow("Специализация *:", &specEdit);
    form.addRow("Телефон *:", &phoneEdit);
    form.addRow("Email *:", &emailEdit);
    form.addRow("Статус:", &activeCheck);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &dlg, [&]() {
        const QString name = nameEdit.text().trimmed();
        const QString specialization = specEdit.text().trimmed();
        const QString phone = phoneEdit.text().trimmed();
        const QString email = emailEdit.text().trimmed();
        const bool active = activeCheck.isChecked();

        if (name.isEmpty()) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Укажите ФИО мастера.");
            return;
        }
        if (specialization.isEmpty()) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Укажите специализацию мастера.");
            return;
        }
        if (!isValidPhone(phone)) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Телефон должен быть в формате +375 (29|44|25) 000-00-00.");
            return;
        }
        if (!isValidEmail(email)) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Email должен быть в формате master@salon.by.");
            return;
        }

        const bool unchanged = (name == origName &&
                                specialization == origSpec &&
                                phone == origPhone &&
                                email == origEmail &&
                                active == origActive);

        bool updated = false;
        try {
            updated = manager->editSpecialist(specId, name, phone, email, specialization, active);
        } catch (const std::exception& e) {
            if (unchanged || isNoChangeOrSelfConflictMessage(QString::fromUtf8(e.what()))) {
                updated = true;
            } else {
                QMessageBox::warning(&dlg, "Ошибка сохранения", QString::fromUtf8(e.what()));
                return;
            }
        }

        if (!updated && !unchanged) {
            QMessageBox::warning(&dlg, "Ошибка", "Не удалось обновить мастера.");
            return;
        }

        for (auto& acc : registeredAccounts) {
            if (acc.role == UserRole::SPECIALIST && acc.linkedEntityId == specId) {
                acc.fullName = name;
                acc.phone = phone;
                acc.specialization = specialization;
                if (active) {
                    acc.isApproved = true;
                }
            }
        }
        saveUsersToFile();
        dlg.accept();
    });

    if (dlg.exec() != QDialog::Accepted) return;

    refreshAllViews();
    statusBar()->showMessage(QString("Мастер №%1 обновлён").arg(specId), 4000);
}

void MainWindow::onDeleteSpecialistById(int specId) {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Удалять мастеров может только администратор.");
        return;
    }

    if (specId <= 0) {
        return;
    }

    if (QMessageBox::question(this, "Подтверждение удаления",
                              QString("Удалить мастера №%1?").arg(specId)) != QMessageBox::Yes) {
        return;
    }

    if (!manager->deleteSpecialist(specId)) {
        QMessageBox::warning(this, "Ошибка", "Мастер не найден.");
        return;
    }

    registeredAccounts.erase(
        std::remove_if(registeredAccounts.begin(), registeredAccounts.end(),
                       [specId](const AuthAccount& acc) {
                           return acc.role == UserRole::SPECIALIST && acc.linkedEntityId == specId;
                       }),
        registeredAccounts.end());
    saveUsersToFile();
    refreshAllViews();
    statusBar()->showMessage(QString("Мастер №%1 удалён").arg(specId), 4000);
}

void MainWindow::updateServicesTable() {
    if (!servicesTable) return;

    const auto& services = manager->getData().services;
    servicesTable->setRowCount(0);
    servicesTable->setRowCount(static_cast<int>(services.size()));

    for (int i = 0; i < static_cast<int>(services.size()); ++i) {
        const auto& s = services[i];
        if (!s) continue;
        const int serviceId = s->getId();

        auto *idItem = new QTableWidgetItem(QString::number(serviceId));
        idItem->setData(Qt::UserRole, serviceId);
        idItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        auto *priceItem = new QTableWidgetItem(QString::number(s->getPrice(), 'f', 2));
        priceItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        auto *durItem = new QTableWidgetItem(QString::number(s->getDuration()));
        durItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        servicesTable->setItem(i, 0, idItem);
        servicesTable->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(s->getName())));
        servicesTable->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(s->getCategory())));
        servicesTable->setItem(i, 3, priceItem);
        servicesTable->setItem(i, 4, durItem);

        auto *actionsWidget = new QWidget(servicesTable);
        auto *actionsLayout = new QHBoxLayout(actionsWidget);
        actionsLayout->setContentsMargins(4, 2, 4, 2);
        actionsLayout->setSpacing(6);

        if (currentRole == UserRole::ADMIN || canSpecialistManageService(serviceId)) {
            auto *btnEdit = new QPushButton("Редактировать", actionsWidget);
            btnEdit->setObjectName("primaryBtn");
            btnEdit->setCursor(Qt::PointingHandCursor);
            connect(btnEdit, &QPushButton::clicked, this, [this, serviceId]() {
                onEditServiceById(serviceId);
            });

            auto *btnDelete = new QPushButton("Удалить", actionsWidget);
            btnDelete->setObjectName("dangerBtn");
            btnDelete->setCursor(Qt::PointingHandCursor);
            connect(btnDelete, &QPushButton::clicked, this, [this, serviceId]() {
                onDeleteServiceById(serviceId);
            });

            actionsLayout->addWidget(btnEdit);
            actionsLayout->addWidget(btnDelete);
        }

        actionsLayout->addStretch();
        servicesTable->setCellWidget(i, 5, actionsWidget);
    }

    fitColumnsToTable(servicesTable, {55, 220, 165, 120, 155, 210}, {0, 4, 3, 1, 1, 2});
}

void MainWindow::onAddCategoryClicked() {
    if (currentRole != UserRole::SPECIALIST || currentSpecialistId <= 0) {
        QMessageBox::warning(this, "Доступ запрещён", "Создавать категории услуг может только мастер.");
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle("Новая категория услуг");
    QFormLayout form(&dlg);
    configureModalDialog(dlg, 450, 170);

    QLineEdit catEdit(&dlg);
    catEdit.setPlaceholderText("Например: Парикмахерские услуги");
    form.addRow("Название категории *:", &catEdit);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &dlg, [&]() {
        const QString category = catEdit.text().trimmed();
        if (category.isEmpty()) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Укажите название категории.");
            return;
        }

        try {
            if (!manager->addSpecialistCategory(currentSpecialistId, category)) {
                QMessageBox::warning(&dlg, "Ошибка", "Не удалось добавить категорию.");
                return;
            }
            dlg.accept();
        } catch (const std::exception& e) {
            QMessageBox::warning(&dlg, "Ошибка", QString::fromUtf8(e.what()));
        }
    });

    if (dlg.exec() != QDialog::Accepted) return;

    saveAutoSave();
    refreshAllViews();
    statusBar()->showMessage("Категория создана", 4000);
}

void MainWindow::onAddServiceClicked() {
    if (currentRole != UserRole::ADMIN && currentRole != UserRole::SPECIALIST) {
        QMessageBox::warning(this, "Доступ запрещён", "Добавлять услуги могут только мастер и администратор.");
        return;
    }

    const QString masterSpecialization = currentMasterSpecialization();
    if (currentRole == UserRole::SPECIALIST && masterSpecialization.isEmpty()) {
        QMessageBox::warning(this, "Ошибка профиля", "У текущего мастера не указана специализация.");
        return;
    }

    const QStringList availableCategories = (currentRole == UserRole::SPECIALIST)
                                                ? currentMasterCategories()
                                                : allSpecialistCreatedCategories();

    if (currentRole == UserRole::SPECIALIST && availableCategories.isEmpty()) {
        QMessageBox::information(this, "Нет категорий",
                                 "Сначала создайте категорию услуг (например, «Парикмахерские услуги») через кнопку «+ Создать категорию».");
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle("Новая услуга");
    QFormLayout form(&dlg);
    configureModalDialog(dlg, 470, 260);

    QLineEdit nameEdit(&dlg);
    nameEdit.setPlaceholderText("Например: Мужская стрижка");

    QComboBox categoryCombo(&dlg);
    categoryCombo.setEditable(currentRole == UserRole::ADMIN);
    for (const QString& cat : availableCategories) {
        categoryCombo.addItem(cat);
    }

    QDoubleSpinBox priceSpin(&dlg);
    priceSpin.setRange(0.0, 10000.0);
    priceSpin.setValue(50.0);
    priceSpin.setSuffix(" BYN");

    QSpinBox durationSpin(&dlg);
    durationSpin.setRange(5, 480);
    durationSpin.setSingleStep(5);
    durationSpin.setValue(60);
    durationSpin.setSuffix(" мин");

    form.addRow("Название услуги *:", &nameEdit);
    form.addRow("Категория *:", &categoryCombo);
    form.addRow("Стоимость:", &priceSpin);
    form.addRow("Длительность:", &durationSpin);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &dlg, [&]() {
        const QString name = nameEdit.text().trimmed();
        const QString category = categoryCombo.currentText().trimmed();

        if (name.isEmpty()) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Укажите название услуги.");
            return;
        }
        if (category.isEmpty()) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Выберите или укажите категорию услуги.");
            return;
        }

        QString reqSpec = masterSpecialization;
        if (currentRole == UserRole::ADMIN) {
            if (!findCategorySpecialization(manager, category, reqSpec)) {
                QMessageBox::warning(&dlg, "Ошибка ввода",
                                     "Категория должна быть создана хотя бы одним мастером.");
                return;
            }
        }

        try {
            auto createdService = manager->addService(name, category, priceSpin.value(), durationSpin.value(), reqSpec);
            if (currentRole == UserRole::SPECIALIST) {
                ensureSpecialistServiceAndCategory(manager, currentSpecialistId, category, createdService);
            }
            dlg.accept();
        } catch (const std::exception& e) {
            QMessageBox::warning(&dlg, "Ошибка добавления услуги", QString::fromUtf8(e.what()));
        }
    });

    if (dlg.exec() != QDialog::Accepted) return;

    saveAutoSave();
    refreshAllViews();
    statusBar()->showMessage("Услуга успешно добавлена", 4000);
}

void MainWindow::onEditServiceById(int serviceId) {
    if (serviceId <= 0) {
        return;
    }

    if (currentRole != UserRole::ADMIN && !canSpecialistManageService(serviceId)) {
        QMessageBox::warning(this, "Доступ запрещён", "Мастер может редактировать только свои услуги.");
        return;
    }

    auto service = manager->getService(serviceId);
    if (!service) {
        QMessageBox::warning(this, "Ошибка", "Услуга не найдена.");
        return;
    }

    const QString masterSpecialization = currentMasterSpecialization();
    const QString origName = QString::fromStdString(service->getName());
    const QString origCategory = QString::fromStdString(service->getCategory());
    const QString origReqSpec = QString::fromStdString(service->getRequiredSpecialization());
    const double origPrice = service->getPrice();
    const int origDuration = service->getDuration();

    QStringList availableCategories = (currentRole == UserRole::SPECIALIST)
                                          ? currentMasterCategories()
                                          : allSpecialistCreatedCategories();
    if (!origCategory.trimmed().isEmpty()) {
        bool hasOrig = false;
        for (const auto& c : availableCategories) {
            if (c.compare(origCategory.trimmed(), Qt::CaseInsensitive) == 0) {
                hasOrig = true;
                break;
            }
        }
        if (!hasOrig) {
            availableCategories.prepend(origCategory.trimmed());
        }
    }

    QDialog dlg(this);
    dlg.setWindowTitle("Редактирование услуги");
    QFormLayout form(&dlg);
    configureModalDialog(dlg, 470, 260);

    QLineEdit nameEdit(origName, &dlg);
    QComboBox categoryCombo(&dlg);
    categoryCombo.setEditable(currentRole == UserRole::ADMIN);
    for (const QString& cat : availableCategories) {
        categoryCombo.addItem(cat);
    }
    int catIdx = categoryCombo.findText(origCategory, Qt::MatchFixedString);
    if (catIdx >= 0) categoryCombo.setCurrentIndex(catIdx);

    QDoubleSpinBox priceSpin(&dlg);
    priceSpin.setRange(0.0, 10000.0);
    priceSpin.setValue(origPrice);
    priceSpin.setSuffix(" BYN");

    QSpinBox durationSpin(&dlg);
    durationSpin.setRange(5, 480);
    durationSpin.setSingleStep(5);
    durationSpin.setValue(origDuration);
    durationSpin.setSuffix(" мин");

    form.addRow("Название услуги *:", &nameEdit);
    form.addRow("Категория *:", &categoryCombo);
    form.addRow("Стоимость:", &priceSpin);
    form.addRow("Длительность:", &durationSpin);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &dlg, [&]() {
        const QString name = nameEdit.text().trimmed();
        const QString category = categoryCombo.currentText().trimmed();
        const double price = priceSpin.value();
        const int duration = durationSpin.value();

        if (name.isEmpty()) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Укажите название услуги.");
            return;
        }
        if (category.isEmpty()) {
            QMessageBox::warning(&dlg, "Ошибка ввода", "Выберите или укажите категорию услуги.");
            return;
        }

        const bool unchanged = (name == origName &&
                                category == origCategory &&
                                qFuzzyCompare(price + 1.0, origPrice + 1.0) &&
                                duration == origDuration);

        const QString reqSpec = (currentRole == UserRole::SPECIALIST && !masterSpecialization.isEmpty())
                                    ? masterSpecialization
                                    : origReqSpec;
        const int ownerId = (currentRole == UserRole::SPECIALIST) ? currentSpecialistId : -1;
        bool updated = false;
        try {
            updated = manager->editService(serviceId, name, category, price, duration, ownerId, reqSpec);
        } catch (const std::exception& e) {
            if (unchanged || isNoChangeOrSelfConflictMessage(QString::fromUtf8(e.what()))) {
                updated = true;
            } else {
                QMessageBox::warning(&dlg, "Ошибка сохранения", QString::fromUtf8(e.what()));
                return;
            }
        }

        if (!updated && !unchanged) {
            QMessageBox::warning(&dlg, "Ошибка", "Не удалось обновить услугу.");
            return;
        }

        if (currentRole == UserRole::SPECIALIST) {
            ensureSpecialistServiceAndCategory(manager, currentSpecialistId, category, nullptr);
        }

        dlg.accept();
    });

    if (dlg.exec() != QDialog::Accepted) return;

    saveAutoSave();
    refreshAllViews();
    statusBar()->showMessage(QString("Услуга №%1 обновлена").arg(serviceId), 4000);
}

void MainWindow::onDeleteServiceById(int serviceId) {
    if (serviceId <= 0) {
        return;
    }

    if (currentRole != UserRole::ADMIN && !canSpecialistManageService(serviceId)) {
        QMessageBox::warning(this, "Доступ запрещён", "Мастер может удалять только свои услуги.");
        return;
    }

    if (QMessageBox::question(this, "Подтверждение удаления",
                              QString("Удалить услугу №%1?").arg(serviceId)) != QMessageBox::Yes) {
        return;
    }

    if (!manager->deleteService(serviceId)) {
        QMessageBox::warning(this, "Ошибка", "Услуга не найдена.");
        return;
    }

    saveAutoSave();
    refreshAllViews();
    statusBar()->showMessage(QString("Услуга №%1 удалена").arg(serviceId), 4000);
}

void MainWindow::updateWorkplacesTable() {
    if (!workplacesTable) return;

    const auto& workplaces = manager->getData().workplaces;
    workplacesTable->setRowCount(0);
    workplacesTable->setRowCount(static_cast<int>(workplaces.size()));

    for (int i = 0; i < static_cast<int>(workplaces.size()); ++i) {
        const auto& w = workplaces[i];
        if (!w) continue;
        const int wpId = w->getId();
        const int maxSpecs = std::max(1, w->getMaxSpecialists());

        auto *idItem = new QTableWidgetItem(QString::number(wpId));
        idItem->setData(Qt::UserRole, wpId);
        idItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        auto *cabItem = new QTableWidgetItem(QString::number(w->getCabinetNumber()));
        cabItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        auto *capItem = new QTableWidgetItem(QString::number(maxSpecs));
        capItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        auto *resItem = new QTableWidgetItem(QString::number(w->getReservations().size()));
        resItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        workplacesTable->setItem(i, 0, idItem);
        workplacesTable->setItem(i, 1, cabItem);
        workplacesTable->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(w->getType())));
        QString reqSpec = QString::fromStdString(w->getSpecializationRequired());
        workplacesTable->setItem(i, 3, new QTableWidgetItem(reqSpec.isEmpty() ? "Универсальный" : reqSpec));
        workplacesTable->setItem(i, 4, capItem);
        workplacesTable->setItem(i, 5, resItem);

        auto *actionsWidget = new QWidget(workplacesTable);
        auto *actionsLayout = new QHBoxLayout(actionsWidget);
        actionsLayout->setContentsMargins(4, 2, 4, 2);
        actionsLayout->setSpacing(6);

        if (currentRole == UserRole::ADMIN) {
            auto *btnEdit = new QPushButton("Редактировать", actionsWidget);
            btnEdit->setObjectName("primaryBtn");
            btnEdit->setCursor(Qt::PointingHandCursor);
            connect(btnEdit, &QPushButton::clicked, this, [this, wpId]() {
                onEditWorkplaceById(wpId);
            });

            auto *btnDelete = new QPushButton("Удалить", actionsWidget);
            btnDelete->setObjectName("dangerBtn");
            btnDelete->setCursor(Qt::PointingHandCursor);
            connect(btnDelete, &QPushButton::clicked, this, [this, wpId]() {
                onDeleteWorkplaceById(wpId);
            });

            actionsLayout->addWidget(btnEdit);
            actionsLayout->addWidget(btnDelete);
        }

        actionsLayout->addStretch();
        workplacesTable->setCellWidget(i, 6, actionsWidget);
    }

    fitColumnsToTable(workplacesTable, {55, 100, 180, 180, 125, 135, 210}, {0, 1, 3, 3, 1, 1, 2});
}

void MainWindow::onAddWorkplaceClicked() {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Добавлять кабинеты может только администратор.");
        return;
    }

    const bool accepted = runWorkplaceDialog(
        this,
        "Новый кабинет",
        104,
        "Стандартный кабинет",
        QString(),
        1,
        [this](int cab, const QString& type, const QString& spec, int maxSpecs, QDialog& dlg) {
            try {
                manager->addWorkplace(cab, type, spec, maxSpecs);
                return true;
            } catch (const std::exception& e) {
                QMessageBox::warning(&dlg, "Ошибка добавления кабинета", QString::fromUtf8(e.what()));
                return false;
            }
        });

    if (!accepted) return;

    refreshAllViews();
    statusBar()->showMessage("Кабинет успешно добавлен", 4000);
}

void MainWindow::onEditWorkplaceById(int wpId) {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Редактировать кабинеты может только администратор.");
        return;
    }

    if (wpId <= 0) {
        return;
    }

    auto wp = manager->getWorkplace(wpId);
    if (!wp) {
        QMessageBox::warning(this, "Ошибка", "Кабинет не найден.");
        return;
    }

    const int origCab = wp->getCabinetNumber();
    const QString origType = QString::fromStdString(wp->getType());
    const QString origSpec = QString::fromStdString(wp->getSpecializationRequired());
    const int origMaxSpecs = std::max(1, wp->getMaxSpecialists());

    const bool accepted = runWorkplaceDialog(
        this,
        "Редактирование кабинета",
        origCab,
        origType,
        origSpec,
        origMaxSpecs,
        [this, wpId, origCab, origType, origSpec, origMaxSpecs](
            int cab, const QString& type, const QString& spec, int maxSpecs, QDialog& dlg) {
            const bool unchanged = (cab == origCab &&
                                    type == origType &&
                                    spec == origSpec &&
                                    maxSpecs == origMaxSpecs);

            bool updated = false;
            try {
                updated = manager->editWorkplace(wpId, cab, type, spec, maxSpecs);
            } catch (const std::exception& e) {
                if (unchanged || isNoChangeOrSelfConflictMessage(QString::fromUtf8(e.what()))) {
                    updated = true;
                } else {
                    QMessageBox::warning(&dlg, "Ошибка сохранения", QString::fromUtf8(e.what()));
                    return false;
                }
            }

            if (!updated && !unchanged) {
                QMessageBox::warning(&dlg, "Ошибка", "Не удалось обновить кабинет.");
                return false;
            }

            return true;
        });

    if (!accepted) return;

    refreshAllViews();
    statusBar()->showMessage(QString("Кабинет №%1 обновлён").arg(wpId), 4000);
}

void MainWindow::onDeleteWorkplaceById(int wpId) {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Удалять кабинеты может только администратор.");
        return;
    }

    if (wpId <= 0) {
        return;
    }

    if (QMessageBox::question(this, "Подтверждение удаления",
                              QString("Удалить кабинет №%1?").arg(wpId)) != QMessageBox::Yes) {
        return;
    }

    if (!manager->deleteWorkplace(wpId)) {
        QMessageBox::warning(this, "Ошибка", "Кабинет не найден.");
        return;
    }

    refreshAllViews();
    statusBar()->showMessage(QString("Кабинет №%1 удалён").arg(wpId), 4000);
}