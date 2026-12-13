#include "MainWindow.h"
#include <QColor>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollBar>
#include <QStatusBar>
#include <QSizePolicy>
#include <QSpacerItem>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>
#include <QFrame>

#include <algorithm>

namespace {
QString qs(const std::string& value) { return QString::fromStdString(value); }

QString patientSummary(const Patient* patient) {
    if (!patient) return {};
    return QStringLiteral("ID: %1  |  Lvl %2")
        .arg(patient->patientID)
        .arg(patient->severityLevel);
}

QString roomStatusText(const Room* room) {
    if (!room) return QStringLiteral("UNKNOWN");
    if (room->isFree()) return QStringLiteral("FREE");
    if (room->isBusy()) return QStringLiteral("TREATING");
    return QStringLiteral("READY");
}
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("Smart Hospital ER Triage & Ward System"));
    resize(1600, 980);
    setMinimumSize(1180, 760);
    buildUi();
    applyStyleSheet();

    timer = new QTimer(this);
    timer->setInterval(250);
    connect(timer, &QTimer::timeout, this, [this] {
        engine.advanceTime(0.25);
        refreshUI();
    });
    timer->start();
    refreshUI();
}

void MainWindow::buildUi() {
    auto* root = new QWidget(this);
    root->setObjectName(QStringLiteral("root"));
    auto* page = new QVBoxLayout(root);
    page->setContentsMargins(22, 18, 22, 14);
    page->setSpacing(14);

    auto* header = new QFrame;
    header->setObjectName(QStringLiteral("headerBar"));
    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(20, 15, 20, 15);
    headerLayout->setSpacing(10);

    auto* titleColumn = new QVBoxLayout;
    titleColumn->setSpacing(2);
    auto* eyebrow = new QLabel(QStringLiteral("CLINICAL COMMAND CENTER"));
    eyebrow->setObjectName(QStringLiteral("eyebrow"));
    auto* title = new QLabel(QStringLiteral("SMART HOSPITAL ER TRIAGE & WARD SYSTEM"));
    title->setObjectName(QStringLiteral("appTitle"));
    titleColumn->addWidget(eyebrow);
    titleColumn->addWidget(title);
    headerLayout->addLayout(titleColumn);
    headerLayout->addStretch();

    waitingBadge = new QLabel;
    waitingBadge->setObjectName(QStringLiteral("pillBadge"));
    occupiedBadge = new QLabel;
    occupiedBadge->setObjectName(QStringLiteral("pillBadge"));
    headerLayout->addWidget(waitingBadge);
    headerLayout->addWidget(occupiedBadge);
    page->addWidget(header);

    auto* mainRow = new QHBoxLayout;
    mainRow->setSpacing(14);

    // Left column: live priority queue and guide.
    auto* leftColumn = new QVBoxLayout;
    leftColumn->setSpacing(14);
    auto* queuePanel = new QFrame;
    queuePanel->setObjectName(QStringLiteral("panel"));
    auto* queueLayout = new QVBoxLayout(queuePanel);
    queueLayout->setContentsMargins(14, 14, 14, 14);
    queueLayout->setSpacing(10);
    queueLayout->addWidget(makeSectionHeader(QStringLiteral("PRIORITY TRIAGE QUEUE"), queueCountLabel));

    auto* queueSearchRow = new QHBoxLayout;
    queueSearchRow->setSpacing(8);
    queueSearch = new QLineEdit;
    queueSearch->setPlaceholderText(QStringLiteral("Search ID or Name..."));
    auto* queueSearchButton = new QPushButton(QStringLiteral("Search"));
    queueSearchButton->setObjectName(QStringLiteral("secondaryButton"));
    queueSearchRow->addWidget(queueSearch, 1);
    queueSearchRow->addWidget(queueSearchButton);
    queueLayout->addLayout(queueSearchRow);

    queueList = new QListWidget;
    queueList->setObjectName(QStringLiteral("queueList"));
    queueList->setSelectionMode(QAbstractItemView::SingleSelection);
    queueLayout->addWidget(queueList, 1);
    leftColumn->addWidget(queuePanel, 1);
    leftColumn->addWidget(makeGuideCard());

    // Center column: room grid and intake.
    auto* centerColumn = new QVBoxLayout;
    centerColumn->setSpacing(14);
    auto* wardPanel = new QFrame;
    wardPanel->setObjectName(QStringLiteral("panel"));
    auto* wardLayout = new QVBoxLayout(wardPanel);
    wardLayout->setContentsMargins(14, 14, 14, 14);
    wardLayout->setSpacing(10);
    auto* wardHeader = new QHBoxLayout;
    auto* wardTitle = new QLabel(QStringLiteral("10-ROOM WARD OVERVIEW"));
    wardTitle->setObjectName(QStringLiteral("sectionTitle"));
    auto* liveLabel = new QLabel(QStringLiteral("● LIVE"));
    liveLabel->setObjectName(QStringLiteral("liveLabel"));
    wardHeader->addWidget(wardTitle);
    wardHeader->addStretch();
    wardHeader->addWidget(liveLabel);
    wardLayout->addLayout(wardHeader);

    auto* grid = new QGridLayout;
    grid->setHorizontalSpacing(10);
    grid->setVerticalSpacing(10);
    for (int room = 1; room <= HospitalEngine::ROOM_COUNT; ++room) {
        auto* card = makeRoomCard(room);
        rooms.push_back({
            card,
            card->findChild<QLabel*>(QStringLiteral("roomHeader")),
            card->findChild<QLabel*>(QStringLiteral("roomStatus")),
            card->findChild<QProgressBar*>(QStringLiteral("roomProgress")),
            card->findChild<QPushButton*>(QStringLiteral("roomAction"))
        });
        const int index = room - 1;
        grid->addWidget(card, index / 5, index % 5);
    }
    wardLayout->addLayout(grid, 1);
    centerColumn->addWidget(wardPanel, 1);

    auto* intakePanel = new QFrame;
    intakePanel->setObjectName(QStringLiteral("panel"));
    auto* intakeLayout = new QHBoxLayout(intakePanel);
    intakeLayout->setContentsMargins(14, 12, 14, 12);
    intakeLayout->setSpacing(9);
    auto* intakeTitle = new QLabel(QStringLiteral("NEW PATIENT INTAKE"));
    intakeTitle->setObjectName(QStringLiteral("sectionTitle"));
    patientName = new QLineEdit;
    patientName->setPlaceholderText(QStringLiteral("Enter patient full name..."));
    severityCombo = new QComboBox;
    severityCombo->addItems({
        QStringLiteral("Level 1 - Minor (5s)"),
        QStringLiteral("Level 2 - Mild (8s)"),
        QStringLiteral("Level 3 - Moderate (12s)"),
        QStringLiteral("Level 4 - Severe (16s)"),
        QStringLiteral("Level 5 - Critical (20s)")
    });
    auto* addButton = new QPushButton(QStringLiteral("Add Patient"));
    addButton->setObjectName(QStringLiteral("primaryButton"));
    intakeLayout->addWidget(intakeTitle);
    intakeLayout->addSpacing(8);
    intakeLayout->addWidget(patientName, 1);
    intakeLayout->addWidget(severityCombo);
    intakeLayout->addWidget(addButton);
    centerColumn->addWidget(intakePanel);

    // Right column: chronological audit log.
    auto* rightColumn = new QVBoxLayout;
    rightColumn->setSpacing(14);
    auto* logPanel = new QFrame;
    logPanel->setObjectName(QStringLiteral("panel"));
    auto* logLayout = new QVBoxLayout(logPanel);
    logLayout->setContentsMargins(14, 14, 14, 14);
    logLayout->setSpacing(10);
    logLayout->addWidget(makeSectionHeader(QStringLiteral("ARRIVAL & AUDIT LOG"), logCountLabel));

    auto* logSearchRow = new QHBoxLayout;
    logSearchRow->setSpacing(8);
    logSearch = new QLineEdit;
    logSearch->setPlaceholderText(QStringLiteral("Search ID or Name..."));
    auto* logSearchButton = new QPushButton(QStringLiteral("Search"));
    logSearchButton->setObjectName(QStringLiteral("secondaryButton"));
    logSearchRow->addWidget(logSearch, 1);
    logSearchRow->addWidget(logSearchButton);
    logLayout->addLayout(logSearchRow);

    logList = new QListWidget;
    logList->setObjectName(QStringLiteral("logList"));
    logList->setSelectionMode(QAbstractItemView::SingleSelection);
    logLayout->addWidget(logList, 1);
    escalateButton = new QPushButton(QStringLiteral("Bump Severity (+1)"));
    escalateButton->setObjectName(QStringLiteral("accentButton"));
    escalateButton->setEnabled(false);
    logLayout->addWidget(escalateButton);
    rightColumn->addWidget(logPanel, 1);

    mainRow->addLayout(leftColumn, 25);
    mainRow->addLayout(centerColumn, 50);
    mainRow->addLayout(rightColumn, 25);
    page->addLayout(mainRow, 1);

    statusHint = new QLabel;
    statusHint->setObjectName(QStringLiteral("statusHint"));
    page->addWidget(statusHint);
    setCentralWidget(root);

    connect(queueSearchButton, &QPushButton::clicked, this, &MainWindow::searchQueue);
    connect(queueSearch, &QLineEdit::returnPressed, this, &MainWindow::searchQueue);
    connect(logSearchButton, &QPushButton::clicked, this, &MainWindow::searchLog);
    connect(logSearch, &QLineEdit::returnPressed, this, &MainWindow::searchLog);
    connect(addButton, &QPushButton::clicked, this, &MainWindow::addPatient);
    connect(patientName, &QLineEdit::returnPressed, this, &MainWindow::addPatient);
    connect(escalateButton, &QPushButton::clicked, this, &MainWindow::bumpSelectedSeverity);
    connect(logList, &QListWidget::itemSelectionChanged, this, [this] {
        escalateButton->setEnabled(logList->currentItem() != nullptr);
    });
}

