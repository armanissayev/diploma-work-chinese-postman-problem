#ifndef CPP_BITMASKS_H
#define CPP_BITMASKS_H

#include <bits/stdc++.h>
using namespace std;

class BitmasksCPP
{
private:
    vector<int> deg;
    int number_of_vertices;

    pair<int, vector<pair<int, int>>> solveHungarian(vector<vector<pair<int, int>>> &graph);
    void dfs(int a, int b, vector<vector<int>> &inter, vector<int> &path);
    vector<int> getShortestPath(int start, int finish, vector<vector<int>> &inter);
    void findEulerianCycle(int v, vector<vector<pair<int, int>>> &graph, vector<bool> &used, vector<int> &path);

public:
    pair<int, vector<int>> getMinimumDistance(vector<vector<pair<int, int>>> &graph);
};

#endif