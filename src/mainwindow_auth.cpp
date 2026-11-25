#include "mainwindow.h"
#include "mainwindow_helpers.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTextStream>
#include <exception>

using namespace salon_ui;

void MainWindow::loadUsersFromFile() {
    registeredAccounts.clear();
    const QString path = usersFilePath();
    if (!QFile::exists(path)) {
        return;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;

        const QStringList parts = line.split('|', Qt::KeepEmptyParts);
        if (parts.size() < 7) continue;

        AuthAccount acc;
        acc.fullName = unescapeField(parts[0]);
        acc.login = unescapeField(parts[1]).trimmed();
        acc.password = unescapeField(parts[2]);
        acc.phone = unescapeField(parts[3]);
        const QString roleStr = parts[4].trimmed();
        if (roleStr == "SPECIALIST") {
            acc.role = UserRole::SPECIALIST;
        } else if (roleStr == "CLIENT") {
            acc.role = UserRole::CLIENT;
        } else {
            continue;
        }
        acc.specialization = unescapeField(parts[5]);
        acc.linkedEntityId = parts[6].toInt();

        if (!acc.login.isEmpty() && !acc.password.isEmpty()) {
            registeredAccounts.push_back(acc);
        }
    }
}

void MainWindow::saveUsersToFile() const {
    QFile file(usersFilePath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        return;
    }

    QTextStream out(&file);
    for (const auto &acc : registeredAccounts) {
        const QString roleStr = (acc.role == UserRole::SPECIALIST) ? "SPECIALIST" : "CLIENT";
        out << escapeField(acc.fullName) << "|"
            << escapeField(acc.login) << "|"
            << escapeField(acc.password) << "|"
            << escapeField(acc.phone) << "|"
            << roleStr << "|"
            << escapeField(acc.specialization) << "|"
            << acc.linkedEntityId << "\n";
    }
}

void MainWindow::syncRegisteredAccountsWithManager() {
    bool changed = false;

    for (auto &acc : registeredAccounts) {
        if (acc.role == UserRole::CLIENT) {
            bool found = false;
            for (const auto &c : manager->getData().clients) {
                if (c && (c->getId() == acc.linkedEntityId ||
                          QString::fromStdString(c->getEmail()).compare(acc.login, Qt::CaseInsensitive) == 0)) {
                    acc.linkedEntityId = c->getId();
                    found = true;
                    break;
                }
            }
            if (!found) {
                try {
                    const QString phone = isValidPhone(acc.phone) ? acc.phone : "+375 (29) 000-00-00";
                    const QString email = isValidEmail(acc.login) ? acc.login : "client@salon.by";
                    auto created = manager->addClient(acc.fullName, phone, email);
                    if (created) {
                        acc.linkedEntityId = created->getId();
                        changed = true;
                    }
                } catch (...) {
                }
            }
        } else if (acc.role == UserRole::SPECIALIST) {
            bool found = false;
            for (const auto &s : manager->getData().specialists) {
                if (s && (s->getId() == acc.linkedEntityId ||
                          QString::fromStdString(s->getEmail()).compare(acc.login, Qt::CaseInsensitive) == 0)) {
                    acc.linkedEntityId = s->getId();
                    found = true;
                    break;
                }
            }
            if (!found) {
                try {
                    const QString phone = isValidPhone(acc.phone) ? acc.phone : "+375 (29) 000-00-00";
                    const QString email = isValidEmail(acc.login) ? acc.login : "master@salon.by";
                    const QString spec = acc.specialization.trimmed().isEmpty() ? "Универсальный" : acc.specialization.trimmed();
                    auto created = manager->addSpecialist(acc.fullName, phone, email, spec);
                    if (created) {
                        acc.linkedEntityId = created->getId();
                        changed = true;
                    }
                } catch (...) {
                }
            }
        }
    }

    if (changed) {
        saveUsersToFile();
    }
}

QString MainWindow::roleNameRussian(UserRole role) const {
    switch (role) {
    case UserRole::ADMIN:      return "Администратор";
    case UserRole::SPECIALIST: return "Мастер";
    case UserRole::CLIENT:     return "Клиент";
    }
    return "Пользователь";
}

QString MainWindow::currentMasterSpecialization() const {
    auto s = manager->getSpecialist(currentSpecialistId);
    if (s) {
        const QString spec = QString::fromStdString(s->getSpecialization()).trimmed();
        if (!spec.isEmpty()) return spec;
    }
    for (const auto& acc : registeredAccounts) {
        if (acc.role == UserRole::SPECIALIST && acc.linkedEntityId == currentSpecialistId) {
            const QString spec = acc.specialization.trimmed();
            if (!spec.isEmpty()) return spec;
        }
    }
    return QString();
}

