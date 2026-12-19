#ifndef DIJKSTRA_BIDIRECTIONAL_H
#define DIJKSTRA_BIDIRECTIONAL_H

#include "graph.h"
#include "result.h"
#include "route_mode.h"

// Ileri ve geri arama yapan, indexed Min-Heap tabanli Bidirectional Dijkstra.
// Yonlu graflar icin ters graf guvenle olusturulur ve orijinal kenar ozellikleri korunur.
DijkstraResult dijkstraBidirectional(
    Graph* graph,
    int start,
    int target,
    RouteMode mode
);

#endif
