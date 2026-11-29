#include "ReferralNetwork.h"
#include <iostream>
#include <limits>

ReferralNetwork::~ReferralNetwork() {
    for (Vertex& v : vertices_) while (v.edges) { AdjNode* p = v.edges; v.edges = p->next; delete p; }
}
int ReferralNetwork::findIndex(int id) const {
    for (int i = 0; i < static_cast<int>(vertices_.size()); ++i) if (vertices_[i].id == id) return i;
    return -1;
}
void ReferralNetwork::addClient(int id) { if (findIndex(id) < 0) vertices_.emplace_back(id); }
bool ReferralNetwork::addReferralEdge(int from, int to, int weight) {
    int a = findIndex(from), b = findIndex(to);
    if (a < 0 || b < 0 || weight < 1 || weight > 10) return false;
    vertices_[a].edges = new AdjNode(b, weight, vertices_[a].edges);
    return true;
}
void ReferralNetwork::displayNetwork() const {
    std::cout << "Referral network (directed edges):\n";
    for (const Vertex& v : vertices_) {
        std::cout << "  " << v.id << ':';
        if (!v.edges) std::cout << " (none)";
        for (AdjNode* p = v.edges; p; p = p->next) std::cout << " -> " << vertices_[p->to].id << " [friction " << p->weight << ']';
        std::cout << '\n';
    }
}
void ReferralNetwork::findWarmestIntroPath(int start, int target) const {
    int source = findIndex(start), dest = findIndex(target), n = static_cast<int>(vertices_.size());
    if (source < 0 || dest < 0) { std::cout << "Start or target client is not in the referral network.\n"; return; }
    const int inf = std::numeric_limits<int>::max();
    std::vector<int> dist(n, inf), parent(n, -1), used(n, 0); dist[source] = 0;
    for (int step = 0; step < n; ++step) {
        int v = -1;
        for (int i = 0; i < n; ++i) if (!used[i] && (v < 0 || dist[i] < dist[v])) v = i;
        if (v < 0 || dist[v] == inf) break;
        used[v] = 1;
        for (AdjNode* e = vertices_[v].edges; e; e = e->next) {
            int next = e->to;
            if (next >= 0 && dist[v] <= inf - e->weight && dist[v] + e->weight < dist[next]) {
                dist[next] = dist[v] + e->weight; parent[next] = v;
            }
        }
    }
    if (dist[dest] == inf) { std::cout << "No referral path from " << start << " to " << target << ".\n"; return; }
    std::vector<int> path;
    for (int v = dest; v != -1; v = parent[v]) path.push_back(vertices_[v].id);
    std::cout << "Warmest introduction (friction " << dist[dest] << "): ";
    for (int i = static_cast<int>(path.size()) - 1; i >= 0; --i) std::cout << path[i] << (i ? " -> " : "\n");
}
