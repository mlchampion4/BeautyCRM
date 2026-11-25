#include "mainwindow.h"
#include "mainwindow_helpers.h"

#include <QAction>
#include <QDate>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QSizePolicy>
#include <QVBoxLayout>
#include <QWidget>

using namespace salon_ui;

void MainWindow::setupUi() {
    QWidget *central = new QWidget(this);
    central->setObjectName("centralWidget");
    setCentralWidget(central);

    QHBoxLayout *rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    QWidget *sidebar = new QWidget(central);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(230);
    sidebar->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(14, 16, 14, 16);
    sidebarLayout->setSpacing(6);

    QLabel *brandTitle = new QLabel("BeautySalon", sidebar);
    brandTitle->setObjectName("brandTitle");
    QLabel *brandSub = new QLabel("Панель управления", sidebar);
    brandSub->setObjectName("brandSub");

    roleBadgeLabel = new QLabel("Гость", sidebar);
    roleBadgeLabel->setObjectName("roleBadge");
    roleBadgeLabel->setWordWrap(true);

    sidebarLayout->addWidget(brandTitle);
    sidebarLayout->addWidget(brandSub);
    sidebarLayout->addWidget(roleBadgeLabel);
    sidebarLayout->addSpacing(6);

    navButtonGroup->setExclusive(true);

    const QStringList navLabels = {
        "Запись и расписание",
        "Клиенты",
        "Мастера",
        "Услуги",
        "Кабинеты",
        "Отчёт и журнал"
    };

    for (int i = 0; i < navLabels.size(); ++i) {
        QPushButton *navBtn = new QPushButton(navLabels[i], sidebar);
        navBtn->setObjectName("navBtn");
        navBtn->setCheckable(true);
        navBtn->setCursor(Qt::PointingHandCursor);
        navButtonGroup->addButton(navBtn, i);
        sidebarLayout->addWidget(navBtn);
    }

    sidebarLayout->addStretch();

    switchRoleBtn = new QPushButton("Сменить аккаунт", sidebar);
    switchRoleBtn->setObjectName("switchRoleBtn");
    switchRoleBtn->setCursor(Qt::PointingHandCursor);
    sidebarLayout->addWidget(switchRoleBtn);

    rootLayout->addWidget(sidebar);

    QWidget *contentArea = new QWidget(central);
    contentArea->setObjectName("contentArea");
    contentArea->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QVBoxLayout *contentLayout = new QVBoxLayout(contentArea);
    contentLayout->setContentsMargins(22, 18, 22, 18);
    contentLayout->setSpacing(16);

    mainStackedWidget = new QStackedWidget(contentArea);
    mainStackedWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    mainStackedWidget->addWidget(createBookingPage());
    mainStackedWidget->addWidget(createClientsPage());
    mainStackedWidget->addWidget(createSpecialistsPage());
    mainStackedWidget->addWidget(createServicesPage());
    mainStackedWidget->addWidget(createWorkplacesPage());
    mainStackedWidget->addWidget(createReportPage());

    contentLayout->addWidget(mainStackedWidget, 1);
    rootLayout->addWidget(contentArea, 1);

    QMenu *fileMenu = menuBar()->addMenu("Файл");
    QAction *actionSave = fileMenu->addAction("Сохранить данные...");
    QAction *actionLoad = fileMenu->addAction("Загрузить данные...");
    fileMenu->addSeparator();
    QAction *actionReport = fileMenu->addAction("Экспортировать отчёт...");

    connect(navButtonGroup, &QButtonGroup::idClicked, this, [this](int idx) {
        mainStackedWidget->setCurrentIndex(idx);
        if (idx == 0) {
            updateAppointmentsTable();
            populateAvailableTimeSlots(false);
        }
        if (idx == 5) onRefreshReportPreview();
        fitColumnsToTable(clientsTable, {60, 210, 175, 220, 105, 130}, {0, 3, 2, 3, 1, 1});
        fitColumnsToTable(specialistsTable, {60, 190, 170, 175, 105, 120}, {0, 3, 3, 2, 1, 1});
        fitColumnsToTable(servicesTable, {60, 240, 170, 120, 165}, {0, 4, 3, 1, 1});
        fitColumnsToTable(workplacesTable, {60, 110, 200, 190, 155}, {0, 1, 3, 3, 1});
        fitColumnsToTable(candidatesTable, {190, 170, 105, 130, 145}, {3, 3, 1, 2, 1});
        fitColumnsToTable(appointmentsTable, {55, 145, 175, 190, 155, 100, 230}, {0, 2, 3, 3, 2, 1, 2});
    });

    connect(switchRoleBtn, &QPushButton::clicked, this, &MainWindow::onSwitchRoleClicked);
    connect(actionSave, &QAction::triggered, this, &MainWindow::onSaveClicked);
    connect(actionLoad, &QAction::triggered, this, &MainWindow::onLoadClicked);
    connect(actionReport, &QAction::triggered, this, &MainWindow::onExportReportClicked);
}

