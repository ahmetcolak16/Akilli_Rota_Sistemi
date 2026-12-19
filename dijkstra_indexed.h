#ifndef DIJKSTRA_INDEXED_H
#define DIJKSTRA_INDEXED_H

#include "graph.h"
#include "result.h"
#include "route_mode.h"

// Decrease-key destekli indeksli Min-Heap kullanan Dijkstra algoritmasi.
DijkstraResult dijkstraIndexed(
    Graph* graph,
    int start,
    int target,
    RouteMode mode
);

#endif
