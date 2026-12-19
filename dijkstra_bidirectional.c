#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <float.h>
#include <math.h>
#include <time.h>

#include "dijkstra_bidirectional.h"
#include "indexed_heap.h"
#include "cost.h"

static int isValidMode(RouteMode mode) {
    return (mode == FASTEST || mode == ECONOMICAL || mode == SAFEST);
}

/*
 * Orijinal grafin ters kenarlarini olusturur.
 * Her ters kenar (v -> u), orijinal (u -> v) kenarinin tum fiziksel
 * ozelliklerini birebir korur. Kismi tahsis hatasinda NULL doner ve
 * ayrilan tum bellek serbest birakilir.
 */
static Graph* buildReverseGraph(const Graph* graph) {
    Graph* rev = createGraph(graph->vertexCount);
    if (!rev) {
        return NULL;
    }

    for (int u = 0; u < graph->vertexCount; u++) {
        Edge* e = graph->adjacencyList[u];
        while (e) {
            int v = e->destination;
            if (v >= 0 && v < graph->vertexCount) {
                if (!addEdge(rev, v, u,
                             e->distance,
                             e->averageSpeed,
                             e->trafficDensity,
                             e->roadWork,
                             e->accidentRisk,
                             e->fuelConsumption)) {
                    freeGraph(rev);
                    return NULL;
                }
            }
            e = e->next;
        }
    }

    return rev;
}

static inline void updateMaxConcurrentHeap(AlgorithmMetrics* m, const IndexedMinHeap* hf, const IndexedMinHeap* hb) {
    uint64_t total = (uint64_t)hf->size + (uint64_t)hb->size;
    if (total > m->maxHeapSize) {
        m->maxHeapSize = total;
    }
}

/*
 * Matematiksel olarak guvenli ve tasmaya karsi korumali durdurma kosulu:
 * Gecerli bir tam yol (mu < DBL_MAX) bulundugunda,
 *   minF + minB >= mu
 * saglaniyorsa daha kisa bir tam yol bulunamaz.
 */
static inline int shouldStopSearch(
    double mu,
    const IndexedMinHeap* heapF,
    const IndexedMinHeap* heapB
) {
    int emptyF = isIndexedHeapEmpty(heapF);
    int emptyB = isIndexedHeapEmpty(heapB);

    if (mu == DBL_MAX) {
        return (emptyF || emptyB);
    }

    if (emptyF || emptyB) {
        return 1;
    }

    double minF = indexedHeapPeekMin(heapF).distance;
    double minB = indexedHeapPeekMin(heapB).distance;

    if (minF > DBL_MAX - minB) {
        return 1;
    }

    return (minF + minB >= mu);
}

static inline void tryUpdateMeet(
    int v,
    const double* distF,
    const double* distB,
    double* mu,
    int* meetNode,
    int* overflowDetected
) {
    if (distF[v] == DBL_MAX || distB[v] == DBL_MAX) {
        return;
    }
    if (distF[v] > DBL_MAX - distB[v]) {
        *overflowDetected = 1;
        return;
    }
    double cand = distF[v] + distB[v];
    if (!isfinite(cand) || cand >= DBL_MAX) {
        *overflowDetected = 1;
        return;
    }
    if (cand < *mu) {
        *mu = cand;
        *meetNode = v;
    }
}

