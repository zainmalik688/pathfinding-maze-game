#include "levels.hpp"

#include <climits>
#include <stdexcept>

#include "maze_generator.hpp"
#include "pathfinding.hpp"

std::vector<std::string> courtyardRows() {
    return {
        "#######################",
        "#o.........#.........o#",
        "#.###.####.#.####.###.#",
        "#.....................#",
        "#.###.#.#######.#.###.#",
        "#.....#....#....#.....#",
        "#####.####.#.####.#####",
        "#####.#.........#.#####",
        "#####.#.##   ##.#.#####",
        "#.....#.#  12 #.#.....#",
        "#.###...#  34 #...###.#",
        "#.###.#.#######.#.###.#",
        "#.....................#",
        "#.###.####.#.####.###.#",
        "#o..#.............#..o#",
        "###.#.#.#######.#.#.###",
        "#.....#.........#.....#",
        "#.#######.#.#.#######.#",
        "#.........#.#.........#",
        "#..........P..........#",
        "#######################",
    };
}

std::vector<std::string> crossroadsRows() {
    return {
        "#######################",
        "#o....#.........#....o#",
        "#.##..#.#######.#..##.#",
        "#.....................#",
        "#.##.#.####.####.#.##.#",
        "#....#....#.#....#....#",
        "####.#.##.#.#.##.#.####",
        "####.#...........#.####",
        "####.#.###   ###.#.####",
        "#......#  1 2  #......#",
        "#.####.#  3 4  #.####.#",
        "#......#########......#",
        "####.#...........#.####",
        "#..........#..........#",
        "#.##.#####.#.#####.##.#",
        "#o.#.......P.......#.o#",
        "##.#.#.#########.#.#.##",
        "#....#.....#.....#....#",
        "#.########.#.########.#",
        "#.....................#",
        "#######################",
    };
}

namespace {

// The walkable tile closest (by Manhattan distance) to a target point.
Point nearestWalkable(const Grid& grid, Point target) {
    Point best = target;
    int bestDistance = INT_MAX;
    for (int y = 0; y < grid.height(); y++) {
        for (int x = 0; x < grid.width(); x++) {
            Point p{x, y};
            int distance = manhattan(p, target);
            if (grid.walkable(p) && distance < bestDistance) {
                best = p;
                bestDistance = distance;
            }
        }
    }
    return best;
}

}  // namespace

Level parseLevel(const std::string& name, const std::vector<std::string>& rows) {
    if (rows.empty() || rows[0].empty()) {
        throw std::runtime_error("level " + name + " is empty");
    }
    int width = static_cast<int>(rows[0].size());
    int height = static_cast<int>(rows.size());

    Level level;
    level.name = name;
    level.grid = Grid(width, height);
    level.hunterStarts.assign(4, Point{-1, -1});
    bool foundPlayer = false;

    for (int y = 0; y < height; y++) {
        if (static_cast<int>(rows[y].size()) != width) {
            throw std::runtime_error("level " + name + ": rows have different lengths");
        }
        for (int x = 0; x < width; x++) {
            Point p{x, y};
            char c = rows[y][x];
            switch (c) {
            case '#': level.grid.set(p, Tile::Wall); break;
            case '.': level.grid.set(p, Tile::Pellet); break;
            case 'o': level.grid.set(p, Tile::ChargeOrb); break;
            case ' ': level.grid.set(p, Tile::Empty); break;
            case 'P':
                level.grid.set(p, Tile::Empty);
                level.playerStart = p;
                foundPlayer = true;
                break;
            case '1': case '2': case '3': case '4':
                level.grid.set(p, Tile::Empty);
                level.hunterStarts[c - '1'] = p;
                break;
            default:
                throw std::runtime_error("level " + name + ": unknown symbol");
            }
        }
    }

    if (!foundPlayer) {
        throw std::runtime_error("level " + name + ": no player start");
    }
    for (Point start : level.hunterStarts) {
        if (start.x < 0) {
            throw std::runtime_error("level " + name + ": missing a hunter start");
        }
    }

    level.corners = {
        nearestWalkable(level.grid, {0, 0}),
        nearestWalkable(level.grid, {width - 1, 0}),
        nearestWalkable(level.grid, {0, height - 1}),
        nearestWalkable(level.grid, {width - 1, height - 1}),
    };
    return level;
}

Level makeLevel(int number) {
    if (number == 1) return parseLevel("Courtyard", courtyardRows());
    if (number == 2) return parseLevel("Crossroads", crossroadsRows());
    return parseLevel("Random maze #" + std::to_string(number),
                      generateMazeRows(23, 21, static_cast<unsigned>(number)));
}
