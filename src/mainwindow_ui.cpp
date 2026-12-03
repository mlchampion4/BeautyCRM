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
    sidebar->setMinimumWidth(210);
    sidebar->setMaximumWidth(250);
    sidebar->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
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
        "Текущие записи",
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
    contentLayout->setContentsMargins(18, 16, 18, 16);
    contentLayout->setSpacing(14);

    mainStackedWidget = new QStackedWidget(contentArea);
    mainStackedWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    mainStackedWidget->addWidget(createBookingPage());
    mainStackedWidget->addWidget(createAppointmentsPage());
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
            populateAvailableTimeSlots(false);
        } else if (idx == 1) {
            updateAppointmentsTable();
        } else if (idx == 4) {
            updateServicesTable();
        } else if (idx == 6) {
            onRefreshReportPreview();
        }
        fitAllTables();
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
    formCard->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QVBoxLayout *formCardLayout = new QVBoxLayout(formCard);
    formCardLayout->setContentsMargins(18, 16, 18, 16);
    formCardLayout->setSpacing(12);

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
        fl->setVerticalSpacing(10);
        fl->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
        fl->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    };

    clientComboBox = new QComboBox(formCard);
    categoryComboBox = new QComboBox(formCard);
    categoryComboBox->setPlaceholderText("Выберите категорию");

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

    for (QWidget *w : {static_cast<QWidget*>(clientComboBox),
                       static_cast<QWidget*>(categoryComboBox),
                       static_cast<QWidget*>(bookingDateEdit),
                       static_cast<QWidget*>(timeSlotComboBox),
                       static_cast<QWidget*>(budgetSpinBox),
                       static_cast<QWidget*>(serviceOptionComboBox)}) {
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

    QFormLayout *rightForm = new QFormLayout();
    configureForm(rightForm);
    rightForm->addRow("Категория:", categoryComboBox);
    rightForm->addRow("Свободное время:", timeSlotComboBox);
    rightForm->addRow("Варианты процедур:", serviceOptionComboBox);

    twoColsLayout->addLayout(leftForm, 1);
    twoColsLayout->addLayout(rightForm, 1);
    formCardLayout->addLayout(twoColsLayout);

    QHBoxLayout *btnRow = new QHBoxLayout();
    btnRow->setContentsMargins(0, 2, 0, 0);
    btnRow->setSpacing(10);
    findCandidatesBtn = new QPushButton("Подобрать свободные варианты", formCard);
    findCandidatesBtn->setObjectName("primaryBtn");
    findCandidatesBtn->setEnabled(false);

    btnRow->addWidget(findCandidatesBtn);
    btnRow->addStretch();
    formCardLayout->addLayout(btnRow);

    candidatesTable = new QTableWidget(0, 6, formCard);
    candidatesTable->setHorizontalHeaderLabels(
        {"Мастер", "Специализация", "Рейтинг", "Кабинет", "Индекс подбора", "Действия"});
    styleTable(candidatesTable);
    candidatesTable->setMinimumHeight(140);
    formCardLayout->addWidget(candidatesTable, 1);

    layout->addWidget(formCard, 1);

    connect(categoryComboBox, &QComboBox::currentIndexChanged, this, [this](int) {
        onCategorySelectionChanged();
    });
    connect(budgetSpinBox, &QDoubleSpinBox::valueChanged, this, [this](double) {
        if (categoryConfirmedForBudget) {
            onUpdateServiceOptionsByBudget();
        }
    });
    connect(serviceOptionComboBox, &QComboBox::currentIndexChanged, this, [this](int) {
        currentCandidates.clear();
        candidatesTable->setRowCount(0);
        if (findCandidatesBtn) {
            findCandidatesBtn->setEnabled(categoryConfirmedForBudget &&
                                          serviceOptionComboBox->isEnabled() &&
                                          serviceOptionComboBox->currentData().toInt() > 0);
        }
        populateAvailableTimeSlots(false);
    });
    connect(bookingDateEdit, &QDateEdit::dateChanged, this, &MainWindow::onRefreshTimeSlotsClicked);
    connect(timeSlotComboBox, &QComboBox::currentIndexChanged, this, [this](int) {
        currentCandidates.clear();
        candidatesTable->setRowCount(0);
    });
    connect(findCandidatesBtn, &QPushButton::clicked, this, &MainWindow::onFindCandidatesClicked);

    return page;
}