QWidget* MainWindow::makeSectionHeader(const QString& title, QLabel*& countLabel) {
    auto* row = new QWidget;
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    auto* label = new QLabel(title);
    label->setObjectName(QStringLiteral("sectionTitle"));
    countLabel = new QLabel;
    countLabel->setObjectName(QStringLiteral("sectionCount"));
    layout->addWidget(label);
    layout->addStretch();
    layout->addWidget(countLabel);
    return row;
}

QFrame* MainWindow::makeRoomCard(int roomNumber) {
    auto* card = new QFrame;
    card->setObjectName(QStringLiteral("roomCard"));
    card->setMinimumHeight(185);
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(11, 10, 11, 11);
    layout->setSpacing(8);

    auto* header = new QLabel;
    header->setObjectName(QStringLiteral("roomHeader"));
    header->setProperty("roomNumber", roomNumber);
    layout->addWidget(header);

    auto* stateRow = new QHBoxLayout;
    stateRow->setSpacing(8);
    auto* status = new QLabel;
    status->setObjectName(QStringLiteral("roomStatus"));
    status->setAlignment(Qt::AlignCenter);
    status->setMinimumHeight(62);
    status->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    auto* progress = new QProgressBar;
    progress->setObjectName(QStringLiteral("roomProgress"));
    progress->setOrientation(Qt::Vertical);
    progress->setRange(0, 100);
    progress->setTextVisible(true);
    progress->setFormat(QStringLiteral("%p%"));
    progress->setFixedWidth(28);
    stateRow->addWidget(status, 1);
    stateRow->addWidget(progress, 0, Qt::AlignCenter);
    layout->addLayout(stateRow, 1);

    auto* action = new QPushButton;
    action->setObjectName(QStringLiteral("roomAction"));
    action->setProperty("roomNumber", roomNumber);
    layout->addWidget(action);
    connect(action, &QPushButton::clicked, this, [this, roomNumber] {
        const Room* room = engine.getRoom(roomNumber);
        if (room && room->isReady()) dischargeRoom(roomNumber);
        else assignRoom(roomNumber);
    });
    return card;
}

