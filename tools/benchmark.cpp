// BFS vs A* benchmark: the same random start/goal pairs are searched with both
// algorithms on several mazes, and we compare tiles explored and search time.
// Build and run:  build.bat bench

#include <algorithm>
#include <cstdio>
#include <random>
#include <vector>

#include "graph.hpp"
#include "levels.hpp"
#include "pathfinding.hpp"

namespace {

struct Totals {
    long long explored = 0;
    int mostExplored = 0;
    double microseconds = 0;
};

}  // namespace

int main() {
    const int pairsPerMaze = 2000;
    std::mt19937 rng(42);  // fixed seed: the same pairs every run

    std::printf("BFS vs A* on %d random start/goal pairs per maze\n\n", pairsPerMaze);
    std::printf("%-17s %4s %4s | %9s %9s %7s | %9s %9s | %8s %8s\n",
                "maze", "V", "E", "BFS tiles", "A* tiles", "saved", "BFS max", "A* max", "BFS us", "A* us");
    std::printf("-----------------------------------------------------------------------------------------------\n");

    int worstSearch = 0;
    int wrongLengths = 0;

    for (int number = 1; number <= 6; number++) {
        Level level = makeLevel(number);
        Graph graph(level.grid);
        Pathfinder pathfinder(graph, level.grid.width());

        std::vector<int> tiles;
        for (int i = 0; i < level.grid.width() * level.grid.height(); i++) {
            if (level.grid.walkable(level.grid.point(i))) tiles.push_back(i);
        }

        Totals bfs;
        Totals astar;
        for (int round = 0; round < pairsPerMaze; round++) {
            int start = tiles[rng() % tiles.size()];
            int goal = tiles[rng() % tiles.size()];

            SearchResult a = pathfinder.bfs(start, goal);
            SearchResult b = pathfinder.aStar(start, goal);
            if (a.path.size() != b.path.size()) wrongLengths++;

            bfs.explored += a.tilesExplored;
            bfs.mostExplored = std::max(bfs.mostExplored, a.tilesExplored);
            bfs.microseconds += a.microseconds;
            astar.explored += b.tilesExplored;
            astar.mostExplored = std::max(astar.mostExplored, b.tilesExplored);
            astar.microseconds += b.microseconds;
        }
        worstSearch = std::max({worstSearch, bfs.mostExplored, astar.mostExplored});

        double bfsAverage = static_cast<double>(bfs.explored) / pairsPerMaze;
        double astarAverage = static_cast<double>(astar.explored) / pairsPerMaze;
        std::printf("%-17s %4d %4d | %9.1f %9.1f %6.0f%% | %9d %9d | %8.2f %8.2f\n",
                    level.name.c_str(), graph.nodeCount(), graph.edgeCount(),
                    bfsAverage, astarAverage, 100.0 * (1.0 - astarAverage / bfsAverage),
                    bfs.mostExplored, astar.mostExplored,
                    bfs.microseconds / pairsPerMaze, astar.microseconds / pairsPerMaze);
    }

    std::printf("\nPaths where A* and BFS gave a different length: %d (should be 0)\n", wrongLengths);
    std::printf("Worst single search: %d tiles, so 4 hunters at worst explore about %d tiles in one frame\n",
                worstSearch, 4 * worstSearch);
    std::printf("(\"tiles\" = tiles taken out of the queue / heap; times depend on the computer)\n");
    return wrongLengths == 0 ? 0 : 1;
}