QWidget* MainWindow::createAppointmentsPage() {
    QWidget *page = new QWidget(this);
    page->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QVBoxLayout *pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(0);

    QFrame *listCard = new QFrame(page);
    listCard->setObjectName("card");
    listCard->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    QVBoxLayout *listLayout = new QVBoxLayout(listCard);
    listLayout->setContentsMargins(16, 14, 16, 14);
    listLayout->setSpacing(10);

    QLabel *apptTitle = new QLabel("Текущие записи", listCard);
    apptTitle->setObjectName("sectionTitle");
    listLayout->addWidget(apptTitle);

    appointmentsTable = new QTableWidget(0, 8, listCard);
    appointmentsTable->setHorizontalHeaderLabels(
        {"ID", "Дата и время", "Клиент", "Услуга", "Мастер", "Кабинет", "Статус / Стоимость", "Действия"});
    styleTable(appointmentsTable);
    listLayout->addWidget(appointmentsTable, 1);

    pageLayout->addWidget(listCard, 1);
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

    top->addWidget(title);
    top->addStretch();
    top->addWidget(addClientBtn);
    layout->addLayout(top);

    clientsTable = new QTableWidget(0, 7, card);
    clientsTable->setHorizontalHeaderLabels(
        {"ID", "ФИО", "Телефон", "Email", "Бонусы", "Посещений", "Действия"});
    styleTable(clientsTable);
    layout->addWidget(clientsTable, 1);

    connect(addClientBtn, &QPushButton::clicked, this, &MainWindow::onAddClientClicked);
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

    top->addWidget(title);
    top->addStretch();
    top->addWidget(addSpecialistBtn);
    layout->addLayout(top);

    specialistsTable = new QTableWidget(0, 7, card);
    specialistsTable->setHorizontalHeaderLabels(
        {"ID", "ФИО", "Специализация", "Телефон", "Рейтинг", "Статус", "Действия"});
    styleTable(specialistsTable);
    layout->addWidget(specialistsTable, 1);

    connect(addSpecialistBtn, &QPushButton::clicked, this, &MainWindow::onAddSpecialistClicked);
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
    addCategoryBtn = new QPushButton("+ Создать категорию", card);
    addCategoryBtn->setObjectName("successBtn");
    addServiceBtn = new QPushButton("+ Добавить услугу", card);
    addServiceBtn->setObjectName("primaryBtn");

    top->addWidget(title);
    top->addStretch();
    top->addWidget(addCategoryBtn);
    top->addWidget(addServiceBtn);
    layout->addLayout(top);

    servicesTable = new QTableWidget(0, 6, card);
    servicesTable->setHorizontalHeaderLabels(
        {"ID", "Название услуги", "Категория", "Цена (BYN)", "Длительность (мин)", "Действия"});
    styleTable(servicesTable);
    layout->addWidget(servicesTable, 1);

    connect(addCategoryBtn, &QPushButton::clicked, this, &MainWindow::onAddCategoryClicked);
    connect(addServiceBtn, &QPushButton::clicked, this, &MainWindow::onAddServiceClicked);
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

    top->addWidget(title);
    top->addStretch();
    top->addWidget(addWorkplaceBtn);
    layout->addLayout(top);

    workplacesTable = new QTableWidget(0, 7, card);
    workplacesTable->setHorizontalHeaderLabels(
        {"ID", "Кабинет №", "Тип помещения", "Требуемая специализация", "Макс. мастеров", "Активных броней", "Действия"});
    styleTable(workplacesTable);
    layout->addWidget(workplacesTable, 1);

    connect(addWorkplaceBtn, &QPushButton::clicked, this, &MainWindow::onAddWorkplaceClicked);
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
    layout->addWidget(reportTextEdit, 1);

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
            padding: 6px 12px;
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
            padding: 6px 12px;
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
            padding: 6px 12px;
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