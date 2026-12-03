#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QButtonGroup>
#include <QTableWidget>
#include <QComboBox>
#include <QDateEdit>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QTextEdit>
#include <QCloseEvent>
#include <QResizeEvent>
#include <QString>
#include <vector>

#include "salonmanager.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    enum class UserRole {
        ADMIN,
        SPECIALIST,
        CLIENT
    };

    struct AuthAccount {
        QString fullName;
        QString login;
        QString password;
        QString phone;
        UserRole role = UserRole::CLIENT;
        QString specialization;
        int linkedEntityId = -1;
        bool isApproved = true;
    };

    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

protected:
    void resizeEvent(QResizeEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onSwitchRoleClicked();
    void onRefreshTimeSlotsClicked();
    void onCategorySelectionChanged();
    void onUpdateServiceOptionsByBudget();
    void onFindCandidatesClicked();
    void onBookCandidateAtRow(int row);
    void onConfirmAppointmentById(int appointmentId);
    void onCompleteAppointmentById(int appointmentId);
    void onCancelAppointmentById(int appointmentId);

    void onAddClientClicked();
    void onEditClientById(int clientId);
    void onDeleteClientById(int clientId);

    void onAddSpecialistClicked();
    void onApproveSpecialistById(int specialistId);
    void onEditSpecialistById(int specialistId);
    void onDeleteSpecialistById(int specialistId);

    void onAddCategoryClicked();
    void onAddServiceClicked();
    void onEditServiceById(int serviceId);
    void onDeleteServiceById(int serviceId);

    void onAddWorkplaceClicked();
    void onEditWorkplaceById(int workplaceId);
    void onDeleteWorkplaceById(int workplaceId);

    void onRefreshReportPreview();
    void onSaveClicked();
    void onLoadClicked();
    void onExportReportClicked();

private:
    void setupUi();
    QWidget* createBookingPage();
    QWidget* createAppointmentsPage();
    QWidget* createClientsPage();
    QWidget* createSpecialistsPage();
    QWidget* createServicesPage();
    QWidget* createWorkplacesPage();
    QWidget* createReportPage();

    void applyModernStyle();
    void refreshAllViews();
    void fitAllTables();
    void updateClientsTable();
    void updateSpecialistsTable();
    void updateServicesTable();
    void updateWorkplacesTable();
    void updateAppointmentsTable();
    void updateBookingCategories();
    void populateAvailableTimeSlots(bool showEmptyWarning);
    void resetBookingSecondStage();
    int selectedFinalServiceId() const;
    QDateTime selectedStartDateTime() const;

    int selectedRowId(QTableWidget *table) const;

    void loadAutoSaveIfExists();
    void saveAutoSave();
    void initDefaultDataIfEmpty();

    void loadUsersFromFile();
    void saveUsersToFile() const;
    void syncRegisteredAccountsWithManager();
    bool showLoginDialog(bool allowCancel);
    bool showRegistrationDialog(QWidget *parentDlg, QString *outLogin);
    void applyRolePermissions();
    QString roleNameRussian(UserRole role) const;
    QString currentMasterSpecialization() const;
    QStringList currentMasterCategories() const;
    QStringList allSpecialistCreatedCategories() const;
    bool canSpecialistManageService(int serviceId) const;

    SalonManager *manager = nullptr;
    QButtonGroup *navButtonGroup = nullptr;
    QStackedWidget *mainStackedWidget = nullptr;

    QLabel *roleBadgeLabel = nullptr;
    QPushButton *switchRoleBtn = nullptr;

    QComboBox *clientComboBox = nullptr;
    QComboBox *categoryComboBox = nullptr;
    QDateEdit *bookingDateEdit = nullptr;
    QComboBox *timeSlotComboBox = nullptr;
    QDoubleSpinBox *budgetSpinBox = nullptr;
    QComboBox *serviceOptionComboBox = nullptr;
    QPushButton *findCandidatesBtn = nullptr;
    QTableWidget *candidatesTable = nullptr;
    QTableWidget *appointmentsTable = nullptr;

    QTableWidget *clientsTable = nullptr;
    QPushButton *addClientBtn = nullptr;

    QTableWidget *specialistsTable = nullptr;
    QPushButton *addSpecialistBtn = nullptr;

    QTableWidget *servicesTable = nullptr;
    QPushButton *addCategoryBtn = nullptr;
    QPushButton *addServiceBtn = nullptr;

    QTableWidget *workplacesTable = nullptr;
    QPushButton *addWorkplaceBtn = nullptr;

    QTextEdit *reportTextEdit = nullptr;
    QPushButton *refreshReportBtn = nullptr;
    QPushButton *exportReportBtn = nullptr;

    std::vector<BookingCandidate> currentCandidates;
    std::vector<AuthAccount> registeredAccounts;
    bool categoryConfirmedForBudget = false;

    UserRole currentRole = UserRole::ADMIN;
    QString currentUserLabel = "Администратор";
    int currentClientId = -1;
    int currentSpecialistId = -1;
};

#endif