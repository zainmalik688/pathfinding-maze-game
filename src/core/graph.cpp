#include "graph.hpp"

Graph::Graph(const Grid& grid)
    : adjacency(grid.width() * grid.height()) {
    const Dir order[] = {Dir::Up, Dir::Left, Dir::Down, Dir::Right};

    for (int y = 0; y < grid.height(); y++) {
        for (int x = 0; x < grid.width(); x++) {
            Point here{x, y};
            if (!grid.walkable(here)) {
                continue;
            }
            nodes++;
            for (Dir d : order) {
                Point next = moveOne(here, d);
                if (grid.walkable(next)) {
                    adjacency[grid.index(here)].push_back(grid.index(next));
                    edges++;
                }
            }
        }
    }
    edges /= 2;  // each link was counted once from each end
}