QWidget* MainWindow::createBookingPage() {
    QWidget *page = new QWidget(this);
    page->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);

    QFrame *formCard = new QFrame(page);
    formCard->setObjectName("card");
    QVBoxLayout *formCardLayout = new QVBoxLayout(formCard);
    formCardLayout->setContentsMargins(18, 14, 18, 14);
    formCardLayout->setSpacing(10);

    QLabel *title = new QLabel("Подбор мастера и оформление записи", formCard);
    title->setObjectName("sectionTitle");
    formCardLayout->addWidget(title);

    auto applyUniformSize = [](QWidget *w) {
        w->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        w->setMinimumHeight(34);
        w->setMaximumHeight(34);
    };

    auto configureForm = [](QFormLayout *fl) {
        fl->setContentsMargins(0, 0, 0, 0);
        fl->setHorizontalSpacing(12);
        fl->setVerticalSpacing(8);
        fl->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
        fl->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    };

    clientComboBox = new QComboBox(formCard);
    serviceComboBox = new QComboBox(formCard);

    confirmServiceBtn = new QPushButton("Подтвердить процедуру", formCard);
    confirmServiceBtn->setObjectName("primaryBtn");
    confirmServiceBtn->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    confirmServiceBtn->setMinimumHeight(34);
    confirmServiceBtn->setMaximumHeight(34);

    QWidget *serviceStageWidget = new QWidget(formCard);
    QHBoxLayout *serviceStageLayout = new QHBoxLayout(serviceStageWidget);
    serviceStageLayout->setContentsMargins(0, 0, 0, 0);
    serviceStageLayout->setSpacing(8);
    serviceStageLayout->addWidget(serviceComboBox, 1);
    serviceStageLayout->addWidget(confirmServiceBtn, 0);

    bookingDateEdit = new QDateEdit(QDate::currentDate(), formCard);
    bookingDateEdit->setDisplayFormat("dd.MM.yyyy");
    bookingDateEdit->setCalendarPopup(true);
    bookingDateEdit->setMinimumDate(QDate::currentDate());

    timeSlotComboBox = new QComboBox(formCard);
    timeSlotComboBox->setPlaceholderText("Выберите свободное время");

    budgetSpinBox = new QDoubleSpinBox(formCard);
    budgetSpinBox->setRange(0.0, 100000.0);
    budgetSpinBox->setValue(0.0);
    budgetSpinBox->setSuffix(" BYN");
    budgetSpinBox->setEnabled(false);

    serviceOptionComboBox = new QComboBox(formCard);
    serviceOptionComboBox->setPlaceholderText("Доступные варианты по цене");
    serviceOptionComboBox->setEnabled(false);

    bonusSpinBox = new QSpinBox(formCard);
    bonusSpinBox->setRange(0, 0);
    bonusSpinBox->setValue(0);
    bonusSpinBox->setSuffix(" б.");

    commentLineEdit = new QLineEdit(formCard);
    commentLineEdit->setPlaceholderText("Пожелания клиента (необязательно)...");

    for (QWidget *w : {static_cast<QWidget*>(clientComboBox),
                       static_cast<QWidget*>(serviceComboBox),
                       static_cast<QWidget*>(bookingDateEdit),
                       static_cast<QWidget*>(timeSlotComboBox),
                       static_cast<QWidget*>(budgetSpinBox),
                       static_cast<QWidget*>(serviceOptionComboBox),
                       static_cast<QWidget*>(bonusSpinBox),
                       static_cast<QWidget*>(commentLineEdit)}) {
        applyUniformSize(w);
    }

    QHBoxLayout *twoColsLayout = new QHBoxLayout();
    twoColsLayout->setContentsMargins(0, 2, 0, 0);
    twoColsLayout->setSpacing(24);

    QFormLayout *leftForm = new QFormLayout();
    configureForm(leftForm);
    leftForm->addRow("Клиент:", clientComboBox);
    leftForm->addRow("Дата:", bookingDateEdit);
    leftForm->addRow("Макс. цена:", budgetSpinBox);
    leftForm->addRow("Списать бонусы:", bonusSpinBox);

    QFormLayout *rightForm = new QFormLayout();
    configureForm(rightForm);
    rightForm->addRow("Процедура:", serviceStageWidget);
    rightForm->addRow("Свободное время:", timeSlotComboBox);
    rightForm->addRow("Варианты процедур:", serviceOptionComboBox);
    rightForm->addRow("Комментарий:", commentLineEdit);

    twoColsLayout->addLayout(leftForm, 1);
    twoColsLayout->addLayout(rightForm, 1);
    formCardLayout->addLayout(twoColsLayout);

    QHBoxLayout *btnRow = new QHBoxLayout();
    btnRow->setContentsMargins(0, 2, 0, 0);
    btnRow->setSpacing(10);
    findCandidatesBtn = new QPushButton("Подобрать свободные варианты", formCard);
    findCandidatesBtn->setObjectName("primaryBtn");
    findCandidatesBtn->setEnabled(false);
    confirmBookingBtn = new QPushButton("Забронировать выбранный вариант", formCard);
    confirmBookingBtn->setObjectName("successBtn");
    confirmBookingBtn->setEnabled(false);

    btnRow->addWidget(findCandidatesBtn);
    btnRow->addWidget(confirmBookingBtn);
    btnRow->addStretch();
    formCardLayout->addLayout(btnRow);

    candidatesTable = new QTableWidget(0, 5, formCard);
    candidatesTable->setHorizontalHeaderLabels(
        {"Мастер", "Специализация", "Рейтинг", "Кабинет", "Индекс подбора"});
    styleTable(candidatesTable);
    candidatesTable->setMinimumHeight(88);
    candidatesTable->setMaximumHeight(96);
    formCardLayout->addWidget(candidatesTable);

    layout->addWidget(formCard);

    QFrame *listCard = new QFrame(page);
    listCard->setObjectName("card");
    QVBoxLayout *listLayout = new QVBoxLayout(listCard);
    listLayout->setContentsMargins(18, 14, 18, 14);
    listLayout->setSpacing(10);

    QHBoxLayout *headerRow = new QHBoxLayout();
    QLabel *apptTitle = new QLabel("Текущие записи", listCard);
    apptTitle->setObjectName("sectionTitle");
    headerRow->addWidget(apptTitle);
    headerRow->addStretch();

    confirmApptBtn = new QPushButton("Подтвердить", listCard);
    confirmApptBtn->setObjectName("primaryBtn");
    completeApptBtn = new QPushButton("Завершить (+бонусы)", listCard);
    completeApptBtn->setObjectName("successBtn");
    cancelApptBtn = new QPushButton("Отменить", listCard);
    cancelApptBtn->setObjectName("dangerBtn");

    headerRow->addWidget(confirmApptBtn);
    headerRow->addWidget(completeApptBtn);
    headerRow->addWidget(cancelApptBtn);
    listLayout->addLayout(headerRow);

    appointmentsTable = new QTableWidget(0, 7, listCard);
    appointmentsTable->setHorizontalHeaderLabels(
        {"ID", "Дата и время", "Клиент", "Услуга", "Мастер", "Кабинет", "Статус / Стоимость"});
    styleTable(appointmentsTable);
    listLayout->addWidget(appointmentsTable);

    layout->addWidget(listCard, 1);

    connect(clientComboBox, &QComboBox::currentIndexChanged, this, [this](int) {
        updateBonusSpinBoxRange();
    });
    connect(confirmServiceBtn, &QPushButton::clicked, this, &MainWindow::onConfirmServiceStageClicked);
    connect(serviceComboBox, &QComboBox::currentIndexChanged, this, [this](int) {
        resetBookingSecondStage();
        populateAvailableTimeSlots(false);
    });
    connect(budgetSpinBox, &QDoubleSpinBox::valueChanged, this, [this](double) {
        if (serviceConfirmedForBudget) {
            onUpdateServiceOptionsByBudget();
        }
    });
    connect(serviceOptionComboBox, &QComboBox::currentIndexChanged, this, [this](int) {
        currentCandidates.clear();
        candidatesTable->setRowCount(0);
        if (confirmBookingBtn) {
            confirmBookingBtn->setEnabled(false);
        }
        if (findCandidatesBtn) {
            findCandidatesBtn->setEnabled(serviceConfirmedForBudget &&
                                          serviceOptionComboBox->isEnabled() &&
                                          serviceOptionComboBox->currentData().toInt() > 0);
        }
        updateBonusSpinBoxRange();
    });
    connect(bookingDateEdit, &QDateEdit::dateChanged, this, &MainWindow::onRefreshTimeSlotsClicked);
    connect(timeSlotComboBox, &QComboBox::currentIndexChanged, this, [this](int) {
        currentCandidates.clear();
        candidatesTable->setRowCount(0);
        if (confirmBookingBtn) {
            confirmBookingBtn->setEnabled(false);
        }
    });
    connect(findCandidatesBtn, &QPushButton::clicked, this, &MainWindow::onFindCandidatesClicked);
    connect(confirmBookingBtn, &QPushButton::clicked, this, &MainWindow::onConfirmBookingClicked);
    connect(confirmApptBtn, &QPushButton::clicked, this, &MainWindow::onConfirmAppointmentClicked);
    connect(completeApptBtn, &QPushButton::clicked, this, &MainWindow::onCompleteAppointmentClicked);
    connect(cancelApptBtn, &QPushButton::clicked, this, &MainWindow::onCancelAppointmentClicked);

    return page;
}

