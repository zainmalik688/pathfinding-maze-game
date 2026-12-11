<div align="center">

# 🟢 Orb Runner

### *Collect. Escape. Outsmart.*

**A maze-chase game in C++ where four hunters find you with BFS and A\* search<br/>on a graph built from the maze.**

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Windows](https://img.shields.io/badge/Windows-GDI-0078D4?logo=windows&logoColor=white)
![g++](https://img.shields.io/badge/g%2B%2B-MinGW--w64-A42E2B?logo=gnu&logoColor=white)
![Tests](https://img.shields.io/badge/tests-89_checks_passing-16a34a)
![Dependencies](https://img.shields.io/badge/extra_libraries-none-475569)

Course project · Data Structures and Algorithms (DSA)

![Orb Runner with the search stats (F1) and hunter paths (F2) turned on](docs/screenshot.png)

</div>

---

## 📖 Table of contents

1. [What is Orb Runner?](#-what-is-orb-runner)
2. [Project status](#-project-status)
3. [How to play](#-how-to-play)
4. [System architecture](#-system-architecture)
5. [The game loop](#-the-game-loop)
6. [The maze as a graph](#%EF%B8%8F-the-maze-as-a-graph)
7. [Hunter AI](#-hunter-ai)
8. [Data structures](#-data-structures)
9. [Algorithms](#%EF%B8%8F-algorithms)
10. [BFS vs A\*](#%EF%B8%8F-bfs-vs-a)
11. [Performance](#-performance)
12. [Tests](#-tests)
13. [Project tree](#-project-tree)
14. [Tech stack](#%EF%B8%8F-tech-stack)
15. [Getting started](#%EF%B8%8F-getting-started)
16. [Roadmap](#-roadmap)
17. [Design notes](#-design-notes)

---

## 💡 What is Orb Runner?

Orb Runner is a **maze-chase game**: you steer a runner through a maze, collect every pellet and stay away from four hunters. The game is a way to show **data structures and algorithms at work**:

- The maze is stored in a **2D array** and turned into a **graph** (adjacency list).
- Every hunter picks a target tile and walks there along a path found with **BFS** or **A\***.
- Key presses wait in a **queue**, A\* uses a **min-heap**, paths are rebuilt with a **stack**, and searches remember tiles in **hash maps and sets**.
- From level 3 every maze is generated with **depth-first search**.
- High scores are ranked with **`std::sort`**.

> [!IMPORTANT]
> The game logic (`src/core`) is plain C++17 with **no Windows code**, so the tests and the benchmark use exactly the same code as the game. Only `src/win32` (window and drawing) is Windows-specific.

---

## 📊 Project status

| Legend | Meaning |
|:---:|---|
| ✅ | Implemented **and verified** by tests |
| 🟡 | Implemented, verified by screenshots only |
| ⬜ | Not built |

| Area | Status | Details |
|---|:---:|---|
| Maze grid and graph | ✅ | 23 × 21 tiles; every maze tested fully connected with no dead ends |
| Player movement and input queue | ✅ | Arrow keys / WASD; an early turn waits for the next corner |
| Pellets, charge orbs, scoring, lives | ✅ | 10 / 50 / 200 points, 3 lives |
| Hunters with BFS and A\* | ✅ | Four original hunters; A\* and BFS give equal path lengths in 1,200 test pairs |
| Chase, rest and scared modes | ✅ | Mode timer and scared mode covered by tests |
| Random mazes with DFS | ✅ | Level 3 and later; the same seed gives the same maze |
| High-score table | ✅ | Sorted, top 10, saved to `scores.txt` and loaded again |
| BFS vs A\* benchmark | ✅ | 2,000 pairs per maze on six mazes |
| Window, drawing, side panel | 🟡 | Screenshots taken with the Windows build running under Wine; see [Getting started](#%EF%B8%8F-getting-started) about Smart App Control |
| Sound | ⬜ | Not planned |

---

## 🎮 How to play

| Key | Action |
|---|---|
| ⬆️ ⬇️ ⬅️ ➡️ or W A S D | Move (a turn pressed early is remembered until the next corner) |
| Enter | Start a game |
| P | Pause / continue |
| H | High-score table (from the menu) |
| F1 | Search stats: FPS, frame time, tiles explored and time of each search |
| F2 | Draw the path each hunter is following |
| Esc | Back to the menu / quit |

| Item | Points | Effect |
|---|:---:|---|
| ⚪ Pellet | 10 | Eat them all to clear the maze |
| 🟠 Charge orb | 50 | Hunters turn grey and scared for a few seconds |
| Scared hunter | 200 | It goes back to the yard for 3 seconds |
| Normal hunter | – | You lose one of your 3 lives |

- **Level 1** is the hand-made *Courtyard* maze, **level 2** the hand-made *Crossroads* maze, and from **level 3** each maze is generated with DFS.
- Hunters get a little faster on every level, and the scared time gets shorter.
- Hunters **chase** for 18 s, then **rest** in their own corner for 6 s.

---

## 🧱 System architecture

```mermaid
flowchart TB
    subgraph WIN["🪟 src/win32 - Windows only"]
        direction TB
        MAIN["main.cpp<br/>window, keys, 60 FPS loop"]
        REN["renderer.cpp<br/>GDI drawing, side panel"]
    end

    subgraph CORE["🧠 src/core - plain C++17"]
        direction TB
        GAME["game.cpp<br/>rules, scoring, lives, modes"]
        HUN["hunter.cpp<br/>targets, path cache"]
        PF["pathfinding.cpp<br/>BFS, A*, stack rebuild"]
        GR["graph.cpp<br/>adjacency list"]
        GRID["grid.cpp<br/>2D array of tiles"]
        LV["levels.cpp<br/>hand-made mazes, parser"]
        GEN["maze_generator.cpp<br/>DFS with a stack"]
        HS["highscores.cpp<br/>std::sort, file"]
        IQ["input_queue.hpp<br/>std::queue"]
    end

    TEST["🧪 tests/tests.cpp"]
    BENCH["📊 tools/benchmark.cpp"]

    MAIN --> GAME
    MAIN --> REN
    REN -.->|"reads state"| GAME
    GAME --> IQ
    GAME --> HUN
    GAME --> HS
    GAME --> LV
    HUN --> PF
    PF --> GR
    GR --> GRID
    LV --> GEN
    LV --> GRID
    TEST --> CORE
    BENCH --> CORE

    classDef done fill:#16a34a,stroke:#14532d,color:#ffffff
    classDef partial fill:#f59e0b,stroke:#92400e,color:#111111
    class GAME,HUN,PF,GR,GRID,LV,GEN,HS,IQ,TEST,BENCH done
    class MAIN,REN partial
```

<sub>🟩 verified by tests · 🟧 verified by screenshots under Wine</sub>

---

## 🔁 The game loop

Every frame runs four steps. At 60 FPS the whole loop has about **16.7 ms**.

```mermaid
flowchart LR
    I["1. Read input<br/>key messages go into the InputQueue"]
    U["2. Update<br/>player step, hunter targets,<br/>BFS / A* when needed"]
    C["3. Collide<br/>O(1) tile check per hunter"]
    R["4. Render<br/>scan the 2D array,<br/>draw to a hidden bitmap"]
    W["Wait for the rest<br/>of the 16.7 ms"]
    I --> U --> C --> R --> W --> I
```

Movement is tile by tile. Between two tiles the player and hunters slide smoothly, so the game still looks fluid.

---

## 🕸️ The maze as a graph

| Graph part | In the maze |
|---|---|
| **Node** | Every walkable tile (not a wall) |
| **Edge** | A link to each open tile above, below, left and right |
| **Weight** | Every step costs 1, so BFS already finds the shortest path |
| **Goal** | From the hunter's tile to its target tile; the path gives its next move |

A tiny example (each tile's number is `row × 7 + column`):

```text
 maze        tile numbers           adjacency list (part)
#######
#.....#      8  9 10 11 12          8:  9, 15
#.###.#      15          19         9:  8, 10
#.....#      22 23 24 25 26         15: 8, 22
#######                             22: 15, 23
```

```mermaid
flowchart LR
    N8(("8")) --- N9(("9")) --- N10(("10")) --- N11(("11")) --- N12(("12"))
    N8 --- N15(("15")) --- N22(("22"))
    N12 --- N19(("19")) --- N26(("26"))
    N22 --- N23(("23")) --- N24(("24")) --- N25(("25")) --- N26
```

The real mazes have about **245 nodes and 290 edges** (shown live with F1).

---

## 🤖 Hunter AI

The four hunters are **original designs** for this project.

| Hunter | Colour | Search | How it picks its target |
|---|---|:---:|---|
| 🔺 Tracker | red | A\* | The player's current tile |
| 🔺 Guard | green | BFS | The pellet closest to the player (found with a BFS flood from the player) |
| 🔺 Prowler | purple | BFS | A random tile; switches to the player when within 6 tiles |
| 🔺 Warden | blue | A\* | Patrols the bottom-left quarter; chases the player who enters it |

```mermaid
flowchart TB
    START(["Hunter reaches a tile"]) --> ST{"State?"}
    ST -->|"waiting or caught"| YARD["Stay in the yard<br/>until the timer ends"]
    ST -->|"scared"| RND["Random open neighbour,<br/>not straight back"]
    ST -->|"active"| MODE{"Rest mode?"}
    MODE -->|"yes"| CORNER["Target = own corner"]
    MODE -->|"no"| KIND{"Which hunter?"}
    KIND -->|"Tracker"| TP["Target = player"]
    KIND -->|"Guard"| TG["BFS flood from the player<br/>target = nearest pellet"]
    KIND -->|"Prowler"| NEAR{"Player within<br/>6 tiles?"}
    NEAR -->|"yes"| TP
    NEAR -->|"no"| TR["Target = random tile"]
    KIND -->|"Warden"| ZONE{"Player in the<br/>bottom-left quarter?"}
    ZONE -->|"yes"| TP
    ZONE -->|"no"| TW["Target = patrol point"]
    CORNER --> PLAN
    TP --> PLAN
    TG --> PLAN
    TR --> PLAN
    TW --> PLAN
    PLAN{"Path used up, or at a<br/>junction and target moved?"}
    PLAN -->|"yes"| SEARCH["Search again<br/>BFS or A*"]
    PLAN -->|"no"| STEP["Step to the next<br/>tile of the cached path"]
    SEARCH --> STEP

    classDef rule fill:#7c3aed,stroke:#4c1d95,color:#ffffff
    classDef search fill:#16a34a,stroke:#14532d,color:#ffffff
    class ST,MODE,KIND,NEAR,ZONE,PLAN rule
    class SEARCH,TG search
```

---

## 🧰 Data structures

| Data structure | Where in the code | What it does |
|---|---|---|
| **2D array** | `Grid` in `src/core/grid.hpp` | Every tile (wall, pellet, orb, empty); any tile read in O(1) |
| **Graph (adjacency list)** | `Graph` in `src/core/graph.hpp` | Walkable tiles are nodes, open neighbours are edges |
| **Queue** | `Pathfinder::bfs` in `src/core/pathfinding.cpp` · `InputQueue` in `src/core/input_queue.hpp` | BFS frontier · buffered key presses (first in, first out) |
| **Priority queue (min-heap)** | `Pathfinder::aStar` | Always gives A\* the tile with the lowest f = g + h |
| **Stack** | `Pathfinder::buildPath` · `generateMazeRows` in `src/core/maze_generator.cpp` | Turns the parent chain around into a start-to-goal path · DFS maze carving without recursion |
| **Hash map / hash set** | `Pathfinder` members | Visited tiles, parent links and best known costs in O(1) average time |

---

## ⚙️ Algorithms

| Algorithm | Used for | Time |
|---|---|:---:|
| **Breadth-First Search** | Paths for Guard and Prowler; the nearest-pellet flood | O(V + E) |
| **A\* search** | Paths for Tracker and Warden, Manhattan-distance heuristic | O(E log V) |
| **Manhattan distance** | A\* heuristic, Prowler's 6-tile rule | O(1) |
| **Depth-First Search** | Random mazes from level 3 (with loops added at dead ends) | O(V + E) |
| **Sorting (`std::sort`)** | High-score table, best 10 kept | O(n log n) |
| **Tile collision check** | Player tile against each hunter tile | O(1) |

<sub>V = walkable tiles, E = links between neighbouring tiles, n = number of scores.</sub>

---

## ⚖️ BFS vs A\*

```mermaid
flowchart LR
    subgraph BFS["Breadth-First Search"]
        direction TB
        B1["Take the oldest tile<br/>from the QUEUE"] --> B2{"Goal?"}
        B2 -->|"no"| B3["Add unvisited neighbours<br/>to the back of the queue"] --> B1
        B2 -->|"yes"| B4["Rebuild the path<br/>with a STACK"]
    end
    subgraph ASTAR["A* search"]
        direction TB
        A1["Take the tile with the lowest<br/>f = g + h from the HEAP"] --> A2{"Goal?"}
        A2 -->|"no"| A3["Push neighbours with<br/>g + 1 and Manhattan h"] --> A1
        A2 -->|"yes"| A4["Rebuild the path<br/>with a STACK"]
    end
```

`build.bat bench` searches the same 2,000 random start/goal pairs on six mazes with both algorithms. Result on the development PC (inside a Linux container; times differ per computer):

```text
maze                 V    E | BFS tiles  A* tiles   saved |   BFS max    A* max |   BFS us    A* us
-----------------------------------------------------------------------------------------------
Courtyard          245  292 |     122.3      27.2     78% |       245       136 |    33.01    22.77
Crossroads         248  293 |     124.9      28.1     77% |       248       178 |    25.56    18.21
Random maze #3     239  262 |     120.1      54.7     54% |       239       228 |    35.80    37.47
Random maze #4     240  264 |     117.9      35.6     70% |       240       193 |    32.35    26.77
Random maze #5     238  260 |     118.8      61.7     48% |       238       197 |    34.75    38.74
Random maze #6     236  256 |     119.8      54.2     55% |       236       226 |    44.82    45.65

Paths where A* and BFS gave a different length: 0 (should be 0)
Worst single search: 248 tiles, so 4 hunters at worst explore about 992 tiles in one frame
```

| Finding | Why |
|---|---|
| Both always find a path of the **same length** | Every step costs 1 and Manhattan distance never overestimates |
| A\* explores **48–78 % fewer tiles** | It looks at the most promising tile first |
| A\* is faster on the hand-made mazes, about equal or slightly slower on most random ones | Long winding corridors shrink the saving, and the heap costs O(log V) per step |

---

## 🚀 Performance

| Proposal target | Result |
|---|---|
| 60 FPS, 16.7 ms per frame | Fixed 60 FPS loop; F1 shows FPS and the time spent per frame |
| About 4,000 search steps per frame (worst-case estimate) | Measured worst case under **1,000** tiles for all four hunters |
| Re-plan only at junctions | ✅ `nextHunterTile` in `src/core/hunter.cpp` keeps the path in corridors |
| Cache each path until its target moves | ✅ Searches again only when the path is used up or the target moved |
| Reuse pre-allocated containers | ✅ `Pathfinder` keeps its queue, heap, maps and sets and only clears them |
| `std::chrono` search timers | ✅ Every search records its time in microseconds |

---

## 🧪 Tests

`.\build.bat test` runs **89 checks** in `tests/tests.cpp` (no test framework needed):

| Group | What is checked |
|---|---|
| Small maze | BFS and A\* find the known 4-step path; the path is a chain of neighbours; start = goal gives an empty path |
| All mazes | 23 × 21, fully connected, no dead ends, symmetric adjacency lists, enough pellets; the same seed gives the same maze |
| BFS = A\* | 1,200 random pairs on four mazes, always the same path length |
| Input queue | First in, first out; keeps at most 2 presses |
| High scores | Ranks, sorted best first, trimmed to 10, saved and loaded again |
| Game rules | Moving, eating, losing a life, the chase-to-rest timer, hunters leaving the yard, charge orbs, catching a scared hunter, scared mode ending |

---

## 🌳 Project tree

```text
pathfinding-maze-game/
├── 🧠 src/core/                  game logic and all DSA code (no Windows code)
│   ├── types.hpp                 ✅ Point and directions
│   ├── grid.hpp · grid.cpp       ✅ 2D array of tiles
│   ├── graph.hpp · graph.cpp     ✅ adjacency-list graph
│   ├── pathfinding.hpp · .cpp    ✅ BFS, A*, Manhattan distance, path rebuild with a stack
│   ├── maze_generator.hpp · .cpp ✅ DFS maze generator (explicit stack)
│   ├── levels.hpp · levels.cpp   ✅ hand-made mazes and the map parser
│   ├── input_queue.hpp           ✅ queue of key presses
│   ├── hunter.hpp · hunter.cpp   ✅ hunter targets, path caching, random steps
│   ├── highscores.hpp · .cpp     ✅ high-score file and sorting
│   └── game.hpp · game.cpp       ✅ update, scoring, lives, modes, collisions
│
├── 🪟 src/win32/                 Windows window and drawing
│   ├── main.cpp                  🟡 window, keys, 60 FPS game loop
│   └── renderer.hpp · .cpp       🟡 GDI drawing, side panel, menus
│
├── 🧪 tests/tests.cpp            ✅ 89 self-checking tests
├── 📊 tools/benchmark.cpp        ✅ BFS vs A* benchmark
├── 🖼️ docs/screenshot.png        picture used in this README
├── 🔨 build.bat                  one-command build (game, tests, benchmark)
├── 🙈 .gitignore                 build output and saved scores
└── 📄 README.md                  you are here
```

---

## 🛠️ Tech stack

| Layer | Technology | Why |
|---|---|---|
| Language | C++17 | Course language; STL containers for every data structure |
| Containers | `std::vector` · `std::queue` · `std::priority_queue` · `std::stack` · `std::unordered_map` · `std::unordered_set` | The structures from the proposal, straight from the standard library |
| Graphics | Windows GDI (comes with Windows) | No extra library to install or match to the compiler |
| Compiler | g++ (MinGW-w64), built with `-static` | The `.exe` runs on other Windows PCs without extra DLLs |
| Timing | `std::chrono::steady_clock` | Search times, frame time and FPS |
| Build | `build.bat` | One command, nothing else to install |

---

## ▶️ Getting started

### Prerequisites

**g++ (MinGW-w64)** for Windows. Check with `g++ --version`. If it is missing, install it in PowerShell:

```powershell
winget install BrechtSanders.WinLibs.POSIX.UCRT
```

Then close and reopen the terminal.

### Build and run

```powershell
.\build.bat run
```

| Command | What it does |
|---|---|
| `.\build.bat` | Builds `build\orb_runner.exe` |
| `.\build.bat run` | Builds and starts the game |
| `.\build.bat test` | Builds and runs the tests |
| `.\build.bat bench` | Builds and runs the BFS vs A\* benchmark |

High scores are saved in `scores.txt` next to the game.

> [!WARNING]
> **"Blocked by your organization's Device Guard policy"?** That message comes from Windows **Smart App Control**, which blocks programs that are not signed, including ones you compile yourself. It is a Windows security setting (Windows Security → App & browser control → Smart App Control). On many Windows versions it cannot be turned back on without resetting Windows, so decide carefully, or run the game on a PC where it is off.

---

## 🚦 Roadmap

The plan from the proposal, week by week:

```mermaid
flowchart LR
    W1["✅ Week 1 - Design<br/>maze layout, classes,<br/>data structures"]
    W2["✅ Week 2 - Core game<br/>grid, movement,<br/>pellets, scoring"]
    W3["✅ Week 3 - Hunter AI<br/>BFS, A*, chase,<br/>rest and scared"]
    W4["✅ Week 4 - Test and polish<br/>collisions, lives, menus,<br/>high-score table"]
    W5["🟡 Week 5 - Evaluate<br/>benchmark done;<br/>report and live demo"]
    W1 --> W2 --> W3 --> W4 --> W5

    classDef done fill:#16a34a,stroke:#14532d,color:#ffffff
    classDef partial fill:#f59e0b,stroke:#92400e,color:#111111
    class W1,W2,W3,W4 done
    class W5 partial
```

---

## 📝 Design notes

| Topic | Note |
|---|---|
| Graphics | The proposal planned SFML with a console fallback. SFML is not part of a normal compiler install and must match the exact compiler version, so this version uses the Windows GDI that every Windows PC already has. All game logic lives in `src/core`, so another graphics library could replace `src/win32` later. |
| Originality | The game name, mazes, hunter designs, colours and look are original to this project. |
| Look | A very simple interface with solid colours only, no gradients. |

---

<div align="center">

**Orb Runner** · Data Structures and Algorithms course project<br/>
<sub>Build with <code>.\build.bat run</code> · Tests with <code>.\build.bat test</code> · Benchmark with <code>.\build.bat bench</code></sub>

</div>
