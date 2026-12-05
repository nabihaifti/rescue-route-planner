// rescue.h : all the data structures and algorithms
#pragma once
#include <algorithm>
#include <set>
#include <string>
#include <utility>
#include <vector>

const double FAR_AWAY = 1e18;   // means "cannot be reached"

// 1. MIN-HEAP : always gives back the item with the smallest key
struct HeapItem { double key; int value; };

class MinHeap {
public:
    std::vector<HeapItem> items;

    bool empty() const { return items.empty(); }

    void push(double key, int value) {
        items.push_back({key, value});
        int i = (int)items.size() - 1;
        while (i > 0) {                                   // bubble up
            int parent = (i - 1) / 2;
            if (items[parent].key <= items[i].key) break;
            std::swap(items[i], items[parent]);
            i = parent;
        }
    }

    HeapItem pop() {                                      // only call if not empty
        HeapItem top = items[0];
        items[0] = items.back();
        items.pop_back();
        int i = 0, n = (int)items.size();
        while (true) {                                    // bubble down
            int left = 2 * i + 1, right = 2 * i + 2, small = i;
            if (left < n && items[left].key < items[small].key) small = left;
            if (right < n && items[right].key < items[small].key) small = right;
            if (small == i) break;
            std::swap(items[i], items[small]);
            i = small;
        }
        return top;
    }
};

// 2. GRAPH : places are nodes, roads are edges, stored as an adjacency list
struct Node { double x, y; std::string name; };
struct Road { int to; double length; };

class Graph {
public:
    std::vector<Node> nodes;
    std::vector<std::vector<Road>> adj;                   // adj[i] = roads leaving node i
    std::set<std::pair<int, int>> closed;                 // blocked roads

    int addNode(double x, double y, const std::string& name = "") {
        nodes.push_back({x, y, name});
        adj.push_back({});
        return (int)nodes.size() - 1;
    }
    void addRoad(int a, int b, double length, bool oneWay = false) {
        adj[a].push_back({b, length});
        if (!oneWay) adj[b].push_back({a, length});
    }
    // length of the road from a to b, or -1 if you cannot drive that way
    double roadLength(int a, int b) const {
        for (const Road& r : adj[a])
            if (r.to == b) return r.length;
        return -1;
    }
    void removeRoad(int a, int b) {                       // removes the direction a -> b
        for (size_t i = 0; i < adj[a].size(); i++)
            if (adj[a][i].to == b) { adj[a].erase(adj[a].begin() + i); return; }
    }
    static std::pair<int, int> roadId(int a, int b) { return {std::min(a, b), std::max(a, b)}; }
    void toggleRoad(int a, int b) {
        auto id = roadId(a, b);
        if (closed.count(id)) closed.erase(id);
        else closed.insert(id);
    }
    bool isClosed(int a, int b) const { return closed.count(roadId(a, b)) > 0; }
};

// 3. DIJKSTRA : shortest distance from start to every other node
struct Search { std::vector<double> dist; std::vector<int> prev; };

inline Search dijkstra(const Graph& g, int start) {
    Search s;
    s.dist.assign(g.nodes.size(), FAR_AWAY);
    s.prev.assign(g.nodes.size(), -1);
    MinHeap heap;
    s.dist[start] = 0;
    heap.push(0, start);

    while (!heap.empty()) {
        HeapItem top = heap.pop();
        int u = top.value;
        if (top.key > s.dist[u]) continue;                // old entry, skip it
        for (const Road& road : g.adj[u]) {
            if (g.isClosed(u, road.to)) continue;
            double newDist = s.dist[u] + road.length;
            if (newDist < s.dist[road.to]) {              // found a shorter way
                s.dist[road.to] = newDist;
                s.prev[road.to] = u;
                heap.push(newDist, road.to);
            }
        }
    }
    return s;
}

// Walk backwards through prev[] to rebuild the route
inline std::vector<int> pathTo(const std::vector<int>& prev, int end) {
    std::vector<int> path;
    for (int at = end; at != -1; at = prev[at]) path.push_back(at);
    std::reverse(path.begin(), path.end());
    return path;
}

