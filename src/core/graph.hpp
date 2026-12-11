#pragma once

#include <vector>

#include "grid.hpp"

// DATA STRUCTURE: graph stored as an adjacency list.
// Node = a walkable tile (its grid index).
// Edge = a link to an open tile above, below, left or right. Every edge costs 1 step.
class Graph {
public:
    Graph() = default;
    explicit Graph(const Grid& grid);

    const std::vector<int>& neighbours(int node) const { return adjacency[node]; }
    int degree(int node) const { return static_cast<int>(adjacency[node].size()); }

    int nodeCount() const { return nodes; }  // V
    int edgeCount() const { return edges; }  // E

private:
    std::vector<std::vector<int>> adjacency;  // adjacency[node] = list of neighbour nodes
    int nodes = 0;
    int edges = 0;
};
