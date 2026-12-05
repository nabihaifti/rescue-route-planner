// town.h : our map. 42 places, the roads between them, and the rescue stations.
// To change the town, only this file needs editing.
#pragma once
#include <cmath>
#include "rescue.h"

// road length in metres, worked out from the drawing (1 map unit = 3 metres)
inline void connect(Graph& g, int a, int b, bool oneWay = false) {
    double dx = g.nodes[a].x - g.nodes[b].x, dy = g.nodes[a].y - g.nodes[b].y;
    g.addRoad(a, b, std::round(std::sqrt(dx * dx + dy * dy) * 3), oneWay);
}

inline Town bigTown() {
    Town t;
    Graph& g = t.graph;

    // places: x, y, name            (number in the comment = node number of the first one)
    g.addNode( 80, 70,"Hill View");        g.addNode(255, 85,"Library");          g.addNode( 430, 65,"Rose Hospital");    //  0
    g.addNode(600, 90,"Toy Shop");         g.addNode(790, 65,"Flower Market");    g.addNode( 955, 85,"Museum");           //  3
    g.addNode(1120,70,"Lakeside");                                                                                        //  6
    g.addNode( 95,205,"Bakery");           g.addNode(245,190,"North Police");     g.addNode( 440,210,"Book Nook");        //  7
    g.addNode(610,195,"Clock Tower");      g.addNode(775,210,"North Fire");       g.addNode( 975,195,"Art School");       // 10
    g.addNode(1110,210,"Tea House");                                                                                      // 13
    g.addNode( 75,325,"Pet Clinic");       g.addNode(260,310,"Post Office");      g.addNode( 420,330,"Candy Store");      // 14
    g.addNode(620,315,"Town Hall");        g.addNode(800,330,"Cinema");           g.addNode( 950,310,"Sunny Hospital");   // 17
    g.addNode(1125,325,"Bird Park");                                                                                      // 20
    g.addNode( 90,520,"River Walk");       g.addNode(250,535,"Fish Market");      g.addNode( 445,515,"South Fire");       // 21
    g.addNode(605,530,"Bridge Cafe");      g.addNode(780,515,"Music Hall");       g.addNode( 970,535,"Bank");             // 24
    g.addNode(1115,520,"Orchard");                                                                                        // 27
    g.addNode( 80,650,"Tulip Hospital");   g.addNode(265,635,"School");           g.addNode( 425,655,"Playground");       // 28
    g.addNode(620,640,"Central Mall");     g.addNode(795,655,"South Police");     g.addNode( 955,635,"Pottery");          // 31
    g.addNode(1120,650,"Windmill");                                                                                       // 34
    g.addNode( 95,775,"Farm");             g.addNode(245,765,"Stadium");          g.addNode( 440,780,"Pizza Corner");     // 35
    g.addNode(605,765,"Bus Stop");         g.addNode(785,780,"Garden Homes");     g.addNode( 975,765,"Ice Cream");        // 38
    g.addNode(1110,775,"Train Station");                                                                                  // 41

    // roads going left to right
    int across[][2] = {{0,1},{1,2},{2,3},{3,4},{5,6},
                       {7,8},{8,9},{9,10},{10,11},{11,12},
                       {14,15},{16,17},{18,19},{19,20},
                       {21,22},{22,23},{23,24},{24,25},{25,26},{26,27},
                       {28,29},{29,30},{30,31},{32,33},{33,34},
                       {35,36},{36,37},{37,38},{39,40},{40,41}};
    // roads going up and down (15-22, 17-24 and 19-26 are the bridges over the river)
    int down[][2] = {{0,7},{1,8},{2,9},{3,10},{4,11},{5,12},{6,13},
                     {7,14},{8,15},{10,17},{11,18},{12,19},{13,20},
                     {15,22},{17,24},{19,26},
                     {21,28},{22,29},{23,30},{24,31},{25,32},{26,33},{27,34},
                     {28,35},{30,37},{31,38},{32,39},{34,41}};
    // diagonal shortcuts
    int slant[][2] = {{0,8},{12,20},{25,33},{28,36},{9,15},{4,12}};

    for (auto& r : across) connect(g, r[0], r[1]);
    for (auto& r : down)   connect(g, r[0], r[1]);
    for (auto& r : slant)  connect(g, r[0], r[1]);

    // one-way roads (drive only from the first place to the second)
    connect(g, 15, 16, true);
    connect(g, 17, 18, true);
    connect(g, 31, 32, true);
    connect(g, 11, 17, true);

    t.stations = {{2, AMBULANCE}, {19, AMBULANCE}, {28, AMBULANCE},
                  {11, FIRE_TRUCK}, {23, FIRE_TRUCK},
                  {8, POLICE}, {32, POLICE}};
    return t;
}