QWidget* MainWindow::createClientsPage() {
    QFrame *card = new QFrame(this);
    card->setObjectName("card");
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);

    QHBoxLayout *top = new QHBoxLayout();
    QLabel *title = new QLabel("База клиентов", card);
    title->setObjectName("sectionTitle");
    addClientBtn = new QPushButton("+ Добавить клиента", card);
    addClientBtn->setObjectName("primaryBtn");
    editClientBtn = new QPushButton("Редактировать", card);
    editClientBtn->setObjectName("primaryBtn");
    deleteClientBtn = new QPushButton("Удалить", card);
    deleteClientBtn->setObjectName("dangerBtn");

    top->addWidget(title);
    top->addStretch();
    top->addWidget(addClientBtn);
    top->addWidget(editClientBtn);
    top->addWidget(deleteClientBtn);
    layout->addLayout(top);

    clientsTable = new QTableWidget(0, 6, card);
    clientsTable->setHorizontalHeaderLabels(
        {"ID", "ФИО", "Телефон", "Email", "Бонусы", "Посещений"});
    styleTable(clientsTable);
    layout->addWidget(clientsTable);

    connect(addClientBtn, &QPushButton::clicked, this, &MainWindow::onAddClientClicked);
    connect(editClientBtn, &QPushButton::clicked, this, &MainWindow::onEditClientClicked);
    connect(deleteClientBtn, &QPushButton::clicked, this, &MainWindow::onDeleteClientClicked);
    return card;
}

