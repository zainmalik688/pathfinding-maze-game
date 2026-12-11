#pragma once

#include <string>
#include <vector>

// Builds a random maze as text rows (same symbols as the hand-made levels).
// width and height must be odd (for example 23 x 21).
// The same seed always gives the same maze.
std::vector<std::string> generateMazeRows(int width, int height, unsigned seed);
