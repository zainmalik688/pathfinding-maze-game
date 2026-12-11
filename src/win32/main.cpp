// Orb Runner - a maze-chase game for a Data Structures & Algorithms course.
// This file opens the window and runs the game loop:
//   1. read input  2. update  3. collide  4. render   (about 60 times a second)

#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <chrono>

#include "game.hpp"
#include "renderer.hpp"

namespace {

Game* gGame = nullptr;
bool gShowStats = false;
bool gShowPaths = false;

void handleKey(WPARAM key) {
    switch (key) {
    case VK_UP:    case 'W': gGame->pressDirection(Dir::Up); break;
    case VK_DOWN:  case 'S': gGame->pressDirection(Dir::Down); break;
    case VK_LEFT:  case 'A': gGame->pressDirection(Dir::Left); break;
    case VK_RIGHT: case 'D': gGame->pressDirection(Dir::Right); break;
    case VK_RETURN: gGame->pressEnter(); break;
    case 'P':       gGame->pressPause(); break;
    case 'H':       gGame->pressScores(); break;
    case VK_ESCAPE: gGame->pressEscape(); break;
    case VK_F1:     gShowStats = !gShowStats; break;
    case VK_F2:     gShowPaths = !gShowPaths; break;
    default: break;
    }
}

LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_KEYDOWN:
        handleKey(wParam);
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wParam) == WA_INACTIVE) gGame->pauseIfPlaying();
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT paint;
        BeginPaint(window, &paint);  // the game loop redraws every frame anyway
        EndPaint(window, &paint);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcA(window, message, wParam, lParam);
    }
}

}  // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand) {
    Game game("scores.txt");
    gGame = &game;

    WNDCLASSA windowClass{};
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    windowClass.lpszClassName = "OrbRunnerWindow";
    RegisterClassA(&windowClass);

    // A fixed-size window whose inside is exactly the size we draw.
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT frame{0, 0, Renderer::Width, Renderer::Height};
    AdjustWindowRect(&frame, style, FALSE);
    HWND window = CreateWindowA("OrbRunnerWindow", "Orb Runner", style, CW_USEDEFAULT, CW_USEDEFAULT,
                                frame.right - frame.left, frame.bottom - frame.top,
                                nullptr, nullptr, instance, nullptr);
    if (!window) {
        MessageBoxA(nullptr, "Could not create the window.", "Orb Runner", MB_ICONERROR);
        return 1;
    }
    ShowWindow(window, showCommand);

    Renderer renderer(window);
    timeBeginPeriod(1);  // lets Sleep() wait in 1 ms steps, for a steady 60 FPS

    using Clock = std::chrono::steady_clock;
    const double frameBudget = 1.0 / 60.0;
    Clock::time_point started = Clock::now();
    Clock::time_point lastFrame = started;
    Clock::time_point fpsWindowStart = started;
    int framesInWindow = 0;
    FrameStats stats;
    bool running = true;

    while (running) {
        // 1. Read input: Windows delivers key presses as messages.
        MSG message;
        while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) running = false;
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
        if (!running) break;
        if (game.wantsQuit()) {
            DestroyWindow(window);
            continue;
        }

        Clock::time_point frameStart = Clock::now();
        double dt = std::chrono::duration<double>(frameStart - lastFrame).count();
        lastFrame = frameStart;
        dt = std::min(dt, 0.05);  // after a long pause, do not jump ahead

        // 2 + 3. Update and collide, then 4. render.
        game.update(dt);
        double clock = std::chrono::duration<double>(frameStart - started).count();
        renderer.draw(game, stats, gShowStats, gShowPaths, clock);

        Clock::time_point workDone = Clock::now();
        stats.frameMs = std::chrono::duration<double, std::milli>(workDone - frameStart).count();

        framesInWindow++;
        double windowSeconds = std::chrono::duration<double>(workDone - fpsWindowStart).count();
        if (windowSeconds >= 0.5) {
            stats.fps = framesInWindow / windowSeconds;
            framesInWindow = 0;
            fpsWindowStart = workDone;
        }

        // Wait for the rest of the 16.7 ms frame.
        double spent = std::chrono::duration<double>(Clock::now() - frameStart).count();
        if (spent < frameBudget) {
            Sleep(static_cast<DWORD>((frameBudget - spent) * 1000.0));
        }
    }

    timeEndPeriod(1);
    return 0;
}
