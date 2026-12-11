#include "renderer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace {

// Solid colours only.
const COLORREF kBackground = RGB(244, 244, 238);
const COLORREF kWall = RGB(52, 73, 94);
const COLORREF kPellet = RGB(120, 120, 120);
const COLORREF kOrb = RGB(230, 126, 34);
const COLORREF kPlayer = RGB(0, 150, 136);
const COLORREF kText = RGB(33, 33, 33);
const COLORREF kMuted = RGB(105, 105, 105);
const COLORREF kWhite = RGB(255, 255, 255);
const COLORREF kScared = RGB(144, 164, 174);

COLORREF hunterColour(HunterKind kind) {
    switch (kind) {
    case HunterKind::Tracker: return RGB(211, 47, 47);   // red
    case HunterKind::Guard:   return RGB(56, 142, 60);   // green
    case HunterKind::Prowler: return RGB(123, 31, 162);  // purple
    case HunterKind::Warden:  return RGB(21, 101, 192);  // blue
    }
    return kText;
}

void fillRect(HDC dc, int left, int top, int right, int bottom, COLORREF colour) {
    SetDCBrushColor(dc, colour);
    RECT rect{left, top, right, bottom};
    FillRect(dc, &rect, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
}

void outlineRect(HDC dc, int left, int top, int right, int bottom, int thickness, COLORREF colour) {
    fillRect(dc, left, top, right, top + thickness, colour);
    fillRect(dc, left, bottom - thickness, right, bottom, colour);
    fillRect(dc, left, top, left + thickness, bottom, colour);
    fillRect(dc, right - thickness, top, right, bottom, colour);
}

void useSolidBrush(HDC dc, COLORREF colour) {
    SelectObject(dc, GetStockObject(DC_BRUSH));
    SelectObject(dc, GetStockObject(NULL_PEN));
    SetDCBrushColor(dc, colour);
}

void fillCircle(HDC dc, int cx, int cy, int radius, COLORREF colour) {
    useSolidBrush(dc, colour);
    Ellipse(dc, cx - radius, cy - radius, cx + radius + 1, cy + radius + 1);
}

// A wedge that points the way the hunter is moving.
void fillWedge(HDC dc, POINT centre, int dx, int dy, int size, COLORREF colour) {
    if (dx == 0 && dy == 0) dy = -1;  // standing still: point up
    POINT corners[3] = {
        {centre.x + dx * size, centre.y + dy * size},
        {centre.x - dx * size * 4 / 5 - dy * size, centre.y - dy * size * 4 / 5 + dx * size},
        {centre.x - dx * size * 4 / 5 + dy * size, centre.y - dy * size * 4 / 5 - dx * size},
    };
    useSolidBrush(dc, colour);
    Polygon(dc, corners, 3);
}

void text(HDC dc, HFONT font, int x, int y, const std::string& line, COLORREF colour, UINT align = TA_LEFT) {
    SelectObject(dc, font);
    SetTextColor(dc, colour);
    SetBkMode(dc, TRANSPARENT);
    SetTextAlign(dc, align | TA_TOP);
    TextOutA(dc, x, y, line.c_str(), static_cast<int>(line.size()));
}

HFONT makeFont(int height, int weight, const char* face) {
    return CreateFontA(-height, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       DEFAULT_PITCH, face);
}

std::string format(const char* pattern, double a = 0, double b = 0, double c = 0) {
    char buffer[160];
    std::snprintf(buffer, sizeof(buffer), pattern, a, b, c);
    return buffer;
}

}  // namespace

Renderer::Renderer(HWND windowHandle)
    : window(windowHandle) {
    HDC windowDc = GetDC(window);
    backDc = CreateCompatibleDC(windowDc);
    backBitmap = CreateCompatibleBitmap(windowDc, Width, Height);
    oldBitmap = SelectObject(backDc, backBitmap);
    ReleaseDC(window, windowDc);

    titleFont = makeFont(52, FW_BOLD, "Segoe UI");
    bigFont = makeFont(24, FW_BOLD, "Segoe UI");
    textFont = makeFont(17, FW_NORMAL, "Segoe UI");
    monoFont = makeFont(15, FW_NORMAL, "Consolas");
}

Renderer::~Renderer() {
    SelectObject(backDc, oldBitmap);
    DeleteObject(backBitmap);
    DeleteDC(backDc);
    DeleteObject(titleFont);
    DeleteObject(bigFont);
    DeleteObject(textFont);
    DeleteObject(monoFont);
}

