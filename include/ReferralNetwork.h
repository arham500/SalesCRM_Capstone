#ifndef REFERRAL_NETWORK_H
#define REFERRAL_NETWORK_H

#include <string>
#include <vector>

class ReferralNetwork {
    struct AdjNode { int to, weight; AdjNode* next; AdjNode(int id, int cost, AdjNode* n) : to(id), weight(cost), next(n) {} };
    struct Vertex { int id; AdjNode* edges; Vertex(int clientId) : id(clientId), edges(nullptr) {} };
    std::vector<Vertex> vertices_;
    int findIndex(int clientId) const;
public:
    ReferralNetwork() = default;
    ~ReferralNetwork();
    ReferralNetwork(const ReferralNetwork&) = delete;
    ReferralNetwork& operator=(const ReferralNetwork&) = delete;
    void addClient(int clientId);
    bool addReferralEdge(int fromClientId, int toClientId, int frictionWeight);
    void displayNetwork() const;
    void findWarmestIntroPath(int startId, int targetId) const;
};

#endif
