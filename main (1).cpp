#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <queue>
#include <vector>

using namespace std;

struct Patient {
    int id;
    string name;
    int severity;
    string condition;
    Patient* next;

    Patient(int i, string n, int s, string c) {
        id = i;
        name = n;
        severity = s;
        condition = c;
        next = nullptr;
    }
};

struct HistoryEntry {
    string action;
    int id;
    string name;
    int severity;
    string condition;
};

struct PriorityItem {
    int severity;
    int id;
    string name;
    string condition;

    bool operator>(const PriorityItem& other) const {
        if (severity != other.severity) {
            return severity > other.severity;
        }
        return id > other.id;
    }
};

class HospitalSystem {
private:
    Patient* head;
    vector<HistoryEntry> actionStack;
    priority_queue<PriorityItem, vector<PriorityItem>, greater<PriorityItem>> triageQueue;
    string filename;

    void pushHistory(string action, Patient* p) {
        HistoryEntry entry;
        entry.action = action;
        entry.id = p->id;
        entry.name = p->name;
        entry.severity = p->severity;
        entry.condition = p->condition;
        actionStack.push_back(entry);
    }

    void rebuildTriageQueue() {
        while (!triageQueue.empty()) {
            triageQueue.pop();
        }
        Patient* curr = head;
        while (curr != nullptr) {
            PriorityItem item;
            item.severity = curr->severity;
            item.id = curr->id;
            item.name = curr->name;
            item.condition = curr->condition;
            triageQueue.push(item);
            curr = curr->next;
        }
    }

    Patient* findPatientById(int id) {
        Patient* curr = head;
        while (curr != nullptr) {
            if (curr->id == id) {
                return curr;
            }
            curr = curr->next;
        }
        return nullptr;
    }

public:
    HospitalSystem(string file = "patients_data.txt") {
        head = nullptr;
        filename = file;
        loadFromFile();
    }

    ~HospitalSystem() {
        Patient* curr = head;
        while (curr != nullptr) {
            Patient* temp = curr;
            curr = curr->next;
            delete temp;
        }
    }

    void addPatient(int id, string name, int severity, string condition, bool recordHistory = true) {
        if (findPatientById(id) != nullptr) {
            cout << "Patient with ID " << id << " already exists." << endl;
            return;
        }
        if (severity < 1 || severity > 5) {
            cout << "Invalid severity. Enter a value from 1 (critical) to 5 (minor)." << endl;
            return;
        }

        Patient* newNode = new Patient(id, name, severity, condition);
        if (head == nullptr) {
            head = newNode;
        } else {
            Patient* curr = head;
            while (curr->next != nullptr) {
                curr = curr->next;
            }
            curr->next = newNode;
        }

        PriorityItem item;
        item.severity = severity;
        item.id = id;
        item.name = name;
        item.condition = condition;
        triageQueue.push(item);

        if (recordHistory) {
            pushHistory("ADD", newNode);
            saveToFile();
        }
        cout << "Patient added successfully." << endl;
    }

    void editPatient(int id, string newName, int newSeverity, string newCondition) {
        Patient* target = findPatientById(id);
        if (target == nullptr) {
            cout << "Patient not found." << endl;
            return;
        }
        if (newSeverity < 1 || newSeverity > 5) {
            cout << "Invalid severity. Enter a value from 1 (critical) to 5 (minor)." << endl;
            return;
        }

        pushHistory("EDIT", target);
        target->name = newName;
        target->severity = newSeverity;
        target->condition = newCondition;

        rebuildTriageQueue();
        saveToFile();
        cout << "Patient updated successfully." << endl;
    }

    void deletePatient(int id) {
        if (head == nullptr) {
            cout << "No patient records available." << endl;
            return;
        }

        Patient* curr = head;
        Patient* prev = nullptr;

        while (curr != nullptr && curr->id != id) {
            prev = curr;
            curr = curr->next;
        }

        if (curr == nullptr) {
            cout << "Patient not found." << endl;
            return;
        }

        pushHistory("DELETE", curr);

        if (prev == nullptr) {
            head = curr->next;
        } else {
            prev->next = curr->next;
        }

        delete curr;
        rebuildTriageQueue();
        saveToFile();
        cout << "Patient deleted successfully." << endl;
    }

    void searchPatient(int id) {
        Patient* target = findPatientById(id);
        if (target == nullptr) {
            cout << "Patient not found." << endl;
            return;
        }
        cout << "ID: " << target->id
             << " | Name: " << target->name
             << " | Severity: " << target->severity
             << " | Condition: " << target->condition << endl;
    }

    void printAllPatients() {
        if (head == nullptr) {
            cout << "No patient records found." << endl;
            return;
        }
        cout << "\n--- All Patient Records (Linked List) ---" << endl;
        Patient* curr = head;
        while (curr != nullptr) {
            cout << "ID: " << curr->id
                 << " | Name: " << curr->name
                 << " | Severity: " << curr->severity
                 << " | Condition: " << curr->condition << endl;
            curr = curr->next;
        }
    }

