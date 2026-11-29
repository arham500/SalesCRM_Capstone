#include "CRMStorage.h"
#include <algorithm>
#include <limits>
#include <iostream>
#include <iomanip>

ClientBST::ClientBST() : root_(nullptr) {}
ClientBST::~ClientBST() { destroyNode(root_); }
ClientBST::BSTNode* ClientBST::insertNode(BSTNode* node, Client* client, bool& inserted) {
    if (!node) { inserted = true; return new BSTNode(client); }
    if (client->id < node->data->id) node->left = insertNode(node->left, client, inserted);
    else if (client->id > node->data->id) node->right = insertNode(node->right, client, inserted);
    return node;
}
Client* ClientBST::searchNode(BSTNode* node, int id) {
    if (!node || node->data->id == id) return node ? node->data : nullptr;
    return searchNode(id < node->data->id ? node->left : node->right, id);
}
void ClientBST::collectNode(BSTNode* node, std::vector<Client*>& out) {
    if (!node) return;
    collectNode(node->left, out); out.push_back(node->data); collectNode(node->right, out);
}
void ClientBST::destroyNode(BSTNode* node) {
    if (!node) return;
    destroyNode(node->left); destroyNode(node->right); delete node->data; delete node;
}
bool ClientBST::insert(Client* client) {
    if (!client || search(client->id)) return false;
    bool inserted = false; root_ = insertNode(root_, client, inserted); return inserted;
}
Client* ClientBST::search(int id) const { return searchNode(root_, id); }
void ClientBST::inOrderCollect(std::vector<Client*>& out) const { collectNode(root_, out); }

bool PriorityMaxHeap::higher(int a, int b) const {
    return items_[a]->priorityWeight == items_[b]->priorityWeight
        ? items_[a]->id < items_[b]->id : items_[a]->priorityWeight > items_[b]->priorityWeight;
}
void PriorityMaxHeap::swapAt(int a, int b) {
    std::swap(items_[a], items_[b]); items_[a]->heapIndex = a; items_[b]->heapIndex = b;
}
void PriorityMaxHeap::siftUp(int i) {
    while (i > 0) { int p = (i - 1) / 2; if (!higher(i, p)) break; swapAt(i, p); i = p; }
}
void PriorityMaxHeap::siftDown(int i) {
    for (;;) {
        int best = i, left = 2 * i + 1, right = left + 1;
        if (left < size() && higher(left, best)) best = left;
        if (right < size() && higher(right, best)) best = right;
        if (best == i) break;
        swapAt(i, best); i = best;
    }
}
bool PriorityMaxHeap::insert(Client* client) {
    if (!client || client->heapIndex != -1) return false;
    client->priorityWeight = std::max(5, client->priorityWeight);
    client->heapIndex = size(); items_.push_back(client); siftUp(client->heapIndex); return true;
}
Client* PriorityMaxHeap::extractMax() {
    if (items_.empty()) return nullptr;
    Client* top = items_[0]; Client* last = items_.back(); items_.pop_back(); top->heapIndex = -1;
    if (!items_.empty()) { items_[0] = last; last->heapIndex = 0; siftDown(0); }
    return top;
}
bool PriorityMaxHeap::remove(Client* c) {
    if (!c || c->heapIndex < 0 || c->heapIndex >= size() || items_[c->heapIndex] != c) return false;
    int index = c->heapIndex;
    Client* last = items_.back(); items_.pop_back(); c->heapIndex = -1;
    if (index < size()) {
        items_[index] = last; last->heapIndex = index;
        if (index > 0 && higher(index, (index - 1) / 2)) siftUp(index); else siftDown(index);
    }
    return true;
}
Client* PriorityMaxHeap::peekMax() const { return items_.empty() ? nullptr : items_[0]; }
bool PriorityMaxHeap::updatePriority(Client* c, int weight) {
    if (!c || c->heapIndex < 0 || c->heapIndex >= size() || items_[c->heapIndex] != c) return false;
    int old = c->priorityWeight; c->priorityWeight = std::max(5, weight);
    if (c->priorityWeight > old) siftUp(c->heapIndex); else siftDown(c->heapIndex);
    return true;
}
void PriorityMaxHeap::applyAgingBoost(int boostAmount) {
    if (boostAmount <= 0) return;
    std::vector<Client*> clients = items_;
    for (Client* c : clients) {
        int weight = c->priorityWeight > std::numeric_limits<int>::max() - boostAmount
            ? std::numeric_limits<int>::max() : c->priorityWeight + boostAmount;
        updatePriority(c, weight);
    }
}
std::string PriorityMaxHeap::getRecommendedTask() const {
    Client* c = peekMax();
    if (!c) return "No client leads are available.";
    std::string task;
    if (c->priorityWeight >= 80) task = "URGENT: Schedule Closing Call";
    else if (c->priorityWeight >= 50) task = "HIGH: Send Custom Proposal / Follow-up";
    else if (c->priorityWeight >= 20) task = "MEDIUM: Nurture with Case Study";
    else task = "LOW: Move to Automated Drip Campaign";
    const InteractionNode* last = c->history.latest();
    if (last) task += " (latest response: " + last->responseType + ")";
    return c->name + " at " + c->company + " — " + task;
}
const std::vector<Client*>& PriorityMaxHeap::rankings() const { return items_; }
int PriorityMaxHeap::size() const { return static_cast<int>(items_.size()); }

