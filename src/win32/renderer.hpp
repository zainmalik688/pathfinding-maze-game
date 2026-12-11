#pragma once

#include <windows.h>

#include "game.hpp"

struct FrameStats {
    double fps = 0;
    double frameMs = 0;  // time spent on update + drawing in the last frame
};

// Draws the game with plain Windows GDI calls and solid colours only.
// Everything is drawn into a hidden bitmap first, then copied to the window
// in one go, so the picture never flickers (double buffering).
class Renderer {
public:
    static const int TileSize = 28;
    static const int Columns = 23;
    static const int Rows = 21;
    static const int HudHeight = 48;
    static const int FooterHeight = 28;
    static const int MazeWidth = Columns * TileSize;
    static const int PanelWidth = 290;  // side panel on the right: hunters and stats
    static const int Width = MazeWidth + PanelWidth;
    static const int Height = HudHeight + Rows * TileSize + FooterHeight;

    explicit Renderer(HWND window);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void draw(const Game& game, const FrameStats& stats, bool showStats, bool showPaths, double clock);

private:
    POINT tileCentre(const Game& game, int tile) const;
    POINT movingCentre(const Game& game, int fromTile, int toTile, double fraction) const;

    void drawMaze(const Game& game, double clock);
    void drawPaths(const Game& game);
    void drawPlayer(const Game& game);
    void drawHunters(const Game& game);
    void drawHud(const Game& game);
    void drawFooter();
    void drawMessage(const char* title, const char* line);
    void drawMenu();
    void drawHighScores(const Game& game);
    void drawSidePanel(const Game& game, const FrameStats& stats, bool showStats);

    HWND window;
    HDC backDc = nullptr;
    HBITMAP backBitmap = nullptr;
    HGDIOBJ oldBitmap = nullptr;
    HFONT titleFont = nullptr;
    HFONT bigFont = nullptr;
    HFONT textFont = nullptr;
    HFONT monoFont = nullptr;
};
