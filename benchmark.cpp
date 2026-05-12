
#include <bits/stdc++.h>
#include <sys/resource.h>

#include "CPP_solutions/CPP_bitmasks.h"
#include "CPP_solutions/CPP_blossom.h"

using namespace std;

using Graph = vector<vector<pair<int, int>>>;

struct InputEdge
{
    int u, v, w;
};

struct GraphInfo
{
    int n = 0;
    int m = 0;
    int odd_vertices = 0;
    double density = 0.0;
    bool connected = false;
};

struct ValidationResult
{
    bool valid = true;
    string message = "OK";
    long long recalculated_distance = 0;
    int path_vertices = 0;
    int path_edges = 0;
};

struct RunStats
{
    string name;

    bool executed = false;
    bool crashed = false;

    long long answer_distance = -1;
    vector<int> path;

    double single_time_ms = 0.0;
    double avg_time_ms = 0.0;
    double min_time_ms = 0.0;
    double max_time_ms = 0.0;

    long long peak_memory_kb = -1;

    ValidationResult validation;
};

long long getPeakMemoryKB()
{
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) != 0)
    {
        return -1;
    }

#ifdef __APPLE__
    // macOS reports ru_maxrss in bytes.
    return usage.ru_maxrss / 1024;
#else
    // Linux usually reports ru_maxrss in kilobytes.
    return usage.ru_maxrss;
#endif
}

Graph buildGraph(int n, const vector<InputEdge> &edges)
{
    Graph g(n);

    for (const auto &e : edges)
    {
        g[e.u].push_back({e.v, e.w});
        g[e.v].push_back({e.u, e.w});
    }

    return g;
}

bool isConnectedIgnoringIsolated(const Graph &g)
{
    int n = (int)g.size();

    int start = -1;
    for (int i = 0; i < n; i++)
    {
        if (!g[i].empty())
        {
            start = i;
            break;
        }
    }

    if (start == -1)
    {
        return true;
    }

    vector<int> used(n, 0);
    queue<int> q;

    used[start] = 1;
    q.push(start);

    while (!q.empty())
    {
        int u = q.front();
        q.pop();

        for (auto [v, w] : g[u])
        {
            if (!used[v])
            {
                used[v] = 1;
                q.push(v);
            }
        }
    }

    for (int i = 0; i < n; i++)
    {
        if (!g[i].empty() && !used[i])
        {
            return false;
        }
    }

    return true;
}

GraphInfo analyzeGraph(const Graph &g)
{
    GraphInfo info;
    info.n = (int)g.size();

    long long sum_deg = 0;

    for (int i = 0; i < info.n; i++)
    {
        int deg = (int)g[i].size();
        sum_deg += deg;

        if (deg % 2 == 1)
        {
            info.odd_vertices++;
        }
    }

    info.m = (int)(sum_deg / 2);

    if (info.n <= 1)
    {
        info.density = 0.0;
    }
    else
    {
        double max_edges = 1.0 * info.n * (info.n - 1) / 2.0;
        info.density = info.m / max_edges;
    }

    info.connected = isConnectedIgnoringIsolated(g);

    return info;
}

map<pair<int, int>, multiset<int>> buildEdgeWeightsByPair(const vector<InputEdge> &edges)
{
    map<pair<int, int>, multiset<int>> mp;

    for (auto e : edges)
    {
        int u = e.u;
        int v = e.v;

        if (u > v)
        {
            swap(u, v);
        }

        mp[{u, v}].insert(e.w);
    }

    return mp;
}

map<pair<int, int>, int> buildRequiredEdgeMultiplicity(const vector<InputEdge> &edges)
{
    map<pair<int, int>, int> need;

    for (auto e : edges)
    {
        int u = e.u;
        int v = e.v;

        if (u > v)
        {
            swap(u, v);
        }

        need[{u, v}]++;
    }

    return need;
}

