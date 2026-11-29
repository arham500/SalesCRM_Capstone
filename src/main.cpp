#include "Analytics.h"
#include "CRMStorage.h"
#include "ReferralNetwork.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
using namespace std;

struct ActionSnapshot {
    int clientId, previousWeight;
    DealStage previousStage;
    bool wasInHeap;
    string actionDescription;
};
class UndoStack {
    struct Node { ActionSnapshot item; Node* next; Node(const ActionSnapshot& value, Node* below) : item(value), next(below) {} };
    Node* top_ = nullptr;
public:
    ~UndoStack() { ActionSnapshot ignored; while (pop(ignored)) {} }
    void push(const ActionSnapshot& item) { top_ = new Node(item, top_); }
    bool pop(ActionSnapshot& item) {
        if (!top_) return false;
        Node* old = top_; top_ = old->next; item = old->item; delete old; return true;
    }
};

static bool readInt(const string& prompt, int& value) {
    for (;;) {
        cout << prompt;
        if (cin >> value) { cin.ignore(numeric_limits<streamsize>::max(), '\n'); return true; }
        if (cin.eof()) return false;
        cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Enter a valid whole number.\n";
    }
}
static bool readDouble(const string& prompt, double& value) {
    for (;;) {
        cout << prompt;
        if (cin >> value && value >= 0) { cin.ignore(numeric_limits<streamsize>::max(), '\n'); return true; }
        if (cin.eof()) return false;
        cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Enter a valid non-negative number.\n";
    }
}
static int responseDelta(const string& response) {
    if (response == "Demo") return 30;
    if (response == "Positive") return 15;
    if (response == "No response") return -10;
    if (response == "Uninterested") return -30;
    return 0;
}
static void addClient(ClientBST& bst, PriorityMaxHeap& heap, ReferralNetwork& network,
                      int id, const string& name, const string& company, double value, int score) {
    Client* c = new Client(id, name, company, value, score);
    if (!bst.insert(c)) { delete c; cout << "Client ID already exists.\n"; return; }
    heap.insert(c); network.addClient(id);
}
static bool loadSeed(ClientBST& bst, PriorityMaxHeap& heap, ReferralNetwork& network) {
    ifstream file("data/seed_data.csv");
    if (!file) return false;
    string line;
    while (getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        stringstream row(line); string type; getline(row, type, ',');
        if (type == "CLIENT") {
            string id, name, company, value, score, stage, response, notes, date;
            if (!getline(row,id,',') || !getline(row,name,',') || !getline(row,company,',') ||
                !getline(row,value,',') || !getline(row,score,',') || !getline(row,stage,',') || !getline(row,response,',') ||
                !getline(row,notes,',') || !getline(row,date)) continue;
            try {
                int clientId = stoi(id), weight = stoi(score); double deal = stod(value);
                addClient(bst, heap, network, clientId, name, company, deal, weight);
                Client* c = bst.search(clientId);
                if (c) { c->stage = stringToDealStage(stage); if (c->stage == DealStage::CLOSED_WON || c->stage == DealStage::CLOSED_LOST) heap.remove(c); c->history.append(response, notes, responseDelta(response), date); }
            } catch (...) { cerr << "Skipped malformed client row.\n"; }
        } else if (type == "EDGE") {
            string from, to, cost;
            if (getline(row,from,',') && getline(row,to,',') && getline(row,cost)) {
                try { network.addReferralEdge(stoi(from), stoi(to), stoi(cost)); }
                catch (...) { cerr << "Skipped malformed referral row.\n"; }
            }
        }
    }
    return true;
}
static void loadFallback(ClientBST& bst, PriorityMaxHeap& heap, ReferralNetwork& network) {
    addClient(bst,heap,network,101,"Alice Morgan","Northstar Analytics",125000,85);
    addClient(bst,heap,network,102,"Ben Carter","BluePeak Logistics",78000,70);
    addClient(bst,heap,network,103,"Cara Singh","Meridian Health",210000,62);
    Client* a=bst.search(101); a->history.append("Demo","Requested a tailored product demonstration",30,"2026-11-01");
    Client* b=bst.search(102); b->history.append("Positive","Interested in a pilot",15,"2026-11-03");
    network.addReferralEdge(101,102,2); network.addReferralEdge(102,103,3);
}
static void showQueue(PriorityMaxHeap& heap) {
    cout << "\nRecommended task: " << heap.getRecommendedTask() << "\n\nPriority rankings:\n";
    vector<Client*> ranking = heap.rankings(); Analytics::quickSort(ranking, SortKey::PriorityWeight);
    for (size_t i=0; i<ranking.size(); ++i)
        cout << setw(2) << (i+1) << ". #" << ranking[i]->id << " " << ranking[i]->name
                  << " | " << dealStageToString(ranking[i]->stage) << " | score " << ranking[i]->priorityWeight << " | deal $" << fixed << setprecision(2) << ranking[i]->dealValue << '\n';
}
static void showClient(Client* c) {
    if (!c) { cout << "Client not found.\n"; return; }
    cout << "\nClient #" << c->id << " | " << c->name << " | " << c->company
              << " | Deal $" << fixed << setprecision(2) << c->dealValue
              << " | Priority " << c->priorityWeight << " | Stage " << dealStageToString(c->stage) << "\nInteraction history (forward):\n";
    c->history.displayForward(); cout << "Interaction history (backward):\n"; c->history.displayBackward();
}
static void pipelineReport(ClientBST& bst) {
    vector<Client*> clients; bst.inOrderCollect(clients); Analytics::mergeSort(clients, SortKey::DealValue);
    cout << "\nPipeline by deal value:\n";
    for (Client* c : clients) cout << "#" << c->id << " | " << c->name << " | " << c->company
        << " | $" << fixed << setprecision(2) << c->dealValue << " | score " << c->priorityWeight << " | stage " << dealStageToString(c->stage) << '\n';
    double target = 0;
    if (!readDouble("Deal value to search: $", target)) return;
    int at = Analytics::binarySearchByDealValue(clients, target);
    if (at < 0) cout << "No client found at that deal value.\n";
    else cout << "Found: #" << clients[at]->id << " " << clients[at]->name << "\n";
}
static void printMenu() {
    cout << "\n========== SALES CRM & TASK ENGINE ==========\n"
              << "1. Top recommended task and priority rankings\n"
              << "2. Add new client lead\n"
              << "3. Search client and view history\n"
              << "4. Log client response\n"
              << "5. Undo last logged response\n"
              << "6. Find warmest referral path\n"
              << "7. Sorted pipeline report and deal search\n"
              << "8. Sorting benchmark (10,000 records)\n"
              << "9. Apply dormant lead aging boost\n"
              << "10. Display referral network\n"
              << "11. View Executive Revenue Forecast & Pipeline Dashboard\n"
              << "0. Exit\n=============================================\n";
}

