#ifndef CRM_STORAGE_H
#define CRM_STORAGE_H

#include "Models.h"
#include <string>
#include <vector>

class ClientBST {
    struct BSTNode { Client* data; BSTNode* left; BSTNode* right; explicit BSTNode(Client* c) : data(c), left(nullptr), right(nullptr) {} };
    BSTNode* root_;
    static BSTNode* insertNode(BSTNode* node, Client* client, bool& inserted);
    static Client* searchNode(BSTNode* node, int id);
    static void collectNode(BSTNode* node, std::vector<Client*>& out);
    static void destroyNode(BSTNode* node);
public:
    ClientBST();
    ~ClientBST();
    ClientBST(const ClientBST&) = delete;
    ClientBST& operator=(const ClientBST&) = delete;
    bool insert(Client* client);
    Client* search(int clientId) const;
    void inOrderCollect(std::vector<Client*>& out) const;
};

class PriorityMaxHeap {
    std::vector<Client*> items_;
    bool higher(int a, int b) const;
    void swapAt(int a, int b);
    void siftUp(int index);
    void siftDown(int index);
public:
    bool insert(Client* client);
    Client* extractMax();
    bool remove(Client* client);
    Client* peekMax() const;
    bool updatePriority(Client* client, int newWeight);
    void applyAgingBoost(int boostAmount = 5);
    std::string getRecommendedTask() const;
    const std::vector<Client*>& rankings() const;
    int size() const;
};

class CRMStorage {
    ClientBST& clients_;
public:
    explicit CRMStorage(ClientBST& clients) : clients_(clients) {}
    void generatePipelineDashboard() const;
};

#endif