static RouteStatus reconstructBidirectionalPath(
    int start,
    int target,
    int meetNode,
    int n,
    const int* prevF,
    Edge* const* prevEdgeF,
    const int* prevB,
    Edge* const* prevEdgeB,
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

    if (meetNode < 0 || meetNode >= n) {
        return ROUTE_UNREACHABLE;
    }

    int* fwdRev = (int*)malloc((size_t)n * sizeof(int));
    int* bwdSeq = (int*)malloc((size_t)n * sizeof(int));
    if (!fwdRev || !bwdSeq) {
        free(fwdRev);
        free(bwdSeq);
        return ROUTE_ALLOC_ERROR;
    }

    /* Ileri parca: meetNode -> ... -> start */
    int fwdLen = 0;
    int cur = meetNode;
    while (cur != -1) {
        if (cur < 0 || cur >= n || fwdLen >= n) {
            free(fwdRev);
            free(bwdSeq);
            return ROUTE_ALLOC_ERROR;
        }
        fwdRev[fwdLen++] = cur;
        if (cur == start) break;
        cur = prevF[cur];
    }
    if (fwdLen == 0 || fwdRev[fwdLen - 1] != start) {
        free(fwdRev);
        free(bwdSeq);
        return ROUTE_ALLOC_ERROR;
    }

    /* Geri parca: meetNode'dan sonra target'a kadar (meetNode tekrarlanmaz) */
    int bwdLen = 0;
    cur = meetNode;
    while (cur != target) {
        int next = prevB[cur];
        if (next < 0 || next >= n || bwdLen >= n) {
            free(fwdRev);
            free(bwdSeq);
            return ROUTE_ALLOC_ERROR;
        }
        bwdSeq[bwdLen++] = next;
        cur = next;
    }

    int totalLen = fwdLen + bwdLen;
    if (totalLen <= 0 || totalLen > n) {
        free(fwdRev);
        free(bwdSeq);
        return ROUTE_ALLOC_ERROR;
    }

    int* finalPath = (int*)malloc((size_t)totalLen * sizeof(int));
    if (!finalPath) {
        free(fwdRev);
        free(bwdSeq);
        return ROUTE_ALLOC_ERROR;
    }

    for (int i = 0; i < fwdLen; i++) {
        finalPath[i] = fwdRev[fwdLen - 1 - i];
    }
    for (int i = 0; i < bwdLen; i++) {
        finalPath[fwdLen + i] = bwdSeq[i];
    }

    free(fwdRev);
    free(bwdSeq);

    /* Paralel kenarlarda dogru fiziksel metrikler */
    double totalDistance = 0.0;
    double estimatedTime = 0.0;
    double totalFuel = 0.0;

    /* Ileri parca kenarlari: prevEdgeF[finalPath[i]] (i = 1 .. fwdLen-1) */
    for (int i = 1; i < fwdLen; i++) {
        int to = finalPath[i];
        Edge* e = prevEdgeF[to];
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

    /* Geri parca kenarlari: prevEdgeB[finalPath[i]] -> (finalPath[i] -> finalPath[i+1]) */
    for (int i = fwdLen - 1; i < totalLen - 1; i++) {
        int from = finalPath[i];
        Edge* e = prevEdgeB[from];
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
    result->pathLength = totalLen;
    result->totalDistance = totalDistance;
    result->estimatedTime = estimatedTime;
    result->totalFuel = totalFuel;
    return ROUTE_OK;
}

DijkstraResult dijkstraBidirectional(
    Graph* graph,
    int start,
    int target,
    RouteMode mode
) {
    if (!graph || graph->vertexCount <= 0 || !graph->adjacencyList ||
        start < 0 || start >= graph->vertexCount ||
        target < 0 || target >= graph->vertexCount ||
        !isValidMode(mode)) {
        return createEmptyResult(ROUTE_INVALID_INPUT);
    }

    if (start == target) {
        DijkstraResult res = createEmptyResult(ROUTE_OK);
        res.path = (int*)malloc(sizeof(int));
        if (!res.path) {
            return createEmptyResult(ROUTE_ALLOC_ERROR);
        }
        res.path[0] = start;
        res.pathLength = 1;
        res.totalCost = 0.0;
        res.visitedNodeCount = 1;
        res.metrics.settledNodes = 1;
        return res;
    }

    int n = graph->vertexCount;
    if ((size_t)n > SIZE_MAX / sizeof(double) ||
        (size_t)n > SIZE_MAX / sizeof(Edge*) ||
        (size_t)n > SIZE_MAX / sizeof(int)) {
        return createEmptyResult(ROUTE_ALLOC_ERROR);
    }

    Graph* revGraph = buildReverseGraph(graph);
    if (!revGraph) {
        return createEmptyResult(ROUTE_ALLOC_ERROR);
    }

    double* distF     = (double*)malloc((size_t)n * sizeof(double));
    double* distB     = (double*)malloc((size_t)n * sizeof(double));
    int*    settledF  = (int*)calloc((size_t)n, sizeof(int));
    int*    settledB  = (int*)calloc((size_t)n, sizeof(int));
    int*    prevF     = (int*)malloc((size_t)n * sizeof(int));
    int*    prevB     = (int*)malloc((size_t)n * sizeof(int));
    Edge**  prevEdgeF = (Edge**)calloc((size_t)n, sizeof(Edge*));
    Edge**  prevEdgeB = (Edge**)calloc((size_t)n, sizeof(Edge*));

    IndexedMinHeap* heapF = createIndexedMinHeap(n);
    IndexedMinHeap* heapB = createIndexedMinHeap(n);

    if (!distF || !distB || !settledF || !settledB || !prevF || !prevB ||
        !prevEdgeF || !prevEdgeB || !heapF || !heapB) {
        freeIndexedMinHeap(heapF);
        freeIndexedMinHeap(heapB);
        free(distF); free(distB); free(settledF); free(settledB);
        free(prevF); free(prevB); free(prevEdgeF); free(prevEdgeB);
        freeGraph(revGraph);
        return createEmptyResult(ROUTE_ALLOC_ERROR);
    }

    for (int i = 0; i < n; i++) {
        distF[i] = DBL_MAX;
        distB[i] = DBL_MAX;
        prevF[i] = -1;
        prevB[i] = -1;
    }
    distF[start] = 0.0;
    distB[target] = 0.0;

    DijkstraResult result = createEmptyResult(ROUTE_OK);

    if (!indexedHeapInsert(heapF, start, 0.0) || !indexedHeapInsert(heapB, target, 0.0)) {
        freeIndexedMinHeap(heapF);
        freeIndexedMinHeap(heapB);
        free(distF); free(distB); free(settledF); free(settledB);
        free(prevF); free(prevB); free(prevEdgeF); free(prevEdgeB);
        freeGraph(revGraph);
        return createEmptyResult(ROUTE_ALLOC_ERROR);
    }
    result.metrics.heapPushes = 2;
    updateMaxConcurrentHeap(&result.metrics, heapF, heapB);

    double mu = DBL_MAX;
    int meetNode = -1;
    int overflowDetected = 0;
    int allocFailed = 0;

    clock_t startTime = clock();

    while (!shouldStopSearch(mu, heapF, heapB)) {
        /* Daha kucuk minimum anahtara sahip yonu genislet */
        int expandForward = (heapF->nodes[0].distance <= heapB->nodes[0].distance);

        if (expandForward) {
            IndexedHeapNode cur = indexedHeapExtractMin(heapF);
            result.metrics.heapPops++;
            int u = cur.vertex;
            if (u < 0 || u >= n || settledF[u]) continue;

            settledF[u] = 1;
            result.metrics.settledNodes++;
            result.visitedNodeCount++;

            tryUpdateMeet(u, distF, distB, &mu, &meetNode, &overflowDetected);

            Edge* edge = graph->adjacencyList[u];
            while (edge) {
                int v = edge->destination;
                result.metrics.inspectedEdges++;
                if (v >= 0 && v < n && !settledF[v]) {
                    double cost = calculateCost(edge, mode);
                    if (cost != DBL_MAX && isfinite(cost) && cost >= 0.0) {
                        if (cost > DBL_MAX - distF[u]) {
                            overflowDetected = 1;
                        } else {
                            double newDist = distF[u] + cost;
                            if (!isfinite(newDist) || newDist >= DBL_MAX) {
                                overflowDetected = 1;
                            } else {
                                result.relaxationCount++;
                                if (newDist < distF[v]) {
                                    distF[v] = newDist;
                                    prevF[v] = u;
                                    prevEdgeF[v] = edge;
                                    result.metrics.successfulRelaxations++;

                                    int op = indexedHeapPushOrDecrease(heapF, v, newDist);
                                    if (op == 1) {
                                        result.metrics.heapPushes++;
                                        updateMaxConcurrentHeap(&result.metrics, heapF, heapB);
                                    } else if (op == 2) {
                                        result.metrics.decreaseKeys++;
                                    } else {
                                        allocFailed = 1;
                                        break;
                                    }

                                    tryUpdateMeet(v, distF, distB, &mu, &meetNode, &overflowDetected);
                                }
                            }
                        }
                    }
                }
                edge = edge->next;
            }
        } else {
            IndexedHeapNode cur = indexedHeapExtractMin(heapB);
            result.metrics.heapPops++;
            int v = cur.vertex;
            if (v < 0 || v >= n || settledB[v]) continue;

            settledB[v] = 1;
            result.metrics.settledNodes++;
            result.visitedNodeCount++;

            tryUpdateMeet(v, distF, distB, &mu, &meetNode, &overflowDetected);

            Edge* edge = revGraph->adjacencyList[v];
            while (edge) {
                int u = edge->destination; /* Orijinal kenar: u -> v */
                result.metrics.inspectedEdges++;
                if (u >= 0 && u < n && !settledB[u]) {
                    double cost = calculateCost(edge, mode);
                    if (cost != DBL_MAX && isfinite(cost) && cost >= 0.0) {
                        if (cost > DBL_MAX - distB[v]) {
                            overflowDetected = 1;
                        } else {
                            double newDist = distB[v] + cost;
                            if (!isfinite(newDist) || newDist >= DBL_MAX) {
                                overflowDetected = 1;
                            } else {
                                result.relaxationCount++;
                                if (newDist < distB[u]) {
                                    distB[u] = newDist;
                                    prevB[u] = v;
                                    prevEdgeB[u] = edge;
                                    result.metrics.successfulRelaxations++;

                                    int op = indexedHeapPushOrDecrease(heapB, u, newDist);
                                    if (op == 1) {
                                        result.metrics.heapPushes++;
                                        updateMaxConcurrentHeap(&result.metrics, heapF, heapB);
                                    } else if (op == 2) {
                                        result.metrics.decreaseKeys++;
                                    } else {
                                        allocFailed = 1;
                                        break;
                                    }

                                    tryUpdateMeet(u, distF, distB, &mu, &meetNode, &overflowDetected);
                                }
                            }
                        }
                    }
                }
                edge = edge->next;
            }
        }

        if (allocFailed) break;
    }

    clock_t endTime = clock();
    double elapsedMs = ((double)(endTime - startTime) / CLOCKS_PER_SEC) * 1000.0;

    freeIndexedMinHeap(heapF);
    freeIndexedMinHeap(heapB);

    if (allocFailed) {
        AlgorithmMetrics m = result.metrics;
        int vis = result.visitedNodeCount;
        int rel = result.relaxationCount;
        free(distF); free(distB); free(settledF); free(settledB);
        free(prevF); free(prevB); free(prevEdgeF); free(prevEdgeB);
        freeGraph(revGraph);
        result = createEmptyResult(ROUTE_ALLOC_ERROR);
        result.metrics = m;
        result.visitedNodeCount = vis;
        result.relaxationCount = rel;
        result.executionTimeMs = elapsedMs;
        return result;
    }

    if (mu == DBL_MAX || meetNode < 0 || !isfinite(mu)) {
        RouteStatus st = overflowDetected ? ROUTE_OVERFLOW : ROUTE_UNREACHABLE;
        AlgorithmMetrics m = result.metrics;
        int vis = result.visitedNodeCount;
        int rel = result.relaxationCount;
        free(distF); free(distB); free(settledF); free(settledB);
        free(prevF); free(prevB); free(prevEdgeF); free(prevEdgeB);
        freeGraph(revGraph);
        result = createEmptyResult(st);
        result.metrics = m;
        result.visitedNodeCount = vis;
        result.relaxationCount = rel;
        result.executionTimeMs = elapsedMs;
        return result;
    }

    result.totalCost = mu;
    result.executionTimeMs = elapsedMs;

    RouteStatus recStatus = reconstructBidirectionalPath(
        start, target, meetNode, n,
        prevF, prevEdgeF, prevB, prevEdgeB, &result
    );

    if (recStatus != ROUTE_OK) {
        AlgorithmMetrics m = result.metrics;
        int vis = result.visitedNodeCount;
        int rel = result.relaxationCount;
        free(distF); free(distB); free(settledF); free(settledB);
        free(prevF); free(prevB); free(prevEdgeF); free(prevEdgeB);
        freeGraph(revGraph);
        result = createEmptyResult(recStatus);
        result.metrics = m;
        result.visitedNodeCount = vis;
        result.relaxationCount = rel;
        result.executionTimeMs = elapsedMs;
        return result;
    }

    free(distF); free(distB); free(settledF); free(settledB);
    free(prevF); free(prevB); free(prevEdgeF); free(prevEdgeB);
    freeGraph(revGraph);
    return result;
}
