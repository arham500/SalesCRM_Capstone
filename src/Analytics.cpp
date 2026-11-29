#include "Analytics.h"
#include <chrono>
#include <cmath>
#include <iostream>

bool Analytics::before(const Client* a, const Client* b, SortKey key) {
    if (key == SortKey::DealValue) return a->dealValue < b->dealValue || (a->dealValue == b->dealValue && a->id < b->id);
    return a->priorityWeight > b->priorityWeight || (a->priorityWeight == b->priorityWeight && a->id < b->id);
}
void Analytics::mergeSortRange(std::vector<Client*>& a, std::vector<Client*>& temp, int l, int r, SortKey key) {
    if (r - l < 2) return;
    int m = l + (r - l) / 2; mergeSortRange(a, temp, l, m, key); mergeSortRange(a, temp, m, r, key);
    int i = l, j = m, k = l;
    while (i < m || j < r) temp[k++] = (j == r || (i < m && before(a[i], a[j], key))) ? a[i++] : a[j++];
    for (i = l; i < r; ++i) a[i] = temp[i];
}
void Analytics::quickSortRange(std::vector<Client*>& a, int l, int r, SortKey key) {
    int i = l, j = r; Client* pivot = a[l + (r - l) / 2];
    while (i <= j) {
        while (before(a[i], pivot, key)) ++i;
        while (before(pivot, a[j], key)) --j;
        if (i <= j) { Client* t = a[i]; a[i++] = a[j]; a[j--] = t; }
    }
    if (l < j) quickSortRange(a, l, j, key);
    if (i < r) quickSortRange(a, i, r, key);
}
void Analytics::mergeSort(std::vector<Client*>& a, SortKey key) {
    if (a.size() < 2) return;
    std::vector<Client*> temp(a.size()); mergeSortRange(a, temp, 0, static_cast<int>(a.size()), key);
}
void Analytics::quickSort(std::vector<Client*>& a, SortKey key) {
    if (a.size() > 1) quickSortRange(a, 0, static_cast<int>(a.size()) - 1, key);
}
int Analytics::binarySearchByDealValue(const std::vector<Client*>& a, double target) {
    int l = 0, r = static_cast<int>(a.size()) - 1;
    while (l <= r) {
        int m = l + (r - l) / 2;
        if (std::fabs(a[m]->dealValue - target) < 0.005) return m;
        if (a[m]->dealValue < target) l = m + 1; else r = m - 1;
    }
    return -1;
}
void Analytics::runSortingBenchmark(int sampleSize) {
    if (sampleSize < 1) sampleSize = 1;
    std::vector<Client*> records; records.reserve(sampleSize);
    unsigned int seed = 2463534242u;
    for (int i = 0; i < sampleSize; ++i) {
        seed = seed * 1664525u + 1013904223u;
        records.push_back(new Client(i + 1, "Lead", "Benchmark", (seed % 10000000) / 100.0, 5 + static_cast<int>(seed % 96)));
    }
    std::vector<Client*> merge = records, quick = records;
    auto start = std::chrono::steady_clock::now(); mergeSort(merge, SortKey::DealValue);
    auto middle = std::chrono::steady_clock::now(); quickSort(quick, SortKey::DealValue);
    auto end = std::chrono::steady_clock::now();
    auto mergeUs = std::chrono::duration_cast<std::chrono::microseconds>(middle - start).count();
    auto quickUs = std::chrono::duration_cast<std::chrono::microseconds>(end - middle).count();
    std::cout << "Sorting " << sampleSize << " records by deal value:\n"
              << "  Merge sort: " << mergeUs << " us (" << mergeUs / 1000.0 << " ms)\n"
              << "  Quick sort: " << quickUs << " us (" << quickUs / 1000.0 << " ms)\n";
    for (Client* c : records) delete c;
}
