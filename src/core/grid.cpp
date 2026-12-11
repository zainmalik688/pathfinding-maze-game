#include "grid.hpp"

Grid::Grid(int width, int height)
    : w(width), h(height), tiles(height, std::vector<Tile>(width, Tile::Wall)) {}

bool Grid::inside(Point p) const {
    return p.x >= 0 && p.y >= 0 && p.x < w && p.y < h;
}

Tile Grid::at(Point p) const {
    return inside(p) ? tiles[p.y][p.x] : Tile::Wall;
}

void Grid::set(Point p, Tile tile) {
    if (inside(p)) {
        tiles[p.y][p.x] = tile;
    }
}

bool Grid::walkable(Point p) const {
    return at(p) != Tile::Wall;
}

int Grid::countCollectibles() const {
    int count = 0;
    for (const auto& row : tiles) {
        for (Tile tile : row) {
            if (tile == Tile::Pellet || tile == Tile::ChargeOrb) {
                count++;
            }
        }
    }
    return count;
}