QFrame* MainWindow::makeGuideCard() {
    auto* card = new QFrame;
    card->setObjectName(QStringLiteral("panel"));
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(7);
    auto* title = new QLabel(QStringLiteral("SEVERITY TRIAGE GUIDE"));
    title->setObjectName(QStringLiteral("sectionTitle"));
    layout->addWidget(title);

    const QStringList entries = {
        QStringLiteral("Lvl 1  (5s)   —  Cold / Minor injury"),
        QStringLiteral("Lvl 2  (8s)   —  Mild fever / Minor sprain"),
        QStringLiteral("Lvl 3  (12s)  —  Moderate fracture / Deep laceration"),
        QStringLiteral("Lvl 4  (16s)  —  Severe trauma / Acute pain"),
        QStringLiteral("Lvl 5  (20s)  —  Critical crisis / Life-threatening emergency")
    };
    for (int i = 0; i < entries.size(); ++i) {
        auto* row = new QLabel(entries.at(i));
        row->setObjectName(QStringLiteral("guideLevel%1").arg(i + 1));
        row->setWordWrap(true);
        layout->addWidget(row);
    }
    return card;
}

void MainWindow::applyStyleSheet() {
    setStyleSheet(QStringLiteral(R"QSS(
        * { font-family: "Segoe UI", "Noto Sans", sans-serif; }
        QMainWindow, QWidget#root { background: #0f172a; color: #f8fafc; }
        QFrame#headerBar, QFrame#panel, QFrame#roomCard {
            background: #1e293b; border: 1px solid #334155; border-radius: 12px;
        }
        QFrame#headerBar { border-color: #24506b; }
        QLabel#eyebrow { color: #38bdf8; font-size: 9pt; font-weight: 700; letter-spacing: 1px; }
        QLabel#appTitle { color: #f8fafc; font-size: 16pt; font-weight: 700; }
        QLabel#pillBadge { background: #0f3b53; color: #7dd3fc; border: 1px solid #0369a1; border-radius: 15px; padding: 7px 12px; font-weight: 700; }
        QLabel#sectionTitle { color: #f8fafc; font-size: 11pt; font-weight: 700; letter-spacing: .3px; }
        QLabel#sectionCount { color: #94a3b8; font-size: 9pt; }
        QLabel#liveLabel { color: #34d399; font-size: 9pt; font-weight: 700; }
        QLabel#statusHint { color: #94a3b8; padding: 2px 4px; font-size: 9pt; }
        QLineEdit, QComboBox { background: #0f172a; color: #f8fafc; border: 1px solid #334155; border-radius: 8px; padding: 6px 10px; min-height: 20px; }
        QLineEdit:focus, QComboBox:focus { border: 1px solid #38bdf8; }
        QComboBox QAbstractItemView { background: #1e293b; color: #f8fafc; selection-background-color: #0284c7; }
        QPushButton { background: #334155; color: #f8fafc; border: 1px solid #475569; border-radius: 8px; padding: 7px 12px; font-weight: 700; }
        QPushButton:hover { background: #475569; border-color: #64748b; }
        QPushButton:pressed { background: #1e40af; }
        QPushButton:disabled { background: #1e293b; color: #64748b; border-color: #334155; }
        QPushButton#primaryButton { background: #0284c7; border-color: #38bdf8; }
        QPushButton#primaryButton:hover { background: #0ea5e9; }
        QPushButton#secondaryButton { padding: 6px 11px; }
        QPushButton#accentButton { background: #0e7490; border-color: #22d3ee; color: #ecfeff; }
        QPushButton#accentButton:hover { background: #0891b2; }
        QPushButton#roomAction[roomState="free"] { background: #047857; border-color: #34d399; }
        QPushButton#roomAction[roomState="ready"] { background: #b45309; border-color: #fbbf24; }
        QListWidget { background: #0f172a; border: none; border-radius: 8px; outline: none; padding: 3px; }
        QListWidget::item { color: #cbd5e1; padding: 7px 8px; border-radius: 6px; margin: 1px 0; }
        QListWidget::item:hover { background: #263348; }
        QListWidget::item:selected { background: #0284c7; color: white; }
        QScrollBar:vertical { width: 8px; background: transparent; margin: 2px; }
        QScrollBar::handle:vertical { background: #475569; border-radius: 4px; min-height: 25px; }
        QScrollBar::handle:vertical:hover { background: #64748b; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QLabel#roomHeader { color: #94a3b8; font-size: 9pt; font-weight: 700; }
        QLabel#roomStatus { border-radius: 10px; font-size: 15pt; font-weight: 800; padding: 9px; }
        QProgressBar#roomProgress { background: #0f172a; border: 1px solid #334155; border-radius: 7px; color: #e0f2fe; font-size: 7pt; font-weight: 700; }
        QProgressBar#roomProgress::chunk { background: #10b981; border-radius: 6px; }
        QLabel#guideLevel1 { color: #86efac; } QLabel#guideLevel2 { color: #bef264; }
        QLabel#guideLevel3 { color: #facc15; } QLabel#guideLevel4 { color: #fbbf24; } QLabel#guideLevel5 { color: #f87171; }
    )QSS"));
}

void MainWindow::refreshUI() {
    refreshHeader();
    refreshQueue();
    refreshLog();
    refreshRooms();
    showStatusMessage();
}

void MainWindow::refreshHeader() {
    waitingBadge->setText(QStringLiteral("Waiting: %1").arg(engine.getWaitingCount()));
    occupiedBadge->setText(QStringLiteral("Occupied Rooms: %1/%2")
                           .arg(engine.getOccupiedRooms()).arg(HospitalEngine::ROOM_COUNT));
    queueCountLabel->setText(QStringLiteral("%1 waiting").arg(engine.getWaitingCount()));
    logCountLabel->setText(QStringLiteral("%1 records").arg(engine.getLogCount()));
}

void MainWindow::refreshQueue() {
    const int selectedId = queueList->currentItem()
        ? queueList->currentItem()->data(Qt::UserRole).toInt() : -1;
    queueList->clear();
    int count = 0;
    Patient** snapshot = engine.getQueueSnapshot(count);
    for (int i = 0; i < count; ++i) {
        Patient* patient = snapshot[i];
        auto* item = new QListWidgetItem(
            QStringLiteral("#%1  •  ID %2  |  %3  (Lvl %4)")
                .arg(i + 1, 2, 10, QLatin1Char('0'))
                .arg(patient->patientID)
                .arg(qs(patient->name))
                .arg(patient->severityLevel));
        item->setData(Qt::UserRole, patient->patientID);
        if (patient->severityLevel >= 5) item->setForeground(QColor("#f87171"));
        else if (patient->severityLevel == 4) item->setForeground(QColor("#fbbf24"));
        queueList->addItem(item);
        if (patient->patientID == selectedId) queueList->setCurrentItem(item);
    }
    delete[] snapshot;
}

void MainWindow::refreshLog() {
    const int selectedId = logList->currentItem()
        ? logList->currentItem()->data(Qt::UserRole).toInt() : -1;
    logList->clear();
    int index = 1;
    for (const DLLNode* node = engine.getLogHead(); node; node = node->next, ++index) {
        Patient* patient = node->data;
        auto* item = new QListWidgetItem(
            QStringLiteral("[%1]  •  ID %2  |  %3  |  Lvl %4  |  %5")
                .arg(index, 2, 10, QLatin1Char('0'))
                .arg(patient->patientID)
                .arg(qs(patient->name))
                .arg(patient->severityLevel)
                .arg(QString::fromLatin1(statusToString(patient->status))));
        item->setData(Qt::UserRole, patient->patientID);
        if (patient->severityLevel >= 5) item->setForeground(QColor("#f87171"));
        else if (patient->severityLevel == 4) item->setForeground(QColor("#fbbf24"));
        logList->addItem(item);
        if (patient->patientID == selectedId) logList->setCurrentItem(item);
    }
    escalateButton->setEnabled(logList->currentItem() != nullptr &&
                                logList->currentItem()->data(Qt::UserRole).isValid());
}

void MainWindow::refreshRooms() {
    for (int i = 0; i < rooms.size(); ++i) {
        const int roomNumber = i + 1;
        const Room* room = engine.getRoom(roomNumber);
        if (!room) continue;
        Patient* patient = room->getPatient();
        const QString state = roomStatusText(room).toLower();
        rooms[i].header->setText(patient
            ? QStringLiteral("ROOM #%1   %2").arg(roomNumber).arg(patientSummary(patient))
            : QStringLiteral("ROOM #%1   AVAILABLE").arg(roomNumber));
        rooms[i].status->setText(roomStatusText(room));
        rooms[i].progress->setValue(room->getProgress());
        rooms[i].action->setProperty("roomState", state);
        rooms[i].action->style()->unpolish(rooms[i].action);
        rooms[i].action->style()->polish(rooms[i].action);

        if (room->isFree()) {
            rooms[i].status->setStyleSheet(QStringLiteral("background:#10b981;color:#022c22;"));
            rooms[i].action->setText(QStringLiteral("Assign Next"));
            rooms[i].action->setEnabled(true);
        } else if (room->isBusy()) {
            rooms[i].status->setStyleSheet(QStringLiteral("background:#ef4444;color:#ffffff;"));
            rooms[i].action->setText(QStringLiteral("In Progress..."));
            rooms[i].action->setEnabled(false);
        } else {
            rooms[i].status->setStyleSheet(QStringLiteral("background:#f59e0b;color:#451a03;"));
            rooms[i].action->setText(QStringLiteral("Discharge"));
            rooms[i].action->setEnabled(true);
        }
    }
}

void MainWindow::showStatusMessage() {
    const QString message = qs(engine.getStatusMessage());
    statusBar()->showMessage(message);
    statusHint->setText(message);
}

void MainWindow::selectPatientInList(QListWidget* list, Patient* patient, const QString& notFoundMessage) {
    if (!patient) {
        statusBar()->showMessage(notFoundMessage);
        statusHint->setText(notFoundMessage);
        return;
    }
    for (int i = 0; i < list->count(); ++i) {
        auto* item = list->item(i);
        if (item->data(Qt::UserRole).toInt() == patient->patientID) {
            list->setCurrentItem(item);
            list->scrollToItem(item, QAbstractItemView::PositionAtCenter);
            return;
        }
    }
    statusBar()->showMessage(notFoundMessage);
    statusHint->setText(notFoundMessage);
}

void MainWindow::searchQueue() {
    const QString query = queueSearch->text().trimmed();
    if (query.isEmpty()) return;
    Patient* patient = nullptr;
    bool numeric = false;
    query.toInt(&numeric);
    if (numeric) patient = engine.searchQueueByID(query.toInt());
    else patient = engine.searchQueueByName(query.toStdString());
    selectPatientInList(queueList, patient, QStringLiteral("Not found in queue"));
}

void MainWindow::searchLog() {
    const QString query = logSearch->text().trimmed();
    if (query.isEmpty()) return;
    Patient* patient = nullptr;
    bool numeric = false;
    query.toInt(&numeric);
    if (numeric) patient = engine.searchLogByID(query.toInt());
    else patient = engine.searchLogByName(query.toStdString());
    selectPatientInList(logList, patient, QStringLiteral("Not found in log"));
}

void MainWindow::addPatient() {
    const QString name = patientName->text().trimmed();
    Patient* patient = engine.addPatient(name.toStdString(), severityCombo->currentIndex() + 1);
    if (patient) patientName->clear();
    refreshUI();
}

void MainWindow::bumpSelectedSeverity() {
    if (!logList->currentItem()) return;
    const int id = logList->currentItem()->data(Qt::UserRole).toInt();
    engine.escalatePatient(id);
    refreshUI();
}

void MainWindow::assignRoom(int roomNumber) {
    engine.assignNextToRoom(roomNumber);
    refreshUI();
}

void MainWindow::dischargeRoom(int roomNumber) {
    engine.dischargeRoom(roomNumber);
    refreshUI();
}