ValidationResult validateCPPTour(
    const Graph &g,
    const vector<InputEdge> &original_edges,
    long long claimed_distance,
    const vector<int> &path)
{
    ValidationResult res;

    int n = (int)g.size();
    res.path_vertices = (int)path.size();
    res.path_edges = max(0, (int)path.size() - 1);

    if (path.empty())
    {
        res.valid = false;
        res.message = "Returned path is empty.";
        return res;
    }

    for (int x : path)
    {
        if (x < 0 || x >= n)
        {
            res.valid = false;
            res.message = "Returned path contains an invalid vertex index.";
            return res;
        }
    }

    if (path.front() != path.back())
    {
        res.valid = false;
        res.message = "Returned path is not closed. CPP tour must start and end at the same vertex.";
        return res;
    }

    auto edge_weights = buildEdgeWeightsByPair(original_edges);
    auto required = buildRequiredEdgeMultiplicity(original_edges);

    map<pair<int, int>, int> used;

    long long total = 0;

    for (int i = 0; i + 1 < (int)path.size(); i++)
    {
        int u = path[i];
        int v = path[i + 1];

        if (u == v)
        {
            res.valid = false;
            res.message = "Returned path contains a self-transition.";
            return res;
        }

        int a = u;
        int b = v;

        if (a > b)
        {
            swap(a, b);
        }

        auto it = edge_weights.find({a, b});

        if (it == edge_weights.end())
        {
            res.valid = false;
            res.message = "Returned path uses an edge that does not exist in the original graph.";
            return res;
        }

        /*
            If there are parallel edges, the exact edge is ambiguous because the path contains
            only vertices, not edge IDs. Therefore, we use the minimum weight between the pair.
            For simple graphs, this is exact.
        */
        int best_w = *it->second.begin();

        total += best_w;
        used[{a, b}]++;
    }

    res.recalculated_distance = total;

    for (auto [edge, cnt] : required)
    {
        if (used[edge] < cnt)
        {
            res.valid = false;
            res.message = "Returned path does not cover every original edge.";
            return res;
        }
    }

    if (total != claimed_distance)
    {
        res.valid = false;
        res.message =
            "Claimed distance does not match independently recalculated path distance.";
        return res;
    }

    res.valid = true;
    res.message = "OK";
    return res;
}

template <typename Solver>
RunStats benchmarkSolver(
    const string &name,
    Solver &solver,
    const Graph &g,
    const vector<InputEdge> &original_edges,
    int repeats)
{
    RunStats stats;
    stats.name = name;

    vector<double> times;
    times.reserve(repeats);

    long long answer_distance = -1;
    vector<int> answer_path;

    try
    {
        for (int run = 0; run < repeats; run++)
        {
            auto start = chrono::high_resolution_clock::now();

            Graph graph_copy = g;
            auto result = solver.getMinimumDistance(graph_copy);

            auto finish = chrono::high_resolution_clock::now();

            double elapsed_ms =
                chrono::duration<double, milli>(finish - start).count();

            times.push_back(elapsed_ms);

            if (run == 0)
            {
                answer_distance = result.first;
                answer_path = result.second;
            }
        }

        stats.executed = true;
        stats.crashed = false;
    }
    catch (const exception &e)
    {
        stats.executed = true;
        stats.crashed = true;
        stats.validation.valid = false;
        stats.validation.message = string("Solver crashed with exception: ") + e.what();
        return stats;
    }
    catch (...)
    {
        stats.executed = true;
        stats.crashed = true;
        stats.validation.valid = false;
        stats.validation.message = "Solver crashed with unknown exception.";
        return stats;
    }

    stats.answer_distance = answer_distance;
    stats.path = answer_path;

    stats.single_time_ms = times.front();
    stats.avg_time_ms = accumulate(times.begin(), times.end(), 0.0) / times.size();
    stats.min_time_ms = *min_element(times.begin(), times.end());
    stats.max_time_ms = *max_element(times.begin(), times.end());

    stats.peak_memory_kb = getPeakMemoryKB();

    stats.validation = validateCPPTour(
        g,
        original_edges,
        answer_distance,
        answer_path);

    return stats;
}

vector<InputEdge> readEdgeListInput(int &n)
{
    int m;
    cin >> n >> m;

    vector<InputEdge> edges(m);

    int mn_vertex = INT_MAX;
    int mx_vertex = INT_MIN;

    for (int i = 0; i < m; i++)
    {
        cin >> edges[i].u >> edges[i].v >> edges[i].w;

        mn_vertex = min(mn_vertex, min(edges[i].u, edges[i].v));
        mx_vertex = max(mx_vertex, max(edges[i].u, edges[i].v));
    }

    /*
        Auto-detect 1-indexed input.

        If vertices are from 1 to N, convert them to 0 to N-1,
        because your C++ graph uses 0-based indexing.
    */
    if (mn_vertex == 1 && mx_vertex == n)
    {
        for (auto &e : edges)
        {
            e.u--;
            e.v--;
        }
    }

    return edges;
}

