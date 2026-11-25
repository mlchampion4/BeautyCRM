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
    };

    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

protected:
    void resizeEvent(QResizeEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onSwitchRoleClicked();
    void onRefreshTimeSlotsClicked();
    void onConfirmServiceStageClicked();
    void onUpdateServiceOptionsByBudget();
    void onFindCandidatesClicked();
    void onConfirmBookingClicked();
    void onConfirmAppointmentClicked();
    void onCompleteAppointmentClicked();
    void onCancelAppointmentClicked();

    void onAddClientClicked();
    void onEditClientClicked();
    void onDeleteClientClicked();

    void onAddSpecialistClicked();
    void onEditSpecialistClicked();
    void onDeleteSpecialistClicked();

    void onAddServiceClicked();
    void onEditServiceClicked();
    void onDeleteServiceClicked();

    void onAddWorkplaceClicked();
    void onEditWorkplaceClicked();
    void onDeleteWorkplaceClicked();

    void onRefreshReportPreview();
    void onSaveClicked();
    void onLoadClicked();
    void onExportReportClicked();

private:
    void setupUi();
    QWidget* createBookingPage();
    QWidget* createClientsPage();
    QWidget* createSpecialistsPage();
    QWidget* createServicesPage();
    QWidget* createWorkplacesPage();
    QWidget* createReportPage();

    void applyModernStyle();
    void refreshAllViews();
    void updateClientsTable();
    void updateSpecialistsTable();
    void updateServicesTable();
    void updateWorkplacesTable();
    void updateAppointmentsTable();
    void updateBookingCombos();
    void populateAvailableTimeSlots(bool showEmptyWarning);
    void resetBookingSecondStage();
    int selectedFinalServiceId() const;
    QDateTime selectedStartDateTime() const;
    void updateBonusSpinBoxRange();

    int selectedRowId(QTableWidget *table) const;
    int selectedAppointmentId() const;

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
    bool canSpecialistManageService(int serviceId) const;
    void syncServiceActionButtons();

    SalonManager *manager = nullptr;
    QButtonGroup *navButtonGroup = nullptr;
    QStackedWidget *mainStackedWidget = nullptr;

    QLabel *roleBadgeLabel = nullptr;
    QPushButton *switchRoleBtn = nullptr;

    QComboBox *clientComboBox = nullptr;
    QComboBox *serviceComboBox = nullptr;
    QPushButton *confirmServiceBtn = nullptr;
    QDateEdit *bookingDateEdit = nullptr;
    QComboBox *timeSlotComboBox = nullptr;
    QDoubleSpinBox *budgetSpinBox = nullptr;
    QComboBox *serviceOptionComboBox = nullptr;
    QSpinBox *bonusSpinBox = nullptr;
    QLineEdit *commentLineEdit = nullptr;
    QPushButton *findCandidatesBtn = nullptr;
    QPushButton *confirmBookingBtn = nullptr;
    QTableWidget *candidatesTable = nullptr;
    QTableWidget *appointmentsTable = nullptr;
    QPushButton *confirmApptBtn = nullptr;
    QPushButton *completeApptBtn = nullptr;
    QPushButton *cancelApptBtn = nullptr;

    QTableWidget *clientsTable = nullptr;
    QPushButton *addClientBtn = nullptr;
    QPushButton *editClientBtn = nullptr;
    QPushButton *deleteClientBtn = nullptr;

    QTableWidget *specialistsTable = nullptr;
    QPushButton *addSpecialistBtn = nullptr;
    QPushButton *editSpecialistBtn = nullptr;
    QPushButton *deleteSpecialistBtn = nullptr;

    QTableWidget *servicesTable = nullptr;
    QPushButton *addServiceBtn = nullptr;
    QPushButton *editServiceBtn = nullptr;
    QPushButton *deleteServiceBtn = nullptr;

    QTableWidget *workplacesTable = nullptr;
    QPushButton *addWorkplaceBtn = nullptr;
    QPushButton *editWorkplaceBtn = nullptr;
    QPushButton *deleteWorkplaceBtn = nullptr;

    QTextEdit *reportTextEdit = nullptr;
    QPushButton *refreshReportBtn = nullptr;
    QPushButton *exportReportBtn = nullptr;

    std::vector<BookingCandidate> currentCandidates;
    std::vector<AuthAccount> registeredAccounts;
    bool serviceConfirmedForBudget = false;

    UserRole currentRole = UserRole::ADMIN;
    QString currentUserLabel = "Администратор";
    int currentClientId = -1;
    int currentSpecialistId = -1;
};

#endif