// ---------------------------------------------------------------- positions

POINT Renderer::tileCentre(const Game& game, int tile) const {
    const Grid& grid = game.level.grid;
    int originX = (MazeWidth - grid.width() * TileSize) / 2;
    int originY = HudHeight + (Rows * TileSize - grid.height() * TileSize) / 2;
    Point p = grid.point(tile);
    return {originX + p.x * TileSize + TileSize / 2, originY + p.y * TileSize + TileSize / 2};
}

// Moves are tile by tile; in between we slide smoothly from the old tile to the new one.
POINT Renderer::movingCentre(const Game& game, int fromTile, int toTile, double fraction) const {
    fraction = std::min(1.0, std::max(0.0, fraction));
    POINT a = tileCentre(game, fromTile);
    POINT b = tileCentre(game, toTile);
    return {a.x + static_cast<LONG>((b.x - a.x) * fraction), a.y + static_cast<LONG>((b.y - a.y) * fraction)};
}

// ---------------------------------------------------------------- frame

void Renderer::draw(const Game& game, const FrameStats& stats, bool showStats, bool showPaths, double clock) {
    fillRect(backDc, 0, 0, Width, Height, kBackground);

    if (game.screen == Screen::Menu) {
        drawMenu();
    } else if (game.screen == Screen::HighScores) {
        drawHighScores(game);
    } else {
        drawMaze(game, clock);
        if (showPaths) drawPaths(game);
        drawHunters(game);
        drawPlayer(game);
        drawHud(game);
        drawFooter();
        drawSidePanel(game, stats, showStats);

        std::string levelLine = "Level " + std::to_string(game.levelNumber) + "  -  " + game.level.name;
        if (game.screen == Screen::Ready) {
            drawMessage("Get ready!", levelLine.c_str());
        } else if (game.screen == Screen::Paused) {
            drawMessage("Paused", "P to continue, Esc for the menu");
        } else if (game.screen == Screen::LevelClear) {
            drawMessage("Level cleared!", "Next maze coming up...");
        } else if (game.screen == Screen::GameOver) {
            std::string line = "Score " + std::to_string(game.score);
            if (game.lastRank > 0) line += "  -  high score #" + std::to_string(game.lastRank) + "!";
            line += "   (Enter)";
            drawMessage("Game over", line.c_str());
        }
    }

    HDC windowDc = GetDC(window);
    BitBlt(windowDc, 0, 0, Width, Height, backDc, 0, 0, SRCCOPY);
    ReleaseDC(window, windowDc);
}

// ---------------------------------------------------------------- pieces

// Render step: one scan over the 2D array.
void Renderer::drawMaze(const Game& game, double clock) {
    const Grid& grid = game.level.grid;
    bool orbVisible = std::fmod(clock, 0.6) < 0.4;  // charge orbs blink

    for (int y = 0; y < grid.height(); y++) {
        for (int x = 0; x < grid.width(); x++) {
            POINT c = tileCentre(game, grid.index({x, y}));
            int half = TileSize / 2;
            switch (grid.at({x, y})) {
            case Tile::Wall:
                fillRect(backDc, c.x - half, c.y - half, c.x + half, c.y + half, kWall);
                break;
            case Tile::Pellet:
                fillCircle(backDc, c.x, c.y, 3, kPellet);
                break;
            case Tile::ChargeOrb:
                if (orbVisible) fillCircle(backDc, c.x, c.y, 8, kOrb);
                break;
            case Tile::Empty:
                break;
            }
        }
    }
}

// F2: the path each hunter is following right now (the result of its last BFS / A* search).
void Renderer::drawPaths(const Game& game) {
    for (const Hunter& hunter : game.hunters) {
        if (hunter.state != HunterState::Active) continue;
        for (std::size_t i = hunter.pathPos; i < hunter.path.size(); i++) {
            POINT c = tileCentre(game, hunter.path[i]);
            fillRect(backDc, c.x - 4, c.y - 4, c.x + 4, c.y + 4, hunterColour(hunter.kind));
        }
    }
}

void Renderer::drawPlayer(const Game& game) {
    const Player& player = game.player;
    POINT c = movingCentre(game, player.prevTile, player.tile, player.progress / game.playerStepTime());
    fillCircle(backDc, c.x, c.y, 11, kPlayer);

    // A small white dot shows which way the player is heading.
    Point step = moveOne({0, 0}, player.dir);
    fillCircle(backDc, c.x + step.x * 5, c.y + step.y * 5, 3, kWhite);
}

