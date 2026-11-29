#include "Models.h"
#include <algorithm>
#include <iostream>

std::string dealStageToString(DealStage stage) {
    switch (stage) {
        case DealStage::LEAD: return "LEAD";
        case DealStage::QUALIFIED: return "QUALIFIED";
        case DealStage::PROPOSAL_SENT: return "PROPOSAL_SENT";
        case DealStage::NEGOTIATION: return "NEGOTIATION";
        case DealStage::CLOSED_WON: return "CLOSED_WON";
        case DealStage::CLOSED_LOST: return "CLOSED_LOST";
    }
    return "LEAD";
}
DealStage stringToDealStage(const std::string& str) {
    if (str == "QUALIFIED") return DealStage::QUALIFIED;
    if (str == "PROPOSAL_SENT") return DealStage::PROPOSAL_SENT;
    if (str == "NEGOTIATION") return DealStage::NEGOTIATION;
    if (str == "CLOSED_WON") return DealStage::CLOSED_WON;
    if (str == "CLOSED_LOST") return DealStage::CLOSED_LOST;
    return DealStage::LEAD;
}

InteractionNode::InteractionNode(const std::string& response, const std::string& detail, int delta, const std::string& time)
    : responseType(response), notes(detail), timestamp(time), scoreDelta(delta), prev(nullptr), next(nullptr) {}

InteractionHistory::InteractionHistory() : head_(nullptr), tail_(nullptr) {}
InteractionHistory::~InteractionHistory() { while (removeLast()) {} }
void InteractionHistory::append(const std::string& response, const std::string& notes, int delta, const std::string& timestamp) {
    InteractionNode* node = new InteractionNode(response, notes, delta, timestamp);
    node->prev = tail_;
    if (tail_) tail_->next = node; else head_ = node;
    tail_ = node;
}
bool InteractionHistory::removeLast() {
    if (!tail_) return false;
    InteractionNode* old = tail_;
    tail_ = old->prev;
    if (tail_) tail_->next = nullptr; else head_ = nullptr;
    delete old;
    return true;
}
const InteractionNode* InteractionHistory::latest() const { return tail_; }
void InteractionHistory::displayForward() const {
    if (!head_) { std::cout << "  (no interactions)\n"; return; }
    for (InteractionNode* p = head_; p; p = p->next)
        std::cout << "  " << p->timestamp << " | " << p->responseType << " (" << (p->scoreDelta >= 0 ? "+" : "") << p->scoreDelta << ") | " << p->notes << '\n';
}
void InteractionHistory::displayBackward() const {
    if (!tail_) { std::cout << "  (no interactions)\n"; return; }
    for (InteractionNode* p = tail_; p; p = p->prev)
        std::cout << "  " << p->timestamp << " | " << p->responseType << " (" << (p->scoreDelta >= 0 ? "+" : "") << p->scoreDelta << ") | " << p->notes << '\n';
}
Client::Client(int clientId, const std::string& clientName, const std::string& clientCompany, double value, int weight)
    : id(clientId), name(clientName), company(clientCompany), dealValue(value), priorityWeight(weight < 5 ? 5 : weight), heapIndex(-1), stage(DealStage::LEAD) {}
Client::~Client() {
    std::fill(name.begin(), name.end(), '\0');
    std::fill(company.begin(), company.end(), '\0');
}
