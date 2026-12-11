#include "game.hpp"

#include <algorithm>

namespace {

const double kReadyTime = 2.0;
const double kLevelClearTime = 2.0;
const double kChaseTime = 18.0;
const double kRestTime = 6.0;
const double kKnockedOutTime = 3.0;
const double kPlayerStep = 0.13;

}  // namespace

Game::Game(const std::string& scoreFile)
    : highScores(scoreFile) {
    highScores.load();
    loadLevel(1);  // so the menu has a maze behind it
}

// ---------------------------------------------------------------- input

void Game::pressDirection(Dir d) {
    if (screen == Screen::Playing || screen == Screen::Ready) {
        input.push(d);
    }
}

void Game::pressEnter() {
    if (screen == Screen::Menu) {
        startNewGame();
    } else if (screen == Screen::GameOver || screen == Screen::HighScores) {
        screen = Screen::Menu;
    }
}

void Game::pressPause() {
    if (screen == Screen::Playing) {
        screen = Screen::Paused;
    } else if (screen == Screen::Paused) {
        screen = Screen::Playing;
    }
}

void Game::pressEscape() {
    if (screen == Screen::Menu) {
        quitRequested = true;
    } else {
        screen = Screen::Menu;  // leaving a game does not save its score
    }
}

void Game::pressScores() {
    if (screen == Screen::Menu) {
        screen = Screen::HighScores;
    } else if (screen == Screen::HighScores) {
        screen = Screen::Menu;
    }
}

void Game::pauseIfPlaying() {
    if (screen == Screen::Playing) {
        screen = Screen::Paused;
    }
}

// ---------------------------------------------------------------- setup

void Game::startNewGame() {
    score = 0;
    lives = StartLives;
    lastRank = 0;
    loadLevel(1);
    screen = Screen::Ready;
    screenTimer = kReadyTime;
}

void Game::loadLevel(int number) {
    levelNumber = number;
    level = makeLevel(number);
    graph = Graph(level.grid);
    pathfinder = Pathfinder(graph, level.grid.width());
    collectiblesLeft = level.grid.countCollectibles();

    walkableTiles.clear();
    for (int y = 0; y < level.grid.height(); y++) {
        for (int x = 0; x < level.grid.width(); x++) {
            if (level.grid.walkable({x, y})) {
                walkableTiles.push_back(level.grid.index({x, y}));
            }
        }
    }

    // The Warden's patrol point: the walkable tile nearest the middle of the bottom-left quarter.
    Point centre{level.grid.width() / 4, level.grid.height() * 3 / 4};
    wardenPost = walkableTiles.front();
    for (int tile : walkableTiles) {
        if (manhattan(level.grid.point(tile), centre) < manhattan(level.grid.point(wardenPost), centre)) {
            wardenPost = tile;
        }
    }

    resetPositions();
}

void Game::resetPositions() {
    const Grid& grid = level.grid;
    player = Player{};
    player.tile = player.prevTile = grid.index(level.playerStart);
    input.clear();

    // kind, algorithm, home corner (0 TL, 1 TR, 2 BL, 3 BR), seconds before leaving the yard
    struct Setup { HunterKind kind; Algorithm algorithm; int corner; double delay; };
    const Setup setups[] = {
        {HunterKind::Tracker, Algorithm::AStar, 1, 0.0},
        {HunterKind::Guard,   Algorithm::BFS,   0, 2.0},
        {HunterKind::Prowler, Algorithm::BFS,   3, 4.0},
        {HunterKind::Warden,  Algorithm::AStar, 2, 6.0},
    };

    hunters.clear();
    for (int i = 0; i < 4; i++) {
        Hunter hunter;
        hunter.kind = setups[i].kind;
        hunter.algorithm = setups[i].algorithm;
        hunter.startTile = grid.index(level.hunterStarts[i]);
        hunter.tile = hunter.prevTile = hunter.startTile;
        hunter.homeCorner = grid.index(level.corners[setups[i].corner]);
        hunter.state = HunterState::Waiting;
        hunter.stateTimer = setups[i].delay;
        hunters.push_back(hunter);
    }

    mode = HunterMode::Chase;
    modeTimer = kChaseTime;
    scaredTimer = 0;
}

// ---------------------------------------------------------------- timing

double Game::playerStepTime() const {
    return kPlayerStep;
}

double Game::hunterStepTime(const Hunter& hunter) const {
    if (hunter.state == HunterState::Scared) {
        return 0.24;
    }
    // A little faster on every level, but never faster than the player.
    return std::max(0.135, 0.16 - 0.006 * (levelNumber - 1));
}

// ---------------------------------------------------------------- update

void Game::update(double dt) {
    switch (screen) {
    case Screen::Ready:
        screenTimer -= dt;
        if (screenTimer <= 0) {
            screen = Screen::Playing;
        }
        break;
    case Screen::LevelClear:
        screenTimer -= dt;
        if (screenTimer <= 0) {
            loadLevel(levelNumber + 1);
            screen = Screen::Ready;
            screenTimer = kReadyTime;
        }
        break;
    case Screen::Playing:
        updatePlaying(dt);
        break;
    default:
        break;
    }
}