void Renderer::drawHunters(const Game& game) {
    for (const Hunter& hunter : game.hunters) {
        if (hunter.state == HunterState::KnockedOut) {
            POINT c = tileCentre(game, hunter.startTile);
            outlineRect(backDc, c.x - 10, c.y - 10, c.x + 10, c.y + 10, 2, hunterColour(hunter.kind));
            continue;
        }

        COLORREF colour = hunterColour(hunter.kind);
        if (hunter.state == HunterState::Scared) {
            bool endingSoon = game.scaredTimer < 2.0;
            bool flash = static_cast<int>(game.scaredTimer * 4) % 2 == 0;
            colour = (endingSoon && flash) ? kWhite : kScared;
        }

        POINT c = movingCentre(game, hunter.prevTile, hunter.tile, hunter.progress / game.hunterStepTime(hunter));
        Point from = game.level.grid.point(hunter.prevTile);
        Point to = game.level.grid.point(hunter.tile);
        fillWedge(backDc, c, to.x - from.x, to.y - from.y, 11, colour);
    }
}

void Renderer::drawHud(const Game& game) {
    fillRect(backDc, 0, 0, Width, HudHeight, kWall);
    text(backDc, bigFont, 14, 10, "SCORE " + std::to_string(game.score), kWhite);

    std::string levelLine = "Level " + std::to_string(game.levelNumber) + "  -  " + game.level.name;
    text(backDc, textFont, MazeWidth / 2, 5, levelLine, kWhite, TA_CENTER);

    std::string modeLine = "Hunters chasing";
    if (game.scaredTimer > 0) {
        modeLine = format("Hunters scared: %.0f s", std::ceil(game.scaredTimer));
    } else if (game.mode == HunterMode::Rest) {
        modeLine = "Hunters resting";
    }
    text(backDc, textFont, MazeWidth / 2, 25, modeLine, kWhite, TA_CENTER);

    for (int i = 0; i < game.lives; i++) {
        fillCircle(backDc, Width - 24 - i * 26, HudHeight / 2, 9, kPlayer);
    }
}

void Renderer::drawFooter() {
    text(backDc, textFont, Width / 2, Height - FooterHeight + 4,
         "Arrows / WASD move    P pause    F1 stats    F2 paths    Esc menu", kMuted, TA_CENTER);
}

void Renderer::drawMessage(const char* title, const char* line) {
    int boxWidth = 420;
    int boxHeight = 92;
    int left = (MazeWidth - boxWidth) / 2;
    int top = HudHeight + (Rows * TileSize - boxHeight) / 2;
    fillRect(backDc, left, top, left + boxWidth, top + boxHeight, kWhite);
    outlineRect(backDc, left, top, left + boxWidth, top + boxHeight, 3, kWall);
    text(backDc, bigFont, MazeWidth / 2, top + 16, title, kText, TA_CENTER);
    text(backDc, textFont, MazeWidth / 2, top + 54, line, kMuted, TA_CENTER);
}

void Renderer::drawMenu() {
    int centre = Width / 2;
    text(backDc, titleFont, centre, 50, "ORB RUNNER", kWall, TA_CENTER);
    text(backDc, textFont, centre, 118, "A maze-chase game  -  Data Structures & Algorithms project", kMuted, TA_CENTER);

    int y = 170;
    text(backDc, bigFont, 60, y, "How to play", kText);
    const char* rules[] = {
        "Collect every pellet (10) and charge orb (50) to clear the maze.",
        "A charge orb scares the hunters for a few seconds: catch one for 200.",
        "Touching a hunter costs one of your 3 lives.",
    };
    for (const char* rule : rules) {
        y += 30;
        text(backDc, textFont, 60, y, rule, kText);
    }

    y += 50;
    text(backDc, bigFont, 60, y, "The hunters", kText);
    const HunterKind kinds[] = {HunterKind::Tracker, HunterKind::Guard, HunterKind::Prowler, HunterKind::Warden};
    const char* algorithms[] = {"A*", "BFS", "BFS", "A*"};
    for (int i = 0; i < 4; i++) {
        y += 32;
        fillWedge(backDc, {72, y + 11}, 1, 0, 10, hunterColour(kinds[i]));
        std::string line = std::string(hunterName(kinds[i])) + " (" + algorithms[i] + ")  -  " + hunterRule(kinds[i]);
        text(backDc, textFont, 96, y, line, kText);
    }

    y += 64;
    text(backDc, bigFont, centre, y, "ENTER  play", kWall, TA_CENTER);
    text(backDc, textFont, centre, y + 40, "H  high scores        Esc  quit", kMuted, TA_CENTER);
}

