#include "pathfinding.hpp"

#include <chrono>
#include <cstdlib>
#include <stack>

namespace {

using Clock = std::chrono::steady_clock;

double microsecondsSince(Clock::time_point began) {
    return std::chrono::duration<double, std::micro>(Clock::now() - began).count();
}

}  // namespace

const char* algorithmName(Algorithm algorithm) {
    return algorithm == Algorithm::BFS ? "BFS" : "A*";
}

int manhattan(Point a, Point b) {
    return std::abs(a.x - b.x) + std::abs(a.y - b.y);
}

Pathfinder::Pathfinder(const Graph& g, int gridWidth)
    : graph(&g), width(gridWidth) {}

void Pathfinder::clearContainers() {
    // clear() keeps the memory the containers already own, so later searches reuse it.
    while (!frontier.empty()) frontier.pop();
    while (!open.empty()) open.pop();
    visited.clear();
    closed.clear();
    parent.clear();
    bestCost.clear();
}

// ALGORITHM: Breadth-First Search. Time O(V + E), memory O(V).
// It explores the maze level by level using a queue, so the first time it
// reaches the goal it has used the fewest possible steps.
SearchResult Pathfinder::bfs(int start, int goal) {
    Clock::time_point began = Clock::now();
    SearchResult result;
    clearContainers();

    frontier.push(start);
    visited.insert(start);

    while (!frontier.empty()) {
        int node = frontier.front();
        frontier.pop();
        result.tilesExplored++;

        if (node == goal) {
            result.found = true;
            break;
        }
        for (int next : graph->neighbours(node)) {
            // insert() returns false when the tile was already in the set (O(1) on average).
            if (!visited.insert(next).second) {
                continue;
            }
            parent[next] = node;
            frontier.push(next);
        }
    }

    if (result.found) {
        result.path = buildPath(start, goal);
    }
    result.microseconds = microsecondsSince(began);
    return result;
}

// ALGORITHM: A* search. Time O(E log V), memory O(V).
// Always expands the tile with the lowest f = g + h first, where
// g = steps from the start and h = Manhattan distance to the goal.
SearchResult Pathfinder::aStar(int start, int goal) {
    Clock::time_point began = Clock::now();
    SearchResult result;
    clearContainers();

    Point goalPoint = toPoint(goal);
    int startH = manhattan(toPoint(start), goalPoint);
    bestCost[start] = 0;
    open.push({startH, startH, start});

    while (!open.empty()) {
        OpenEntry top = open.top();
        open.pop();

        // The heap can hold an older, worse copy of a tile we already finished: skip it.
        if (!closed.insert(top.node).second) {
            continue;
        }
        result.tilesExplored++;

        if (top.node == goal) {
            result.found = true;
            break;
        }
        int g = bestCost[top.node];
        for (int next : graph->neighbours(top.node)) {
            if (closed.count(next) > 0) {
                continue;
            }
            int newCost = g + 1;  // every step costs 1
            auto known = bestCost.find(next);
            if (known != bestCost.end() && known->second <= newCost) {
                continue;  // we already have an equal or better way to this tile
            }
            bestCost[next] = newCost;
            parent[next] = top.node;
            int h = manhattan(toPoint(next), goalPoint);
            open.push({newCost + h, h, next});
        }
    }

    if (result.found) {
        result.path = buildPath(start, goal);
    }
    result.microseconds = microsecondsSince(began);
    return result;
}

SearchResult Pathfinder::find(Algorithm algorithm, int start, int goal) {
    return algorithm == Algorithm::BFS ? bfs(start, goal) : aStar(start, goal);
}

int Pathfinder::nearest(int start, const std::function<bool(int)>& wanted, int& explored) {
    clearContainers();
    explored = 0;
    frontier.push(start);
    visited.insert(start);

    while (!frontier.empty()) {
        int node = frontier.front();
        frontier.pop();
        explored++;
        if (wanted(node)) {
            return node;
        }
        for (int next : graph->neighbours(node)) {
            if (visited.insert(next).second) {
                frontier.push(next);
            }
        }
    }
    return -1;
}

// DATA STRUCTURE: stack.
// The parent links run backwards (goal -> start). Pushing them on a stack and
// popping them again turns the order around, giving start -> goal.
std::vector<int> Pathfinder::buildPath(int start, int goal) const {
    std::stack<int> backwards;
    for (int node = goal; node != start; node = parent.at(node)) {
        backwards.push(node);
    }

    std::vector<int> path;
    path.reserve(backwards.size());
    while (!backwards.empty()) {
        path.push_back(backwards.top());
        backwards.pop();
    }
    return path;
}
