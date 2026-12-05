// server.cpp : the web page asks questions, C++ answers them
#include <iostream>
#include <mutex>
#include "httplib.h"
#include "json.hpp"
#include "town.h"

using json = nlohmann::json;

Town town = bigTown();
EmergencyQueue waiting;
std::vector<Mission> active;                       // help that is out right now
std::mutex lock_;                                  // handle one request at a time

// "between Bakery and Library", or just "Bakery" if the spot is at the end of a road
std::string describe(const Spot& s) {
    if (s.t < 0.12) return "at " + town.graph.nodes[s.a].name;
    if (s.t > 0.88) return "at " + town.graph.nodes[s.b].name;
    return "between " + town.graph.nodes[s.a].name + " and " + town.graph.nodes[s.b].name;
}

// Everything the page needs in order to draw
json state() {
    const Graph& g = town.graph;
    json s = {{"nodes", json::array()}, {"roads", json::array()}, {"stations", json::array()},
              {"types", json::array()}, {"queue", json::array()}, {"active", json::array()}};
    for (const Node& n : g.nodes) s["nodes"].push_back({{"x", n.x}, {"y", n.y}, {"name", n.name}});
    for (int a = 0; a < (int)g.nodes.size(); a++) {
        for (const Road& r : g.adj[a]) {
            bool oneWay = g.roadLength(r.to, a) < 0;
            if (oneWay || a < r.to)                // list a two-way road only once
                s["roads"].push_back({{"a", a}, {"b", r.to}, {"length", r.length},
                                      {"oneWay", oneWay}, {"closed", g.isClosed(a, r.to)}});
        }
    }
    for (const Station& st : town.stations)
        s["stations"].push_back({{"node", st.node}, {"service", st.service},
                                 {"free", st.freeVehicles()}, {"total", st.total}});
    for (const Mission& m : active)
        s["active"].push_back({{"id", m.emergency.id}, {"type", m.emergency.type},
                               {"where", describe(m.emergency.spot)}});
    for (const EmergencyType& t : emergencyTypes()) s["types"].push_back(t.name);
    for (const Emergency& e : waiting.list())
        s["queue"].push_back({{"id", e.id}, {"severity", e.severity}, {"type", e.type},
                              {"x", e.spot.x}, {"y", e.spot.y}, {"where", describe(e.spot)}});
    return s;
}

json tripJson(const Trip& t, const Graph& map, int namedNode) {
    json points = json::array();
    for (int i : t.path) points.push_back({map.nodes[i].x, map.nodes[i].y});
    return {{"service", t.service}, {"station", town.graph.nodes[namedNode].name},
            {"length", t.length}, {"points", points}};
}

void reply(httplib::Response& res, const json& body) {
    res.set_content(body.dump(), "application/json");
}

double number(const httplib::Request& req, const char* name) {
    return std::stod(req.get_param_value(name));
}

// the point on a road that the user clicked; false if the click was nowhere near a road
bool clickedSpot(const httplib::Request& req, httplib::Response& res, Spot& spot) {
    spot = nearestSpot(town.graph, number(req, "x"), number(req, "y"));
    if (spot.away <= 40 * 40) return true;
    res.status = 400;
    reply(res, {{"error", "Please click on a road."}});
    return false;
}

int main() {
    httplib::Server server;
    if (!server.set_mount_point("/", "frontend")) {
        std::cout << "Run this program from the project folder (the one with 'frontend' inside).\n";
        return 1;
    }

    server.Get("/state", [](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> guard(lock_);
        reply(res, state());
    });

    server.Post("/reset", [](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> guard(lock_);
        town = bigTown();
        waiting = EmergencyQueue();
        active.clear();
        reply(res, state());
    });

    server.Post("/report", [](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> guard(lock_);
        Spot spot;
        if (!clickedSpot(req, res, spot)) return;
        int severity = std::max(1, std::min(3, (int)number(req, "severity")));
        int type = std::max(0, std::min((int)emergencyTypes().size() - 1, (int)number(req, "type")));
        waiting.add(severity, type, spot);
        reply(res, state());
    });

    server.Post("/block", [](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> guard(lock_);
        Spot spot;
        if (!clickedSpot(req, res, spot)) return;
        town.graph.toggleRoad(spot.a, spot.b);
        reply(res, state());
    });

    server.Post("/send", [](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> guard(lock_);
        json answer;
        SendResult r = sendNext(town, waiting, active);
        answer["skipped"] = json::array();
        for (const Skipped& k : r.skipped) answer["skipped"].push_back({{"id", k.id}, {"problem", k.problem}});
        if (!r.sent) {
            answer["message"] = r.skipped.empty() ? "Nobody is waiting. Click a road to report an emergency."
                                                  : "Nobody can be helped right now.";
        } else {
            const Emergency& e = r.emergency;
            const Dispatch& d = r.dispatch;
            answer["id"] = e.id;
            answer["type"] = emergencyTypes()[e.type].name;
            answer["where"] = describe(e.spot);
            answer["coming"] = json::array();
            for (const Trip& t : d.coming) answer["coming"].push_back(tripJson(t, d.map, t.station));
            if (d.hasPatient) answer["hospital"] = tripJson(d.toHospital, d.map, d.toHospital.station);
        }
        answer["state"] = state();
        reply(res, answer);
    });

    server.Post("/done", [](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> guard(lock_);
        finishMission(town, active, (int)number(req, "id"));
        reply(res, state());
    });

    std::cout << "Open http://localhost:8080 in your browser. Press Ctrl+C to stop.\n";
    if (!server.listen("127.0.0.1", 8080)) {
        std::cout << "Could not start. Close any older Rescue window first (port 8080 is in use).\n";
        return 1;
    }
}
