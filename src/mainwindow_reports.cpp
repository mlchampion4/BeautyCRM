#include "mainwindow.h"
#include "mainwindow_helpers.h"

#include <QDateTime>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QStatusBar>
#include <QTextStream>
#include <exception>

using namespace salon_ui;

void MainWindow::onSaveClicked() {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Сохранять базу данных может только администратор.");
        return;
    }

    QString filename = QFileDialog::getSaveFileName(
        this, "Сохранить данные салона", "salon_data.txt", "Text Files (*.txt)");
    if (filename.isEmpty()) return;

    try {
        manager->saveToFile(filename);
        statusBar()->showMessage("База данных сохранена: " + filename, 4000);
        QMessageBox::information(this, "Сохранение", "Данные успешно сохранены.");
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка сохранения", e.what());
    }
}

void MainWindow::onLoadClicked() {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Загружать базу данных может только администратор.");
        return;
    }

    QString filename = QFileDialog::getOpenFileName(
        this, "Загрузить данные салона", "", "Text Files (*.txt)");
    if (filename.isEmpty()) return;

    try {
        manager->loadFromFile(filename);
        currentCandidates.clear();
        candidatesTable->setRowCount(0);
        syncRegisteredAccountsWithManager();
        refreshAllViews();
        statusBar()->showMessage("База данных загружена: " + filename, 4000);
        QMessageBox::information(this, "Загрузка", "Данные успешно загружены.");
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка загрузки", e.what());
    }
}

void MainWindow::onExportReportClicked() {
    if (currentRole != UserRole::ADMIN) {
        QMessageBox::warning(this, "Доступ запрещён", "Экспортировать отчёт может только администратор.");
        return;
    }

    QString filename = QFileDialog::getSaveFileName(
        this, "Сохранить отчёт", "salon_report.txt", "Text Files (*.txt)");
    if (filename.isEmpty()) return;

    try {
        manager->generateReport(filename);
        QMessageBox::information(this, "Отчёт", "Отчёт успешно сохранён.");
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка отчёта", e.what());
    }
}

void MainWindow::onRefreshReportPreview() {
    const auto& d = manager->getData();
    double totalRevenue = 0.0;
    int completedCount = 0;

    for (const auto& a : d.appointments) {
        if (a && a->getStatus() == Status::COMPLETED) {
            totalRevenue += a->calculateFinalCost();
            ++completedCount;
        }
    }

    QString summary;
    summary += "=====================================================\n";
    summary += "            СВОДНЫЙ ОТЧЁТ САЛОНА КРАСОТЫ\n";
    summary += "=====================================================\n";
    summary += QString("Дата формирования: %1\n\n")
                   .arg(QDateTime::currentDateTime().toString("dd.MM.yyyy HH:mm:ss"));
    summary += QString("Клиентов в базе:      %1\n").arg(d.clients.size());
    summary += QString("Активных мастеров:    %1\n").arg(d.specialists.size());
    summary += QString("Услуг в каталоге:     %1\n").arg(d.services.size());
    summary += QString("Рабочих кабинетов:    %1\n").arg(d.workplaces.size());
    summary += QString("Всего записей:        %1 (завершено: %2)\n")
                   .arg(d.appointments.size()).arg(completedCount);
    summary += QString("Выручка (заверш.):    %1 BYN\n\n")
                   .arg(totalRevenue, 0, 'f', 2);

    summary += "--- ПОСЛЕДНИЕ СОБЫТИЯ ЖУРНАЛА ---\n";
    QFile logFile("salon_log.txt");
    if (logFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&logFile);
        summary += in.readAll();
    } else {
        summary += "Журнал событий пока пуст.\n";
    }

    reportTextEdit->setPlainText(summary);
}