QWidget* MainWindow::createSpecialistsPage() {
    QFrame *card = new QFrame(this);
    card->setObjectName("card");
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);

    QHBoxLayout *top = new QHBoxLayout();
    QLabel *title = new QLabel("Мастера салона", card);
    title->setObjectName("sectionTitle");
    addSpecialistBtn = new QPushButton("+ Добавить мастера", card);
    addSpecialistBtn->setObjectName("primaryBtn");
    editSpecialistBtn = new QPushButton("Редактировать", card);
    editSpecialistBtn->setObjectName("primaryBtn");
    deleteSpecialistBtn = new QPushButton("Удалить", card);
    deleteSpecialistBtn->setObjectName("dangerBtn");

    top->addWidget(title);
    top->addStretch();
    top->addWidget(addSpecialistBtn);
    top->addWidget(editSpecialistBtn);
    top->addWidget(deleteSpecialistBtn);
    layout->addLayout(top);

    specialistsTable = new QTableWidget(0, 6, card);
    specialistsTable->setHorizontalHeaderLabels(
        {"ID", "ФИО", "Специализация", "Телефон", "Рейтинг", "Статус"});
    styleTable(specialistsTable);
    layout->addWidget(specialistsTable);

    connect(addSpecialistBtn, &QPushButton::clicked, this, &MainWindow::onAddSpecialistClicked);
    connect(editSpecialistBtn, &QPushButton::clicked, this, &MainWindow::onEditSpecialistClicked);
    connect(deleteSpecialistBtn, &QPushButton::clicked, this, &MainWindow::onDeleteSpecialistClicked);
    return card;
}

