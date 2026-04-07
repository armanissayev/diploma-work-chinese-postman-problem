// checker.cpp  —  Validates the Chinese Postman Problem solver output.
//
// Performs 5 correctness checks + a BONUS exact optimality check:
//
//   [1] VALID VERTICES      — all path vertices are in [0, N-1]
//   [2] CLOSED WALK         — walk starts and ends at the same vertex
//   [3] PATH VALIDITY       — every (u,v) step is a real graph edge
//   [4] EDGE COVERAGE       — every edge is traversed at least once
//   [5] COST CONSISTENCY    — solver's printed integer == sum of walked weights
//   [BONUS] EXACT OPTIMALITY — checker independently computes the CPP optimum
//                              via Floyd-Warshall (correct k,i,j order) +
//                              bitmask DP min-weight perfect matching on odd
//                              vertices, and compares against solver's answer.
//
// ── Input format ─────────────────────────────────────────────────────────────
//   Graph file  (same format as generator.cpp output):
//       Line 1:   N
//       Lines 2…N+1: deg[u]  v1 w1  v2 w2  …
//
//   Solver stdout (mixed with debug lines from CPP_bitmasks.cpp):
//       Any number of lines matching "<int> <int>:" (odd-pair debug lines)
//       One line:  <distance>
//       One line:  <v0> <v1> … <vk>
//
// ── Usage ────────────────────────────────────────────────────────────────────
//   Compile:
//       g++ -O2 -std=c++17 -o checker checker.cpp
//
//   Run:
//       ./generator 10 8 20 42 > graph.txt
//       ./solver    < graph.txt 2>/dev/null > out.txt
//       ./checker graph.txt out.txt
//
//   Stress loop:
//       for seed in $(seq 1 500); do
//           ./generator 10 5 20 $seed > g.txt 2>/dev/null
//           ./solver < g.txt > o.txt 2>/dev/null
//           result=$(./checker g.txt o.txt)
//           echo "$result" | grep -q "ALL CHECKS PASSED" || echo "FAILED seed=$seed"
//       done
// ─────────────────────────────────────────────────────────────────────────────

#include <bits/stdc++.h>
using namespace std;

// ── ANSI colours ──────────────────────────────────────────────────────────────
#ifdef _WIN32
  #define GREEN  ""
  #define RED    ""
  #define YELLOW ""
  #define RESET  ""
#else
  #define GREEN  "\033[32m"
  #define RED    "\033[31m"
  #define YELLOW "\033[33m"
  #define RESET  "\033[0m"
#endif

static int g_failed = 0;
static void pass(const string& m) { cout << GREEN  << "[PASS] " << RESET << m << "\n"; }
static void fail(const string& m) { cout << RED    << "[FAIL] " << RESET << m << "\n"; ++g_failed; }
static void warn(const string& m) { cout << YELLOW << "[WARN] " << RESET << m << "\n"; }
static void info(const string& m) { cout           << "[INFO] "          << m << "\n"; }

// ── Graph ─────────────────────────────────────────────────────────────────────
struct Edge { int u, v, w; };

vector<vector<pair<int,int>>> read_graph(istream& in,
                                          vector<Edge>& edge_list,
                                          map<pair<int,int>,int>& lookup)
{
    int N; in >> N;
    vector<vector<pair<int,int>>> adj(N);
    for (int u = 0; u < N; ++u) {
        int deg; in >> deg;
        for (int i = 0; i < deg; ++i) {
            int v, w; in >> v >> w;
            adj[u].push_back({v, w});
            auto key = make_pair(min(u,v), max(u,v));
            if (!lookup.count(key)) {
                lookup[key] = (int)edge_list.size();
                edge_list.push_back({min(u,v), max(u,v), w});
            }
        }
    }
    return adj;
}

// ── Solver output parsing ─────────────────────────────────────────────────────
// Skips "u v:" debug lines, reads distance integer, then path.
bool parse_solver(istream& in, long long& dist_out, vector<int>& path)
{
    dist_out = -1;
    string line;
    // Phase 1: find the distance line
    while (getline(in, line)) {
        if (line.empty()) continue;
        // Skip debug lines of the form "INT INT:"
        {
            istringstream ss(line);
            int a, b; char c;
            if (ss >> a >> b >> c && c == ':' && !(ss >> ws).good())
                continue;
        }
        // Try to parse as a single integer
        {
            istringstream ss(line);
            long long d; string rest;
            if (ss >> d && (!getline(ss, rest) ||
                rest.find_first_not_of(" \t\r") == string::npos)) {
                dist_out = d;
                break;
            }
        }
    }
    if (dist_out < 0) return false;

    // Phase 2: read the path line
    while (getline(in, line)) {
        if (line.empty()) continue;
        istringstream ss(line); int v;
        while (ss >> v) path.push_back(v);
        if (!path.empty()) break;
    }
    return !path.empty();
}