void printGraphInfo(const GraphInfo &info)
{
    cout << "========== GRAPH INFO ==========\n";
    cout << "Vertices:              " << info.n << "\n";
    cout << "Edges:                 " << info.m << "\n";
    cout << "Odd-degree vertices M: " << info.odd_vertices << "\n";
    cout << "Density:               " << fixed << setprecision(6) << info.density << "\n";
    cout << "Connected:             " << (info.connected ? "YES" : "NO") << "\n";
    cout << "\n";
}

void printRunStats(const RunStats &s)
{
    cout << "========== " << s.name << " ==========\n";

    if (s.crashed)
    {
        cout << "Status:                CRASHED\n";
        cout << "Validation:            FAIL\n";
        cout << "Reason:                " << s.validation.message << "\n\n";
        return;
    }

    cout << "Status:                EXECUTED\n";
    cout << "Answer distance:       " << s.answer_distance << "\n";

    cout << "Validation:            " << (s.validation.valid ? "PASS" : "FAIL") << "\n";
    cout << "Validation message:    " << s.validation.message << "\n";

    cout << "Recalculated distance: " << s.validation.recalculated_distance << "\n";

    cout << "Path vertices:         " << s.validation.path_vertices << "\n";
    cout << "Path edge traversals:  " << s.validation.path_edges << "\n";

    cout << "Single run time:       " << fixed << setprecision(3)
         << s.single_time_ms << " ms\n";

    cout << "Average time:          " << fixed << setprecision(3)
         << s.avg_time_ms << " ms\n";

    cout << "Minimum time:          " << fixed << setprecision(3)
         << s.min_time_ms << " ms\n";

    cout << "Maximum time:          " << fixed << setprecision(3)
         << s.max_time_ms << " ms\n";

    if (s.peak_memory_kb != -1)
    {
        cout << "Peak memory RSS:       " << s.peak_memory_kb << " KB\n";
    }
    else
    {
        cout << "Peak memory RSS:       unavailable\n";
    }

    cout << "\n";
}

void compareSolutions(const RunStats &a, const RunStats &b)
{
    cout << "========== COMPARISON ==========\n";

    bool both_valid = a.validation.valid && b.validation.valid;
    bool same_distance = a.answer_distance == b.answer_distance;

    cout << "Both valid:            " << (both_valid ? "YES" : "NO") << "\n";
    cout << "Same distance:         " << (same_distance ? "YES" : "NO") << "\n";

    if (both_valid && same_distance)
    {
        cout << "Correctness verdict:   PASS\n";
    }
    else
    {
        cout << "Correctness verdict:   FAIL\n";
    }

    if (!a.crashed && !b.crashed && b.avg_time_ms > 0.0)
    {
        double ratio = a.avg_time_ms / b.avg_time_ms;

        cout << fixed << setprecision(3);
        cout << a.name << " / " << b.name << " time ratio: " << ratio << "\n";

        if (ratio > 1.0)
        {
            cout << "Faster solver:         " << b.name << "\n";
        }
        else if (ratio < 1.0)
        {
            cout << "Faster solver:         " << a.name << "\n";
        }
        else
        {
            cout << "Faster solver:         equal\n";
        }
    }

    cout << "\n";
}

int main(int argc, char **argv)
{
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int repeats = 1;

    if (argc >= 2)
    {
        repeats = stoi(argv[1]);
    }

    if (repeats <= 0)
    {
        cerr << "Error: repeats must be positive.\n";
        return 1;
    }

    int n;
    vector<InputEdge> edges = readEdgeListInput(n);
    Graph g = buildGraph(n, edges);

    GraphInfo info = analyzeGraph(g);

    printGraphInfo(info);

    if (!info.connected)
    {
        cout << "The graph is disconnected. Chinese Postman Problem is not valid for this input.\n";
        return 1;
    }

    if (info.m == 0)
    {
        cout << "The graph has no edges. Nothing to solve.\n";
        return 1;
    }

    BitmasksCPP bitmasks_cpp;
    BlossomCPP blossom_cpp;

    RunStats bitmask_stats = benchmarkSolver(
        "BitmasksCPP",
        bitmasks_cpp,
        g,
        edges,
        repeats);

    RunStats blossom_stats = benchmarkSolver(
        "BlossomCPP",
        blossom_cpp,
        g,
        edges,
        repeats);

    printRunStats(bitmask_stats);
    printRunStats(blossom_stats);

    compareSolutions(bitmask_stats, blossom_stats);

    return 0;
}