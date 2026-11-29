# SalesCRM Capstone

A self-contained C++17 console CRM that tracks B2B sales leads, records interaction history, and recommends the next sales action from a dynamically maintained priority heap. It has no third-party dependencies.

## Build and run

Requirements: CMake 3.20+ and a C++17 compiler.

```sh
cmake -S . -B build
cmake --build build
./build/SalesCRM_Capstone
```

On Windows, run `build\Debug\SalesCRM_Capstone.exe` for a Visual Studio generator or `build\SalesCRM_Capstone.exe` for a single-configuration generator. CMake copies `data/` beside the executable build directory; run with the build directory as the working directory so `data/seed_data.csv` is found. If the CSV cannot be opened, three fallback clients and two sample edges are loaded.

## Architecture

- `include/Models.h`, `src/Models.cpp`: `Client`, interaction nodes, and an owning doubly linked interaction history. Client destruction clears its name and company buffers; history destruction frees every node.
- `include/CRMStorage.h`, `src/CRMStorage.cpp`: a recursive client ID BST and an array-backed max-heap. The BST owns each client; the heap stores non-owning pointers. Each client records its heap index so priority changes take logarithmic time.
- `include/ReferralNetwork.h`, `src/ReferralNetwork.cpp`: directed weighted adjacency lists and Dijkstra's shortest-friction path search. Dijkstra uses a manual linear minimum selection array, avoiding a library priority queue.
- `include/Analytics.h`, `src/Analytics.cpp`: hand-written merge sort, quick sort, deal-value binary search, and a deterministic 10,000-record benchmark.
- `src/main.cpp`: validated console menu, CSV and fallback loading, and a manually linked LIFO undo stack.

## Data structures and choices

| Need | Selected | Reason | Excluded alternative |
|---|---|---|---|
| Client lookup | Binary search tree | Recursive ID insertion/search and ordered traversal | `std::map`; a balanced tree is unnecessary for this small in-memory demo |
| Interaction history | Doubly linked list | O(1) append and remove-last, forward/backward traversal | Dynamic array or `std::list`; the node links are explicit for the course requirement |
| Undo | Linked stack | O(1) push/pop and clear LIFO rollback semantics | `std::stack`; manual nodes make the structure visible |
| Task priority | Indexed max-heap | O(1) top and O(log n) insert/update/extract | `std::priority_queue`; it cannot efficiently update a lead in place |
| Referral graph | Directed adjacency lists | Stores only existing edges | Adjacency matrix wastes O(V²) space on a sparse network |
| Shortest route | Dijkstra with manual min selection | Correct for non-negative friction costs | BFS ignores edge weights; library priority queues are disallowed |
| Pipeline analytics | Merge sort, quick sort, binary search | Demonstrates divide-and-conquer and sorted lookup | Quadratic sorts and standard sorting/search helpers |

## Complexity

Let `n` be clients, `k` interactions for a client, `V` graph vertices, and `E` referral edges.

| Operation | Time | Extra space |
|---|---:|---:|
| BST search/insert | O(h), average O(log n), worst O(n) | O(h) recursive stack |
| History append/remove-last | O(1) | O(1) per interaction node |
| Heap peek / insert / priority update | O(1) / O(log n) / O(log n) | O(n) heap storage |
| History display | O(k) | O(1) |
| Referral edge insert/display | O(V) ID lookup / O(V+E) | O(V+E) |
| Dijkstra (manual min selection) | O(V²+E) | O(V) working arrays |
| Merge sort | O(n log n) | O(n) |
| Quick sort | average O(n log n), worst O(n²) | average O(log n) recursion |
| Deal-value binary search | O(log n) | O(1) |
| Undo push/pop | O(1) | O(u) for u pending actions |

Scores have a minimum floor of 5. Response weights are deterministic: Demo +30, Positive +15, No response -10, Uninterested -30, and other responses 0. Recommendations use score bands: 80+, 50–79, 20–49, and below 20. The aging command adds five points to all current leads.

## Seed CSV

The CSV contains ten sample companies (IDs 101–110), each with an opening score and interaction record, followed by twelve directed referral edges. Rows beginning with `#` are comments. Client rows use `CLIENT,id,name,company,deal value,score,response,notes,timestamp`; edges use `EDGE,from,to,friction`.

## Four-member contribution plan

1. **Models and history:** own `Models.h/.cpp`, client lifecycle, and doubly linked interaction history. 
2. **CRM storage and recommendations:** own `CRMStorage.h/.cpp`, recursive BST, indexed heap, and scoring behavior. Usaid Bin Yasir 23i-5154
3. **Referral analysis:** own `ReferralNetwork.h/.cpp`, adjacency list, and Dijkstra implementation. Umair Shehzad 24i-5017
4. **Analytics and integration:** own `Analytics.h/.cpp`, benchmark and searches, plus `main.cpp`, seed data, CMake, and documentation. Shouzab Ali 24i-5157

## Division of Labour

1. **Models and history:** Shouzab Ali 24i-5157
2. **CRM storage and recommendations:** Arham Naveed 24k-5023
3. **Referral analysis:** Umair Shehzad 24i-5017
4. **Analytics and integration:** Bin Yasir 23i-5154