namespace {
struct PipelineTotals {
    int counts[6]{};
    double values[6]{};
    double active = 0.0, weighted = 0.0, won = 0.0;
};
int stageIndex(DealStage stage) { return static_cast<int>(stage); }
}

void CRMStorage::generatePipelineDashboard() const {
    std::vector<Client*> all;
    clients_.inOrderCollect(all);
    PipelineTotals totals;
    const char* names[] = {"LEAD", "QUALIFIED", "PROPOSAL_SENT", "NEGOTIATION", "CLOSED_WON", "CLOSED_LOST"};
    std::cout << "\n================ EXECUTIVE PIPELINE DASHBOARD ================\n";
    for (Client* c : all) {
        const int index = stageIndex(c->stage);
        if (index < 0 || index >= 6) continue;
        ++totals.counts[index]; totals.values[index] += c->dealValue;
        if (c->stage == DealStage::CLOSED_WON) totals.won += c->dealValue;
        else if (c->stage != DealStage::CLOSED_LOST) {
            totals.active += c->dealValue;
            totals.weighted += c->dealValue * (std::min(c->priorityWeight, 100) / 100.0);
        }
    }
    std::cout << std::fixed << std::setprecision(2)
              << "Total Active Pipeline Value: $" << totals.active << '\n'
              << "Weighted Forecast Revenue (including closed-won): $" << totals.weighted + totals.won << '\n'
              << "Closed-Won Revenue: $" << totals.won << "\n\n"
              << std::left << std::setw(18) << "Stage" << std::right << std::setw(10) << "Clients" << std::setw(18) << "Deal Value" << '\n'
              << "--------------------------------------------------------------\n";
    for (int i = 0; i < 6; ++i)
        std::cout << std::left << std::setw(18) << names[i] << std::right << std::setw(10) << totals.counts[i]
                  << std::setw(18) << totals.values[i] << '\n';
    std::cout << "\nAT-RISK HIGH-VALUE DEALS (value >= $15,000; priority < 35)\n";
    bool found = false;
    for (Client* c : all) {
        if (c->stage != DealStage::CLOSED_WON && c->stage != DealStage::CLOSED_LOST && c->dealValue >= 15000.0 && c->priorityWeight < 35) {
            found = true;
            std::cout << "Manager intervention: #" << c->id << " " << c->name << " | " << c->company
                      << " | $" << c->dealValue << " | priority " << c->priorityWeight
                      << " | " << dealStageToString(c->stage) << '\n';
        }
    }
    if (!found) std::cout << "None\n";
    std::cout << "==============================================================\n";
}
