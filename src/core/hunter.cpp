#include "hunter.hpp"

#include <algorithm>

namespace {

const int kProwlerChaseDistance = 6;

bool isWardenZone(const Grid& grid, Point p) {
    return p.x < grid.width() / 2 && p.y > grid.height() / 2;  // bottom-left quarter
}

void plan(Hunter& hunter, int target, HunterContext& context) {
    SearchResult result = context.pathfinder.find(hunter.algorithm, hunter.tile, target);
    hunter.path = result.path;
    hunter.pathPos = 0;
    hunter.plannedTarget = target;
    hunter.lastExplored = result.tilesExplored;
    hunter.lastMicros = result.microseconds;
    hunter.searches++;
}

bool isNeighbour(const Graph& graph, int from, int to) {
    const std::vector<int>& list = graph.neighbours(from);
    return std::find(list.begin(), list.end(), to) != list.end();
}

}  // namespace

const char* hunterName(HunterKind kind) {
    switch (kind) {
    case HunterKind::Tracker: return "Tracker";
    case HunterKind::Guard:   return "Guard";
    case HunterKind::Prowler: return "Prowler";
    case HunterKind::Warden:  return "Warden";
    }
    return "?";
}

const char* hunterRule(HunterKind kind) {
    switch (kind) {
    case HunterKind::Tracker: return "heads straight for you";
    case HunterKind::Guard:   return "waits at the pellet nearest to you";
    case HunterKind::Prowler: return "wanders, chases you within 6 tiles";
    case HunterKind::Warden:  return "guards the bottom-left, chases you there";
    }
    return "";
}

int chooseTarget(Hunter& hunter, HunterContext& context) {
    if (context.restMode) {
        return hunter.homeCorner;
    }

    const Grid& grid = context.grid;
    Point player = grid.point(context.playerTile);
    Point here = grid.point(hunter.tile);

    switch (hunter.kind) {
    case HunterKind::Tracker:
        return context.playerTile;

    case HunterKind::Guard: {
        // BFS flood from the player to the closest pellet or orb that is still there.
        int explored = 0;
        int pellet = context.pathfinder.nearest(context.playerTile, [&grid](int tile) {
            Tile t = grid.at(grid.point(tile));
            return t == Tile::Pellet || t == Tile::ChargeOrb;
        }, explored);
        return pellet >= 0 ? pellet : context.playerTile;
    }

    case HunterKind::Prowler:
        if (manhattan(here, player) <= kProwlerChaseDistance) {
            return context.playerTile;
        }
        if (hunter.roamTarget < 0 || hunter.roamTarget == hunter.tile) {
            hunter.roamTarget = context.walkableTiles[context.rng() % context.walkableTiles.size()];
        }
        return hunter.roamTarget;

    case HunterKind::Warden:
        if (isWardenZone(grid, player)) {
            return context.playerTile;
        }
        // Walk back and forth between the corner and the patrol point.
        if (hunter.tile == hunter.homeCorner) hunter.patrolToCorner = false;
        if (hunter.tile == context.wardenPost) hunter.patrolToCorner = true;
        return hunter.patrolToCorner ? hunter.homeCorner : context.wardenPost;
    }
    return context.playerTile;
}

int randomStep(const Hunter& hunter, const Graph& graph, std::mt19937& rng) {
    std::vector<int> options;
    for (int next : graph.neighbours(hunter.tile)) {
        if (next != hunter.prevTile) {
            options.push_back(next);
        }
    }
    if (options.empty()) {
        return graph.degree(hunter.tile) > 0 ? hunter.prevTile : hunter.tile;
    }
    return options[rng() % options.size()];
}

int nextHunterTile(Hunter& hunter, HunterContext& context) {
    if (hunter.state == HunterState::Scared) {
        return randomStep(hunter, context.graph, context.rng);
    }

    int target = chooseTarget(hunter, context);
    if (target == hunter.tile) {
        return randomStep(hunter, context.graph, context.rng);  // already there: drift around
    }

    // Planned optimisations: keep the cached path in corridors, and only search
    // again when it is used up, or at a junction after the target has moved.
    bool pathUsedUp = hunter.pathPos >= hunter.path.size();
    bool atJunction = context.graph.degree(hunter.tile) >= 3;
    bool targetMoved = target != hunter.plannedTarget;
    if (pathUsedUp || (targetMoved && atJunction)) {
        plan(hunter, target, context);
    }

    // Safety check: the next path tile must be next to us, otherwise plan again.
    if (hunter.pathPos < hunter.path.size() &&
        !isNeighbour(context.graph, hunter.tile, hunter.path[hunter.pathPos])) {
        plan(hunter, target, context);
    }

    if (hunter.pathPos >= hunter.path.size()) {
        return randomStep(hunter, context.graph, context.rng);  // no path found
    }
    return hunter.path[hunter.pathPos++];
}
