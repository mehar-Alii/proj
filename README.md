# GeoRoute

GeoRoute is a C++ data-structures and graph-routing project for the UCP–Johar
Town road network. It includes custom arrays, linked lists, hash tables, a
binary min-heap, stack, queue, Dijkstra, A*, BFS, DFS, a console application,
and a local HTTP/browser interface.

## Project layout

- `headers/` — the complete custom data-structure and routing implementation.
- `data/` — `locations.csv` and directed `roads.csv` input data.
- `main.cpp` — console application.
- `server/GeoRouteServer.cpp` — Windows localhost HTTP server.
- `web/` — the single canonical browser source (`app.ts`) and generated
  browser script (`app.js`).
- `tests/` — structure and validation tests.

The CSV model stores each direction as a separate directed road. A row with
`one_way=no` must have a matching reverse row; the loader validates this rule.
Road IDs must be positive and unique.

## Build with CMake

From this directory in PowerShell:

```powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The server links against Windows Winsock and is intended for Windows.

## Build directly with MinGW

```powershell
g++ -std=c++17 -O2 -I. main.cpp -o main.exe
g++ -std=c++17 -O2 -I. AlgorithmTests.cpp -o AlgorithmTests.exe
g++ -std=c++17 -O2 -I. ScenarioTests.cpp -o ScenarioTests.exe
g++ -std=c++17 -O2 -I. tests\StructureTests.cpp -o tests\StructureTests.exe
g++ -std=c++17 -O2 -I. tests\ValidationTests.cpp -o tests\ValidationTests.exe
g++ -std=c++17 -O2 -I. server\GeoRouteServer.cpp -lws2_32 -o georoute_server.exe
```

Run the tests from the project directory because they use the relative
`data/` paths:

```powershell
.\AlgorithmTests.exe
.\ScenarioTests.exe
.\tests\StructureTests.exe
.\tests\ValidationTests.exe
```

## Run the applications

After the CMake build, use the binaries in `build/`:

```powershell
.\build\georoute.exe
.\build\georoute_server.exe
```

If you built directly with MinGW, use `main.exe` and `georoute_server.exe`
from the project directory instead.

Then open [http://127.0.0.1:8080](http://127.0.0.1:8080). The server exposes
health, statistics, location search, network data, route, algorithm comparison,
road inspection, road-status updates, and status reset endpoints.

Road-status changes are an in-memory simulation and reset when the server
restarts.
