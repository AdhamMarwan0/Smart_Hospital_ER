#pragma once

// Smart Hospital ER Triage & Ward Management System - Backend Core (single file)
// Pure C++17. Build: Visual Studio 2022 -> Console App -> paste into main.cpp -> Ctrl+F5
#include <string>
#include <cctype>
#include <cmath>

// ===================== Patient =====================
enum class PatientStatus { Waiting, InTreatment, ReadyForDischarge, Discharged };

inline const char* statusToString(PatientStatus s) {
    switch (s) {
        case PatientStatus::Waiting:           return "Waiting";
        case PatientStatus::InTreatment:       return "In Treatment";
        case PatientStatus::ReadyForDischarge: return "Ready For Discharge";
        case PatientStatus::Discharged:        return "Discharged";
    }
    return "Unknown";
}

struct Patient {
    int           patientID;            // sequential, starts at 200
    std::string   name;
    int           severityLevel;        // 1 (lowest) .. 5 (highest)
    int           treatmentDurationSec; // 5 / 8 / 12 / 16 / 20
    PatientStatus status;
    int           roomNumber;           // 0 = none, otherwise 1..10

    Patient(int id, const std::string& n, int level)
        : patientID(id), name(n), severityLevel(1), treatmentDurationSec(5),
          status(PatientStatus::Waiting), roomNumber(0) {
        setSeverity(level);
    }

    static int durationForLevel(int level) {
        switch (level) { case 1: return 5; case 2: return 8; case 3: return 12;
                         case 4: return 16; default: return 20; }
    }
    // Internal heap key: Level 5 -> 1 (highest priority) ... Level 1 -> 5
    static int priorityKeyForLevel(int level) { return 6 - level; }

    void setSeverity(int level) {
        if (level < 1) level = 1;
        if (level > 5) level = 5;
        severityLevel = level;
        treatmentDurationSec = durationForLevel(level);
    }
};

// ===================== String helpers =====================
inline std::string toLowerStr(const std::string& s) {
    std::string r = s;
    for (std::size_t i = 0; i < r.size(); ++i)
        r[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(r[i])));
    return r;
}
// Case-insensitive partial (substring) match; exact match is a special case.
inline bool containsIgnoreCase(const std::string& text, const std::string& part) {
    if (part.empty()) return false;
    return toLowerStr(text).find(toLowerStr(part)) != std::string::npos;
}

// ===================== CustomMinHeap (declaration) =====================
// Priority triage queue. Does NOT own the Patient objects (the arrival list does).
class CustomMinHeap {
public:
    CustomMinHeap();
    ~CustomMinHeap();
    CustomMinHeap(const CustomMinHeap&) = delete;
    CustomMinHeap& operator=(const CustomMinHeap&) = delete;

    void     insert(Patient* patient);                 // O(log n)
    Patient* extractTop();                             // O(log n), nullptr if empty
    Patient* peek() const;                             // O(1)
    bool     escalatePatient(int patientID);           // +1 level (cap 5), heapifyUp
    bool     removeByID(int patientID);
    Patient* findByID(int patientID) const;
    Patient* findByName(const std::string& name) const;
    Patient** getSortedSnapshot(int& outCount) const;  // caller delete[]s the array
    bool     isEmpty() const { return size == 0; }
    int      getSize() const { return size; }

private:
    Patient** heapArray;
    int       capacity;
    int       size;

    static bool hasHigherPriority(const Patient* a, const Patient* b);
    void heapifyUp(int index);
    void heapifyDown(int index);
    void resize();
    int  indexOfID(int patientID) const;
};

// ===================== CustomDoublyLinkedList (declaration) =====================
struct DLLNode {
    Patient* data;
    DLLNode* prev;
    DLLNode* next;
    explicit DLLNode(Patient* p) : data(p), prev(nullptr), next(nullptr) {}
};