int main() {
    ClientBST clients; PriorityMaxHeap tasks; ReferralNetwork referrals; UndoStack undo;
    if (!loadSeed(clients, tasks, referrals)) { cout << "Seed CSV not found; loading fallback clients.\n"; loadFallback(clients,tasks,referrals); }
    else { vector<Client*> loaded; clients.inOrderCollect(loaded); cout << "Loaded " << loaded.size() << " clients from data/seed_data.csv (" << tasks.size() << " active).\n"; }
    int choice = 0;
    for (;;) {
        printMenu(); if (!readInt("Choice: ", choice)) break;
        if (choice == 0) break;
        if (choice == 1) showQueue(tasks);
        else if (choice == 2) {
            int id = 0, score = 5; double deal = 0; string name, company;
            if (!readInt("Client ID: ",id) || !readDouble("Deal value: $",deal) || !readInt("Starting score (minimum 5): ",score)) break;
            cout << "Client name: "; getline(cin,name); cout << "Company: "; getline(cin,company);
            addClient(clients,tasks,referrals,id,name,company,deal,score);
        } else if (choice == 3) {
            int id; if (!readInt("Client ID: ",id)) break; showClient(clients.search(id));
        } else if (choice == 4) {
            int id; if (!readInt("Client ID: ",id)) break;
            Client* c=clients.search(id); if (!c) { cout << "Client not found.\n"; continue; }
            string response, notes, timestamp;
            cout << "Response type (Demo/Positive/No response/Uninterested/Other): "; getline(cin,response);
            cout << "Notes: "; getline(cin,notes); cout << "Timestamp: "; getline(cin,timestamp);
            int old=c->priorityWeight, delta=responseDelta(response);
            DealStage oldStage = c->stage; bool wasInHeap = c->heapIndex >= 0;
            string closeChoice;
            cout << "Close deal? (W=Won, L=Lost, Enter=Keep open): "; getline(cin,closeChoice);
            undo.push({id,old,oldStage,wasInHeap,"Log response: "+response}); c->history.append(response,notes,delta,timestamp);
            if (wasInHeap) tasks.updatePriority(c,old+delta); else c->priorityWeight = max(5,old+delta);
            if (c->stage != DealStage::CLOSED_WON && c->stage != DealStage::CLOSED_LOST) {
                if (c->priorityWeight >= 80) c->stage = DealStage::NEGOTIATION;
                else if (c->priorityWeight >= 50 && (c->stage == DealStage::LEAD || c->stage == DealStage::QUALIFIED)) c->stage = DealStage::PROPOSAL_SENT;
                else if (c->priorityWeight >= 25 && c->stage == DealStage::LEAD) c->stage = DealStage::QUALIFIED;
            }
            if (closeChoice == "W" || closeChoice == "w") c->stage = DealStage::CLOSED_WON;
            else if (closeChoice == "L" || closeChoice == "l") c->stage = DealStage::CLOSED_LOST;
            if (c->stage == DealStage::CLOSED_WON || c->stage == DealStage::CLOSED_LOST) tasks.remove(c);
            cout << "Response logged. New score: " << c->priorityWeight << " (delta " << delta << "). Stage: " << dealStageToString(c->stage) << ".\n";
        } else if (choice == 5) {
            ActionSnapshot action;
            if (!undo.pop(action)) { cout << "Nothing to undo.\n"; continue; }
            Client* c=clients.search(action.clientId);
            if (c) { c->history.removeLast(); c->stage = action.previousStage; c->priorityWeight = action.previousWeight;
                if (action.wasInHeap && c->heapIndex == -1) tasks.insert(c);
                else if (!action.wasInHeap && c->heapIndex >= 0) tasks.remove(c);
                else if (action.wasInHeap) tasks.updatePriority(c,action.previousWeight);
                cout << action.actionDescription << " undone.\n"; }
        } else if (choice == 6) {
            int start = 0, target = 0; if (!readInt("Start client ID: ",start) || !readInt("Target client ID: ",target)) break;
            referrals.findWarmestIntroPath(start,target);
        } else if (choice == 7) pipelineReport(clients);
        else if (choice == 8) Analytics::runSortingBenchmark(10000);
        else if (choice == 9) { tasks.applyAgingBoost(); cout << "Dormant lead boost applied (+5; minimum score remains 5).\n"; }
        else if (choice == 10) referrals.displayNetwork();
        else if (choice == 11) CRMStorage(clients).generatePipelineDashboard();
        else cout << "Choose a menu option from 0 to 11.\n";
    }
    cout << "Goodby7e.\n";
    return 0;
}
