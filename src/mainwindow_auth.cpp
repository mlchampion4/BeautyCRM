#include "mainwindow.h"
#include "mainwindow_helpers.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTextStream>
#include <QToolButton>
#include <exception>

using namespace salon_ui;

namespace {

QWidget* makePasswordFieldWithToggle(QDialog *parent, QLineEdit *lineEdit) {
    auto *container = new QWidget(parent);
    auto *layout = new QHBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);

    auto *toggleBtn = new QToolButton(container);
    toggleBtn->setCheckable(true);
    toggleBtn->setText(QStringLiteral("Показать"));
    toggleBtn->setToolTip(QStringLiteral("Показать пароль"));
    toggleBtn->setCursor(Qt::PointingHandCursor);

    QObject::connect(toggleBtn, &QToolButton::toggled, lineEdit, [lineEdit, toggleBtn](bool checked) {
        lineEdit->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
        toggleBtn->setText(checked ? QStringLiteral("Скрыть") : QStringLiteral("Показать"));
        toggleBtn->setToolTip(checked ? QStringLiteral("Скрыть пароль") : QStringLiteral("Показать пароль"));
    });

    layout->addWidget(lineEdit, 1);
    layout->addWidget(toggleBtn, 0);
    return container;
}

bool matchesAnySpecialization(const SalonManager *manager, const QString& candidate) {
    if (!manager || candidate.trimmed().isEmpty()) return false;
    const QString clean = candidate.trimmed();
    for (const auto& spec : manager->getData().specialists) {
        if (!spec) continue;
        const QString s = QString::fromStdString(spec->getSpecialization()).trimmed();
        if (!s.isEmpty() && s.compare(clean, Qt::CaseInsensitive) == 0) {
            return true;
        }
    }
    return false;
}

}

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

    bool needsRewrite = false;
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

        if (parts.size() >= 8) {
            acc.isApproved = (parts[7].trimmed().toInt() != 0);
        } else {
            acc.isApproved = true;
            needsRewrite = true;
        }

        if (!acc.login.isEmpty() && !acc.password.isEmpty()) {
            if (!isHashedPasswordFormat(acc.password)) {
                acc.password = hashPassword(acc.password);
                needsRewrite = true;
            }
            registeredAccounts.push_back(acc);
        }
    }
    file.close();

    if (needsRewrite) {
        saveUsersToFile();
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
        const QString hashedPass = isHashedPasswordFormat(acc.password)
                                       ? acc.password
                                       : hashPassword(acc.password);
        out << escapeField(acc.fullName) << "|"
            << escapeField(acc.login) << "|"
            << escapeField(hashedPass) << "|"
            << escapeField(acc.phone) << "|"
            << roleStr << "|"
            << escapeField(acc.specialization) << "|"
            << acc.linkedEntityId << "|"
            << (acc.isApproved ? 1 : 0) << "\n";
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
                    if (!acc.isApproved && s->isActive()) {
                        s->setActive(false);
                    }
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
                        created->setActive(acc.isApproved);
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

QStringList MainWindow::currentMasterCategories() const {
    QStringList list;
    auto addUnique = [this, &list](const QString& raw) {
        const QString clean = raw.trimmed();
        if (clean.isEmpty()) return;
        if (matchesAnySpecialization(manager, clean)) return;
        for (const auto& existing : list) {
            if (existing.compare(clean, Qt::CaseInsensitive) == 0) return;
        }
        list.append(clean);
    };

    auto spec = manager->getSpecialist(currentSpecialistId);
    if (spec) {
        for (const auto& cat : spec->getCategories()) {
            addUnique(QString::fromStdString(cat));
        }
        for (const auto& svc : spec->getServices()) {
            if (svc) {
                addUnique(QString::fromStdString(svc->getCategory()));
            }
        }
    }

    return list;
}

QStringList MainWindow::allSpecialistCreatedCategories() const {
    QStringList list;
    auto addUnique = [this, &list](const QString& raw) {
        const QString clean = raw.trimmed();
        if (clean.isEmpty()) return;
        if (matchesAnySpecialization(manager, clean)) return;
        for (const auto& existing : list) {
            if (existing.compare(clean, Qt::CaseInsensitive) == 0) return;
        }
        list.append(clean);
    };

    for (const auto& spec : manager->getData().specialists) {
        if (!spec || !spec->isActive()) continue;
        for (const auto& cat : spec->getCategories()) {
            addUnique(QString::fromStdString(cat));
        }
        for (const auto& svc : spec->getServices()) {
            if (svc) {
                addUnique(QString::fromStdString(svc->getCategory()));
            }
        }
    }

    for (const auto& svc : manager->getData().services) {
        if (!svc) continue;
        addUnique(QString::fromStdString(svc->getCategory()));
    }

    return list;
}

bool MainWindow::canSpecialistManageService(int serviceId) const {
    if (currentRole == UserRole::ADMIN) return true;
    if (currentRole != UserRole::SPECIALIST || serviceId <= 0 || currentSpecialistId <= 0) return false;

    auto spec = manager->getSpecialist(currentSpecialistId);
    if (!spec) return false;

    const auto ownedServices = spec->getServices();
    for (const auto& svc : ownedServices) {
        if (svc && svc->getId() == serviceId) {
            return true;
        }
    }
    return false;
}

bool MainWindow::showRegistrationDialog(QWidget *parentDlg, QString *outLogin) {
    QDialog regDlg(parentDlg);
    regDlg.setWindowTitle("Регистрация — BeautySalon CRM");
    regDlg.setModal(true);
    QFormLayout form(&regDlg);
    configureModalDialog(regDlg, 520, 390);

    QComboBox roleCombo(&regDlg);
    roleCombo.addItem("Клиент", static_cast<int>(UserRole::CLIENT));
    roleCombo.addItem("Мастер", static_cast<int>(UserRole::SPECIALIST));

    QLineEdit nameEdit(&regDlg);
    nameEdit.setPlaceholderText("Иванов Иван Иванович");

    QLineEdit phoneEdit(&regDlg);
    phoneEdit.setPlaceholderText("+375 (29) 000-00-00");

    QLineEdit loginEdit(&regDlg);
    loginEdit.setPlaceholderText("user@example.by или логин");

    auto *passwordEdit = new QLineEdit(&regDlg);
    passwordEdit->setEchoMode(QLineEdit::Password);
    passwordEdit->setPlaceholderText("Минимум 4 символа без пробелов");
    QWidget *passwordRow = makePasswordFieldWithToggle(&regDlg, passwordEdit);

    auto *confirmPassEdit = new QLineEdit(&regDlg);
    confirmPassEdit->setEchoMode(QLineEdit::Password);
    confirmPassEdit->setPlaceholderText("Повторите пароль");
    QWidget *confirmPassRow = makePasswordFieldWithToggle(&regDlg, confirmPassEdit);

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
    form.addRow("Пароль *:", passwordRow);
    form.addRow("Подтверждение *:", confirmPassRow);
    form.addRow(&specLabel, &specEdit);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &regDlg);
    form.addRow(&buttons);

    connect(&buttons, &QDialogButtonBox::rejected, &regDlg, &QDialog::reject);
    connect(&buttons, &QDialogButtonBox::accepted, &regDlg, [&]() {
        const auto chosenRole = static_cast<UserRole>(roleCombo.currentData().toInt());
        const QString fullName = nameEdit.text().trimmed();
        const QString phone = phoneEdit.text().trimmed();
        const QString login = loginEdit.text().trimmed();
        const QString password = passwordEdit->text();
        const QString confirmPass = confirmPassEdit->text();
        const QString spec = specEdit.text().trimmed();

        if (fullName.isEmpty()) {
            QMessageBox::warning(&regDlg, "Ошибка валидации", "Укажите ФИО.");
            return;
        }
        if (!isValidPhone(phone)) {
            QMessageBox::warning(&regDlg, "Ошибка валидации",
                                 "Телефон должен быть в формате +375 (29|44|25) 000-00-00.");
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

        const bool approvedByDefault = (chosenRole == UserRole::CLIENT);
        int linkedId = -1;
        const QString emailForEntity = isValidEmail(login) ? login : "user@salon.by";

        try {
            if (chosenRole == UserRole::CLIENT) {
                auto created = manager->addClient(fullName, phone, emailForEntity);
                if (created) linkedId = created->getId();
            } else {
                auto created = manager->addSpecialist(fullName, phone, emailForEntity, spec);
                if (created) {
                    created->setActive(false);
                    linkedId = created->getId();
                }
            }
        } catch (const std::exception &e) {
            QMessageBox::warning(&regDlg, "Ошибка создания профиля", QString::fromUtf8(e.what()));
            return;
        }

        AuthAccount newAcc;
        newAcc.fullName = fullName;
        newAcc.login = login;
        newAcc.password = hashPassword(password);
        newAcc.phone = phone;
        newAcc.role = chosenRole;
        newAcc.specialization = (chosenRole == UserRole::SPECIALIST) ? spec : QString();
        newAcc.linkedEntityId = linkedId;
        newAcc.isApproved = approvedByDefault;

        registeredAccounts.push_back(newAcc);
        saveUsersToFile();
        refreshAllViews();

        if (outLogin) {
            *outLogin = login;
        }

        if (chosenRole == UserRole::SPECIALIST) {
            QMessageBox::information(&regDlg, "Заявка отправлена",
                                     "Регистрация мастера отправлена на подтверждение администратору. Вход станет доступен после одобрения заявки.");
        } else {
            QMessageBox::information(&regDlg, "Регистрация выполнена",
                                     "Аккаунт успешно зарегистрирован и сохранён. Теперь вы можете войти.");
        }
        regDlg.accept();
    });

    return regDlg.exec() == QDialog::Accepted;
}

bool MainWindow::showLoginDialog(bool allowCancel) {
    QDialog dlg(this);
    dlg.setWindowTitle("Авторизация — BeautySalon CRM");
    dlg.setModal(true);
    QFormLayout form(&dlg);
    configureModalDialog(dlg, 500, 260);

    QLineEdit loginEdit(&dlg);
    loginEdit.setPlaceholderText("Введите логин или email");

    auto *passwordEdit = new QLineEdit(&dlg);
    passwordEdit->setEchoMode(QLineEdit::Password);
    passwordEdit->setPlaceholderText("Введите пароль");
    QWidget *passwordRow = makePasswordFieldWithToggle(&dlg, passwordEdit);

    QPushButton registerBtn("Регистрация (Клиент / Мастер)", &dlg);
    registerBtn.setObjectName("primaryBtn");
    registerBtn.setCursor(Qt::PointingHandCursor);

    form.addRow("Логин / Email *:", &loginEdit);
    form.addRow("Пароль *:", passwordRow);
    form.addRow("", &registerBtn);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(&buttons);

    connect(&buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    connect(&registerBtn, &QPushButton::clicked, &dlg, [&]() {
        QString registeredLogin;
        if (showRegistrationDialog(&dlg, &registeredLogin)) {
            loginEdit.setText(registeredLogin);
            passwordEdit->clear();
            passwordEdit->setFocus();
        }
    });

    connect(&buttons, &QDialogButtonBox::accepted, &dlg, [&]() {
        const QString login = loginEdit.text().trimmed();
        const QString password = passwordEdit->text();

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
            if (!verifyPassword(password, adminPasswordHash())) {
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
            if (acc.login.compare(login, Qt::CaseInsensitive) == 0 &&
                verifyPassword(password, acc.password)) {
                if (acc.role == UserRole::SPECIALIST && !acc.isApproved) {
                    QMessageBox::warning(&dlg, "Ожидание подтверждения",
                                         "Ваш аккаунт мастера ещё не подтверждён администратором. Обратитесь к администратору для активации профиля.");
                    return;
                }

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
    setTabVisible(1, isAdmin || isClient);
    setTabVisible(2, isAdmin);
    setTabVisible(3, isAdmin);
    setTabVisible(4, isAdmin || isSpecialist);
    setTabVisible(5, isAdmin);
    setTabVisible(6, isAdmin || isSpecialist);

    addClientBtn->setVisible(isAdmin);
    addSpecialistBtn->setVisible(isAdmin);
    addWorkplaceBtn->setVisible(isAdmin);
    if (addCategoryBtn) addCategoryBtn->setVisible(isSpecialist);
    addServiceBtn->setVisible(isAdmin || isSpecialist);

    clientComboBox->setEnabled(isAdmin);
    categoryComboBox->setEnabled(isAdmin || isClient);
    updateBookingCategories();
    onCategorySelectionChanged();

    exportReportBtn->setEnabled(isAdmin);

    if (isClient && currentClientId > 0) {
        int idx = clientComboBox->findData(currentClientId);
        if (idx >= 0) {
            clientComboBox->setCurrentIndex(idx);
        }
    }

    int targetTab = 0;
    if (isClient) {
        targetTab = 0;
    } else if (isSpecialist) {
        targetTab = 4;
    } else {
        targetTab = 0;
    }

    if (auto *targetBtn = navButtonGroup->button(targetTab)) {
        targetBtn->setChecked(true);
    }
    mainStackedWidget->setCurrentIndex(targetTab);
    if (targetTab == 4) {
        updateServicesTable();
    }
    if (targetTab == 6) {
        onRefreshReportPreview();
    }
    if (targetTab == 0) {
        populateAvailableTimeSlots(false);
    }
    if (targetTab == 1) {
        updateAppointmentsTable();
    }
    fitAllTables();
}

void MainWindow::onSwitchRoleClicked() {
    if (!showLoginDialog(true)) return;
    applyRolePermissions();
    statusBar()->showMessage(QString("Вход выполнен: %1 (%2)")
                                 .arg(currentUserLabel, roleNameRussian(currentRole)), 4000);
}