// Chronological arrival & audit registry. OWNS all Patient objects.
class CustomDoublyLinkedList {
public:
    CustomDoublyLinkedList();
    ~CustomDoublyLinkedList();
    CustomDoublyLinkedList(const CustomDoublyLinkedList&) = delete;
    CustomDoublyLinkedList& operator=(const CustomDoublyLinkedList&) = delete;

    void     append(Patient* patient);                 // O(1)
    Patient* findByID(int patientID) const;            // O(n)
    Patient* findByName(const std::string& name) const;// O(n), case-insensitive
    bool     removeByID(int patientID);                // deletes node AND patient
    DLLNode* getHead() const { return head; }
    DLLNode* getTail() const { return tail; }
    int      getCount() const { return count; }
    bool     isEmpty() const { return count == 0; }

private:
    DLLNode* head;
    DLLNode* tail;
    int      count;
};

// ===================== Room (declaration) =====================
enum class RoomState { Free, Busy, Ready };   // GREEN, RED, YELLOW

// One manual-dispatch ward room. Does not own the patient.
class Room {
public:
    Room();
    void init(int number) { roomNumber = number; }

    bool assign(Patient* p);          // Free -> Busy (progress 0%)
    void advance(double seconds);     // real/simulated time; moves in 25% steps
    bool tickStep();                  // force exactly one 25% step (Busy only)
    Patient* discharge();             // Ready -> Free, returns the patient

    int       getRoomNumber() const { return roomNumber; }
    RoomState getState() const { return state; }
    int       getProgress() const { return progressPercent; }
    Patient*  getPatient() const { return patient; }
    bool isFree()  const { return state == RoomState::Free; }
    bool isBusy()  const { return state == RoomState::Busy; }
    bool isReady() const { return state == RoomState::Ready; }
    const char* colorName() const;
    const char* stateName() const;

private:
    int       roomNumber;
    RoomState state;
    Patient*  patient;
    double    elapsedSec;
    int       progressPercent;   // 0,25,50,75,100
    void      finishIfComplete();
};

// ===================== HospitalEngine (declaration) =====================
// Decoupled controller: a GUI binds only to this public API.
class HospitalEngine {
public:
    static const int ROOM_COUNT = 10;
    static const int FIRST_PATIENT_ID = 200;

    HospitalEngine();
    HospitalEngine(const HospitalEngine&) = delete;
    HospitalEngine& operator=(const HospitalEngine&) = delete;

    // --- Intake ---
    Patient* addPatient(const std::string& name, int level);  // nullptr on invalid input
    // --- Manual dispatch ---
    bool assignNextToRoom(int roomNumber);   // GREEN room pulls #1 patient from heap
    bool dischargeRoom(int roomNumber);      // YELLOW room -> discharge, back to GREEN
    // --- Time ---
    void advanceTime(double seconds);        // all busy rooms
    bool tickRoom(int roomNumber);           // one 25% step on one room
    // --- Escalation (+1 Lvl) in BOTH structures ---
    bool escalatePatient(int patientID);
    // --- Search ---
    Patient* searchQueueByID(int id) const;
    Patient* searchQueueByName(const std::string& name) const;
    Patient* searchLogByID(int id) const;
    Patient* searchLogByName(const std::string& name) const;
    // --- Queries for the UI zones ---
    Patient** getQueueSnapshot(int& count) const;   // caller delete[]s
    const DLLNode* getLogHead() const { return log.getHead(); }
    int getLogCount() const { return log.getCount(); }
    int getWaitingCount() const { return queue.getSize(); }
    int getOccupiedRooms() const;                   // Busy + Ready
    const Room* getRoom(int roomNumber) const;      // 1..10, nullptr if invalid
    int peekNextID() const { return nextPatientID; }
    const std::string& getStatusMessage() const { return statusMessage; }

private:
    CustomMinHeap          queue;
    CustomDoublyLinkedList log;
    Room                   rooms[ROOM_COUNT];
    int                    nextPatientID;
    std::string            statusMessage;
    Room* roomAt(int n);
};
