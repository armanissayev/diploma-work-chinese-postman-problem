#include <bits/stdc++.h>
#include "CPP_bitmasks.h"

using namespace std;

const int INF = 1e9;

vector<int> deg;
int number_of_vertices;

pair<int, vector<pair<int, int>>> BitmasksCPP::solveHungarian(vector<vector<pair<int, int>>> &graph)
{
    int m = (int)graph.size();
    if (m == 0)
        return {0, {}};

    vector<int> isRight(m, 0);
    for (int u = 0; u < m; u++)
    {
        for (auto &[v, w] : graph[u])
        {
            if (v < 0 || v >= m)
            {
                throw runtime_error("Vertex index out of bounds");
            }
            isRight[v] = 1;
        }
    }

    vector<int> leftPart, rightPart;
    for (int v = 0; v < m; v++)
    {
        if (!graph[v].empty())
            leftPart.push_back(v);
        if (isRight[v])
            rightPart.push_back(v);
    }

    int n = (int)leftPart.size();
    if ((int)rightPart.size() != n)
    {
        throw runtime_error("The two partitions must have equal size");
    }

    unordered_map<int, int> rightIndex;
    for (int j = 0; j < n; j++)
    {
        rightIndex[rightPart[j]] = j + 1;
    }

    const long long INF = (long long)4e18;
    vector<vector<long long>> cost(n + 1, vector<long long>(n + 1, INF));

    for (int i = 0; i < n; i++)
    {
        int u = leftPart[i];
        for (auto &[v, w] : graph[u])
        {
            auto it = rightIndex.find(v);
            if (it == rightIndex.end())
            {
                throw runtime_error("Edge goes to a vertex outside the right partition");
            }
            cost[i + 1][it->second] = w;
        }
    }

    for (int i = 1; i <= n; i++)
    {
        for (int j = 1; j <= n; j++)
        {
            if (cost[i][j] == INF)
            {
                throw runtime_error("Graph is not a full bipartite graph");
            }
        }
    }

    vector<long long> u(n + 1), v(n + 1);
    vector<int> p(n + 1), way(n + 1);

    for (int i = 1; i <= n; i++)
    {
        p[0] = i;
        int j0 = 0;
        vector<long long> minv(n + 1, INF);
        vector<char> used(n + 1, false);

        do
        {
            used[j0] = true;
            int i0 = p[j0];
            long long delta = INF;
            int j1 = 0;

            for (int j = 1; j <= n; j++)
            {
                if (used[j])
                    continue;
                long long cur = cost[i0][j] - u[i0] - v[j];
                if (cur < minv[j])
                {
                    minv[j] = cur;
                    way[j] = j0;
                }
                if (minv[j] < delta)
                {
                    delta = minv[j];
                    j1 = j;
                }
            }

            for (int j = 0; j <= n; j++)
            {
                if (used[j])
                {
                    u[p[j]] += delta;
                    v[j] -= delta;
                }
                else
                {
                    minv[j] -= delta;
                }
            }

            j0 = j1;
        } while (p[j0] != 0);

        do
        {
            int j1 = way[j0];
            p[j0] = p[j1];
            j0 = j1;
        } while (j0 != 0);
    }

    vector<int> matchLeftRowToCol(n + 1);
    for (int j = 1; j <= n; j++)
    {
        matchLeftRowToCol[p[j]] = j;
    }

    vector<pair<int, int>> matching;
    long long totalCost = 0;

    for (int i = 1; i <= n; i++)
    {
        int j = matchLeftRowToCol[i];
        int leftVertex = leftPart[i - 1];
        int rightVertex = rightPart[j - 1];
        matching.push_back({leftVertex, rightVertex});
        totalCost += cost[i][j];
    }

    return {(int)totalCost, matching};
}

void BitmasksCPP::dfs(int a, int b, vector<vector<int>> &inter, vector<int> &path)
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

vector<int> BitmasksCPP::getShortestPath(int start, int finish, vector<vector<int>> &inter)
{
    // cerr << start << " " << finish
    vector<int> path;
    dfs(start, finish, inter, path);
    path.push_back(finish);
    return path;
}

void BitmasksCPP::findEulerianCycle(int v, vector<vector<pair<int, int>>> &graph, vector<bool> &used, vector<int> &path)
{
    // cerr << v << endl;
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

// Given bidirected weighted graph
// Goal is to solve Chinese Postman Problem.
// 1. Find all vertices with odd degrees and collect them - Done
// 2. Iterate through all combinations of dividing odd verticies into 2 partitions with equal sizes. - Done
// 3. Create weighted bipartite graph - Done
// 4. Find the shortest matching with k/2 pairs, where k - is the number of odd vertices - Done
// 5. Add new edges - Done
// 6. Find Eulerian Cycle - Done
// 7. Return the path - Done

pair<int, vector<int>> BitmasksCPP::getMinimumDistance(vector<vector<pair<int, int>>> &graph)
{
    number_of_vertices = (int)(graph).size();
    deg.clear();
    deg.resize(number_of_vertices + 2);

    for (int i = 0; i < number_of_vertices; ++i)
    {
        deg[i] = (int)(graph[i]).size();
    }

    vector<int> odd_vertices;
    for (int i = 0; i < number_of_vertices; ++i)
    {
        if (deg[i] % 2 == 1)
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

    int best = 1e9;
    vector<pair<int, int>> best_matching;

    int num_odd_vertices = (int)odd_vertices.size();
    for (long long mask = 0; mask < (1 << num_odd_vertices); ++mask)
    {
        if (__builtin_popcount(mask) != num_odd_vertices / 2)
            continue;

        vector<vector<pair<int, int>>> bipartite_graph(num_odd_vertices);
        vector<int> A, B;
        for (int i = 0; i < num_odd_vertices; ++i)
        {
            if ((mask >> (long long)i) & 1)
            {
                A.push_back(i);
            }
            else
            {
                B.push_back(i);
            }
        }

        for (auto a : A)
        {
            for (auto b : B)
            {
                bipartite_graph[a].push_back({b, dist[odd_vertices[a]][odd_vertices[b]]});
            }
        }

        auto [weight, matching] = solveHungarian(bipartite_graph);

        if (weight >= best)
            continue;

        best_matching = matching;
        best = weight;
    }

    vector<vector<pair<int, int>>> updated_graph(number_of_vertices);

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
    return {0, {}};
}