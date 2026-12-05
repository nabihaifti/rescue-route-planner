# Rescue Route Planner: guide

## Run it (Windows)
1. Close any older black window from the previous version.
2. Unzip the folder (do not run it from inside the zip).
3. Double-click `run.bat`. Your browser opens at http://localhost:8080. Keep the black window open.
4. After you change any C++ code: close the black window, double-click `build.bat`, then `run.bat`.

`build.bat` and `test.bat` need the g++ compiler (MinGW-w64).

## Use it
1. Choose the type of incident and how bad it is.
2. Click anywhere on a road to report it. Add as many as you like.
3. Press **Send help!** to serve the most severe one first.
4. Each station has 2 vehicles. Press **Done** under *Help on the way* to bring them back.
5. **Block a road** then click a road to close it. Click again to open it.

If the most severe incident cannot be helped (road blocked, or vehicles busy), it keeps its place
in the list and the next one that can be helped is served.

| Incident | Who is sent | Patient to hospital? |
|---|---|---|
| Medical | ambulance | yes |
| Fire | fire truck, ambulance | no |
| Road accident | ambulance, police | yes |
| Robbery | police | no |
| Gas leak | fire truck, police | no |
| Pet rescue | fire truck | no |

The town: 42 places, a river with 3 bridges, 4 one-way roads, 3 hospitals, 2 fire stations, 2 police stations.

## Test on the small graph
Double-click `test.bat`. It should end with `23 passed, 0 failed`.
The small graph is drawn in a comment in `backend/test.cpp`. Try one by hand: an incident in the middle of road 0-1
(400 m) is 200 m from Hospital 0, so the ambulance travels 200 m.

The last tests check the big town: every incident type, in the middle of every road, can be reached.

## How it works
    Web page (frontend)  --asks-->  C++ server (backend)  --answers-->  Web page draws it
The page only draws. All data structures and route finding are in C++.

| File | What is in it |
|---|---|
| backend/rescue.h | heap, graph, Dijkstra, spot on a road, incident types, dispatch, queue (**study this one**) |
| backend/town.h | the map: places, roads, stations (edit this to change the town) |
| backend/server.cpp | connects the web page to the C++ code |
| backend/test.cpp | tests |
| backend/httplib.h, json.hpp | ready-made libraries (cpp-httplib, nlohmann/json). No need to study their insides |
| frontend/ | the cute web page |

## Data structures and algorithms
V = number of places, E = number of roads.

| Thing | Simple explanation | Cost |
|---|---|---|
| Graph, adjacency list | each place keeps a list of roads leaving it | memory O(V + E) |
| Min-heap (written by us) | a tree in an array; smallest key is always on top | push and pop O(log n) |
| Dijkstra | keep taking the closest unfinished place and improve its neighbours | O((V + E) log V) |
| prev array | remembers where we came from; walk it backwards to get the route | O(route length) |
| Priority queue of incidents | uses our heap: severity first, then who called first | O(log n) |
| Set | stores blocked roads | O(log n) |
| Vector of missions | remembers which stations lent vehicles | O(n) to find one |
| Nearest spot on a road | checks every road and finds the closest point | O(E) |
| Adding the spot | copy the graph, cut the road in two, put a new node in the middle | O(V + E) |

## Reporting anywhere on a road (the clever part)
Dijkstra only works between nodes, but an incident can happen halfway along a road.
So we remember `t`, how far along the road it is (0 = start, 1 = end). When sending help we
**copy** the graph, remove that road, add a node at the spot, and connect it to both ends with
lengths `length * t` and `length * (1 - t)`. One-way roads stay one-way. The real map is never changed.

## One incident, step by step
1. You click. C++ finds the closest point on a road.
2. The incident goes into the priority queue.
3. **Send help!** takes the most severe one that can be helped. Others are put back.
4. The spot is added to a copy of the graph.
5. For each vehicle needed, Dijkstra runs from every station of that kind; the closest one is sent.
6. If there is a patient, Dijkstra runs from the spot to find the closest hospital.
7. The page draws the routes.

## Questions your teacher may ask
- **Why a graph?** Roads connect places, which is exactly nodes and edges.
- **Why an adjacency list, not a matrix?** Each place has only a few roads, so a matrix would be mostly empty.
- **Why Dijkstra, not BFS?** BFS counts steps. Our roads have different lengths.
- **Why a heap?** To get the closest place quickly instead of searching all of them.
- **What is `if (top.key > s.dist[u]) continue`?** The heap can hold an older, longer entry. We skip it.
- **Can Dijkstra use negative lengths?** No. Road lengths are never negative.
- **How are one-way roads handled?** The edge is added in one direction only.
- **Why did a nearby hospital not send the ambulance?** Check for a one-way road or a blocked road.
- **What if no vehicle is free?** The incident waits in the priority queue and the next possible one is served.
- **Could a minor incident go before a critical one?** Only when the critical one cannot be helped at that moment.
- **How could it be faster?** Run Dijkstra once from the spot on a reversed graph, instead of once per station.
- **Where do road lengths come from?** The distance on the drawing; 1 map unit is 3 metres.

## Limits (say these honestly)
The town is made up, times assume 40 km/h, there is no live traffic, vehicles come back only when you press Done, and the return drive is not simulated.