bool MainWindow::canSpecialistManageService(int serviceId) const {
    if (currentRole == UserRole::ADMIN) return true;
    if (currentRole != UserRole::SPECIALIST || serviceId <= 0) return false;
    return manager->specialistOwnsService(currentSpecialistId, serviceId);
}

void MainWindow::syncServiceActionButtons() {
    if (currentRole == UserRole::ADMIN) {
        addServiceBtn->setVisible(true);
        editServiceBtn->setVisible(true);
        deleteServiceBtn->setVisible(true);
        editServiceBtn->setEnabled(true);
        deleteServiceBtn->setEnabled(true);
        return;
    }

    if (currentRole == UserRole::SPECIALIST) {
        addServiceBtn->setVisible(true);
        editServiceBtn->setVisible(true);
        deleteServiceBtn->setVisible(true);
        const int srvId = selectedRowId(servicesTable);
        const bool allowed = canSpecialistManageService(srvId);
        editServiceBtn->setEnabled(allowed);
        deleteServiceBtn->setEnabled(allowed);
        return;
    }

    addServiceBtn->setVisible(false);
    editServiceBtn->setVisible(false);
    deleteServiceBtn->setVisible(false);
}

bool MainWindow::showRegistrationDialog(QWidget *parentDlg, QString *outLogin) {
    QDialog regDlg(parentDlg);
    regDlg.setWindowTitle("Регистрация — BeautySalon CRM");
    regDlg.setModal(true);
    QFormLayout form(&regDlg);
    configureModalDialog(regDlg, 480, 360);

    QComboBox roleCombo(&regDlg);
    roleCombo.addItem("Клиент", static_cast<int>(UserRole::CLIENT));
    roleCombo.addItem("Мастер", static_cast<int>(UserRole::SPECIALIST));

    QLineEdit nameEdit(&regDlg);
    nameEdit.setPlaceholderText("Иванов Иван Иванович");

    QLineEdit phoneEdit(&regDlg);
    phoneEdit.setPlaceholderText("+375 (29) 000-00-00");

    QLineEdit loginEdit(&regDlg);
    loginEdit.setPlaceholderText("user@example.by или логин");

    QLineEdit passwordEdit(&regDlg);
    passwordEdit.setEchoMode(QLineEdit::Password);
    passwordEdit.setPlaceholderText("Минимум 4 символа без пробелов");

    QLineEdit confirmPassEdit(&regDlg);
    confirmPassEdit.setEchoMode(QLineEdit::Password);
    confirmPassEdit.setPlaceholderText("Повторите пароль");

    QLabel specLabel("Специализация *:", &regDlg);
    QLineEdit specEdit(&regDlg);
    specEdit.setPlaceholderText("Например: Парикмахер");

    auto syncSpecVisibility = [&]() {
        const bool isSpec = (static_cast<UserRole>(roleCombo.currentData().toInt()) == UserRole::SPECIALIST);
        specLabel.setVisible(isSpec);
        specEdit.setVisible(isSpec);
    };

    connect(&roleCombo, &QComboBox::currentIndexChanged, &regDlg, [&](int) {
        syncSpecVisibility();
    });
    syncSpecVisibility();

    form.addRow("Роль *:", &roleCombo);
    form.addRow("ФИО *:", &nameEdit);
    form.addRow("Телефон *:", &phoneEdit);
    form.addRow("Логин / Email *:", &loginEdit);
    form.addRow("Пароль *:", &passwordEdit);
    form.addRow("Подтверждение *:", &confirmPassEdit);
    form.addRow(&specLabel, &specEdit);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &regDlg);
    form.addRow(&buttons);

    connect(&buttons, &QDialogButtonBox::rejected, &regDlg, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &regDlg, [&]() {
        const auto chosenRole = static_cast<UserRole>(roleCombo.currentData().toInt());
        const QString fullName = nameEdit.text().trimmed();
        const QString phone = phoneEdit.text().trimmed();
        const QString login = loginEdit.text().trimmed();
        const QString password = passwordEdit.text();
        const QString confirmPass = confirmPassEdit.text();
        const QString spec = specEdit.text().trimmed();

        if (fullName.isEmpty()) {
            QMessageBox::warning(&regDlg, "Ошибка валидации", "Укажите ФИО.");
            return;
        }
        if (!isValidPhone(phone)) {
            QMessageBox::warning(&regDlg, "Ошибка валидации",
                                 "Телефон должен быть в формате +375 (29) 000-00-00.");
            return;
        }
        if (!isValidLogin(login)) {
            QMessageBox::warning(&regDlg, "Ошибка валидации",
                                 "Логин или email должен содержать от 3 до 64 символов (латиница, цифры, ., _, %, +, -, @).");
            return;
        }
        if (login.compare(kAdminLogin, Qt::CaseInsensitive) == 0) {
            QMessageBox::warning(&regDlg, "Ошибка валидации",
                                 "Этот логин зарезервирован администратором.");
            return;
        }
        if (!isValidPassword(password)) {
            QMessageBox::warning(&regDlg, "Ошибка валидации",
                                 "Пароль должен быть длиной от 4 до 64 символов без пробелов.");
            return;
        }
        if (password != confirmPass) {
            QMessageBox::warning(&regDlg, "Ошибка валидации", "Пароли не совпадают.");
            return;
        }
        if (chosenRole == UserRole::SPECIALIST && spec.isEmpty()) {
            QMessageBox::warning(&regDlg, "Ошибка валидации", "Укажите специализацию мастера.");
            return;
        }

        for (const auto &acc : registeredAccounts) {
            if (acc.login.compare(login, Qt::CaseInsensitive) == 0) {
                QMessageBox::warning(&regDlg, "Ошибка регистрации",
                                     "Пользователь с таким логином/email уже зарегистрирован.");
                return;
            }
        }

        int linkedId = -1;
        const QString emailForEntity = isValidEmail(login) ? login : "user@salon.by";

        try {
            if (chosenRole == UserRole::CLIENT) {
                auto created = manager->addClient(fullName, phone, emailForEntity);
                if (created) linkedId = created->getId();
            } else {
                auto created = manager->addSpecialist(fullName, phone, emailForEntity, spec);
                if (created) linkedId = created->getId();
            }
        } catch (const std::exception &e) {
            QMessageBox::warning(&regDlg, "Ошибка создания профиля", e.what());
            return;
        }

        AuthAccount newAcc;
        newAcc.fullName = fullName;
        newAcc.login = login;
        newAcc.password = password;
        newAcc.phone = phone;
        newAcc.role = chosenRole;
        newAcc.specialization = (chosenRole == UserRole::SPECIALIST) ? spec : QString();
        newAcc.linkedEntityId = linkedId;

        registeredAccounts.push_back(newAcc);
        saveUsersToFile();
        refreshAllViews();

        if (outLogin) {
            *outLogin = login;
        }

        QMessageBox::information(&regDlg, "Регистрация выполнена",
                                 "Аккаунт успешно зарегистрирован и сохранён. Теперь вы можете войти.");
        regDlg.accept();
    });

    return regDlg.exec() == QDialog::Accepted;
}

