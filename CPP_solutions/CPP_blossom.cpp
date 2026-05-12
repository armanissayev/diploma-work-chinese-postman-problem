#include "CPP_blossom.h"
#include "../blossom5/PerfectMatching.h"

void BlossomCPP::dfs(int a, int b, vector<vector<int>> &inter, vector<int> &path)
{
    // path.push_back(inter[a][b]);
    // cerr << a << " " << b << endl;
    if (a != inter[a][b])
    {
        dfs(a, inter[a][b], inter, path);
    }
    if (a == inter[a][b])
    {
        path.push_back(inter[a][b]);
        // cerr << a << " " << b << " -> " << inter[a][b] << endl;
    }
    if (a != inter[a][b])
    {
        dfs(inter[a][b], b, inter, path);
    }
}

vector<int> BlossomCPP::getShortestPath(int start, int finish, vector<vector<int>> &inter)
{
    vector<int> path;
    dfs(start, finish, inter, path);
    path.push_back(finish);
    return path;
}

void BlossomCPP::findEulerianCycle(int v, vector<vector<pair<int, int>>> &graph, vector<bool> &used, vector<int> &path)
{
    while (!graph[v].empty())
    {
        int to = graph[v].back().first, id = graph[v].back().second;
        graph[v].pop_back();
        if (used[id])
            continue;
        used[id] = true;
        findEulerianCycle(to, graph, used, path);
    }
    path.push_back(v);
}

pair<int, vector<pair<int, int>>> BlossomCPP::getMinimumBlossom(vector<vector<pair<int, int>>> &graph)
{
    int n = (int)graph.size();

    if (n == 0)
    {
        return {0, {}};
    }

    assert(n % 2 == 0);

    const int INF = 1e9;

    vector<vector<int>> cost(n, vector<int>(n, INF));

    for (int i = 0; i < n; ++i)
    {
        cost[i][i] = 0;

        for (auto [to, w] : graph[i])
        {
            if (i == to)
                continue;

            cost[i][to] = min(cost[i][to], w);
        }
    }

    vector<tuple<int, int, int>> edges;

    for (int i = 0; i < n; ++i)
    {
        for (int j = i + 1; j < n; ++j)
        {
            if (cost[i][j] < INF)
            {
                edges.push_back({i, j, cost[i][j]});
            }
        }
    }

    PerfectMatching *pm = new PerfectMatching(n, (int)edges.size());

    for (auto [u, v, w] : edges)
    {
        pm->AddEdge(u, v, w);
    }

    PerfectMatching::Options options;
    options.verbose = false;
    pm->options = options;

    pm->Solve();

    vector<pair<int, int>> matching;
    long long total_weight = 0;

    for (int i = 0; i < n; ++i)
    {
        int j = pm->GetMatch(i);

        assert(j >= 0);
        assert(j < n);

        if (i < j)
        {
            matching.push_back({i, j});
            total_weight += cost[i][j];
        }
    }

    delete pm;

    assert((int)matching.size() * 2 == n);
    assert(total_weight <= (long long)INT_MAX);

    return {(int)total_weight, matching};
}

pair<int, vector<int>> BlossomCPP::getMinimumDistance(vector<vector<pair<int, int>>> &graph)
{
    number_of_vertices = (int)graph.size();
    vector<int> odd_vertices;

    for (int i = 0; i < number_of_vertices; ++i)
    {
        if ((int)graph[i].size() % 2 == 1)
        {
            odd_vertices.push_back(i);
        }
    }

    vector<vector<int>> dist(number_of_vertices, vector<int>(number_of_vertices, 1e9));
    vector<vector<int>> inter(number_of_vertices, vector<int>(number_of_vertices, -1));

    int total_weight = 0;

    vector<pair<int, int>> all_edges;

    for (int i = 0; i < number_of_vertices; ++i)
    {
        for (auto [to, w] : graph[i])
        {
            dist[i][to] = dist[to][i] = w;
            inter[i][to] = i;
            inter[to][i] = to;

            if (i < to)
                all_edges.push_back({i, to});

            total_weight += w;
        }
        dist[i][i] = 0;
        inter[i][i] = i;
    }

    total_weight /= 2;
    for (int k = 0; k < number_of_vertices; ++k)
    {
        for (int i = 0; i < number_of_vertices; ++i)
        {
            for (int j = 0; j < number_of_vertices; ++j)
            {
                if (dist[i][k] == 1e9)
                    continue;
                if (dist[k][j] == 1e9)
                    continue;
                if (dist[i][j] > dist[i][k] + dist[k][j])
                {
                    dist[i][j] = dist[i][k] + dist[k][j];
                    inter[i][j] = k;
                }
            }
        }
    }

    vector<vector<pair<int, int>>> odd_vertices_graph((int)odd_vertices.size());
    for (int i = 0; i < odd_vertices.size(); ++i)
    {
        for (int j = i + 1; j < odd_vertices.size(); ++j)
        {
            odd_vertices_graph[i].push_back({j, dist[odd_vertices[i]][odd_vertices[j]]});
            odd_vertices_graph[j].push_back({i, dist[odd_vertices[j]][odd_vertices[i]]});
        }
    }

    auto [best, best_matching] = getMinimumBlossom(odd_vertices_graph);

    for (auto [a, b] : best_matching)
    {
        // cout << odd_vertices[a] << " " << odd_vertices[b] << ":\n";
        int x = odd_vertices[a], y = odd_vertices[b];

        if (dist[x][y] == 1e9)
        {
            assert(false);
        }

        vector<int> path = getShortestPath(x, y, inter);

        for (int i = 0; i < (int)path.size() - 1; ++i)
        {
            int u = path[i], v = path[i + 1];
            // cerr << u << " " << v << endl;

            all_edges.push_back({u, v});
        }
        // cerr << endl;
    }

    vector<vector<pair<int, int>>> updated_graph(number_of_vertices);

    for (int i = 0; i < (int)all_edges.size(); ++i)
    {
        int u = all_edges[i].first, v = all_edges[i].second;
        updated_graph[u].push_back({v, i});
        updated_graph[v].push_back({u, i});
    }

    vector<bool> used((int)all_edges.size(), false);
    vector<int> eulerian_cycle;

    findEulerianCycle(0, updated_graph, used, eulerian_cycle);

    // return minimumDistance;

    total_weight += best;

    return {total_weight, eulerian_cycle};
}

// 1. Find all odd degree vertices
// 2. Calculate the shortest distances between vertices
//