// ── Connectivity ──────────────────────────────────────────────────────────────
bool connected(const vector<vector<pair<int,int>>>& adj)
{
    int N = (int)adj.size();
    vector<bool> vis(N, false);
    queue<int> q; q.push(0); vis[0] = true; int cnt = 1;
    while (!q.empty()) {
        int u = q.front(); q.pop();
        for (auto [v, w] : adj[u]) if (!vis[v]) { vis[v] = true; ++cnt; q.push(v); }
    }
    return cnt == N;
}

// ── Floyd-Warshall (CORRECT k-outermost order) ────────────────────────────────
vector<vector<int>> floyd_warshall(const vector<vector<pair<int,int>>>& adj)
{
    int N = (int)adj.size();
    const int INF = 1e9;
    vector<vector<int>> d(N, vector<int>(N, INF));
    for (int i = 0; i < N; ++i) {
        d[i][i] = 0;
        for (auto [v, w] : adj[i]) d[i][v] = min(d[i][v], w);
    }
    // k MUST be the outermost loop for correctness
    for (int k = 0; k < N; ++k)
        for (int i = 0; i < N; ++i)
            for (int j = 0; j < N; ++j)
                if (d[i][k] < INF && d[k][j] < INF)
                    d[i][j] = min(d[i][j], d[i][k] + d[k][j]);
    return d;
}

// ── Bitmask DP: min-weight perfect matching ───────────────────────────────────
// odd[i] are vertex indices into the dist matrix.
// Returns optimal matching cost, or -1 if matching is impossible.
int min_perfect_matching(const vector<int>& odd,
                          const vector<vector<int>>& dist)
{
    int m = (int)odd.size();
    if (m == 0) return 0;
    if (m % 2 != 0) return -1;

    const int INF = 1e9;
    vector<int> dp(1 << m, INF);
    dp[0] = 0;

    for (int mask = 0; mask < (1 << m); ++mask) {
        if (dp[mask] >= INF) continue;
        // Find the lowest-index unmatched vertex
        int i = 0;
        while (i < m && ((mask >> i) & 1)) ++i;
        if (i == m) continue; // all matched
        // Pair i with every higher unmatched vertex j
        for (int j = i + 1; j < m; ++j) {
            if ((mask >> j) & 1) continue;
            int new_mask = mask | (1 << i) | (1 << j);
            int c = dist[odd[i]][odd[j]];
            if (c < INF)
                dp[new_mask] = min(dp[new_mask], dp[mask] + c);
        }
    }
    int full = (1 << m) - 1;
    return (dp[full] >= INF) ? -1 : dp[full];
}

