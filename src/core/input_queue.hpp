#pragma once

#include <cstddef>
#include <queue>

#include "types.hpp"

// DATA STRUCTURE: queue (first in, first out).
// Buffers the player's arrow-key presses so a turn pressed a little early is
// still taken at the next corner. Only the last few presses are kept.
class InputQueue {
public:
    static constexpr std::size_t MaxPresses = 2;

    void push(Dir d) {
        if (presses.size() == MaxPresses) {
            presses.pop();  // too many waiting: forget the oldest press
        }
        presses.push(d);
    }

    bool empty() const { return presses.empty(); }
    std::size_t size() const { return presses.size(); }
    Dir front() const { return presses.empty() ? Dir::None : presses.front(); }
    void pop() { if (!presses.empty()) presses.pop(); }
    void clear() { while (!presses.empty()) presses.pop(); }

private:
    std::queue<Dir> presses;
};