bool MainWindow::showLoginDialog(bool allowCancel) {
    QDialog dlg(this);
    dlg.setWindowTitle("Авторизация — BeautySalon CRM");
    dlg.setModal(true);
    QFormLayout form(&dlg);
    configureModalDialog(dlg, 460, 250);

    QLineEdit loginEdit(&dlg);
    loginEdit.setPlaceholderText("Введите логин или email");

    QLineEdit passwordEdit(&dlg);
    passwordEdit.setEchoMode(QLineEdit::Password);
    passwordEdit.setPlaceholderText("Введите пароль");

    QPushButton registerBtn("Регистрация (Клиент / Мастер)", &dlg);
    registerBtn.setObjectName("primaryBtn");
    registerBtn.setCursor(Qt::PointingHandCursor);

    form.addRow("Логин / Email *:", &loginEdit);
    form.addRow("Пароль *:", &passwordEdit);
    form.addRow("", &registerBtn);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&buttons);

    connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    connect(&registerBtn, &QPushButton::clicked, &dlg, [&]() {
        QString registeredLogin;
        if (showRegistrationDialog(&dlg, &registeredLogin)) {
            loginEdit.setText(registeredLogin);
            passwordEdit.clear();
            passwordEdit.setFocus();
        }
    });

    connect(&buttons, &QDialogButtonBox::accepted, &dlg, [&]() {
        const QString login = loginEdit.text().trimmed();
        const QString password = passwordEdit.text();

        if (!isValidLogin(login)) {
            QMessageBox::warning(&dlg, "Ошибка валидации",
                                 "Введите корректный логин или email (от 3 до 64 символов).");
            return;
        }
        if (!isValidPassword(password)) {
            QMessageBox::warning(&dlg, "Ошибка валидации",
                                 "Введите пароль длиной от 4 до 64 символов без пробелов.");
            return;
        }

        if (login.compare(kAdminLogin, Qt::CaseInsensitive) == 0) {
            if (password != kAdminPassword) {
                QMessageBox::warning(&dlg, "Ошибка авторизации", "Неверный пароль администратора.");
                return;
            }
            currentRole = UserRole::ADMIN;
            currentUserLabel = "Администратор";
            currentClientId = -1;
            currentSpecialistId = -1;
            dlg.accept();
            return;
        }

        for (const auto &acc : registeredAccounts) {
            if (acc.login.compare(login, Qt::CaseInsensitive) == 0 && acc.password == password) {
                currentRole = acc.role;
                currentUserLabel = acc.fullName.isEmpty() ? acc.login : acc.fullName;
                if (acc.role == UserRole::CLIENT) {
                    currentClientId = acc.linkedEntityId;
                    currentSpecialistId = -1;
                } else {
                    currentSpecialistId = acc.linkedEntityId;
                    currentClientId = -1;
                }
                dlg.accept();
                return;
            }
        }

        QMessageBox::warning(&dlg, "Ошибка авторизации",
                             "Неверный логин или пароль. Если аккаунта ещё нет — нажмите «Регистрация».");
    });

    const bool accepted = (dlg.exec() == QDialog::Accepted);
    if (!accepted && !allowCancel) {
        return false;
    }
    return accepted;
}

