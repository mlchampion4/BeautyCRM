#include "mainwindow.h"
#include "mainwindow_helpers.h"

#include <QCoreApplication>
#include <QFile>
#include <QMessageBox>
#include <QResizeEvent>
#include <QStatusBar>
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

    if (!showLoginDialog(true)) {
        QCoreApplication::quit();
        return;
    }

    applyRolePermissions();
    statusBar()->showMessage(QString("Вход выполнен: %1 (%2)")
                                 .arg(currentUserLabel, roleNameRussian(currentRole)));
}

void MainWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    fitColumnsToTable(clientsTable, {60, 210, 175, 220, 105, 130}, {0, 3, 2, 3, 1, 1});
    fitColumnsToTable(specialistsTable, {60, 190, 170, 175, 105, 120}, {0, 3, 3, 2, 1, 1});
    fitColumnsToTable(servicesTable, {60, 240, 170, 120, 165}, {0, 4, 3, 1, 1});
    fitColumnsToTable(workplacesTable, {60, 110, 200, 190, 155}, {0, 1, 3, 3, 1});
    fitColumnsToTable(candidatesTable, {190, 170, 105, 130, 145}, {3, 3, 1, 2, 1});
    fitColumnsToTable(appointmentsTable, {55, 145, 175, 190, 155, 100, 230}, {0, 2, 3, 3, 2, 1, 2});
}

void MainWindow::closeEvent(QCloseEvent *event) {
    saveAutoSave();
    saveUsersToFile();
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
                             QString("Не удалось загрузить базу данных при запуске:\n%1").arg(e.what()));
    }
}

void MainWindow::saveAutoSave() {
    try {
        manager->saveToFile(autoSaveFilePath());
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка автосохранения",
                             QString("Не удалось сохранить базу данных при выходе:\n%1").arg(e.what()));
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
        manager->addWorkplace(101, "Парикмахерский зал", "Парикмахер");
        manager->addWorkplace(102, "Кабинет косметологии", "Косметолог");
        manager->addWorkplace(103, "Ногтевая студия", "Мастер маникюра");

        auto s1 = manager->addService("Женская стрижка и укладка", "Парикмахер", 55.0, 60);
        auto s2 = manager->addService("Сложное окрашивание", "Парикмахер", 160.0, 150);
        auto s3 = manager->addService("Уходовая чистка лица", "Косметолог", 95.0, 75);
        auto s4 = manager->addService("Маникюр с покрытием гель-лак", "Мастер маникюра", 65.0, 90);

        auto m1 = manager->addSpecialist("Анна Ковалёва", "+375 (29) 111-22-33", "anna@salon.by", "Парикмахер");
        m1->addService(s1);
        m1->addService(s2);
        m1->updateRating(5);

        auto m2 = manager->addSpecialist("Елена Морозова", "+375 (29) 222-33-44", "elena@salon.by", "Косметолог");
        m2->addService(s3);
        m2->updateRating(5);

        auto m3 = manager->addSpecialist("Мария Соколова", "+375 (29) 333-44-55", "maria@salon.by", "Мастер маникюра");
        m3->addService(s4);
        m3->updateRating(5);

        auto c1 = manager->addClient("Ольга Новикова", "+375 (44) 555-66-77", "olga@mail.by");
        c1->addBonusPoints(25);
        c1->setPreferredSpecialist(m1->getId());

        auto c2 = manager->addClient("Виктория Литвин", "+375 (33) 777-88-99", "vika@mail.by");
        c2->addBonusPoints(15);
    } catch (const std::exception& e) {
        statusBar()->showMessage(QString("Ошибка инициализации: %1").arg(e.what()));
    }
}

void MainWindow::refreshAllViews() {
    updateClientsTable();
    updateSpecialistsTable();
    updateServicesTable();
    updateWorkplacesTable();
    updateAppointmentsTable();
    updateBookingCombos();
    resetBookingSecondStage();
    populateAvailableTimeSlots(false);
    syncServiceActionButtons();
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