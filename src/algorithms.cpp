#include "scheduler.h"

using namespace std;

// Checks if two courses share at least one enrolled student
static bool hasCommonStudent(const vector<string>& a, const vector<string>& b) {
    for (const string& s1 : a) {
        for (const string& s2 : b) {
            if (s1 == s2) return true;
        }
    }
    return false;
}

// Constructs an undirected graph where edges represent student exam conflicts
vector<vector<int>> buildConflictGraph(const vector<Course>& courses) {
    int V = (int)courses.size();
    vector<vector<int>> adj(V);
    for (int i = 0; i < V; i++) {
        for (int j = i + 1; j < V; j++) {
            if (hasCommonStudent(courses[i].students, courses[j].students)) {
                adj[i].push_back(j);
                adj[j].push_back(i);
            }
        }
    }
    return adj;
}

// Merges two sorted subarrays of vertices ordered by descending conflict degree
static void mergeVertices(vector<int>& arr, int left, int mid, int right, const vector<vector<int>>& adj) {
    int n1 = mid - left + 1;
    int n2 = right - mid;
    vector<int> L(n1), R(n2);
    for (int i = 0; i < n1; i++) L[i] = arr[left + i];
    for (int j = 0; j < n2; j++) R[j] = arr[mid + 1 + j];

    int i = 0, j = 0, k = left;
    while (i < n1 && j < n2) {
        bool takeLeft = false;
        if (adj[L[i]].size() > adj[R[j]].size()) {
            takeLeft = true;
        } else if (adj[L[i]].size() == adj[R[j]].size() && L[i] < R[j]) {
            takeLeft = true;
        }

        if (takeLeft) arr[k++] = L[i++];
        else arr[k++] = R[j++];
    }
    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];
}

// Recursively sorts course vertices by conflict degree using Merge Sort
static void mergeSortVertices(vector<int>& arr, int left, int right, const vector<vector<int>>& adj) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSortVertices(arr, left, mid, adj);
    mergeSortVertices(arr, mid + 1, right, adj);
    mergeVertices(arr, left, mid, right, adj);
}

// Assigns exam slots sequentially using Basic Greedy Graph Coloring
int basicGreedyColoring(int V, const vector<vector<int>>& adj, vector<int>& slot) {
    if (V == 0) return 0;
    slot.assign(V, -1);
    slot[0] = 0;
    vector<bool> used(V, false);
    int maxSlot = 0;

    for (int u = 1; u < V; u++) {
        for (int neighbor : adj[u]) {
            if (slot[neighbor] != -1) {
                used[slot[neighbor]] = true;
            }
        }
        int c = 0;
        while (c < V && used[c]) {
            c++;
        }
        slot[u] = c;
        if (c > maxSlot) maxSlot = c;

        for (int neighbor : adj[u]) {
            if (slot[neighbor] != -1) {
                used[slot[neighbor]] = false;
            }
        }
    }
    return maxSlot + 1;
}

// Assigns exam slots using Degree-Ordered Greedy Coloring to minimize total slots
int degreeOrderedGreedyColoring(int V, const vector<vector<int>>& adj, vector<int>& slot) {
    if (V == 0) return 0;
    slot.assign(V, -1);
    vector<int> order(V);
    for (int i = 0; i < V; i++) order[i] = i;

    mergeSortVertices(order, 0, V - 1, adj);

    vector<bool> used(V, false);
    int maxSlot = 0;

    for (int idx = 0; idx < V; idx++) {
        int u = order[idx];
        for (int neighbor : adj[u]) {
            if (slot[neighbor] != -1) {
                used[slot[neighbor]] = true;
            }
        }
        int c = 0;
        while (c < V && used[c]) {
            c++;
        }
        slot[u] = c;
        if (c > maxSlot) maxSlot = c;

        for (int neighbor : adj[u]) {
            if (slot[neighbor] != -1) {
                used[slot[neighbor]] = false;
            }
        }
    }
    return maxSlot + 1;
}

// Checks if assigning slot c to course u violates any neighbor conflict
static bool isSafeSlot(int u, int c, const vector<vector<int>>& adj, const vector<int>& slot) {
    for (int neighbor : adj[u]) {
        if (slot[neighbor] == c) return false;
    }
    return true;
}

// Recursively attempts to color all courses using at most m exam slots
static bool solveBacktrack(int u, int V, int m, const vector<vector<int>>& adj, vector<int>& slot) {
    if (u == V) return true;

    int limit = (u == 0) ? 1 : m;
    for (int c = 0; c < limit; c++) {
        if (isSafeSlot(u, c, adj, slot)) {
            slot[u] = c;
            if (solveBacktrack(u + 1, V, m, adj, slot)) return true;
            slot[u] = -1;
        }
    }
    return false;
}

// Finds the exact minimum number of exam slots using Backtracking
int backtrackingColoring(int V, const vector<vector<int>>& adj, vector<int>& bestSlot, int upperBound) {
    if (V == 0) return 0;
    degreeOrderedGreedyColoring(V, adj, bestSlot);

    vector<int> currentSlot(V, -1);
    for (int m = 1; m < upperBound; m++) {
        currentSlot.assign(V, -1);
        if (solveBacktrack(0, V, m, adj, currentSlot)) {
            bestSlot = currentSlot;
            return m;
        }
    }
    return upperBound;
}

// Audits the final exam schedule to confirm zero student conflicts exist
bool verifySchedule(int V, const vector<vector<int>>& adj, const vector<int>& slot) {
    if ((int)slot.size() != V) return false;
    for (int u = 0; u < V; u++) {
        if (slot[u] < 0) return false;
        for (int neighbor : adj[u]) {
            if (slot[u] == slot[neighbor]) return false;
        }
    }
    return true;
}