void MainWindow::applyRolePermissions() {
    const bool isAdmin = (currentRole == UserRole::ADMIN);
    const bool isSpecialist = (currentRole == UserRole::SPECIALIST);
    const bool isClient = (currentRole == UserRole::CLIENT);

    roleBadgeLabel->setText(QString("%1 — %2").arg(roleNameRussian(currentRole), currentUserLabel));

    auto setTabVisible = [this](int index, bool visible) {
        if (auto *btn = navButtonGroup->button(index)) {
            btn->setVisible(visible);
        }
    };

    setTabVisible(0, isAdmin || isClient);
    setTabVisible(1, isAdmin);
    setTabVisible(2, isAdmin);
    setTabVisible(3, isAdmin || isSpecialist);
    setTabVisible(4, isAdmin);
    setTabVisible(5, isAdmin || isSpecialist);

    addClientBtn->setVisible(isAdmin);
    editClientBtn->setVisible(isAdmin);
    deleteClientBtn->setVisible(isAdmin);

    addSpecialistBtn->setVisible(isAdmin);
    editSpecialistBtn->setVisible(isAdmin);
    deleteSpecialistBtn->setVisible(isAdmin);

    addWorkplaceBtn->setVisible(isAdmin);
    editWorkplaceBtn->setVisible(isAdmin);
    deleteWorkplaceBtn->setVisible(isAdmin);

    syncServiceActionButtons();

    clientComboBox->setEnabled(isAdmin);
    serviceComboBox->setEnabled(isAdmin || isClient);
    resetBookingSecondStage();

    confirmApptBtn->setVisible(isAdmin);
    completeApptBtn->setVisible(isAdmin);
    cancelApptBtn->setVisible(isAdmin || isClient);

    exportReportBtn->setEnabled(isAdmin);

    if (isClient && currentClientId > 0) {
        int idx = clientComboBox->findData(currentClientId);
        if (idx >= 0) {
            clientComboBox->setCurrentIndex(idx);
        }
    }

    updateBonusSpinBoxRange();

    int targetTab = 0;
    if (isClient) {
        targetTab = 0;
    } else if (isSpecialist) {
        targetTab = 3;
    } else {
        targetTab = 0;
    }

    if (auto *targetBtn = navButtonGroup->button(targetTab)) {
        targetBtn->setChecked(true);
    }
    mainStackedWidget->setCurrentIndex(targetTab);
    if (targetTab == 5) {
        onRefreshReportPreview();
    }
    if (targetTab == 0) {
        updateAppointmentsTable();
        populateAvailableTimeSlots(false);
    }
}

void MainWindow::onSwitchRoleClicked() {
    if (!showLoginDialog(true)) return;
    applyRolePermissions();
    statusBar()->showMessage(QString("Вход выполнен: %1 (%2)")
                                 .arg(currentUserLabel, roleNameRussian(currentRole)), 4000);
}