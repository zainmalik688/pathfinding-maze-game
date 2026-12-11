@echo off
rem Builds Orb Runner with g++ (MinGW-w64). No other libraries are needed.
rem   build.bat          build the game        -> build\orb_runner.exe
rem   build.bat run      build and start the game
rem   build.bat test     build and run the tests
rem   build.bat bench    build and run the BFS vs A* benchmark

setlocal
cd /d "%~dp0"

where g++ >nul 2>nul
if errorlevel 1 (
    echo g++ was not found. Install MinGW-w64 first, see README.md.
    exit /b 1
)

if not exist build mkdir build

set FLAGS=-std=c++17 -O2 -Wall -Wextra -static -Isrc\core
set CORE=src\core\grid.cpp src\core\graph.cpp src\core\pathfinding.cpp src\core\maze_generator.cpp src\core\levels.cpp src\core\hunter.cpp src\core\highscores.cpp src\core\game.cpp

if /i "%1"=="test" goto test
if /i "%1"=="bench" goto bench

echo Building the game...
g++ %FLAGS% %CORE% src\win32\renderer.cpp src\win32\main.cpp -o build\orb_runner.exe -mwindows -lgdi32 -lwinmm
if errorlevel 1 exit /b 1
echo Done: build\orb_runner.exe
if /i "%1"=="run" start "" /d "%~dp0build" "%~dp0build\orb_runner.exe"
exit /b 0

:test
echo Building the tests...
g++ %FLAGS% %CORE% tests\tests.cpp -o build\tests.exe
if errorlevel 1 exit /b 1
build\tests.exe
exit /b %errorlevel%

:bench
echo Building the benchmark...
g++ %FLAGS% %CORE% tools\benchmark.cpp -o build\benchmark.exe
if errorlevel 1 exit /b 1
build\benchmark.exe
exit /b %errorlevel%