// 4. A SPOT ANYWHERE ON A ROAD
// It is on the road between a and b. t says how far along: 0 = at a, 1 = at b, 0.5 = middle.
struct Spot { int a = -1, b = -1; double t = 0, x = 0, y = 0, away = FAR_AWAY; };

// Find the closest point on any road to where the user clicked (checks every road)
inline Spot nearestSpot(const Graph& g, double x, double y) {
    Spot best;
    for (int a = 0; a < (int)g.nodes.size(); a++) {
        for (const Road& r : g.adj[a]) {
            const Node& p = g.nodes[a];
            const Node& q = g.nodes[r.to];
            double dx = q.x - p.x, dy = q.y - p.y, len2 = dx * dx + dy * dy;
            double t = len2 > 0 ? ((x - p.x) * dx + (y - p.y) * dy) / len2 : 0;
            t = std::max(0.0, std::min(1.0, t));
            double sx = p.x + t * dx, sy = p.y + t * dy;
            double away = (sx - x) * (sx - x) + (sy - y) * (sy - y);   // squared distance
            if (away < best.away) best = {a, r.to, t, sx, sy, away};
        }
    }
    return best;
}

// Cut the road at the spot and put a new node there. We work on a COPY of the map.
inline int addSpot(Graph& g, const Spot& s) {
    double forward = g.roadLength(s.a, s.b);              // a -> b
    double backward = g.roadLength(s.b, s.a);             // b -> a (-1 on one-way roads)
    int n = g.addNode(s.x, s.y);
    if (forward >= 0) {
        g.removeRoad(s.a, s.b);
        g.addRoad(s.a, n, forward * s.t, true);
        g.addRoad(n, s.b, forward * (1 - s.t), true);
    }
    if (backward >= 0) {
        g.removeRoad(s.b, s.a);
        g.addRoad(s.b, n, backward * (1 - s.t), true);
        g.addRoad(n, s.a, backward * s.t, true);
    }
    if (g.isClosed(s.a, s.b)) {                           // both halves of a blocked road stay blocked
        g.toggleRoad(s.a, n);
        g.toggleRoad(n, s.b);
    }
    return n;
}

// 5. STATIONS AND EMERGENCY TYPES
enum Service { AMBULANCE = 0, FIRE_TRUCK = 1, POLICE = 2 };
struct Station {
    int node; Service service;
    int total = 2, busy = 0;                              // each station owns 2 vehicles
    int freeVehicles() const { return total - busy; }
};
const char* const VEHICLE_NAMES[] = {"ambulance", "fire truck", "police car"};

struct EmergencyType { std::string name; std::vector<Service> needs; bool toHospital; };

inline const std::vector<EmergencyType>& emergencyTypes() {
    static const std::vector<EmergencyType> types = {
        {"Medical",       {AMBULANCE},             true},
        {"Fire",          {FIRE_TRUCK, AMBULANCE}, false},
        {"Road accident", {AMBULANCE, POLICE},     true},
        {"Robbery",       {POLICE},                false},
        {"Gas leak",      {FIRE_TRUCK, POLICE},    false},
        {"Pet rescue",    {FIRE_TRUCK},            false},
    };
    return types;
}

struct Town { Graph graph; std::vector<Station> stations; };

// 6. DISPATCH : for every service needed, the closest station sends help
struct Trip { Service service; int station = -1; double length = FAR_AWAY; std::vector<int> path; };

struct Dispatch {
    bool ok = true;
    std::string problem;            // why help could not be sent
    Graph map;                      // copy of the town with the spot added
    std::vector<Trip> coming;       // vehicles driving to the emergency
    bool hasPatient = false;
    Trip toHospital;
};

