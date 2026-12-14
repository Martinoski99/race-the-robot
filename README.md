# race-the-robot

C++ course project (Athens). A small maze game with SDL2: you race a robot
to the goal. Whoever gets there first wins.

## Play

At the start the console asks for a level:

- `1` easy: greedy robot, fast but takes detours
- `2` hard: BFS robot, always the shortest path but slower

Then click into the game window.

- Arrow keys: move
- 1 / 2: new race after the end
- Esc: quit

You are the blue block, the robot is grey with an antenna, green is the goal,
red is the start.

## Build

Open `race-the-robot.sln` in Visual Studio, set `race-the-robot` as startup
project and press F5. SDL2 is included in the repo.

## C++ concepts

- **Classes:** `Grid`, `Planner`, `GreedyPlanner`, `BFSPlanner`
- **Inheritance with virtual methods:** `Planner` is an abstract base class with
  a virtual `next_step`, both planners inherit from it and override it
- **Templates:** `Vec2<T>` for positions, `Grid<T>` for the map
- **Exceptions:** `load_map` throws a `std::runtime_error` if the map file is
  missing or wrong, `main` catches it
- **STL:** `std::vector`, `std::queue`, `std::string`, `std::ifstream`