// One frame of the game loop: input was already queued, now update and collide.
void Game::updatePlaying(double dt) {
    updateModes(dt);

    player.progress += dt;
    while (player.progress >= playerStepTime()) {
        player.progress -= playerStepTime();
        stepPlayer();
        if (checkCollisions()) return;
    }

    for (Hunter& hunter : hunters) {
        updateHunter(hunter, dt);
        if (checkCollisions()) return;
    }

    if (collectiblesLeft == 0) {
        screen = Screen::LevelClear;
        screenTimer = kLevelClearTime;
    }
}

void Game::updateModes(double dt) {
    if (scaredTimer > 0) {
        scaredTimer -= dt;  // the chase/rest timer waits while hunters are scared
        if (scaredTimer <= 0) {
            for (Hunter& hunter : hunters) {
                if (hunter.state == HunterState::Scared) {
                    hunter.state = HunterState::Active;
                    hunter.path.clear();
                }
            }
        }
        return;
    }

    modeTimer -= dt;
    if (modeTimer <= 0) {
        mode = (mode == HunterMode::Chase) ? HunterMode::Rest : HunterMode::Chase;
        modeTimer = (mode == HunterMode::Chase) ? kChaseTime : kRestTime;
        for (Hunter& hunter : hunters) {
            hunter.path.clear();  // new mode, new targets: plan again at the next tile
        }
    }
}

void Game::updateHunter(Hunter& hunter, double dt) {
    if (hunter.state == HunterState::Waiting || hunter.state == HunterState::KnockedOut) {
        hunter.stateTimer -= dt;
        if (hunter.stateTimer <= 0) {
            hunter.state = HunterState::Active;
            hunter.path.clear();
        }
        return;
    }

    HunterContext context{level.grid, graph, pathfinder, rng, walkableTiles,
                          player.tile, mode == HunterMode::Rest, wardenPost};
    hunter.progress += dt;
    while (hunter.progress >= hunterStepTime(hunter)) {
        hunter.progress -= hunterStepTime(hunter);
        int next = nextHunterTile(hunter, context);
        hunter.prevTile = hunter.tile;
        hunter.tile = next;
    }
}

void Game::stepPlayer() {
    const Grid& grid = level.grid;
    Point here = grid.point(player.tile);

    // Take the oldest queued turn if that way is open. If it is not open yet,
    // keep it for the next corner, unless a newer press is waiting behind it.
    while (!input.empty()) {
        Dir wanted = input.front();
        if (grid.walkable(moveOne(here, wanted))) {
            player.dir = wanted;
            input.pop();
            break;
        }
        if (input.size() > 1) {
            input.pop();
            continue;
        }
        break;
    }

    player.prevTile = player.tile;
    Point next = moveOne(here, player.dir);
    if (player.dir == Dir::None || !grid.walkable(next)) {
        return;  // blocked by a wall: stand still
    }
    player.tile = grid.index(next);
    eat(player.tile);
}

// O(1) grid lookup: what is on the tile the player just entered?
void Game::eat(int tile) {
    Point p = level.grid.point(tile);
    Tile what = level.grid.at(p);
    if (what == Tile::Pellet) {
        score += PelletPoints;
        level.grid.set(p, Tile::Empty);
        collectiblesLeft--;
    } else if (what == Tile::ChargeOrb) {
        score += OrbPoints;
        level.grid.set(p, Tile::Empty);
        collectiblesLeft--;
        startScared();
    }
}

void Game::startScared() {
    scaredTimer = std::max(3.0, 7.0 - 0.5 * (levelNumber - 1));
    for (Hunter& hunter : hunters) {
        if (hunter.state == HunterState::Active || hunter.state == HunterState::Scared) {
            hunter.state = HunterState::Scared;
            hunter.path.clear();
        }
    }
}

// ALGORITHM: tile collision check, O(1) per hunter.
// A hit is the same tile, or two neighbours that swapped tiles in the same step.
bool Game::checkCollisions() {
    for (Hunter& hunter : hunters) {
        if (hunter.state == HunterState::KnockedOut) continue;

        bool sameTile = hunter.tile == player.tile;
        bool swapped = hunter.tile == player.prevTile && hunter.prevTile == player.tile;
        if (!sameTile && !swapped) continue;

        if (hunter.state == HunterState::Scared) {
            score += CatchPoints;
            hunter.state = HunterState::KnockedOut;
            hunter.stateTimer = kKnockedOutTime;
            hunter.tile = hunter.prevTile = hunter.startTile;
            hunter.progress = 0;
            hunter.path.clear();
            continue;
        }
        loseLife();
        return true;
    }
    return false;
}

void Game::loseLife() {
    lives--;
    if (lives <= 0) {
        lastRank = highScores.add(score, levelNumber, todayString());
        screen = Screen::GameOver;
        return;
    }
    resetPositions();
    screen = Screen::Ready;
    screenTimer = kReadyTime;
}