inline Dispatch dispatch(const Town& town, const Spot& spot, const EmergencyType& type) {
    Dispatch d;
    d.map = town.graph;
    int here = addSpot(d.map, spot);

    for (Service service : type.needs) {
        Trip best{service};
        bool anyFree = false;
        for (const Station& st : town.stations) {
            if (st.service != service || st.freeVehicles() == 0) continue;
            anyFree = true;
            Search s = dijkstra(d.map, st.node);
            if (s.dist[here] < best.length) best = {service, st.node, s.dist[here], pathTo(s.prev, here)};
        }
        if (best.station == -1) {
            d.ok = false;
            d.problem = anyFree ? "a road is blocked"
                                : "every " + std::string(VEHICLE_NAMES[service]) + " is busy";
        }
        d.coming.push_back(best);
    }

    if (type.toHospital) {
        d.hasPatient = true;
        d.toHospital = {AMBULANCE};
        Search s = dijkstra(d.map, here);
        for (const Station& st : town.stations) {
            if (st.service == AMBULANCE && s.dist[st.node] < d.toHospital.length)
                d.toHospital = {AMBULANCE, st.node, s.dist[st.node], pathTo(s.prev, st.node)};
        }
        if (d.toHospital.station == -1) {
            d.ok = false;
            d.problem = "no open road to a hospital";
        }
    }
    return d;
}

// 7. EMERGENCY QUEUE : most severe first (1 = critical); ties go to who called first
struct Emergency { int id, severity, type; Spot spot; };

class EmergencyQueue {
    MinHeap heap;
    std::vector<Emergency> all;                           // all[id - 1] = that emergency
    static double key(const Emergency& e) { return e.severity * 1000000.0 + e.id; }
public:
    void add(int severity, int type, const Spot& spot) {
        Emergency e{(int)all.size() + 1, severity, type, spot};
        all.push_back(e);
        heap.push(key(e), e.id);
    }
    bool empty() const { return heap.empty(); }
    Emergency next() { return all[heap.pop().value - 1]; }    // only call if not empty
    void putBack(const Emergency& e) { heap.push(key(e), e.id); }
    std::vector<Emergency> list() const {                 // waiting list, in serving order
        MinHeap copy = heap;
        std::vector<Emergency> result;
        while (!copy.empty()) result.push_back(all[copy.pop().value - 1]);
        return result;
    }
};

// 8. SENDING HELP AND GETTING VEHICLES BACK
struct Mission { Emergency emergency; std::vector<int> stations; };   // stations that lent a vehicle

struct Skipped { int id; std::string problem; };
struct SendResult {
    bool sent = false;
    Emergency emergency{};
    Dispatch dispatch;
    std::vector<Skipped> skipped;   // more urgent incidents that cannot be helped right now
};

inline void changeBusy(Town& town, int node, int amount) {
    for (Station& st : town.stations)
        if (st.node == node) st.busy += amount;
}

// Serve the most urgent incident that CAN be helped, so one stuck incident never blocks the rest
inline SendResult sendNext(Town& town, EmergencyQueue& waiting, std::vector<Mission>& active) {
    SendResult result;
    std::vector<Emergency> putAside;
    while (!waiting.empty() && !result.sent) {
        Emergency e = waiting.next();
        Dispatch d = dispatch(town, e.spot, emergencyTypes()[e.type]);
        if (!d.ok) {
            putAside.push_back(e);
            result.skipped.push_back({e.id, d.problem});
            continue;
        }
        Mission m{e, {}};
        for (const Trip& t : d.coming) {
            changeBusy(town, t.station, 1);
            m.stations.push_back(t.station);
        }
        active.push_back(m);
        result.sent = true;
        result.emergency = e;
        result.dispatch = d;
    }
    for (const Emergency& e : putAside) waiting.putBack(e);   // they keep their old place
    return result;
}

// The job is done: vehicles go back to their stations
inline void finishMission(Town& town, std::vector<Mission>& active, int id) {
    for (size_t i = 0; i < active.size(); i++) {
        if (active[i].emergency.id != id) continue;
        for (int node : active[i].stations) changeBusy(town, node, -1);
        active.erase(active.begin() + i);
        return;
    }
}
