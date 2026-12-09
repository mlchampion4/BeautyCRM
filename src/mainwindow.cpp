#include "mainwindow.h"
#include "mainwindow_helpers.h"

#include <QCoreApplication>
#include <QFile>
#include <QMessageBox>
#include <QResizeEvent>
#include <QStatusBar>
#include <QTimer>
#include <cstdlib>
#include <exception>

using namespace salon_ui;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    manager(new SalonManager(this)),
    navButtonGroup(new QButtonGroup(this)) {
    setWindowTitle("BeautySalon CRM — Управление салоном красоты");
    setupUi();
    applyModernStyle();
    loadAutoSaveIfExists();
    initDefaultDataIfEmpty();
    loadUsersFromFile();
    syncRegisteredAccountsWithManager();
    refreshAllViews();

    if (!showLoginDialog(false)) {
        hide();
        QTimer::singleShot(0, qApp, &QCoreApplication::quit);
        std::exit(0);
    }

    applyRolePermissions();
    refreshAllViews();
    statusBar()->showMessage(QString("Вход выполнен: %1 (%2)")
                                 .arg(currentUserLabel, roleNameRussian(currentRole)));
    QTimer::singleShot(0, this, [this]() {
        fitAllTables();
    });
}

void MainWindow::fitAllTables() {
    fitColumnsToTable(clientsTable, {55, 190, 165, 200, 90, 110, 210}, {0, 3, 2, 3, 1, 1, 2});
    fitColumnsToTable(specialistsTable, {55, 180, 160, 165, 90, 155, 270}, {0, 3, 3, 2, 1, 1, 3});
    fitColumnsToTable(servicesTable, {55, 220, 165, 120, 155, 210}, {0, 4, 3, 1, 1, 2});
    fitColumnsToTable(workplacesTable, {55, 100, 180, 180, 125, 135, 210}, {0, 1, 3, 3, 1, 1, 2});
    fitColumnsToTable(candidatesTable, {150, 140, 85, 105, 110, 145}, {2, 2, 1, 1, 1, 2});
    fitColumnsToTable(appointmentsTable, {50, 130, 135, 150, 135, 85, 150, 220}, {1, 2, 2, 2, 2, 1, 2, 2});
}

void MainWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    fitAllTables();
}

void MainWindow::closeEvent(QCloseEvent *event) {
    try {
        saveAutoSave();
        saveUsersToFile();
    } catch (...) {
    }
    QMainWindow::closeEvent(event);
}

void MainWindow::loadAutoSaveIfExists() {
    const QString path = autoSaveFilePath();
    if (!QFile::exists(path)) {
        return;
    }

    try {
        manager->loadFromFile(path);
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка автозагрузки",
                             QString("Не удалось загрузить базу данных при запуске:\n%1").arg(QString::fromUtf8(e.what())));
    } catch (...) {
        QMessageBox::warning(this, "Ошибка автозагрузки",
                             "Неизвестная ошибка при загрузке базы данных.");
    }
}

void MainWindow::saveAutoSave() {
    try {
        manager->saveToFile(autoSaveFilePath());
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка автосохранения",
                             QString("Не удалось сохранить базу данных при выходе:\n%1").arg(QString::fromUtf8(e.what())));
    } catch (...) {
    }
}

void MainWindow::initDefaultDataIfEmpty() {
    if (!manager->getData().clients.empty() ||
        !manager->getData().specialists.empty() ||
        !manager->getData().services.empty() ||
        !manager->getData().workplaces.empty()) {
        return;
    }

    try {
        manager->addWorkplace(101, "Парикмахерский зал", "Парикмахер", 2);
        manager->addWorkplace(102, "Кабинет косметологии", "Косметолог", 1);
        manager->addWorkplace(103, "Ногтевая студия", "Мастер маникюра", 2);

        auto m1 = manager->addSpecialist("Анна Ковалёва", "+375 (29) 111-22-33", "anna@salon.by", "Парикмахер");
        auto m2 = manager->addSpecialist("Елена Морозова", "+375 (29) 222-33-44", "elena@salon.by", "Косметолог");
        auto m3 = manager->addSpecialist("Мария Соколова", "+375 (29) 333-44-55", "maria@salon.by", "Мастер маникюра");

        if (m1) {
            m1->addCategory("Парикмахерские услуги");
            m1->updateRating(5);
        }
        if (m2) {
            m2->addCategory("Косметология");
            m2->updateRating(5);
        }
        if (m3) {
            m3->addCategory("Ногтевой сервис");
            m3->updateRating(5);
        }

        auto s1 = manager->addService("Женская стрижка и укладка", "Парикмахерские услуги", 55.0, 60, "Парикмахер");
        auto s2 = manager->addService("Сложное окрашивание", "Парикмахерские услуги", 160.0, 150, "Парикмахер");
        auto s3 = manager->addService("Уходовая чистка лица", "Косметология", 95.0, 75, "Косметолог");
        auto s4 = manager->addService("Маникюр с покрытием гель-лак", "Ногтевой сервис", 65.0, 90, "Мастер маникюра");

        if (m1 && s1) m1->addService(s1);
        if (m1 && s2) m1->addService(s2);
        if (m2 && s3) m2->addService(s3);
        if (m3 && s4) m3->addService(s4);

        auto c1 = manager->addClient("Ольга Новикова", "+375 (44) 555-66-77", "olga@mail.by");
        if (c1) {
            c1->addBonusPoints(25);
            if (m1) c1->setPreferredSpecialist(m1->getId());
        }

        auto c2 = manager->addClient("Виктория Литвин", "+375 (25) 777-88-99", "vika@mail.by");
        if (c2) {
            c2->addBonusPoints(15);
        }
    } catch (const std::exception& e) {
        statusBar()->showMessage(QString("Ошибка инициализации: %1").arg(QString::fromUtf8(e.what())));
    }
}

void MainWindow::refreshAllViews() {
    try {
        updateClientsTable();
        updateSpecialistsTable();
        updateServicesTable();
        updateWorkplacesTable();
        updateAppointmentsTable();
        updateBookingCategories();

        if (categoryComboBox && categoryComboBox->count() > 0 &&
            (currentRole == UserRole::ADMIN || currentRole == UserRole::CLIENT)) {
            onCategorySelectionChanged();
        } else {
            resetBookingSecondStage();
            populateAvailableTimeSlots(false);
        }

        fitAllTables();
    } catch (const std::exception& e) {
        if (statusBar()) {
            statusBar()->showMessage(QString("Ошибка обновления интерфейса: %1").arg(QString::fromUtf8(e.what())));
        }
    } catch (...) {
    }
}

int MainWindow::selectedRowId(QTableWidget *table) const {
    if (!table) return -1;
    const int row = table->currentRow();
    if (row < 0) return -1;
    auto *item = table->item(row, 0);
    if (!item) return -1;
    const QVariant userData = item->data(Qt::UserRole);
    return userData.isValid() ? userData.toInt() : item->text().toInt();
}