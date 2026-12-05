# Rescue Route Planner

A Data Structures and Algorithms project. Report incidents anywhere on a town's roads and
send the closest free ambulance, fire truck or police car.

- **Backend (C++17):** graph as an adjacency list, our own min-heap, Dijkstra, and a priority queue of incidents
- **Frontend:** HTML and JavaScript, which only draws the map

## Run (Windows, needs g++ from MinGW-w64)
1. `test.bat` runs the tests
2. `build.bat` builds the server
3. `run.bat` starts it and opens http://localhost:8080

See [GUIDE.md](GUIDE.md) for how it works.

Uses [cpp-httplib](https://github.com/yhirose/cpp-httplib) and [nlohmann/json](https://github.com/nlohmann/json).
