#pragma once

// Small shared types used by every part of the game.

enum class Dir { None, Up, Down, Left, Right };

// A tile position in the maze: x = column, y = row.
struct Point {
    int x = 0;
    int y = 0;
};

inline bool operator==(Point a, Point b) { return a.x == b.x && a.y == b.y; }
inline bool operator!=(Point a, Point b) { return !(a == b); }

// The tile next to p in direction d.
inline Point moveOne(Point p, Dir d) {
    switch (d) {
    case Dir::Up:    return {p.x, p.y - 1};
    case Dir::Down:  return {p.x, p.y + 1};
    case Dir::Left:  return {p.x - 1, p.y};
    case Dir::Right: return {p.x + 1, p.y};
    default:         return p;
    }
}

inline Dir opposite(Dir d) {
    switch (d) {
    case Dir::Up:    return Dir::Down;
    case Dir::Down:  return Dir::Up;
    case Dir::Left:  return Dir::Right;
    case Dir::Right: return Dir::Left;
    default:         return Dir::None;
    }
}
