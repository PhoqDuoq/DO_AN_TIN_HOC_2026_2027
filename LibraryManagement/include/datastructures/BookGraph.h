#ifndef BOOKGRAPH_H
#define BOOKGRAPH_H

#include <unordered_map>
#include <vector>
#include <cstddef>
using namespace std;

class Book;

class BookGraph {
public:
    BookGraph();
    ~BookGraph();

    void addBook(int id);
    void addEdge(int fromBookId, int toBookId);
    vector<int> shortestPath(int startId, int endId) const;
    vector<int> breadthFirst(int startId, size_t maxNodes = static_cast<size_t>(-1)) const;
    vector<int> depthFirst(int startId, size_t maxNodes = static_cast<size_t>(-1)) const;
    void clear();

private:
    unordered_map<int, vector<int>> adjacencyList;
};

#endif
