#include "maze_generator.hpp"

#include <random>
#include <stack>

#include "types.hpp"

namespace {

const Dir kDirections[] = {Dir::Up, Dir::Down, Dir::Left, Dir::Right};

bool isOpen(const std::vector<std::string>& rows, Point p) {
    return rows[p.y][p.x] != '#';
}

// Cells sit on odd rows and columns; the tiles between them are walls that can be knocked out.
bool isCell(int width, int height, Point p) {
    return p.x > 0 && p.y > 0 && p.x < width - 1 && p.y < height - 1 && p.x % 2 == 1 && p.y % 2 == 1;
}

int openNeighbours(const std::vector<std::string>& rows, Point p) {
    int count = 0;
    for (Dir d : kDirections) {
        if (isOpen(rows, moveOne(p, d))) count++;
    }
    return count;
}

}  // namespace

// ALGORITHM: Depth-First Search maze generation (recursive backtracker),
// written with an explicit stack instead of recursion. Time O(V + E).
std::vector<std::string> generateMazeRows(int width, int height, unsigned seed) {
    std::mt19937 rng(seed);
    std::vector<std::string> rows(height, std::string(width, '#'));
    std::vector<std::vector<bool>> visited(height, std::vector<bool>(width, false));

    // 1. Carve a "perfect" maze (exactly one route between any two cells) with DFS.
    std::stack<Point> stack;
    Point first{1, 1};
    rows[first.y][first.x] = '.';
    visited[first.y][first.x] = true;
    stack.push(first);

    while (!stack.empty()) {
        Point current = stack.top();

        std::vector<Dir> choices;
        for (Dir d : kDirections) {
            Point cell = moveOne(moveOne(current, d), d);  // two tiles away
            if (isCell(width, height, cell) && !visited[cell.y][cell.x]) {
                choices.push_back(d);
            }
        }
        if (choices.empty()) {
            stack.pop();  // dead end: go back to the previous cell
            continue;
        }

        Dir d = choices[rng() % choices.size()];
        Point wall = moveOne(current, d);
        Point cell = moveOne(wall, d);
        rows[wall.y][wall.x] = '.';
        rows[cell.y][cell.x] = '.';
        visited[cell.y][cell.x] = true;
        stack.push(cell);
    }

    // 2. A perfect maze is full of dead ends, which makes a chase game unfair.
    //    Knock out one extra wall at every dead end so the maze gets loops.
    for (int y = 1; y < height - 1; y += 2) {
        for (int x = 1; x < width - 1; x += 2) {
            Point cell{x, y};
            if (openNeighbours(rows, cell) != 1) continue;

            std::vector<Point> walls;
            for (Dir d : kDirections) {
                Point wall = moveOne(cell, d);
                Point beyond = moveOne(wall, d);
                if (!isOpen(rows, wall) && isCell(width, height, beyond)) {
                    walls.push_back(wall);
                }
            }
            if (!walls.empty()) {
                Point wall = walls[rng() % walls.size()];
                rows[wall.y][wall.x] = '.';
            }
        }
    }

    // 3. Open a 5 x 3 yard in the middle where the hunters start (no pellets there).
    int cx = width / 2;
    int cy = height / 2;
    for (int y = cy - 1; y <= cy + 1; y++) {
        for (int x = cx - 2; x <= cx + 2; x++) {
            rows[y][x] = ' ';
        }
    }
    rows[cy][cx - 1] = '1';
    rows[cy][cx + 1] = '2';
    rows[cy - 1][cx] = '3';
    rows[cy + 1][cx] = '4';

    // 4. Charge orbs in the four corners, player at the bottom middle.
    rows[1][1] = 'o';
    rows[1][width - 2] = 'o';
    rows[height - 2][1] = 'o';
    rows[height - 2][width - 2] = 'o';

    int px = (width / 2) % 2 == 1 ? width / 2 : width / 2 - 1;  // a cell column, always open
    rows[height - 2][px] = 'P';
    return rows;
}
