// Small self-checking tests for the game logic. No test framework needed.
// Build and run:  build.bat test

#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

#include "game.hpp"
#include "graph.hpp"
#include "highscores.hpp"
#include "input_queue.hpp"
#include "levels.hpp"
#include "maze_generator.hpp"
#include "pathfinding.hpp"

namespace {

int failures = 0;
int checks = 0;

void check(bool ok, const std::string& what) {
    checks++;
    if (!ok) {
        failures++;
        std::printf("FAIL: %s\n", what.c_str());
    }
}

// True if every walkable tile can be reached from the first one (BFS flood).
bool isConnected(const Grid& grid, const Graph& graph) {
    Pathfinder pathfinder(graph, grid.width());
    int first = -1;
    for (int i = 0; i < grid.width() * grid.height() && first < 0; i++) {
        if (grid.walkable(grid.point(i))) first = i;
    }
    int explored = 0;
    pathfinder.nearest(first, [](int) { return false; }, explored);  // floods everything
    return explored == graph.nodeCount();
}

int deadEnds(const Grid& grid, const Graph& graph) {
    int count = 0;
    for (int i = 0; i < grid.width() * grid.height(); i++) {
        if (grid.walkable(grid.point(i)) && graph.degree(i) < 2) count++;
    }
    return count;
}

void testSmallGrid() {
    // A tiny maze where the shortest route from the top-left to the bottom-left is known: 4 steps.
    std::vector<std::string> rows = {
        "#######",
        "#P...1#",
        "#.###.#",
        "#.#2#.#",
        "#.#34.#",
        "#.....#",
        "#######",
    };
    Level level = parseLevel("small", rows);
    Graph graph(level.grid);
    Pathfinder pathfinder(graph, level.grid.width());

    int start = level.grid.index({1, 1});
    int goal = level.grid.index({1, 5});
    SearchResult bfs = pathfinder.bfs(start, goal);
    SearchResult astar = pathfinder.aStar(start, goal);
    check(bfs.found && bfs.path.size() == 4, "BFS finds the 4-step path straight down");
    check(astar.found && astar.path.size() == 4, "A* finds the same 4-step path");
    check(astar.tilesExplored <= bfs.tilesExplored, "A* explores no more tiles than BFS here");
    check(bfs.path.back() == goal, "path ends on the goal");
    check(graph.degree(start) == 2, "start tile has 2 neighbours");

    // The path must be a chain of neighbouring tiles that starts next to the start.
    bool chained = true;
    int previous = start;
    for (int tile : bfs.path) {
        chained = chained && manhattan(level.grid.point(previous), level.grid.point(tile)) == 1;
        previous = tile;
    }
    check(chained, "path steps one tile at a time");

    SearchResult same = pathfinder.bfs(start, start);
    check(same.found && same.path.empty(), "start == goal gives an empty path");
}

void testLevels() {
    for (int number = 1; number <= 8; number++) {
        Level level = makeLevel(number);
        Graph graph(level.grid);
        std::string name = level.name;
        check(level.grid.width() == 23 && level.grid.height() == 21, name + " is 23 x 21");
        check(isConnected(level.grid, graph), name + " is fully connected");
        check(deadEnds(level.grid, graph) == 0, name + " has no dead ends");
        check(level.grid.countCollectibles() > 100, name + " has plenty of pellets");
        check(level.grid.walkable(level.playerStart), name + " player start is open");
        // Each edge was counted from both ends, so the adjacency lists hold 2E entries.
        int listEntries = 0;
        for (int i = 0; i < level.grid.width() * level.grid.height(); i++) listEntries += graph.degree(i);
        check(listEntries == 2 * graph.edgeCount(), name + " adjacency list is symmetric");
    }
    check(generateMazeRows(23, 21, 5) == generateMazeRows(23, 21, 5), "same seed gives the same maze");
    check(generateMazeRows(23, 21, 5) != generateMazeRows(23, 21, 6), "different seeds give different mazes");
}

void testBfsMatchesAStar() {
    std::mt19937 rng(7);
    for (int number = 1; number <= 4; number++) {
        Level level = makeLevel(number);
        Graph graph(level.grid);
        Pathfinder pathfinder(graph, level.grid.width());
        std::vector<int> tiles;
        for (int i = 0; i < level.grid.width() * level.grid.height(); i++) {
            if (level.grid.walkable(level.grid.point(i))) tiles.push_back(i);
        }
        int mismatches = 0;
        for (int round = 0; round < 300; round++) {
            int a = tiles[rng() % tiles.size()];
            int b = tiles[rng() % tiles.size()];
            if (pathfinder.bfs(a, b).path.size() != pathfinder.aStar(a, b).path.size()) mismatches++;
        }
        check(mismatches == 0, level.name + ": A* path length always equals BFS (both shortest)");
    }
}

void testInputQueue() {
    InputQueue queue;
    queue.push(Dir::Up);
    queue.push(Dir::Left);
    queue.push(Dir::Down);  // queue is full: the oldest (Up) is dropped
    check(queue.size() == InputQueue::MaxPresses, "input queue keeps at most 2 presses");
    check(queue.front() == Dir::Left, "input queue is first in, first out");
    queue.pop();
    check(queue.front() == Dir::Down, "next press comes out after the first");
}

void testHighScores() {
    const char* file = "test_scores.tmp";
    std::remove(file);
    HighScoreTable table(file);
    check(table.add(300, 1, "2026-01-01") == 1, "first score is rank 1");
    check(table.add(900, 2, "2026-01-02") == 1, "a better score becomes rank 1");
    check(table.add(500, 1, "2026-01-03") == 2, "a middle score is rank 2");
    for (int i = 0; i < 12; i++) table.add(1000 + i, 3, "2026-01-04");
    check(table.entries().size() == HighScoreTable::MaxEntries, "table keeps only the best 10");
    check(table.add(1, 1, "2026-01-05") == 0, "a low score does not get in");

    bool sorted = true;
    for (std::size_t i = 1; i < table.entries().size(); i++) {
        sorted = sorted && table.entries()[i - 1].score >= table.entries()[i].score;
    }
    check(sorted, "table is sorted best first");

    HighScoreTable reloaded(file);
    reloaded.load();
    check(reloaded.entries().size() == table.entries().size() &&
          reloaded.entries().front().score == table.entries().front().score, "table survives save and load");
    std::remove(file);
}

void testGameRules() {
    const char* file = "test_game_scores.tmp";
    std::remove(file);
    Game game(file);
    check(game.screen == Screen::Menu, "game starts on the menu");
    game.pressEnter();
    check(game.screen == Screen::Ready && game.lives == Game::StartLives, "Enter starts a game with 3 lives");

    game.update(2.5);  // the ready countdown ends
    check(game.screen == Screen::Playing, "after the countdown the game is playing");

    // Walk left for a while: the player must move and eat pellets.
    int startTile = game.player.tile;
    game.pressDirection(Dir::Left);
    for (int frame = 0; frame < 30; frame++) game.update(1.0 / 60);
    check(game.player.tile != startTile, "player moves after pressing Left");
    check(game.score > 0, "eating pellets adds score");

    // Put a hunter on the player's tile: that costs a life.
    int livesBefore = game.lives;
    game.hunters[0].state = HunterState::Active;
    game.hunters[0].tile = game.hunters[0].prevTile = game.player.tile;
    game.hunters[0].progress = 0;  // neither of them takes a step in the next frame
    game.player.progress = 0;
    game.update(1.0 / 60);
    check(game.lives == livesBefore - 1, "touching a hunter costs a life");
    check(game.screen == Screen::Ready, "after losing a life the level restarts with a countdown");
    std::remove(file);
}

void testHunterRelease() {
    const char* file = "test_release_scores.tmp";
    std::remove(file);
    Game game(file);
    game.pressEnter();
    game.update(2.5);
    check(game.hunters[3].state == HunterState::Waiting, "the last hunter waits in the yard at the start");
    game.update(6.5);  // longer than the longest release delay (6 s)
    bool allOut = true;
    for (const Hunter& hunter : game.hunters) allOut = allOut && hunter.state == HunterState::Active;
    check(allOut, "all four hunters leave the yard within 6 seconds");
    for (int frame = 0; frame < 60; frame++) game.update(1.0 / 60);
    bool allSearched = true;
    for (const Hunter& hunter : game.hunters) allSearched = allSearched && hunter.searches > 0;
    check(allSearched || game.lives < Game::StartLives, "every released hunter plans a path");
    std::remove(file);
}

void testModeTimer() {
    const char* file = "test_mode_scores.tmp";
    std::remove(file);
    Game game(file);
    game.pressEnter();
    game.update(2.5);
    check(game.mode == HunterMode::Chase, "hunters start in chase mode");
    game.update(18.5);  // longer than the 18 s chase period
    check(game.mode == HunterMode::Rest, "after 18 s the hunters switch to rest mode");
    std::remove(file);
}

void testChargeOrb() {
    const char* file = "test_orb_scores.tmp";
    std::remove(file);
    Game game(file);
    game.pressEnter();
    game.update(2.5);

    // Put a charge orb on the tile left of the player and let all hunters out of the yard.
    Point left = moveOne(game.level.grid.point(game.player.tile), Dir::Left);
    game.level.grid.set(left, Tile::ChargeOrb);  // it was a pellet, so the count stays the same
    for (Hunter& hunter : game.hunters) {
        hunter.state = HunterState::Active;
    }

    int scoreBefore = game.score;
    game.pressDirection(Dir::Left);
    game.player.progress = game.playerStepTime();  // take the step in the next update
    game.update(0.001);
    check(game.score == scoreBefore + Game::OrbPoints, "a charge orb gives 50 points");
    check(game.scaredTimer > 0, "a charge orb starts scared mode");
    bool allScared = true;
    for (const Hunter& hunter : game.hunters) allScared = allScared && hunter.state == HunterState::Scared;
    check(allScared, "all hunters outside the yard become scared");

    // Touching a scared hunter catches it instead of costing a life.
    Hunter& caught = game.hunters[1];
    caught.tile = caught.prevTile = game.player.tile;
    caught.progress = 0;
    game.player.progress = 0;
    int livesBefore = game.lives;
    scoreBefore = game.score;
    game.update(1.0 / 60);
    check(game.score == scoreBefore + Game::CatchPoints && game.lives == livesBefore,
          "catching a scared hunter gives 200 points and no life is lost");
    check(caught.state == HunterState::KnockedOut && caught.tile == caught.startTile,
          "a caught hunter goes back to its start in the yard");

    for (int frame = 0; frame < 60 * 8; frame++) game.update(1.0 / 60);
    bool noneScared = true;
    for (const Hunter& hunter : game.hunters) noneScared = noneScared && hunter.state != HunterState::Scared;
    check(game.scaredTimer <= 0 && noneScared, "scared mode ends after a few seconds");
    std::remove(file);
}

}  // namespace

int main() {
    testSmallGrid();
    testLevels();
    testBfsMatchesAStar();
    testInputQueue();
    testHighScores();
    testGameRules();
    testHunterRelease();
    testModeTimer();
    testChargeOrb();

    std::printf("%d checks, %d failed\n", checks, failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
