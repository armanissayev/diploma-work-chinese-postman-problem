#include <bits/stdc++.h>
#include <sys/resource.h>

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
    long long original_weight_sum = 0;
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

long long getPeakMemoryKB()
{
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) != 0)
    {
        return -1;
    }

#ifdef __APPLE__
    return usage.ru_maxrss / 1024;
#else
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

GraphInfo analyzeGraph(const Graph &g, const vector<InputEdge> &edges)
{
    GraphInfo info;
    info.n = (int)g.size();
    info.m = (int)edges.size();

    vector<int> deg(info.n, 0);

    for (const auto &e : edges)
    {
        deg[e.u]++;
        deg[e.v]++;
        info.original_weight_sum += e.w;
    }

    for (int i = 0; i < info.n; i++)
    {
        if (deg[i] % 2 == 1)
        {
            info.odd_vertices++;
        }
    }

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
            res.message = "Returned path contains invalid vertex index.";
            return res;
        }
    }

    if (path.front() != path.back())
    {
        res.valid = false;
        res.message = "Returned path is not closed.";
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
            res.message = "Returned path uses non-existing edge.";
            return res;
        }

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
        res.message = "Claimed distance does not match recalculated distance.";
        return res;
    }

    res.valid = true;
    res.message = "OK";
    return res;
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

int main(int argc, char **argv)
{
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int repeats = 3;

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

    GraphInfo info = analyzeGraph(g, edges);

    if (!info.connected)
    {
        cout << "STATUS,DISCONNECTED\n";
        return 1;
    }

    BlossomCPP solver;

    vector<double> times;
    times.reserve(repeats);

    long long answer_distance = -1;
    vector<int> answer_path;

    for (int run = 0; run < repeats; run++)
    {
        Graph graph_copy = g;

        auto start = chrono::high_resolution_clock::now();

        auto result = solver.getMinimumDistance(graph_copy);

        auto finish = chrono::high_resolution_clock::now();

        double elapsed_ms = chrono::duration<double, milli>(finish - start).count();

        times.push_back(elapsed_ms);

        if (run == 0)
        {
            answer_distance = result.first;
            answer_path = result.second;
        }
    }

    double avg_ms = accumulate(times.begin(), times.end(), 0.0) / times.size();
    double min_ms = *min_element(times.begin(), times.end());
    double max_ms = *max_element(times.begin(), times.end());

    ValidationResult validation = validateCPPTour(
        g,
        edges,
        answer_distance,
        answer_path);

    long long extra_cost = answer_distance - info.original_weight_sum;
    long long peak_memory_kb = getPeakMemoryKB();

    cout << "STATUS," << (validation.valid ? "OK" : "INVALID") << "\n";
    cout << "N," << info.n << "\n";
    cout << "M," << info.m << "\n";
    cout << "ODD_VERTICES," << info.odd_vertices << "\n";
    cout << "DENSITY," << fixed << setprecision(8) << info.density << "\n";
    cout << "ORIGINAL_WEIGHT_SUM," << info.original_weight_sum << "\n";
    cout << "ANSWER_DISTANCE," << answer_distance << "\n";
    cout << "EXTRA_COST," << extra_cost << "\n";
    cout << "PATH_VERTICES," << validation.path_vertices << "\n";
    cout << "PATH_EDGE_TRAVERSALS," << validation.path_edges << "\n";
    cout << "REPEATS," << repeats << "\n";
    cout << "AVG_MS," << fixed << setprecision(6) << avg_ms << "\n";
    cout << "MIN_MS," << fixed << setprecision(6) << min_ms << "\n";
    cout << "MAX_MS," << fixed << setprecision(6) << max_ms << "\n";
    cout << "PEAK_MEMORY_KB," << peak_memory_kb << "\n";
    cout << "VALIDATION_MESSAGE," << validation.message << "\n";

    return validation.valid ? 0 : 2;
}