#ifndef PERFORMANCE_TEST_H
#define PERFORMANCE_TEST_H

#include "graph.h"
#include "route_mode.h"
#include "dijkstra_array.h"
#include "dijkstra_heap.h"
#include "result.h"

#include <time.h>
#include <stdlib.h>
#include <stdio.h>

Graph* generateRandomConnectedGraph(int vertexCount, int extraEdgeCount);
void runPerformanceTests(void);
double measureArrayDijkstraPerformance(
    Graph* graph,
    int startNode,
    int targetNode,
    RouteMode mode,
    int repeatCount
);
double measureHeapDijkstraPerformance(
    Graph* graph,
    int startNode,
    int targetNode,
    RouteMode mode,
    int repeatCount
);

#endif