QWidget* MainWindow::createServicesPage() {
    QFrame *card = new QFrame(this);
    card->setObjectName("card");
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);

    QHBoxLayout *top = new QHBoxLayout();
    QLabel *title = new QLabel("Каталог услуг", card);
    title->setObjectName("sectionTitle");
    addServiceBtn = new QPushButton("+ Добавить услугу", card);
    addServiceBtn->setObjectName("primaryBtn");
    editServiceBtn = new QPushButton("Редактировать", card);
    editServiceBtn->setObjectName("primaryBtn");
    deleteServiceBtn = new QPushButton("Удалить", card);
    deleteServiceBtn->setObjectName("dangerBtn");

    top->addWidget(title);
    top->addStretch();
    top->addWidget(addServiceBtn);
    top->addWidget(editServiceBtn);
    top->addWidget(deleteServiceBtn);
    layout->addLayout(top);

    servicesTable = new QTableWidget(0, 5, card);
    servicesTable->setHorizontalHeaderLabels(
        {"ID", "Название услуги", "Специализация", "Цена (BYN)", "Длительность (мин)"});
    styleTable(servicesTable);
    layout->addWidget(servicesTable);

    connect(addServiceBtn, &QPushButton::clicked, this, &MainWindow::onAddServiceClicked);
    connect(editServiceBtn, &QPushButton::clicked, this, &MainWindow::onEditServiceClicked);
    connect(deleteServiceBtn, &QPushButton::clicked, this, &MainWindow::onDeleteServiceClicked);
    connect(servicesTable, &QTableWidget::itemSelectionChanged, this, &MainWindow::syncServiceActionButtons);
    return card;
}

QWidget* MainWindow::createWorkplacesPage() {
    QFrame *card = new QFrame(this);
    card->setObjectName("card");
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);

    QHBoxLayout *top = new QHBoxLayout();
    QLabel *title = new QLabel("Кабинеты и рабочие места", card);
    title->setObjectName("sectionTitle");
    addWorkplaceBtn = new QPushButton("+ Добавить кабинет", card);
    addWorkplaceBtn->setObjectName("primaryBtn");
    editWorkplaceBtn = new QPushButton("Редактировать", card);
    editWorkplaceBtn->setObjectName("primaryBtn");
    deleteWorkplaceBtn = new QPushButton("Удалить", card);
    deleteWorkplaceBtn->setObjectName("dangerBtn");

    top->addWidget(title);
    top->addStretch();
    top->addWidget(addWorkplaceBtn);
    top->addWidget(editWorkplaceBtn);
    top->addWidget(deleteWorkplaceBtn);
    layout->addLayout(top);

    workplacesTable = new QTableWidget(0, 5, card);
    workplacesTable->setHorizontalHeaderLabels(
        {"ID", "Кабинет №", "Тип помещения", "Требуемая специализация", "Активных броней"});
    styleTable(workplacesTable);
    layout->addWidget(workplacesTable);

    connect(addWorkplaceBtn, &QPushButton::clicked, this, &MainWindow::onAddWorkplaceClicked);
    connect(editWorkplaceBtn, &QPushButton::clicked, this, &MainWindow::onEditWorkplaceClicked);
    connect(deleteWorkplaceBtn, &QPushButton::clicked, this, &MainWindow::onDeleteWorkplaceClicked);
    return card;
}

