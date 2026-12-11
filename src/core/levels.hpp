#pragma once

#include <string>
#include <vector>

#include "grid.hpp"

// Map symbols:
//   #  wall          .  pellet (10 points)     o  charge orb (50 points)
//      (space) empty  P  player start           1-4  hunter starts
struct Level {
    std::string name;
    Grid grid;
    Point playerStart;
    std::vector<Point> hunterStarts;  // 4 tiles, in the order of the symbols 1, 2, 3, 4
    std::vector<Point> corners;       // walkable tiles nearest to: top-left, top-right, bottom-left, bottom-right
};

// Turns text rows into a level. Throws std::runtime_error if the map is broken.
Level parseLevel(const std::string& name, const std::vector<std::string>& rows);

// Level 1 and 2 are hand-made. Level 3 and later are generated with DFS (seed = level number).
Level makeLevel(int number);

std::vector<std::string> courtyardRows();
std::vector<std::string> crossroadsRows();
