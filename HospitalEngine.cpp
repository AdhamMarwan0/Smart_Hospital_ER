#include "HospitalEngine.h"

#include <cmath>
#include <cctype>
#include <string>

// ===================== CustomMinHeap (implementation) =====================
CustomMinHeap::CustomMinHeap() : heapArray(nullptr), capacity(16), size(0) {
    heapArray = new Patient*[capacity];
    for (int i = 0; i < capacity; ++i) heapArray[i] = nullptr;
}

CustomMinHeap::~CustomMinHeap() {
    delete[] heapArray;   // patients are owned elsewhere
    heapArray = nullptr;
}

bool CustomMinHeap::hasHigherPriority(const Patient* a, const Patient* b) {
    if (!a) return false;
    if (!b) return true;
    if (a->severityLevel == b->severityLevel)
        return a->patientID < b->patientID;            // earlier arrival wins
    return Patient::priorityKeyForLevel(a->severityLevel) <
           Patient::priorityKeyForLevel(b->severityLevel);
}

void CustomMinHeap::resize() {
    int newCap = capacity * 2;
    Patient** bigger = new Patient*[newCap];
    for (int i = 0; i < newCap; ++i) bigger[i] = (i < size) ? heapArray[i] : nullptr;
    delete[] heapArray;
    heapArray = bigger;
    capacity = newCap;
}

void CustomMinHeap::heapifyUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (hasHigherPriority(heapArray[index], heapArray[parent])) {
            Patient* t = heapArray[index];
            heapArray[index] = heapArray[parent];
            heapArray[parent] = t;
            index = parent;
        } else break;
    }
}

void CustomMinHeap::heapifyDown(int index) {
    while (true) {
        int l = 2 * index + 1, r = 2 * index + 2, best = index;
        if (l < size && hasHigherPriority(heapArray[l], heapArray[best])) best = l;
        if (r < size && hasHigherPriority(heapArray[r], heapArray[best])) best = r;
        if (best == index) break;
        Patient* t = heapArray[index];
        heapArray[index] = heapArray[best];
        heapArray[best] = t;
        index = best;
    }
}

void CustomMinHeap::insert(Patient* patient) {
    if (!patient) return;
    if (size == capacity) resize();
    heapArray[size++] = patient;
    heapifyUp(size - 1);
}

Patient* CustomMinHeap::extractTop() {
    if (size == 0) return nullptr;
    Patient* top = heapArray[0];
    heapArray[0] = heapArray[size - 1];
    heapArray[size - 1] = nullptr;
    --size;
    if (size > 0) heapifyDown(0);
    return top;
}

Patient* CustomMinHeap::peek() const { return size == 0 ? nullptr : heapArray[0]; }

int CustomMinHeap::indexOfID(int patientID) const {
    for (int i = 0; i < size; ++i)
        if (heapArray[i] && heapArray[i]->patientID == patientID) return i;
    return -1;
}

bool CustomMinHeap::escalatePatient(int patientID) {
    int idx = indexOfID(patientID);
    if (idx < 0) return false;
    Patient* p = heapArray[idx];
    p->setSeverity(p->severityLevel + 1);   // capped at 5, updates duration
    heapifyUp(idx);
    return true;
}

bool CustomMinHeap::removeByID(int patientID) {
    int idx = indexOfID(patientID);
    if (idx < 0) return false;
    heapArray[idx] = heapArray[size - 1];
    heapArray[size - 1] = nullptr;
    --size;
    if (idx < size) { heapifyUp(idx); heapifyDown(idx); }
    return true;
}

Patient* CustomMinHeap::findByID(int patientID) const {
    int idx = indexOfID(patientID);
    return idx < 0 ? nullptr : heapArray[idx];
}

Patient* CustomMinHeap::findByName(const std::string& name) const {
    if (name.empty()) return nullptr;
    // exact match first, then partial; ties resolved by earliest arrival
    Patient* best = nullptr;
    for (int i = 0; i < size; ++i) {
        if (toLowerStr(heapArray[i]->name) == toLowerStr(name)) {
            if (!best || heapArray[i]->patientID < best->patientID) best = heapArray[i];
        }
    }
    if (best) return best;
    for (int i = 0; i < size; ++i) {
        if (containsIgnoreCase(heapArray[i]->name, name)) {
            if (!best || heapArray[i]->patientID < best->patientID) best = heapArray[i];
        }
    }
    return best;
}