QWidget* MainWindow::createReportPage() {
    QFrame *card = new QFrame(this);
    card->setObjectName("card");
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->setSpacing(12);

    QHBoxLayout *top = new QHBoxLayout();
    QLabel *title = new QLabel("Сводный отчёт и журнал событий", card);
    title->setObjectName("sectionTitle");
    refreshReportBtn = new QPushButton("Обновить сводку", card);
    refreshReportBtn->setObjectName("primaryBtn");
    exportReportBtn = new QPushButton("Сохранить отчёт в файл", card);
    exportReportBtn->setObjectName("successBtn");

    top->addWidget(title);
    top->addStretch();
    top->addWidget(refreshReportBtn);
    top->addWidget(exportReportBtn);
    layout->addLayout(top);

    reportTextEdit = new QTextEdit(card);
    reportTextEdit->setReadOnly(true);
    layout->addWidget(reportTextEdit);

    connect(refreshReportBtn, &QPushButton::clicked, this, &MainWindow::onRefreshReportPreview);
    connect(exportReportBtn, &QPushButton::clicked, this, &MainWindow::onExportReportClicked);
    return card;
}

void MainWindow::applyModernStyle() {
    setStyleSheet(R"(
        QMainWindow {
            background-color: #182232;
            color: #1f2937;
        }
        QMenuBar {
            background-color: #182232;
            color: #d1d5db;
            border: none;
        }
        QMenuBar::item {
            background-color: #182232;
            color: #d1d5db;
            padding: 4px 10px;
        }
        QMenuBar::item:selected {
            background-color: #243247;
            color: #ffffff;
        }
        QMenu {
            background-color: #ffffff;
            color: #111827;
            border: 1px solid #d1d5db;
        }
        QMenu::item:selected {
            background-color: #dbeafe;
            color: #1e3a8a;
        }
        QStatusBar {
            background-color: #182232;
            color: #9ca3af;
            border: none;
        }
        QWidget#centralWidget {
            background-color: #182232;
            color: #1f2937;
        }
        QWidget#contentArea {
            background-color: #f3f5f9;
            color: #1f2937;
        }
        QWidget#sidebar {
            background-color: #182232;
            color: #f9fafb;
        }
        QLabel {
            color: #111827;
        }
        QMessageBox {
            background-color: #182232;
            color: #ffffff;
        }
        QMessageBox QLabel {
            color: #ffffff;
            background-color: transparent;
        }
        QMessageBox QPushButton {
            background-color: #243247;
            color: #ffffff;
            border: 1px solid #475569;
            border-radius: 6px;
            padding: 6px 18px;
            min-width: 72px;
            font-weight: 600;
        }
        QMessageBox QPushButton:hover {
            background-color: #334155;
        }
        QLabel#brandTitle {
            font-size: 21px;
            font-weight: 700;
            color: #ffffff;
        }
        QLabel#brandSub {
            font-size: 12px;
            color: #9ca3af;
        }
        QLabel#roleBadge {
            background-color: #243247;
            color: #93c5fd;
            border-radius: 6px;
            padding: 6px 8px;
            font-size: 12px;
            font-weight: 600;
        }
        QPushButton#switchRoleBtn {
            background-color: #243247;
            color: #f3f4f6;
            border: 1px solid #374151;
            border-radius: 8px;
            padding: 8px 10px;
            font-size: 13px;
            font-weight: 600;
        }
        QPushButton#switchRoleBtn:hover {
            background-color: #334155;
            color: #ffffff;
        }
        QPushButton#navBtn {
            background-color: transparent;
            color: #d1d5db;
            border: none;
            border-radius: 8px;
            padding: 9px 12px;
            text-align: left;
            font-size: 14px;
            font-weight: 500;
        }
        QPushButton#navBtn:hover {
            background-color: #243247;
            color: #ffffff;
        }
        QPushButton#navBtn:checked {
            background-color: #3b82f6;
            color: #ffffff;
            font-weight: 600;
        }
        QListWidget {
            background-color: #ffffff;
            color: #111827;
            border: 1px solid #d1d5db;
            border-radius: 7px;
            font-size: 13px;
        }
        QListWidget::item {
            color: #111827;
            background-color: transparent;
            padding: 6px 10px;
        }
        QListWidget::item:hover {
            background-color: #eff6ff;
            color: #111827;
        }
        QListWidget::item:selected {
            background-color: #dbeafe;
            color: #1e3a8a;
            font-weight: 600;
        }
        QFrame#card {
            background-color: #ffffff;
            border: 1px solid #e5e7eb;
            border-radius: 12px;
        }
        QLabel#sectionTitle {
            font-size: 16px;
            font-weight: 700;
            color: #111827;
        }
        QLineEdit, QComboBox, QDateEdit, QDateTimeEdit, QDoubleSpinBox, QSpinBox {
            background-color: #f9fafb;
            border: 1px solid #d1d5db;
            border-radius: 7px;
            padding: 6px 10px;
            min-height: 22px;
            color: #111827;
        }
        QComboBox:disabled, QDateEdit:disabled, QDateTimeEdit:disabled, QDoubleSpinBox:disabled, QSpinBox:disabled, QLineEdit:disabled {
            background-color: #f9fafb;
            color: #111827;
        }
        QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QDateTimeEdit:focus, QDoubleSpinBox:focus, QSpinBox:focus {
            border: 1px solid #3b82f6;
            background-color: #ffffff;
            color: #111827;
        }
        QComboBox QAbstractItemView {
            background-color: #ffffff;
            color: #111827;
            border: 1px solid #d1d5db;
            selection-background-color: #dbeafe;
            selection-color: #1e3a8a;
            outline: none;
        }
        QComboBox QAbstractItemView::item {
            color: #111827;
            background-color: #ffffff;
            padding: 6px 10px;
            min-height: 22px;
        }
        QComboBox QAbstractItemView::item:hover {
            background-color: #eff6ff;
            color: #111827;
        }
        QComboBox QAbstractItemView::item:selected {
            background-color: #dbeafe;
            color: #1e3a8a;
        }
        QPushButton#primaryBtn {
            background-color: #2563eb;
            color: #ffffff;
            border: none;
            border-radius: 7px;
            padding: 8px 15px;
            font-weight: 600;
        }
        QPushButton#primaryBtn:hover {
            background-color: #1d4ed8;
        }
        QPushButton#primaryBtn:disabled {
            background-color: #93c5fd;
            color: #eff6ff;
        }
        QPushButton#successBtn {
            background-color: #059669;
            color: #ffffff;
            border: none;
            border-radius: 7px;
            padding: 8px 15px;
            font-weight: 600;
        }
        QPushButton#successBtn:hover {
            background-color: #047857;
        }
        QPushButton#successBtn:disabled {
            background-color: #a7f3d0;
            color: #ecfdf5;
        }
        QPushButton#dangerBtn {
            background-color: #dc2626;
            color: #ffffff;
            border: none;
            border-radius: 7px;
            padding: 8px 15px;
            font-weight: 600;
        }
        QPushButton#dangerBtn:hover {
            background-color: #b91c1c;
        }
        QPushButton#dangerBtn:disabled {
            background-color: #fca5a5;
            color: #fef2f2;
        }
        QTableWidget {
            background-color: #ffffff;
            alternate-background-color: #f8fafc;
            selection-background-color: #dbeafe;
            selection-color: #1e3a8a;
            color: #111827;
            font-size: 13px;
        }
        QTableWidget::item {
            color: #111827;
            padding: 4px 12px;
        }
        QTableWidget::item:selected {
            background-color: #dbeafe;
            color: #1e3a8a;
        }
        QHeaderView::section {
            background-color: #f1f5f9;
            color: #475569;
            padding: 8px 12px;
            border: none;
            border-bottom: 1px solid #e2e8f0;
            font-weight: 700;
        }
        QScrollBar:horizontal {
            background: #f1f5f9;
            height: 8px;
            border-radius: 4px;
            margin: 2px 0 0 0;
        }
        QScrollBar::handle:horizontal {
            background: #cbd5e1;
            min-width: 36px;
            border-radius: 4px;
        }
        QScrollBar::handle:horizontal:hover {
            background: #94a3b8;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0px;
        }
        QTextEdit {
            background-color: #f8fafc;
            color: #111827;
            border: 1px solid #e2e8f0;
            border-radius: 8px;
            padding: 10px;
            font-family: "Consolas", "Courier New", monospace;
            font-size: 12px;
        }
    )");
}