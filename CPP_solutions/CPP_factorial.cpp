#include <bits/stdc++.h>
#include "CPP_factorial.h"

using namespace std;

const int INF = 1e9;
vector<int> deg;
int number_of_vertices;

void FactorialCPP::bfs(vector<vector<int>> &graph, int start, vector<int> &dist)
{
    dist[start] = 0;
    queue<int> q;
    q.push(start);
    while (!q.empty())
    {
        int v = q.front();
        q.pop();

        for (auto to : graph[v])
        {
            if (dist[to] > dist[v] + 1)
            {
                dist[to] = dist[v] + 1;
                q.push(to);
            }
        }
    }
}

int FactorialCPP::addMinimumEdges(vector<vector<int>> &graph, vector<int> &odd_vertices)
{
    int number_of_odd_vertices = (int)(odd_vertices).size();
    vector<vector<int>> dist(number_of_odd_vertices + 5, vector<int>(number_of_vertices + 5, INF));
    for (int i = 0; i < number_of_odd_vertices; ++i)
    {
        bfs(graph, odd_vertices[i], dist[i]);
    }

    vector<pair<int, int>> vertices;
    for (int i = 0; i < number_of_odd_vertices; ++i)
    {
        vertices.push_back({odd_vertices[i], i});
    }

    int minimumEdges = INF;
    do
    {
        int edgesToAdd = 0;
        for (int i = 0; i < number_of_odd_vertices; i += 2)
        {
            edgesToAdd += dist[vertices[i].second][vertices[i + 1].first];
        }
        minimumEdges = min(minimumEdges, edgesToAdd);
    } while (next_permutation(vertices.begin(), vertices.end()));

    return minimumEdges;
}

int FactorialCPP::getMinimumDistance(vector<vector<int>> &graph)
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

    int number_of_edges = 0;
    for (int i = 0; i < number_of_vertices; ++i)
    {
        number_of_edges += deg[i];
    }
    number_of_edges /= 2;

    int minimumDistance = number_of_edges;
    minimumDistance += addMinimumEdges(graph, odd_vertices);
    return minimumDistance;
}