Patient** CustomMinHeap::getSortedSnapshot(int& outCount) const {
    outCount = 0;
    if (size == 0) return nullptr;
    CustomMinHeap temp;                       // clone of pointers only
    for (int i = 0; i < size; ++i) temp.insert(heapArray[i]);
    Patient** sorted = new Patient*[size];
    while (!temp.isEmpty()) sorted[outCount++] = temp.extractTop();
    return sorted;
}

// ===================== CustomDoublyLinkedList (implementation) =====================
CustomDoublyLinkedList::CustomDoublyLinkedList() : head(nullptr), tail(nullptr), count(0) {}

CustomDoublyLinkedList::~CustomDoublyLinkedList() {
    DLLNode* cur = head;
    while (cur) {
        DLLNode* nxt = cur->next;
        delete cur->data;
        delete cur;
        cur = nxt;
    }
    head = tail = nullptr;
    count = 0;
}

void CustomDoublyLinkedList::append(Patient* patient) {
    if (!patient) return;
    DLLNode* node = new DLLNode(patient);
    if (!tail) { head = tail = node; }
    else { node->prev = tail; tail->next = node; tail = node; }
    ++count;
}

Patient* CustomDoublyLinkedList::findByID(int patientID) const {
    for (DLLNode* c = head; c; c = c->next)
        if (c->data->patientID == patientID) return c->data;
    return nullptr;
}

Patient* CustomDoublyLinkedList::findByName(const std::string& name) const {
    if (name.empty()) return nullptr;
    for (DLLNode* c = head; c; c = c->next)          // exact first
        if (toLowerStr(c->data->name) == toLowerStr(name)) return c->data;
    for (DLLNode* c = head; c; c = c->next)          // then partial
        if (containsIgnoreCase(c->data->name, name)) return c->data;
    return nullptr;
}

bool CustomDoublyLinkedList::removeByID(int patientID) {
    for (DLLNode* c = head; c; c = c->next) {
        if (c->data->patientID == patientID) {
            if (c->prev) c->prev->next = c->next; else head = c->next;
            if (c->next) c->next->prev = c->prev; else tail = c->prev;
            delete c->data;
            delete c;
            --count;
            return true;
        }
    }
    return false;
}

// ===================== Room (implementation) =====================
Room::Room() : roomNumber(0), state(RoomState::Free), patient(nullptr),
               elapsedSec(0.0), progressPercent(0) {}

bool Room::assign(Patient* p) {
    if (!p || state != RoomState::Free) return false;
    patient = p;
    state = RoomState::Busy;
    elapsedSec = 0.0;
    progressPercent = 0;
    p->status = PatientStatus::InTreatment;
    p->roomNumber = roomNumber;
    return true;
}

void Room::finishIfComplete() {
    if (progressPercent >= 100) {
        progressPercent = 100;
        state = RoomState::Ready;
        if (patient) patient->status = PatientStatus::ReadyForDischarge;
    }
}

void Room::advance(double seconds) {
    if (state != RoomState::Busy || !patient || seconds <= 0.0) return;
    elapsedSec += seconds;
    double interval = patient->treatmentDurationSec / 4.0;   // per 25% tick
    int steps = static_cast<int>(std::floor(elapsedSec / interval + 1e-9));
    if (steps > 4) steps = 4;
    progressPercent = steps * 25;
    finishIfComplete();
}

bool Room::tickStep() {
    if (state != RoomState::Busy || !patient) return false;
    double interval = patient->treatmentDurationSec / 4.0;
    progressPercent += 25;
    elapsedSec = (progressPercent / 25) * interval;
    finishIfComplete();
    return true;
}

Patient* Room::discharge() {
    if (state != RoomState::Ready) return nullptr;
    Patient* p = patient;
    p->status = PatientStatus::Discharged;
    p->roomNumber = 0;
    patient = nullptr;
    state = RoomState::Free;
    elapsedSec = 0.0;
    progressPercent = 0;
    return p;
}

const char* Room::colorName() const {
    switch (state) { case RoomState::Free: return "GREEN";
                     case RoomState::Busy: return "RED"; default: return "YELLOW"; }
}
const char* Room::stateName() const {
    switch (state) { case RoomState::Free: return "FREE";
                     case RoomState::Busy: return "BUSY"; default: return "READY"; }
}

