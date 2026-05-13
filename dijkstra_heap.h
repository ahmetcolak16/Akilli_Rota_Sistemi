#ifndef DIJKSTRA_HEAP_H
#define DIJKSTRA_HEAP_H

#include "graph.h"
#include "route_mode.h"
#include "result.h"

// Min-Heap tabanli Dijkstra ile en dusuk maliyetli rotayi bulur.
DijkstraResult dijkstraHeap(
    Graph* graph,
    int start,
    int target,
    RouteMode mode
);

#endif
