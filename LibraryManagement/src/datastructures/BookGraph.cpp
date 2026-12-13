#include "BookGraph.h"

#include <algorithm>
#include <queue>
#include <unordered_set>
#include <limits>
#include <stack>
using namespace std;

BookGraph::BookGraph() = default;

BookGraph::~BookGraph() = default;

void BookGraph::addBook(int id) {
    adjacencyList[id];
}

void BookGraph::addEdge(int fromBookId, int toBookId) {
    if (fromBookId == toBookId) return;
    vector<int>& neighbors = adjacencyList[fromBookId];
    if (find(neighbors.begin(), neighbors.end(), toBookId) == neighbors.end())
        neighbors.push_back(toBookId);
    adjacencyList[toBookId];
}

vector<int> BookGraph::breadthFirst(int startId, size_t maxNodes) const {
    vector<int> result;
    if (adjacencyList.find(startId) == adjacencyList.end() || maxNodes == 0) return result;
    queue<int> pending;
    unordered_set<int> visited;
    pending.push(startId);
    visited.insert(startId);
    while (!pending.empty() && result.size() < maxNodes) {
        int current = pending.front(); pending.pop();
        result.push_back(current);
        const vector<int>& neighbors = adjacencyList.at(current);
        for (size_t i = 0; i < neighbors.size(); ++i)
            if (visited.insert(neighbors[i]).second) pending.push(neighbors[i]);
    }
    return result;
}

vector<int> BookGraph::depthFirst(int startId, size_t maxNodes) const {
    vector<int> result;
    if (adjacencyList.find(startId) == adjacencyList.end() || maxNodes == 0) return result;
    stack<int> pending;
    unordered_set<int> visited;
    pending.push(startId);
    while (!pending.empty() && result.size() < maxNodes) {
        int current = pending.top(); pending.pop();
        if (!visited.insert(current).second) continue;
        result.push_back(current);
        const vector<int>& neighbors = adjacencyList.at(current);
        for (vector<int>::const_reverse_iterator it = neighbors.rbegin(); it != neighbors.rend(); ++it)
            if (visited.find(*it) == visited.end()) pending.push(*it);
    }
    return result;
}

vector<int> BookGraph::shortestPath(int startId, int endId) const {
    unordered_map<int, int> dist;
    unordered_map<int, int> prev;
    queue<int> queue;

    if (adjacencyList.find(startId) == adjacencyList.end()) {
        return {};
    }

    dist[startId] = 0;
    queue.push(startId);

    while (!queue.empty()) {
        int current = queue.front();
        queue.pop();

        for (int neighbor : adjacencyList.at(current)) {
            if (dist.find(neighbor) == dist.end()) {
                dist[neighbor] = dist[current] + 1;
                prev[neighbor] = current;
                queue.push(neighbor);
                if (neighbor == endId) {
                    vector<int> path;
                    int node = endId;
                    while (node != startId) {
                        path.push_back(node);
                        node = prev[node];
                    }
                    path.push_back(startId);
                    reverse(path.begin(), path.end());
                    return path;
                }
            }
        }
    }

    return {};
}

void BookGraph::clear() {
    adjacencyList.clear();
}
