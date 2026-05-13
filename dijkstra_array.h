#ifndef DIJKSTRA_ARRAY_H
#define DIJKSTRA_ARRAY_H

#include "graph.h"
#include "route_mode.h"
#include "result.h"

// Dizi tabanli Dijkstra ile en dusuk maliyetli rotayi bulur.
DijkstraResult dijkstraArray(
    Graph* graph,
    int start,
    int target,
    RouteMode mode
);

#endif
