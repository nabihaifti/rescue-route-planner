// test.cpp : first checks everything on a small graph, then checks the big town
#include <cmath>
#include <iostream>
#include "town.h"

int passed = 0, failed = 0;
void check(const std::string& name, bool ok) {
    ok ? passed++ : failed++;
    std::cout << (ok ? "PASS  " : "FAIL  ") << name << "\n";
}

// SMALL GRAPH, easy to check by hand:
//
//   Hospital(0) ---400--- (1) ---600--- Hospital(2)
//        |                 |
//       500               300
//        |                 |
//   Fire(3)  ----400---- (4) <--200--- Police(5)   (one way: 5 -> 4)
Town smallTown() {
    Town t;
    Graph& g = t.graph;
    g.addNode(0, 0); g.addNode(100, 0); g.addNode(200, 0);
    g.addNode(0, 100); g.addNode(100, 100); g.addNode(200, 100);
    g.addRoad(0, 1, 400); g.addRoad(1, 2, 600); g.addRoad(0, 3, 500);
    g.addRoad(1, 4, 300); g.addRoad(3, 4, 400);
    g.addRoad(5, 4, 200, true);
    g.addRoad(2, 5, 700);
    t.stations = {{0, AMBULANCE}, {2, AMBULANCE}, {3, FIRE_TRUCK}, {5, POLICE}};
    return t;
}

const EmergencyType& type(const std::string& name) {
    for (const EmergencyType& t : emergencyTypes())
        if (t.name == name) return t;
    return emergencyTypes()[0];
}

int main() {
    MinHeap h;
    for (int n : {5, 1, 9, 3, 7, 2}) h.push(n, n);
    std::vector<int> out;
    while (!h.empty()) out.push_back(h.pop().value);
    check("Heap gives smallest first", out == std::vector<int>{1, 2, 3, 5, 7, 9});

    Town t = smallTown();
    Spot middle = nearestSpot(t.graph, 50, 3);            // click near the middle of road 0-1
    check("Click lands in the middle of road 0-1", middle.a == 0 && middle.b == 1 && std::fabs(middle.t - 0.5) < 1e-9);

    Dispatch d = dispatch(t, middle, type("Medical"));
    check("Medical: ambulance comes 200 m from hospital 0", d.ok && d.coming[0].station == 0 && d.coming[0].length == 200);
    check("Medical: patient goes 200 m back", d.hasPatient && d.toHospital.length == 200);
    check("Original town is not changed", t.graph.nodes.size() == 6 && t.graph.roadLength(0, 1) == 400);

    d = dispatch(t, middle, type("Fire"));
    check("Fire: sends fire truck (700 m) and ambulance", d.coming.size() == 2 && d.coming[0].length == 700 && d.coming[1].length == 200);
    check("Fire: no hospital trip", !d.hasPatient);

    d = dispatch(t, middle, type("Robbery"));
    check("Robbery: police use the one-way road (700 m)", d.coming[0].length == 700);  // 200 + 300 + 200

    Spot oneWay = nearestSpot(t.graph, 110, 100);         // on the one-way road 5 -> 4, close to 4
    d = dispatch(t, oneWay, type("Medical"));
    check("On a one-way road: ambulance must enter from the start (880 m)",
          std::fabs(d.coming[0].length - 880) < 1e-6 && d.coming[0].path[d.coming[0].path.size() - 2] == 5);
    check("On a one-way road: patient leaves forwards (720 m)", std::fabs(d.toHospital.length - 720) < 1e-6);

    t.graph.toggleRoad(0, 1);
    check("Cannot reach a spot on a blocked road", !dispatch(t, middle, type("Medical")).ok);
    t.graph.toggleRoad(0, 1);
    t.graph.toggleRoad(1, 4);
    check("Blocked road: police take the long way", dispatch(t, middle, type("Robbery")).coming[0].length == 1300);  // 200+400+500+200

    EmergencyQueue q;
    q.add(3, 0, middle); q.add(1, 0, middle); q.add(2, 0, middle); q.add(1, 0, middle);
    std::vector<int> order;
    while (!q.empty()) order.push_back(q.next().id);
    check("Queue: critical first, then who called first", order == std::vector<int>{2, 4, 3, 1});

    // limited vehicles and the waiting list
    Town small = smallTown();                             // 1 fire station with 2 trucks
    EmergencyQueue calls;
    std::vector<Mission> out2;
    int fire = 5, robbery = 3;                            // "Pet rescue" needs a fire truck
    calls.add(1, fire, middle); calls.add(1, fire, middle); calls.add(1, fire, middle);
    calls.add(3, robbery, middle);
    sendNext(small, calls, out2); sendNext(small, calls, out2);
    check("Two fire trucks go out", small.stations[2].freeVehicles() == 0 && out2.size() == 2);
    SendResult r = sendNext(small, calls, out2);
    check("Stuck incident does not block the queue", r.sent && r.emergency.id == 4);
    check("It says why #3 had to wait", r.skipped.size() == 1 && r.skipped[0].problem == "every fire truck is busy");
    check("#3 stays on the waiting list", calls.list().size() == 1 && calls.list()[0].id == 3);
    finishMission(small, out2, 1);
    check("Finishing a job frees the truck", small.stations[2].freeVehicles() == 1);
    r = sendNext(small, calls, out2);
    check("Then #3 gets help", r.sent && r.emergency.id == 3 && calls.empty());
    finishMission(small, out2, 99);
    check("Finishing an unknown job changes nothing", out2.size() == 3);

    // the big town: every kind of emergency, in the middle of every road
    Town big = bigTown();
    check("Big town has 42 places", big.graph.nodes.size() == 42);
    bool allConnected = true;
    for (int i = 0; i < 42; i++)
        for (double x : dijkstra(big.graph, i).dist)
            if (x == FAR_AWAY) allConnected = false;
    check("Every place can reach every other place", allConnected);
    int tried = 0, worked = 0;
    for (int a = 0; a < 42; a++)
        for (const Road& r : big.graph.adj[a]) {
            const Node& p = big.graph.nodes[a];
            const Node& s = big.graph.nodes[r.to];
            Spot spot = nearestSpot(big.graph, (p.x + s.x) / 2, (p.y + s.y) / 2);
            for (const EmergencyType& e : emergencyTypes()) { tried++; worked += dispatch(big, spot, e).ok; }
        }
    check("Help reaches every road for every emergency type (" + std::to_string(tried) + " cases)", tried == worked);

    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed ? 1 : 0;
}
