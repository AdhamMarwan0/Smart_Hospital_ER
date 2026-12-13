#pragma once

#include <QMainWindow>
#include <QVector>

#include "HospitalEngine.h"

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QComboBox;
class QProgressBar;
class QTimer;
class QFrame;

class MainWindow final : public QMainWindow {
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

private:
    struct RoomWidgets {
        QFrame* card = nullptr;
        QLabel* header = nullptr;
        QLabel* status = nullptr;
        QProgressBar* progress = nullptr;
        QPushButton* action = nullptr;
    };

    HospitalEngine engine;
    QTimer* timer = nullptr;

    QLabel* waitingBadge = nullptr;
    QLabel* occupiedBadge = nullptr;
    QLabel* queueCountLabel = nullptr;
    QLabel* logCountLabel = nullptr;
    QLabel* statusHint = nullptr;
    QListWidget* queueList = nullptr;
    QListWidget* logList = nullptr;
    QLineEdit* queueSearch = nullptr;
    QLineEdit* logSearch = nullptr;
    QLineEdit* patientName = nullptr;
    QComboBox* severityCombo = nullptr;
    QPushButton* escalateButton = nullptr;
    QVector<RoomWidgets> rooms;

    void buildUi();
    void applyStyleSheet();
    QWidget* makeSectionHeader(const QString& title, QLabel*& countLabel);
    QFrame* makeRoomCard(int roomNumber);
    QFrame* makeGuideCard();
    void refreshUI();
    void refreshHeader();
    void refreshQueue();
    void refreshLog();
    void refreshRooms();
    void showStatusMessage();
    void searchQueue();
    void searchLog();
    void addPatient();
    void bumpSelectedSeverity();
    void assignRoom(int roomNumber);
    void dischargeRoom(int roomNumber);
    void selectPatientInList(QListWidget* list, Patient* patient, const QString& notFoundMessage);
};
