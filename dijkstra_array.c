#include <stdio.h>
#include <stdlib.h>
#include <float.h>
#include <time.h>
#include "dijkstra_array.h"
#include "graph.h"
#include "cost.h"
#include "result.h"
#include "route_mode.h"

/*
   Ziyaret edilmemis dugumler arasinda en dusuk dist degerine sahip
   dugumun indeksini dondurur. Bulunamazsa -1 dondurur.
 */
static int findMinDistVertex(double* dist, int* visited, int vertexCount) {
    int minIndex = -1;
    double minVal = DBL_MAX;

    for (int i = 0; i < vertexCount; i++) {
        if (!visited[i] && dist[i] < minVal) {
            minVal = dist[i];
			minIndex = i;
        }
    }
    return minIndex;
}

DijkstraResult dijkstraArray(
    Graph* graph,
    int start,
    int target,
    RouteMode mode
) {
    DijkstraResult result;
    result.totalCost      = DBL_MAX;
    result.totalDistance  = 0.0;
    result.estimatedTime  = 0.0;
    result.totalFuel      = 0.0;
    result.path           = NULL;
    result.pathLength     = 0;
    result.visitedNodeCount  = 0;
    result.relaxationCount   = 0;
    result.executionTimeMs   = 0.0;

    if (!graph || start < 0 || start >= graph->vertexCount ||
        target < 0 || target >= graph->vertexCount) {
        fprintf(stderr, "Gecersiz dizi Dijkstra parametresi.\n");
        return result;
    }

    int n = graph->vertexCount;

    double* dist     = (double*)malloc(n * sizeof(double));
    int*    visited  = (int*)calloc(n, sizeof(int));
    int*    previous = (int*)malloc(n * sizeof(int));

    if (!dist || !visited || !previous) {
        fprintf(stderr, "Dijkstra (dizi) icin bellek ayrilamadi.\n");
        free(dist); free(visited); free(previous);
        return result;
    }

    for (int i = 0; i < n; i++) {
        dist[i]     = DBL_MAX;
        previous[i] = -1;
    }
    dist[start] = 0.0;

    clock_t startTime = clock();

    for (int iter = 0; iter < n; iter++) {
        int u = findMinDistVertex(dist, visited, n);
        if (u == -1 || dist[u] == DBL_MAX) break;

        visited[u] = 1;
        result.visitedNodeCount++;

        if (u == target) break;

        Edge* edge = graph->adjacencyList[u];
        while (edge) {
            int v = edge->destination;
            if (!visited[v]) {
                double cost = calculateCost(edge, mode);

                if (cost != DBL_MAX && dist[u] != DBL_MAX) {
                    double newDist = dist[u] + cost;
                    result.relaxationCount++;

                    if (newDist < dist[v]) {
                        dist[v]     = newDist;
                        previous[v] = u;
                    }
                }
            }
            edge = edge->next;
        }
    }

    clock_t endTime = clock();
    result.executionTimeMs =
        ((double)(endTime - startTime) / CLOCKS_PER_SEC) * 1000.0;

    // Hedefe rota yoksa erken don
    if (dist[target] == DBL_MAX) {
        fprintf(stderr, "Uyari: Hedef dugume ulasan rota bulunamadi.\n");
        free(dist); free(visited); free(previous);
        return result;
    }

    result.totalCost = dist[target];

    int pathCapacity = n;
    int* tempPath = (int*)malloc(pathCapacity * sizeof(int));
    if (!tempPath) {
        free(dist); free(visited); free(previous);
        return result;
    }

    int tempLen = 0;
    int current = target;
    while (current != -1) {
        tempPath[tempLen++] = current;
        current = previous[current];
    }

    result.pathLength = tempLen;
    result.path = (int*)malloc(tempLen * sizeof(int));
    if (!result.path) {
        free(dist); free(visited); free(previous); free(tempPath);
        return result;
    }
    for (int i = 0; i < tempLen; i++) {
        result.path[i] = tempPath[tempLen - 1 - i];
    }
    free(tempPath);

    /* Toplam mesafe, sure ve yakit hesapla */
    for (int i = 0; i < result.pathLength - 1; i++) {
        int from = result.path[i];
        int to   = result.path[i + 1];
        Edge* e  = graph->adjacencyList[from];
        while (e) {
            if (e->destination == to) {
                double edgeTime = 0.0;
                if (e->averageSpeed > 0.0) {
                    edgeTime = (e->distance / e->averageSpeed) * 60.0;
                }

                result.totalDistance += e->distance;
                result.totalFuel += (e->distance * e->fuelConsumption) / 100.0;
                result.estimatedTime += edgeTime;

                break;
            }
            e = e->next;
        }
    }

    free(dist);
    free(visited);
    free(previous);
    return result;
}