// ===================== HospitalEngine (implementation) =====================
HospitalEngine::HospitalEngine() : nextPatientID(FIRST_PATIENT_ID), statusMessage("Ready") {
    for (int i = 0; i < ROOM_COUNT; ++i) rooms[i].init(i + 1);
}

Room* HospitalEngine::roomAt(int n) {
    return (n >= 1 && n <= ROOM_COUNT) ? &rooms[n - 1] : nullptr;
}
const Room* HospitalEngine::getRoom(int n) const {
    return (n >= 1 && n <= ROOM_COUNT) ? &rooms[n - 1] : nullptr;
}

Patient* HospitalEngine::addPatient(const std::string& name, int level) {
    if (name.empty()) { statusMessage = "Error: patient name is empty."; return nullptr; }
    if (level < 1 || level > 5) { statusMessage = "Error: level must be 1-5."; return nullptr; }
    Patient* p = new Patient(nextPatientID++, name, level);
    log.append(p);      // log owns it
    queue.insert(p);    // queue only references it
    statusMessage = "Added patient ID " + std::to_string(p->patientID) + " (" + name +
                    ", Lvl " + std::to_string(level) + ").";
    return p;
}

bool HospitalEngine::assignNextToRoom(int roomNumber) {
    Room* r = roomAt(roomNumber);
    if (!r) { statusMessage = "Error: invalid room number."; return false; }
    if (!r->isFree()) { statusMessage = "Error: room #" + std::to_string(roomNumber) + " is not free."; return false; }
    if (queue.isEmpty()) { statusMessage = "Error: no patients waiting."; return false; }
    Patient* p = queue.extractTop();
    r->assign(p);
    statusMessage = "Assigned Patient ID " + std::to_string(p->patientID) + " (" + p->name +
                    ", Lvl " + std::to_string(p->severityLevel) + ") to Room #" +
                    std::to_string(roomNumber) + ".";
    return true;
}

bool HospitalEngine::dischargeRoom(int roomNumber) {
    Room* r = roomAt(roomNumber);
    if (!r) { statusMessage = "Error: invalid room number."; return false; }
    if (!r->isReady()) { statusMessage = "Error: room #" + std::to_string(roomNumber) + " is not ready for discharge."; return false; }
    Patient* p = r->discharge();
    statusMessage = "Discharged Patient ID " + std::to_string(p->patientID) + " (" + p->name +
                    ") from Room #" + std::to_string(roomNumber) + ".";
    return true;
}

void HospitalEngine::advanceTime(double seconds) {
    for (int i = 0; i < ROOM_COUNT; ++i) rooms[i].advance(seconds);
}

bool HospitalEngine::tickRoom(int roomNumber) {
    Room* r = roomAt(roomNumber);
    return r ? r->tickStep() : false;
}

bool HospitalEngine::escalatePatient(int patientID) {
    Patient* p = log.findByID(patientID);
    if (!p) { statusMessage = "Error: patient not found."; return false; }
    if (p->status != PatientStatus::Waiting) { statusMessage = "Error: only waiting patients can be escalated."; return false; }
    if (p->severityLevel >= 5) { statusMessage = "Error: patient already at Level 5."; return false; }
    // Heap and list share the same Patient object, so one update is seen by both;
    // the heap call also restores heap order immediately.
    if (!queue.escalatePatient(patientID)) { statusMessage = "Error: patient not in queue."; return false; }
    statusMessage = "Escalated Patient ID " + std::to_string(patientID) + " to Lvl " +
                    std::to_string(p->severityLevel) + ".";
    return true;
}

Patient* HospitalEngine::searchQueueByID(int id) const { return queue.findByID(id); }
Patient* HospitalEngine::searchQueueByName(const std::string& n) const { return queue.findByName(n); }
Patient* HospitalEngine::searchLogByID(int id) const { return log.findByID(id); }
Patient* HospitalEngine::searchLogByName(const std::string& n) const { return log.findByName(n); }
Patient** HospitalEngine::getQueueSnapshot(int& count) const { return queue.getSortedSnapshot(count); }

int HospitalEngine::getOccupiedRooms() const {
    int n = 0;
    for (int i = 0; i < ROOM_COUNT; ++i) if (!rooms[i].isFree()) ++n;
    return n;
}
