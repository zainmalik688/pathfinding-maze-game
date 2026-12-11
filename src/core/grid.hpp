#pragma once

#include <vector>

#include "types.hpp"

enum class Tile { Wall, Empty, Pellet, ChargeOrb };

// DATA STRUCTURE: 2D array.
// The maze is stored as rows of tiles: tiles[y][x].
// Reading or changing any tile is O(1).
class Grid {
public:
    Grid() = default;
    Grid(int width, int height);  // starts as all walls

    int width() const { return w; }
    int height() const { return h; }

    bool inside(Point p) const;
    Tile at(Point p) const;  // tiles outside the maze count as walls
    void set(Point p, Tile tile);
    bool walkable(Point p) const;

    // Every tile also has a single number (its index), used as the graph node id.
    int index(Point p) const { return p.y * w + p.x; }
    Point point(int index) const { return {index % w, index / w}; }

    int countCollectibles() const;  // pellets + charge orbs

private:
    int w = 0;
    int h = 0;
    std::vector<std::vector<Tile>> tiles;
};
