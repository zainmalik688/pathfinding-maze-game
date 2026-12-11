#pragma once

#include <random>
#include <string>
#include <vector>

#include "graph.hpp"
#include "highscores.hpp"
#include "hunter.hpp"
#include "input_queue.hpp"
#include "levels.hpp"
#include "pathfinding.hpp"

enum class Screen { Menu, HighScores, Ready, Playing, Paused, LevelClear, GameOver };
enum class HunterMode { Chase, Rest };

struct Player {
    int tile = 0;
    int prevTile = 0;
    Dir dir = Dir::None;
    double progress = 0;  // time since the last step
};

// All game rules. This part knows nothing about windows or drawing,
// so the tests and the benchmark can use it too.
class Game {
public:
    explicit Game(const std::string& scoreFile);

    // Input
    void pressDirection(Dir d);
    void pressEnter();
    void pressPause();
    void pressEscape();
    void pressScores();
    void pauseIfPlaying();
    bool wantsQuit() const { return quitRequested; }

    // Called once per frame with the time since the last frame, in seconds.
    void update(double dt);

    // Step times (seconds per tile), also used to draw smooth movement.
    double playerStepTime() const;
    double hunterStepTime(const Hunter& hunter) const;

    // State, read by the renderer
    Screen screen = Screen::Menu;
    Level level;
    Graph graph;
    Player player;
    std::vector<Hunter> hunters;
    HunterMode mode = HunterMode::Chase;
    int score = 0;
    int lives = 3;
    int levelNumber = 1;
    int collectiblesLeft = 0;
    double scaredTimer = 0;   // seconds of scared mode left
    double screenTimer = 0;   // for Ready / LevelClear screens
    int lastRank = 0;         // rank of the last finished game (0 = not in the table)
    HighScoreTable highScores;

    static constexpr int StartLives = 3;
    static constexpr int PelletPoints = 10;
    static constexpr int OrbPoints = 50;
    static constexpr int CatchPoints = 200;

private:
    void startNewGame();
    void loadLevel(int number);
    void resetPositions();
    void updatePlaying(double dt);
    void updateModes(double dt);
    void updateHunter(Hunter& hunter, double dt);
    void stepPlayer();
    void eat(int tile);
    void startScared();
    bool checkCollisions();  // true if the player lost a life
    void loseLife();

    Pathfinder pathfinder;
    InputQueue input;
    std::vector<int> walkableTiles;
    int wardenPost = 0;
    double modeTimer = 0;
    std::mt19937 rng{2024};
    bool quitRequested = false;
};
