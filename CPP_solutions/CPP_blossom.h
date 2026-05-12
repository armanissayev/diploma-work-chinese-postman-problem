#ifndef CPP_BLOSSOM_H
#define CPP_BLOSSOM_H

#include <bits/stdc++.h>
using namespace std;

class BlossomCPP
{
private:
    int number_of_vertices;
    void dfs(int a, int b, vector<vector<int>> &inter, vector<int> &path);
    vector<int> getShortestPath(int start, int finish, vector<vector<int>> &inter);
    void findEulerianCycle(int v, vector<vector<pair<int, int>>> &graph, vector<bool> &used, vector<int> &path);
    pair<int, vector<pair<int, int>>> getMinimumBlossom(vector<vector<pair<int, int>>> &graph);

public:
    pair<int, vector<int>> getMinimumDistance(vector<vector<pair<int, int>>> &graph);
};

#endif