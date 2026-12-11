#pragma once

#include <cstddef>
#include <random>
#include <vector>

#include "pathfinding.hpp"

// The four chasers. Each one picks a target tile in its own way, then walks
// there along a path found with BFS or A*.
enum class HunterKind {
    Tracker,  // A*:  goes straight for the player's tile
    Guard,    // BFS: waits at the pellet closest to the player
    Prowler,  // BFS: wanders to random tiles, chases when the player is within 6 tiles
    Warden,   // A*:  patrols the bottom-left quarter, chases the player inside it
};

enum class HunterState {
    Waiting,     // still in the yard at the start of a life
    Active,      // chasing or resting
    Scared,      // after a charge orb: slow, moves at random, can be caught
    KnockedOut,  // caught by the player: back in the yard for a few seconds
};

struct Hunter {
    HunterKind kind = HunterKind::Tracker;
    Algorithm algorithm = Algorithm::AStar;
    HunterState state = HunterState::Waiting;

    int tile = 0;
    int prevTile = 0;     // tile before the last step (used to draw smooth movement)
    int startTile = 0;
    int homeCorner = 0;   // where it rests during rest mode
    double stateTimer = 0;  // waiting time left / knocked-out time left
    double progress = 0;    // time since the last step

    // Cached path: only re-planned when it runs out, or at a junction when the target moved.
    std::vector<int> path;
    std::size_t pathPos = 0;
    int plannedTarget = -1;

    int roamTarget = -1;        // Prowler: current random destination
    bool patrolToCorner = true; // Warden: which end of the patrol it is heading to

    // Numbers from the last search, shown in the stats panel (F1).
    int lastExplored = 0;
    double lastMicros = 0;
    int searches = 0;
};

const char* hunterName(HunterKind kind);
const char* hunterRule(HunterKind kind);

// Everything a hunter needs to know to decide its next step.
struct HunterContext {
    const Grid& grid;
    const Graph& graph;
    Pathfinder& pathfinder;
    std::mt19937& rng;
    const std::vector<int>& walkableTiles;
    int playerTile;
    bool restMode;
    int wardenPost;  // the Warden's patrol point inside its quarter
};

// Decides the tile the hunter steps to next.
int nextHunterTile(Hunter& hunter, HunterContext& context);

// The tile the hunter wants to reach right now.
int chooseTarget(Hunter& hunter, HunterContext& context);

// A random open neighbour, avoiding going straight back if possible.
int randomStep(const Hunter& hunter, const Graph& graph, std::mt19937& rng);
