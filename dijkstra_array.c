#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <float.h>
#include <math.h>
#include <time.h>
#include "dijkstra_array.h"
#include "graph.h"
#include "cost.h"
#include "result.h"
#include "route_mode.h"

static int isValidMode(RouteMode mode) {
    return (mode == FASTEST || mode == ECONOMICAL || mode == SAFEST);
}

/*
   Ziyaret edilmemis dugumler arasinda en dusuk dist degerine sahip
   dugumun indeksini dondurur. Bulunamazsa -1 dondurur.
 */
static int findMinDistVertex(const double* dist, const int* visited, int vertexCount) {
    int minIndex = -1;
    double minVal = DBL_MAX;

    for (int i = 0; i < vertexCount; i++) {
        if (!visited[i] && isfinite(dist[i]) && dist[i] < minVal) {
            minVal = dist[i];
            minIndex = i;
        }
    }
    return minIndex;
}

static RouteStatus reconstructPathAndMetrics(
    int start,
    int target,
    int n,
    const int* previous,
    Edge* const* prevEdge,
    DijkstraResult* result
) {
    if (start == target) {
        result->path = (int*)malloc(sizeof(int));
        if (!result->path) {
            result->pathLength = 0;
            return ROUTE_ALLOC_ERROR;
        }
        result->path[0] = start;
        result->pathLength = 1;
        return ROUTE_OK;
    }

    int* tempPath = (int*)malloc((size_t)n * sizeof(int));
    if (!tempPath) {
        return ROUTE_ALLOC_ERROR;
    }

    int tempLen = 0;
    int current = target;
    while (current != -1) {
        if (current < 0 || current >= n || tempLen >= n) {
            /* Dongu veya sinir asimi korumasi */
            free(tempPath);
            return ROUTE_ALLOC_ERROR;
        }
        tempPath[tempLen++] = current;
        if (current == start) {
            break;
        }
        current = previous[current];
    }

    if (tempLen == 0 || tempPath[tempLen - 1] != start) {
        free(tempPath);
        return ROUTE_ALLOC_ERROR;
    }

    int* finalPath = (int*)malloc((size_t)tempLen * sizeof(int));
    if (!finalPath) {
        free(tempPath);
        return ROUTE_ALLOC_ERROR;
    }

    for (int i = 0; i < tempLen; i++) {
        finalPath[i] = tempPath[tempLen - 1 - i];
    }
    free(tempPath);

    /* Paralel kenarlarda dogru metrik: yalnizca secilen prevEdge kullanilir. */
    double totalDistance = 0.0;
    double estimatedTime = 0.0;
    double totalFuel = 0.0;

    for (int i = 1; i < tempLen; i++) {
        int to = finalPath[i];
        Edge* e = prevEdge[to];
        if (!e) {
            free(finalPath);
            return ROUTE_ALLOC_ERROR;
        }
        double edgeTime = calculateBaseTime(e);
        if (edgeTime == DBL_MAX) {
            free(finalPath);
            return ROUTE_OVERFLOW;
        }
        double edgeFuel = (e->distance * e->fuelConsumption) / 100.0;
        if (!isfinite(edgeFuel) || edgeFuel < 0.0) {
            free(finalPath);
            return ROUTE_OVERFLOW;
        }
        totalDistance += e->distance;
        estimatedTime += edgeTime;
        totalFuel += edgeFuel;
    }

    if (!isfinite(totalDistance) || !isfinite(estimatedTime) || !isfinite(totalFuel)) {
        free(finalPath);
        return ROUTE_OVERFLOW;
    }

    result->path = finalPath;
    result->pathLength = tempLen;
    result->totalDistance = totalDistance;
    result->estimatedTime = estimatedTime;
    result->totalFuel = totalFuel;
    return ROUTE_OK;
}

