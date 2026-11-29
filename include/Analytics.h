#ifndef ANALYTICS_H
#define ANALYTICS_H

#include "Models.h"
#include <vector>

enum class SortKey { DealValue, PriorityWeight };
class Analytics {
    static bool before(const Client* a, const Client* b, SortKey key);
    static void mergeSortRange(std::vector<Client*>& a, std::vector<Client*>& temp, int left, int right, SortKey key);
    static void quickSortRange(std::vector<Client*>& a, int left, int right, SortKey key);
public:
    static void mergeSort(std::vector<Client*>& clients, SortKey key);
    static void quickSort(std::vector<Client*>& clients, SortKey key);
    static int binarySearchByDealValue(const std::vector<Client*>& sortedClients, double targetValue);
    static void runSortingBenchmark(int sampleSize = 10000);
};

#endif
