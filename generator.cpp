#include <bits/stdc++.h>
using namespace std;

// Generates a random weighted connected undirected graph for testing
// the Chinese Postman Problem bitmask implementation.
//
// Output format (adjacency list as C++ initializer, or raw stdin):
//   First line:  N  (number of vertices, 0-indexed)
//   Next N lines: each line starts with deg[v], then deg[v] pairs "to weight"
//                 (only edges u < v are listed once in the raw file;
//                  the solver expects the full symmetric adjacency list,
//                  so the generator prints both directions)
//
// Usage:
//   ./generator <N> <extra_edges> <max_weight> <seed> [--cpp]
//
//   N            - number of vertices  (suggest 4..20 for bitmask solver, M_odd <= 20)
//   extra_edges  - edges added on top of the spanning tree  (0 .. N*(N-1)/2 - (N-1))
//   max_weight   - edge weights drawn from [1 .. max_weight]
//   seed         - RNG seed  (use different values to get different graphs)
//   --cpp        - optional: also print the graph as a C++ vector initializer
//
// The bitmask solver's bottleneck is 2^M * M^2 where M = #odd-degree vertices.
// For safe testing keep M <= 20 (runtime ~ 1e8).  M is printed to stderr.

int main(int argc, char *argv[])
{
    if (argc < 5)
    {
        cerr << "Usage: " << argv[0]
             << " <N> <extra_edges> <max_weight> <seed> [--cpp]\n";
        return 1;
    }

    int N = stoi(argv[1]);
    int extra = stoi(argv[2]);
    int max_w = stoi(argv[3]);
    unsigned seed = (unsigned)stoul(argv[4]);
    bool cpp_mode = (argc >= 6 && string(argv[5]) == "--cpp");

    if (N < 2)
    {
        cerr << "N must be >= 2\n";
        return 1;
    }
    if (max_w < 1)
    {
        cerr << "max_weight must be >= 1\n";
        return 1;
    }

    mt19937 rng(seed);
    auto rw = [&]()
    { return (int)(rng() % max_w) + 1; };

    // --- Build a random spanning tree (guarantees connectivity) ---
    // Prüfer-sequence approach: shuffle vertices, add edges v[i] -- v[i+1]
    // via a random permutation so the tree is random.
    vector<int> perm(N);
    iota(perm.begin(), perm.end(), 0);
    shuffle(perm.begin(), perm.end(), rng);

    // adjacency list: adj[u] = list of {v, weight}
    vector<vector<pair<int, int>>> adj(N);

    auto add_edge = [&](int u, int v, int w)
    {
        adj[u].push_back({v, w});
        adj[v].push_back({u, w});
    };

    for (int i = 0; i + 1 < N; ++i)
        add_edge(perm[i], perm[i + 1], rw());

    // --- Add extra random edges (no multi-edges) ---
    // Collect all possible edges not yet present.
    set<pair<int, int>> existing;
    for (int u = 0; u < N; ++u)
        for (auto [v, w] : adj[u])
            if (u < v)
                existing.insert({u, v});

    vector<pair<int, int>> candidates;
    for (int u = 0; u < N; ++u)
        for (int v = u + 1; v < N; ++v)
            if (!existing.count({u, v}))
                candidates.push_back({u, v});

    shuffle(candidates.begin(), candidates.end(), rng);
    int to_add = min(extra, (int)candidates.size());
    for (int i = 0; i < to_add; ++i)
        add_edge(candidates[i].first, candidates[i].second, rw());

    // --- Count odd-degree vertices and report ---
    int odd_count = 0;
    for (int u = 0; u < N; ++u)
        if ((int)adj[u].size() % 2 == 1)
            ++odd_count;

    cerr << "N=" << N
         << "  edges=" << (N - 1 + to_add)
         << "  odd_degree_vertices(M)=" << odd_count
         << "  bitmask_states=2^" << odd_count << "=" << (1LL << odd_count)
         << "\n";

    // --- Output raw format for the solver ---
    // The solver reads: N, then for each vertex its degree followed by (to, weight) pairs.
    // Here we output in the exact adjacency-list style used in main.cpp.
    cout << N << "\n";
    for (int u = 0; u < N; ++u)
    {
        cout << adj[u].size();
        for (auto [v, w] : adj[u])
            cout << " " << v << " " << w;
        cout << "\n";
    }

    // --- Optionally print C++ initializer ---
    if (cpp_mode)
    {
        cout << "\n// C++ initializer (paste into main.cpp):\n";
        cout << "vector<vector<pair<int,int>>> graph = {\n";
        for (int u = 0; u < N; ++u)
        {
            cout << "    {";
            for (int i = 0; i < (int)adj[u].size(); ++i)
            {
                auto [v, w] = adj[u][i];
                cout << "{" << v << "," << w << "}";
                if (i + 1 < (int)adj[u].size())
                    cout << ", ";
            }
            cout << "}, // " << u << "\n";
        }
        cout << "};\n";
    }

    return 0;
}

// -----------------------------------------------------------------------
// HOW TO WIRE THE GENERATOR TO YOUR SOLVER
// -----------------------------------------------------------------------
// 1. Compile:
//      g++ -O2 -std=c++17 -o generator generator.cpp
//
// 2. Add the following read_graph() helper to your main.cpp and call it
//    instead of hard-coding the adjacency list:
//
//  vector<vector<pair<int,int>>> read_graph() {
//      int N; cin >> N;
//      vector<vector<pair<int,int>>> g(N);
//      for (int u = 0; u < N; ++u) {
//          int deg; cin >> deg;
//          for (int i = 0; i < deg; ++i) {
//              int v, w; cin >> v >> w;
//              g[u].push_back({v, w});
//          }
//      }
//      return g;
//  }
//
// 3. Pipe:
//      ./generator 12 10 50 42 | ./your_solver
//
// COMPLEXITY GUIDE (bitmask solver  O(N^3 + 2^M * M^2)):
//   M = #odd-degree vertices (printed to stderr by the generator)
//   Safe:    M <= 20   (~1e8 ops)
//   Caution: M == 22   (~1e9 ops, a few seconds)
//   Too big: M > 24
//   N can be much larger (N^3 dominates only when M is small).
// -----------------------------------------------------------------------