// ── Main ──────────────────────────────────────────────────────────────────────
int main(int argc, char* argv[])
{
    if (argc < 3) {
        cerr << "Usage: " << argv[0] << " <graph_file> <solver_output_file>\n";
        return 2;
    }
    ifstream gf(argv[1]); if (!gf) { cerr << "Cannot open: " << argv[1] << "\n"; return 2; }
    ifstream sf(argv[2]); if (!sf) { cerr << "Cannot open: " << argv[2] << "\n"; return 2; }

    vector<Edge> edge_list;
    map<pair<int,int>,int> lookup;
    auto adj = read_graph(gf, edge_list, lookup);
    int N = (int)adj.size(), E = (int)edge_list.size();
    info("Graph: N=" + to_string(N) + "  E=" + to_string(E));

    // Check graph is connected (solver pre-condition)
    if (!connected(adj))
        warn("Graph is NOT connected — CPP is undefined on this input.");

    // Parse solver output
    long long declared_dist; vector<int> path;
    if (!parse_solver(sf, declared_dist, path)) {
        fail("Could not parse solver output (missing distance or path).");
        cout << "\n" << RED << "1 CHECK(S) FAILED" << RESET << "\n";
        return 1;
    }
    info("Declared distance : " + to_string(declared_dist));
    info("Path length (steps): " + to_string((int)path.size() - 1));

    // ── CHECK 1: vertex bounds ────────────────────────────────────────────────
    {
        bool ok = true;
        for (int v : path) {
            if (v < 0 || v >= N) {
                fail("CHECK 1 (valid vertices): vertex " + to_string(v)
                     + " is out of range [0," + to_string(N-1) + "].");
                ok = false; break;
            }
        }
        if (ok) pass("CHECK 1 (valid vertices): all vertices in [0," + to_string(N-1) + "].");
    }

    // ── CHECK 2: closed walk ──────────────────────────────────────────────────
    if ((int)path.size() < 2) {
        fail("CHECK 2 (closed walk): path has fewer than 2 vertices.");
    } else if (path.front() != path.back()) {
        fail("CHECK 2 (closed walk): starts at " + to_string(path.front())
             + " but ends at " + to_string(path.back()) + ".");
    } else {
        pass("CHECK 2 (closed walk): starts and ends at vertex "
             + to_string(path.front()) + ".");
    }

    // ── CHECK 3: each step is a real edge; accumulate traversals + cost ───────
    vector<int> traversals(E, 0);
    long long actual_cost = 0;
    {
        bool ok = true;
        for (int i = 0; i + 1 < (int)path.size(); ++i) {
            int u = path[i], v = path[i+1];
            auto it = lookup.find({min(u,v), max(u,v)});
            if (it == lookup.end()) {
                fail("CHECK 3 (path validity): step " + to_string(i)
                     + " uses non-existent edge (" + to_string(u)
                     + " -> " + to_string(v) + ").");
                ok = false; break;
            }
            int idx = it->second;
            traversals[idx]++;
            actual_cost += edge_list[idx].w;
        }
        if (ok) pass("CHECK 3 (path validity): every step uses a real graph edge.");
    }

    // ── CHECK 4: edge coverage ────────────────────────────────────────────────
    {
        vector<int> missed;
        for (int i = 0; i < E; ++i) if (!traversals[i]) missed.push_back(i);
        if (missed.empty()) {
            pass("CHECK 4 (edge coverage): all " + to_string(E) + " edges covered.");
        } else {
            string s = "CHECK 4 (edge coverage): " + to_string(missed.size())
                       + " edge(s) never traversed: ";
            for (int i : missed)
                s += "(" + to_string(edge_list[i].u) + ","
                         + to_string(edge_list[i].v) + ") ";
            fail(s);
        }
    }

    // ── CHECK 5: declared cost == actual walk cost ────────────────────────────
    if (actual_cost == declared_dist) {
        pass("CHECK 5 (cost consistency): declared cost " + to_string(declared_dist)
             + " matches actual walk weight.");
    } else {
        fail("CHECK 5 (cost consistency): declared " + to_string(declared_dist)
             + " but actual walk weight is " + to_string(actual_cost) + ".");
    }

    // ── BONUS: exact optimality ────────────────────────────────────────────────
    // Uses correct Floyd-Warshall (k outermost) + bitmask DP matching.
    // This independently recomputes the CPP optimum and flags any deviation.
    {
        auto dist = floyd_warshall(adj);

        // Detect unreachable pairs (catches disconnected graphs or FW bugs)
        const int INF = 1e9;
        vector<pair<int,int>> unreachable;
        for (int i = 0; i < N; ++i)
            for (int j = i+1; j < N; ++j)
                if (dist[i][j] >= INF) unreachable.push_back({i,j});

        if (!unreachable.empty()) {
            string s = "BONUS (optimality): " + to_string(unreachable.size())
                       + " vertex pair(s) are unreachable — cannot verify optimality. "
                         "First few: ";
            for (int k = 0; k < min((int)unreachable.size(), 3); ++k)
                s += "(" + to_string(unreachable[k].first) + ","
                         + to_string(unreachable[k].second) + ") ";
            warn(s);
        } else {
            int base = 0;
            for (auto& e : edge_list) base += e.w;

            vector<int> odd;
            for (int u = 0; u < N; ++u)
                if ((int)adj[u].size() % 2 == 1) odd.push_back(u);

            if ((int)odd.size() > 20) {
                warn("BONUS (optimality): M=" + to_string(odd.size())
                     + " odd vertices — skipping bitmask DP (would need 2^M states).");
            } else {
                int aug = min_perfect_matching(odd, dist);
                if (aug < 0) {
                    warn("BONUS (optimality): odd vertex count is odd — impossible graph state.");
                } else {
                    int optimal = base + aug;
                    info("BONUS: base_cost=" + to_string(base)
                         + "  augmentation=" + to_string(aug)
                         + "  optimal=" + to_string(optimal));
                    if (declared_dist == (long long)optimal) {
                        pass("BONUS (optimality): answer matches computed optimum "
                             + to_string(optimal) + " ✓");
                    } else if (declared_dist < (long long)optimal) {
                        fail("BONUS (optimality): declared " + to_string(declared_dist)
                             + " is BELOW computed optimum " + to_string(optimal)
                             + " — cost reporting bug.");
                    } else {
                        fail("BONUS (optimality): answer " + to_string(declared_dist)
                             + " > computed optimum " + to_string(optimal)
                             + " (gap=" + to_string(declared_dist - optimal)
                             + ") — suboptimal solution.");
                    }
                }
            }
        }
    }

    // ── Summary ───────────────────────────────────────────────────────────────
    cout << "\n";
    if (g_failed == 0)
        cout << GREEN << "ALL CHECKS PASSED" << RESET << "\n";
    else
        cout << RED << g_failed << " CHECK(S) FAILED" << RESET << "\n";
    return g_failed ? 1 : 0;
}
