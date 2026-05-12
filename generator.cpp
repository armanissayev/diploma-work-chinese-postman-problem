#include <bits/stdc++.h>
using namespace std;

struct Edge
{
    int u, v, w;
};

static long long keyEdge(int u, int v)
{
    if (u > v)
        swap(u, v);
    return (1LL * u << 32) ^ v;
}

int oddCount(int n, const vector<Edge> &edges)
{
    vector<int> deg(n + 1, 0);

    for (const auto &e : edges)
    {
        deg[e.u]++;
        deg[e.v]++;
    }

    int cnt = 0;
    for (int i = 1; i <= n; i++)
    {
        cnt += (deg[i] & 1);
    }

    return cnt;
}

vector<Edge> makeGraph(int n, int extraEdges, int maxWeight, mt19937_64 &rng)
{
    vector<Edge> edges;
    unordered_set<long long> used;

    auto addEdge = [&](int u, int v)
    {
        if (u == v)
            return false;

        if (u > v)
            swap(u, v);
        long long key = keyEdge(u, v);

        if (used.count(key))
            return false;

        used.insert(key);

        int w = uniform_int_distribution<int>(1, maxWeight)(rng);
        edges.push_back({u, v, w});

        return true;
    };

    /*
        Step 1: Generate a random labelled tree using a Prüfer sequence.

        Reason:
        A tree on N vertices is always connected.
        Therefore, after this step, the graph is guaranteed to be connected.
    */

    if (n == 1)
    {
        return edges;
    }

    vector<int> prufer;
    prufer.reserve(max(0, n - 2));

    for (int i = 0; i < n - 2; i++)
    {
        prufer.push_back(uniform_int_distribution<int>(1, n)(rng));
    }

    vector<int> degree(n + 1, 1);

    for (int x : prufer)
    {
        degree[x]++;
    }

    set<int> leaves;

    for (int i = 1; i <= n; i++)
    {
        if (degree[i] == 1)
        {
            leaves.insert(i);
        }
    }

    for (int x : prufer)
    {
        int leaf = *leaves.begin();
        leaves.erase(leaves.begin());

        addEdge(leaf, x);

        degree[leaf]--;
        degree[x]--;

        if (degree[x] == 1)
        {
            leaves.insert(x);
        }
    }

    if (leaves.size() == 2)
    {
        int a = *leaves.begin();
        int b = *next(leaves.begin());
        addEdge(a, b);
    }

    /*
        Step 2: Add random extra edges.

        Reason:
        This controls density.
        A larger number of extra edges means a denser graph.
    */

    int maxExtra = n * (n - 1) / 2 - (n - 1);
    extraEdges = min(extraEdges, maxExtra);

    vector<pair<int, int>> candidates;
    candidates.reserve(maxExtra);

    for (int u = 1; u <= n; u++)
    {
        for (int v = u + 1; v <= n; v++)
        {
            if (!used.count(keyEdge(u, v)))
            {
                candidates.push_back({u, v});
            }
        }
    }

    shuffle(candidates.begin(), candidates.end(), rng);

    for (int i = 0; i < extraEdges && i < (int)candidates.size(); i++)
    {
        addEdge(candidates[i].first, candidates[i].second);
    }

    return edges;
}

int main(int argc, char **argv)
{
    if (argc < 5)
    {
        cerr << "Usage:\n";
        cerr << "  ./generator N extra_edges max_weight seed [target_odd=-1] [attempts=5000]\n\n";
        cerr << "Example:\n";
        cerr << "  ./generator 24 40 100 17 12\n";
        return 1;
    }

    int n = stoi(argv[1]);
    int extraEdges = stoi(argv[2]);
    int maxWeight = stoi(argv[3]);
    unsigned long long seed = stoull(argv[4]);

    int targetOdd = -1;
    if (argc >= 6)
    {
        targetOdd = stoi(argv[5]);
    }

    int attempts = 5000;
    if (argc >= 7)
    {
        attempts = stoi(argv[6]);
    }

    if (n < 1)
    {
        cerr << "Error: N must be positive.\n";
        return 1;
    }

    if (maxWeight < 1)
    {
        cerr << "Error: max_weight must be positive.\n";
        return 1;
    }

    if (targetOdd != -1)
    {
        if (targetOdd < 0 || targetOdd > n || targetOdd % 2 != 0)
        {
            cerr << "Error: target_odd must be an even integer between 0 and N.\n";
            return 1;
        }
    }

    int maxExtra = n * (n - 1) / 2 - max(0, n - 1);

    if (extraEdges < 0)
    {
        cerr << "Error: extra_edges must be non-negative.\n";
        return 1;
    }

    if (extraEdges > maxExtra)
    {
        cerr << "Warning: extra_edges is too large for a simple graph. ";
        cerr << "Clamped to " << maxExtra << ".\n";
        extraEdges = maxExtra;
    }

    vector<Edge> best;
    int bestDiff = INT_MAX;
    int bestOdd = -1;

    for (int attempt = 0; attempt < max(1, attempts); attempt++)
    {
        mt19937_64 rng(seed + 1000003ULL * attempt);

        vector<Edge> cur = makeGraph(n, extraEdges, maxWeight, rng);
        int oc = oddCount(n, cur);

        if (targetOdd == -1)
        {
            best = cur;
            bestOdd = oc;
            break;
        }

        int diff = abs(oc - targetOdd);

        if (diff < bestDiff)
        {
            bestDiff = diff;
            bestOdd = oc;
            best = cur;
        }

        if (oc == targetOdd)
        {
            break;
        }
    }

    if (targetOdd != -1 && bestOdd != targetOdd)
    {
        cerr << "Error: failed to generate graph with target_odd=" << targetOdd;
        cerr << " after " << attempts << " attempts. ";
        cerr << "Best odd_count=" << bestOdd << ".\n";
        cerr << "Advice: increase attempts, change seed, or reduce density constraints.\n";
        return 2;
    }

    cout << n << ' ' << best.size() << '\n';

    for (const auto &e : best)
    {
        cout << e.u << ' ' << e.v << ' ' << e.w << '\n';
    }

    cerr << "# generated connected simple weighted graph\n";
    cerr << "# n=" << n
         << " m=" << best.size()
         << " extra_edges=" << extraEdges
         << " max_weight=" << maxWeight
         << " seed=" << seed
         << " odd_count=" << bestOdd << '\n';

    return 0;
}