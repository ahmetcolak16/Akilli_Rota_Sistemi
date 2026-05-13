
#include <stdio.h>
#include <stdlib.h>
#include <float.h>
#include <time.h>
#include "dijkstra_heap.h"
#include "graph.h"
#include "cost.h"
#include "heap.h"
#include "result.h"
#include "route_mode.h"

DijkstraResult dijkstraHeap(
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
        fprintf(stderr, "Gecersiz heap Dijkstra parametresi.\n");
        return result;
    }

    int n = graph->vertexCount;

    double* dist     = (double*)malloc(n * sizeof(double));
    int*    previous = (int*)malloc(n * sizeof(int));

    if (!dist || !previous) {
        fprintf(stderr, "Dijkstra (heap) icin bellek ayrilamadi.\n");
        free(dist); free(previous);
        return result;
    }

    for (int i = 0; i < n; i++) {
        dist[i]     = DBL_MAX;
        previous[i] = -1;
    }
    dist[start] = 0.0;

    /*
     * Heap kapasitesi: her relaxation yeni bir kayit ekleyebilir.
     * Guvenceli ust sinir olarak kenar sayisinin iki kati + n kullanilir.
     * Basitlik icin n*n aliyoruz; insertHeap zaten realloc ile buyuyor.
     */
    MinHeap* heap = createMinHeap(n * 2);
    if (!heap) {
        free(dist); free(previous);
        return result;
    }
    insertHeap(heap, start, 0.0);

    clock_t startTime = clock();

    while (!isHeapEmpty(heap)) {
        HeapNode current = extractMin(heap);
        int u            = current.vertex;

        /*
         * Guncel olmayan kayit kontrolu.
         * decreaseKey yerine "lazy deletion" yaklasimi kullanilir.
         */
        if (current.distance > dist[u]) {
            continue;
        }

        result.visitedNodeCount++;

        if (u == target) break;

        Edge* edge = graph->adjacencyList[u];
        while (edge) {
            int v         = edge->destination;
            double cost   = calculateCost(edge, mode);
            
            /* Sonsuz maliyet kontrolu */
            if (cost != DBL_MAX && dist[u] != DBL_MAX) {
                double newDist = dist[u] + cost;
                result.relaxationCount++;

                if (newDist < dist[v]) {
                    dist[v]     = newDist;
                    previous[v] = u;
                    insertHeap(heap, v, newDist);
                }
            }
            edge = edge->next;
        }
    }

    clock_t endTime = clock();
    result.executionTimeMs =
        ((double)(endTime - startTime) / CLOCKS_PER_SEC) * 1000.0;

    freeHeap(heap);

    if (dist[target] == DBL_MAX) {
        fprintf(stderr, "Hedef dugume ulasan rota bulunamadi...\n");
        free(dist); free(previous);
        return result;
    }

    result.totalCost = dist[target];

    int* tempPath = (int*)malloc(n * sizeof(int));
    if (!tempPath) {
        free(dist); free(previous);
        return result;
    }

    int tempLen = 0;
    int cur = target;
    while (cur != -1) {
        tempPath[tempLen++] = cur;
        cur = previous[cur];
    }

    result.pathLength = tempLen;
    result.path = (int*)malloc(tempLen * sizeof(int));
    if (!result.path) {
        free(dist); free(previous); free(tempPath);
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
    free(previous);
    return result;
}