void Renderer::drawHighScores(const Game& game) {
    int centre = Width / 2;
    text(backDc, titleFont, centre, 50, "HIGH SCORES", kWall, TA_CENTER);
    text(backDc, textFont, centre, 118, "Sorted with std::sort, best 10 kept", kMuted, TA_CENTER);

    const auto& entries = game.highScores.entries();
    int y = 180;
    if (entries.empty()) {
        text(backDc, bigFont, centre, y, "No scores yet - go and play!", kText, TA_CENTER);
    } else {
        text(backDc, monoFont, 150, y, "RANK   SCORE   LEVEL   DATE", kMuted);
        for (std::size_t i = 0; i < entries.size(); i++) {
            y += 30;
            char line[80];
            std::snprintf(line, sizeof(line), "%3d   %6d   %5d   %s", static_cast<int>(i + 1),
                          entries[i].score, entries[i].level, entries[i].date.c_str());
            text(backDc, monoFont, 150, y, line, kText);
        }
    }
    text(backDc, textFont, centre, Height - 60, "Enter or H to go back", kMuted, TA_CENTER);
}

// Side panel: each hunter and what it is doing; with F1 also the live search numbers.
void Renderer::drawSidePanel(const Game& game, const FrameStats& stats, bool showStats) {
    int left = MazeWidth;
    int top = HudHeight;
    int bottom = HudHeight + Rows * TileSize;
    fillRect(backDc, left, top, Width, bottom, kWhite);
    fillRect(backDc, left, top, left + 3, bottom, kWall);

    int x = left + 18;
    int y = top + 14;
    text(backDc, bigFont, x, y, "Hunters", kText);
    y += 8;
    for (const Hunter& hunter : game.hunters) {
        y += 30;
        const char* doing = game.mode == HunterMode::Rest ? "resting" : "chasing";
        if (hunter.state == HunterState::Waiting) doing = "in the yard";
        if (hunter.state == HunterState::Scared) doing = "scared";
        if (hunter.state == HunterState::KnockedOut) doing = "caught";
        fillWedge(backDc, {x + 9, y + 10}, 1, 0, 9, hunterColour(hunter.kind));
        text(backDc, textFont, x + 28, y, hunterName(hunter.kind), kText);
        text(backDc, textFont, x + 105, y, std::string(algorithmName(hunter.algorithm)) + "  " + doing, kMuted);
    }

    y += 56;
    text(backDc, bigFont, x, y, "Search stats", kText);
    y += 36;
    if (!showStats) {
        text(backDc, textFont, x, y, "F1  show FPS and the cost", kMuted);
        text(backDc, textFont, x, y + 22, "      of each search", kMuted);
        text(backDc, textFont, x, y + 52, "F2  draw each hunter's path", kMuted);
        return;
    }

    int lineHeight = 21;
    text(backDc, monoFont, x, y, format("FPS %.0f", stats.fps), kText);
    y += lineHeight;
    text(backDc, monoFont, x, y, format("frame %.2f ms of %.1f ms", stats.frameMs, 1000.0 / 60), kText);
    y += lineHeight;
    text(backDc, monoFont, x, y, format("graph V=%.0f tiles, E=%.0f links", game.graph.nodeCount(), game.graph.edgeCount()), kText);
    y += lineHeight + 8;
    text(backDc, monoFont, x, y, "hunter   alg tiles     us path", kMuted);

    int totalExplored = 0;
    for (const Hunter& hunter : game.hunters) {
        y += lineHeight;
        int pathLeft = static_cast<int>(hunter.path.size() - std::min(hunter.pathPos, hunter.path.size()));
        char line[96];
        std::snprintf(line, sizeof(line), "%-8s %-3s %5d %6.1f %4d", hunterName(hunter.kind),
                      algorithmName(hunter.algorithm), hunter.lastExplored, hunter.lastMicros, pathLeft);
        text(backDc, monoFont, x, y, line, hunterColour(hunter.kind));
        totalExplored += hunter.lastExplored;
    }
    y += lineHeight + 8;
    text(backDc, monoFont, x, y, format("last 4 searches: %.0f tiles", totalExplored), kText);
    text(backDc, monoFont, x, y + lineHeight, "(proposal estimate: ~4000)", kMuted);
}
