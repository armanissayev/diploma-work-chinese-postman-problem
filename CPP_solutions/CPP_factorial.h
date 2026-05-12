#ifndef CPP_FACTORIAL_H
#define CPP_FACTORIAL_H

#include <bits/stdc++.h>
using namespace std;

class FactorialCPP
{
private:
    vector<int> deg;
    int number_of_vertices;

    int addMinimumEdges(vector<vector<int>> &graph, vector<int> &odd_vertices);
    void bfs(vector<vector<int>> &graph, int start, vector<int> &dist);

public:
    int getMinimumDistance(vector<vector<int>> &graph);
};

#endif