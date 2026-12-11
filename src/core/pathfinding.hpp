#pragma once

#include <functional>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "graph.hpp"

enum class Algorithm { BFS, AStar };

const char* algorithmName(Algorithm algorithm);

struct SearchResult {
    bool found = false;
    std::vector<int> path;    // tiles to walk, in order; the start tile is not included
    int tilesExplored = 0;    // how many tiles the search took out of its queue / heap
    double microseconds = 0;  // measured with std::chrono
};

// ALGORITHM: Manhattan distance |dx| + |dy|. O(1).
// On a grid where you can only move up/down/left/right it never overestimates,
// so A* that uses it still finds the shortest path.
int manhattan(Point a, Point b);

// Runs BFS and A* on the maze graph.
// The containers are members so they are reused between searches instead of
// being created again every time (one of the planned optimisations).
class Pathfinder {
public:
    Pathfinder() = default;
    Pathfinder(const Graph& graph, int gridWidth);

    SearchResult bfs(int start, int goal);
    SearchResult aStar(int start, int goal);
    SearchResult find(Algorithm algorithm, int start, int goal);

    // BFS flood from start until it reaches a tile for which wanted(tile) is true.
    // Returns that tile (the closest one by steps) or -1. explored = tiles taken from the queue.
    int nearest(int start, const std::function<bool(int)>& wanted, int& explored);

private:
    // One entry in the A* open list.
    struct OpenEntry {
        int f;     // g + h
        int h;     // estimate to the goal, used to break ties
        int node;
    };
    // std::priority_queue is a max-heap by default; this order turns it into a min-heap on f.
    struct LowestFFirst {
        bool operator()(const OpenEntry& a, const OpenEntry& b) const {
            if (a.f != b.f) return a.f > b.f;
            return a.h > b.h;
        }
    };

    Point toPoint(int node) const { return {node % width, node / width}; }
    std::vector<int> buildPath(int start, int goal) const;
    void clearContainers();

    const Graph* graph = nullptr;
    int width = 1;

    std::queue<int> frontier;              // DATA STRUCTURE: queue (BFS frontier, first in first out)
    std::priority_queue<OpenEntry, std::vector<OpenEntry>, LowestFFirst> open;  // DATA STRUCTURE: min-heap (A*)
    std::unordered_set<int> visited;       // DATA STRUCTURE: hash set (BFS visited tiles)
    std::unordered_set<int> closed;        // hash set (A* finished tiles)
    std::unordered_map<int, int> parent;   // DATA STRUCTURE: hash map (tile -> tile we came from)
    std::unordered_map<int, int> bestCost; // hash map (A* best known g-score per tile)
};
