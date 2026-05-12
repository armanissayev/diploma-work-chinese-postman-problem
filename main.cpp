#include <bits/stdc++.h>
#include "CPP_solutions/CPP_factorial.h"
#include "CPP_solutions/CPP_bitmasks.h"
#include "CPP_solutions/CPP_blossom.h"

using namespace std;

vector<vector<pair<int, int>>> read_graph()
{
    int N;
    cin >> N;
    vector<vector<pair<int, int>>> g(N);
    for (int u = 0; u < N; ++u)
    {
        int deg;
        cin >> deg;
        for (int i = 0; i < deg; ++i)
        {
            int v, w;
            cin >> v >> w;
            g[u].push_back({v, w});
        }
    }
    return g;
}

int main()
{

    vector<vector<pair<int, int>>> graph1 = {
        {{1, 2}, {3, 1}},        // 0
        {{0, 2}, {3, 2}},        // 1
        {{3, 5}},                // 2
        {{0, 1}, {1, 2}, {2, 5}} // 3
    };

    vector<vector<pair<int, int>>> graph2 = {
        {{1, 1}},                         // 0
        {{0, 1}, {2, 1}, {3, 1}, {4, 1}}, // 1
        {{1, 1}, {3, 1}, {5, 1}},         // 2
        {{1, 1}, {2, 1}, {4, 1}, {6, 1}}, // 3
        {{1, 1}, {3, 1}, {7, 1}},         // 4
        {{2, 1}, {6, 1}},                 // 5
        {{3, 1}, {5, 1}, {7, 1}, {8, 1}}, // 6
        {{4, 1}, {6, 1}},                 // 7
        {{6, 1}}                          // 8
    };

    vector<vector<pair<int, int>>> graph3 = {
        {{1, 1}, {3, 1}}, // 0
        {{0, 1}, {2, 1}}, // 1
        {{1, 1}, {3, 1}}, // 2
        {{2, 1}, {0, 1}}  // 3
    };

    // int n, m;
    // cin >> n >> m;
    // vector<vector<pair<int, int>>> graph = read_graph();

    FactorialCPP factorial_cpp;
    BitmasksCPP bitmasks_cpp;
    BlossomCPP blossom_cpp;

    // cout << factorial_cpp.getMinimumDistance(graph);

    auto [distance, path] = blossom_cpp.getMinimumDistance(graph3);

    cout << distance << "\n";
    // cout << (int)path.size() << "\n";
    for (auto x : path)
        cout << x << " ";
    cout << "\n";

    return 0;
}