    void printTriageOrder() {
        if (triageQueue.empty()) {
            cout << "Triage queue is empty." << endl;
            return;
        }
        cout << "\n--- Emergency Triage Order (Priority Queue: 1 = Highest Priority) ---" << endl;
        priority_queue<PriorityItem, vector<PriorityItem>, greater<PriorityItem>> tempQueue = triageQueue;
        int rank = 1;
        while (!tempQueue.empty()) {
            PriorityItem topItem = tempQueue.top();
            cout << rank++ << ". [Severity " << topItem.severity << "] "
                 << "ID: " << topItem.id
                 << " | Name: " << topItem.name
                 << " | Condition: " << topItem.condition << endl;
            tempQueue.pop();
        }
    }

    void printRecentHistory() {
        if (actionStack.empty()) {
            cout << "History stack is empty." << endl;
            return;
        }
        cout << "\n--- Recent Operations History (Stack: Latest First) ---" << endl;
        for (int i = static_cast<int>(actionStack.size()) - 1; i >= 0; i--) {
            cout << actionStack[i].action
                 << " -> ID: " << actionStack[i].id
                 << " | Name: " << actionStack[i].name
                 << " | Severity: " << actionStack[i].severity
                 << " | Condition: " << actionStack[i].condition << endl;
        }
    }

    void saveToFile() {
        ofstream outFile(filename);
        if (!outFile.is_open()) {
            cout << "Error opening file for writing." << endl;
            return;
        }
        Patient* curr = head;
        while (curr != nullptr) {
            outFile << curr->id << "|" << curr->name << "|" << curr->severity << "|" << curr->condition << "\n";
            curr = curr->next;
        }
        outFile.close();
    }

    void loadFromFile() {
        ifstream inFile(filename);
        if (!inFile.is_open()) {
            return;
        }
        string line;
        while (getline(inFile, line)) {
            if (line.empty()) continue;
            stringstream ss(line);
            string idStr, name, sevStr, condition;
            if (getline(ss, idStr, '|') &&
                getline(ss, name, '|') &&
                getline(ss, sevStr, '|') &&
                getline(ss, condition)) {
                int id = stoi(idStr);
                int sev = stoi(sevStr);
                addPatient(id, name, sev, condition, false);
            }
        }
        inFile.close();
    }
};

int main() {
    HospitalSystem system("patients_data.txt");
    int choice;

    while (true) {
        cout << "\n========== Hospital Emergency & Triage System ==========" << endl;
        cout << "1. Add Patient" << endl;
        cout << "2. Edit Patient" << endl;
        cout << "3. Delete Patient" << endl;
        cout << "4. Search Patient by ID" << endl;
        cout << "5. Print All Patients" << endl;
        cout << "6. Print Emergency Triage Order (Priority Queue)" << endl;
        cout << "7. Print Recent Operations History (Stack)" << endl;
        cout << "8. Save to File" << endl;
        cout << "0. Exit" << endl;
        cout << "Enter your choice: ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Invalid input. Please enter a number." << endl;
            continue;
        }

        if (choice == 0) {
            system.saveToFile();
            cout << "Data saved. Exiting program." << endl;
            break;
        }

        int id, severity;
        string name, condition;

        switch (choice) {
            case 1:
                cout << "Enter Patient ID: ";
                cin >> id;
                cin.ignore();
                cout << "Enter Patient Name: ";
                getline(cin, name);
                cout << "Enter Severity (1=Critical to 5=Minor): ";
                cin >> severity;
                cin.ignore();
                cout << "Enter Condition: ";
                getline(cin, condition);
                system.addPatient(id, name, severity, condition);
                break;

            case 2:
                cout << "Enter Patient ID to edit: ";
                cin >> id;
                cin.ignore();
                cout << "Enter New Name: ";
                getline(cin, name);
                cout << "Enter New Severity (1=Critical to 5=Minor): ";
                cin >> severity;
                cin.ignore();
                cout << "Enter New Condition: ";
                getline(cin, condition);
                system.editPatient(id, name, severity, condition);
                break;

            case 3:
                cout << "Enter Patient ID to delete: ";
                cin >> id;
                system.deletePatient(id);
                break;

            case 4:
                cout << "Enter Patient ID to search: ";
                cin >> id;
                system.searchPatient(id);
                break;

            case 5:
                system.printAllPatients();
                break;

            case 6:
                system.printTriageOrder();
                break;

            case 7:
                system.printRecentHistory();
                break;

            case 8:
                system.saveToFile();
                cout << "Data saved to file successfully." << endl;
                break;

            default:
                cout << "Invalid choice. Try again." << endl;
                break;
        }
    }

    return 0;
}