DijkstraResult dijkstraArray(
    Graph* graph,
    int start,
    int target,
    RouteMode mode
) {
    if (!graph || graph->vertexCount <= 0 || !graph->adjacencyList ||
        start < 0 || start >= graph->vertexCount ||
        target < 0 || target >= graph->vertexCount ||
        !isValidMode(mode)) {
        fprintf(stderr, "Gecersiz dizi Dijkstra parametresi.\n");
        return createEmptyResult(ROUTE_INVALID_INPUT);
    }

    int n = graph->vertexCount;
    if ((size_t)n > SIZE_MAX / sizeof(double) ||
        (size_t)n > SIZE_MAX / sizeof(Edge*)) {
        return createEmptyResult(ROUTE_ALLOC_ERROR);
    }

    DijkstraResult result = createEmptyResult(ROUTE_OK);

    double* dist     = (double*)malloc((size_t)n * sizeof(double));
    int*    visited  = (int*)calloc((size_t)n, sizeof(int));
    int*    previous = (int*)malloc((size_t)n * sizeof(int));
    Edge**  prevEdge = (Edge**)calloc((size_t)n, sizeof(Edge*));

    if (!dist || !visited || !previous || !prevEdge) {
        fprintf(stderr, "Dijkstra (dizi) icin bellek ayrilamadi.\n");
        free(dist); free(visited); free(previous); free(prevEdge);
        return createEmptyResult(ROUTE_ALLOC_ERROR);
    }

    for (int i = 0; i < n; i++) {
        dist[i]     = DBL_MAX;
        previous[i] = -1;
    }
    dist[start] = 0.0;

    clock_t startTime = clock();
    int overflowDetected = 0;

    for (int iter = 0; iter < n; iter++) {
        int u = findMinDistVertex(dist, visited, n);
        if (u == -1 || dist[u] == DBL_MAX) break;

        visited[u] = 1;
        result.visitedNodeCount++;
        result.metrics.settledNodes++;

        if (u == target) break;

        /* Graf algoritma sirasinda degistirilmez varsayimiyla Edge* izlenir. */
        Edge* edge = graph->adjacencyList[u];
        while (edge) {
            int v = edge->destination;
            result.metrics.inspectedEdges++;
            if (v >= 0 && v < n && !visited[v]) {
                double cost = calculateCost(edge, mode);

                if (cost != DBL_MAX && isfinite(cost) && cost >= 0.0) {
                    if (cost > DBL_MAX - dist[u]) {
                        overflowDetected = 1;
                    } else {
                        double newDist = dist[u] + cost;
                        if (!isfinite(newDist) || newDist >= DBL_MAX) {
                            overflowDetected = 1;
                        } else {
                            result.relaxationCount++;
                            if (newDist < dist[v]) {
                                dist[v]     = newDist;
                                previous[v] = u;
                                prevEdge[v] = edge;
                                result.metrics.successfulRelaxations++;
                            }
                        }
                    }
                }
            }
            edge = edge->next;
        }
    }

    clock_t endTime = clock();
    double elapsedMs = ((double)(endTime - startTime) / CLOCKS_PER_SEC) * 1000.0;

    if (dist[target] == DBL_MAX || !isfinite(dist[target])) {
        RouteStatus st = overflowDetected ? ROUTE_OVERFLOW : ROUTE_UNREACHABLE;
        if (st == ROUTE_UNREACHABLE) {
            fprintf(stderr, "Uyari: Hedef dugume ulasan rota bulunamadi.\n");
        }
        int vis = result.visitedNodeCount;
        int rel = result.relaxationCount;
        free(dist); free(visited); free(previous); free(prevEdge);
        result = createEmptyResult(st);
        result.visitedNodeCount = vis;
        result.relaxationCount = rel;
        result.executionTimeMs = elapsedMs;
        return result;
    }

    result.totalCost = dist[target];
    result.executionTimeMs = elapsedMs;

    RouteStatus recStatus = reconstructPathAndMetrics(start, target, n, previous, prevEdge, &result);
    if (recStatus != ROUTE_OK) {
        int vis = result.visitedNodeCount;
        int rel = result.relaxationCount;
        free(dist); free(visited); free(previous); free(prevEdge);
        result = createEmptyResult(recStatus);
        result.visitedNodeCount = vis;
        result.relaxationCount = rel;
        result.executionTimeMs = elapsedMs;
        return result;
    }

    free(dist);
    free(visited);
    free(previous);
    free(prevEdge);
    return result;
}
