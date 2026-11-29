#ifndef MODELS_H
#define MODELS_H

#include <string>

enum class DealStage { LEAD, QUALIFIED, PROPOSAL_SENT, NEGOTIATION, CLOSED_WON, CLOSED_LOST };
std::string dealStageToString(DealStage stage);
DealStage stringToDealStage(const std::string& str);

struct InteractionNode {
    std::string responseType, notes, timestamp;
    int scoreDelta;
    InteractionNode* prev;
    InteractionNode* next;
    InteractionNode(const std::string& response, const std::string& detail, int delta, const std::string& time);
};

class InteractionHistory {
    InteractionNode* head_;
    InteractionNode* tail_;
public:
    InteractionHistory();
    ~InteractionHistory();
    InteractionHistory(const InteractionHistory&) = delete;
    InteractionHistory& operator=(const InteractionHistory&) = delete;
    void append(const std::string& response, const std::string& notes, int delta, const std::string& timestamp);
    bool removeLast();
    const InteractionNode* latest() const;
    void displayForward() const;
    void displayBackward() const;
};

struct Client {
    int id;
    std::string name, company;
    double dealValue;
    int priorityWeight, heapIndex;
    DealStage stage;
    InteractionHistory history;
    Client(int clientId, const std::string& clientName, const std::string& clientCompany,
           double value, int weight = 50);
    ~Client();
    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;
};

#endif
