#include "dijkstra_csr.h"
#include <stdlib.h>
#include <limits.h>
#include <float.h>
#include <math.h>

static inline int isValidMode(RouteMode mode) {
    return (mode == FASTEST || mode == ECONOMICAL || mode == SAFEST);
}

static inline int validateCSRArgs(const CSRGraph* csr, RouteWorkspace* ws, int start, int target, RouteMode mode) {
    if (!csr || !ws || csr->vertexCount <= 0 || !isValidMode(mode)) return 0;
    if (start < 0 || start >= csr->vertexCount || target < 0 || target >= csr->vertexCount) return 0;
    if (!csr->precomputedCost[mode]) return 0;
    if (!ensureRouteWorkspaceCapacity(ws, csr->vertexCount)) return 0;
    return 1;
}

/* E06: Hole-shifting inline indexed heap push/decrease (3-atama swap yerine tek yazim) */
static inline void ihClearFast(IndexedMinHeap* h, int* touched, int touchedCount) {
    for (int i = 0; i < touchedCount; i++) {
        h->position[touched[i]] = -1;
    }
    h->size = 0;
}

static inline void ihSiftUpHole(IndexedMinHeap* h, int idx, int v, double d) {
    while (idx > 0) {
        int p = (idx - 1) >> 1;
        if (h->nodes[p].distance > d) {
            h->nodes[idx] = h->nodes[p];
            h->position[h->nodes[idx].vertex] = idx;
            idx = p;
        } else {
            break;
        }
    }
    h->nodes[idx].vertex = v;
    h->nodes[idx].distance = d;
    h->position[v] = idx;
}

static inline IndexedHeapNode ihPopHole(IndexedMinHeap* h) {
    IndexedHeapNode minNode = h->nodes[0];
    h->position[minNode.vertex] = -1;
    int newSize = --h->size;
    if (newSize > 0) {
        IndexedHeapNode last = h->nodes[newSize];
        int idx = 0;
        int half = newSize >> 1;
        while (idx < half) {
            int child = (idx << 1) + 1;
            int right = child + 1;
            if (right < newSize && h->nodes[right].distance < h->nodes[child].distance) {
                child = right;
            }
            if (h->nodes[child].distance < last.distance) {
                h->nodes[idx] = h->nodes[child];
                h->position[h->nodes[idx].vertex] = idx;
                idx = child;
            } else {
                break;
            }
        }
        h->nodes[idx] = last;
        h->position[last.vertex] = idx;
    }
    return minNode;
}

static inline int lazyPushHole(MinHeap* h, int v, double d) {
    if (h->size >= h->capacity) {
        if (h->capacity > INT_MAX / 2) return 0;
        int newCap = h->capacity * 2;
        if ((size_t)newCap > SIZE_MAX / sizeof(HeapNode)) return 0;
        HeapNode* nn = (HeapNode*)realloc(h->nodes, (size_t)newCap * sizeof(HeapNode));
        if (!nn) return 0;
        h->nodes = nn;
        h->capacity = newCap;
    }
    int idx = h->size++;
    while (idx > 0) {
        int p = (idx - 1) >> 1;
        if (h->nodes[p].distance > d) {
            h->nodes[idx] = h->nodes[p];
            idx = p;
        } else {
            break;
        }
    }
    h->nodes[idx].vertex = v;
    h->nodes[idx].distance = d;
    return 1;
}

static inline HeapNode lazyPopHole(MinHeap* h) {
    HeapNode minNode = h->nodes[0];
    int newSize = --h->size;
    if (newSize > 0) {
        HeapNode last = h->nodes[newSize];
        int idx = 0;
        int half = newSize >> 1;
        while (idx < half) {
            int child = (idx << 1) + 1;
            int right = child + 1;
            if (right < newSize && h->nodes[right].distance < h->nodes[child].distance) {
                child = right;
            }
            if (h->nodes[child].distance < last.distance) {
                h->nodes[idx] = h->nodes[child];
                idx = child;
            } else {
                break;
            }
        }
        h->nodes[idx] = last;
    }
    return minNode;
}

/* E05: Sifir gecici malloc ile yol yeniden olusturma (ws->pathBuf kullanarak) */
static RouteStatus reconstructCSRPath(
    const CSRGraph* csr,
    RouteWorkspace* ws,
    int start,
    int target,
    DijkstraResult* result
) {
    if (start == target) {
        result->path = (int*)malloc(sizeof(int));
        if (!result->path) return ROUTE_ALLOC_ERROR;
        result->path[0] = start;
        result->pathLength = 1;
        return ROUTE_OK;
    }

    int n = csr->vertexCount;
    int len = 0;
    int cur = target;
    while (cur != -1) {
        if (cur < 0 || cur >= n || len >= n) return ROUTE_ALLOC_ERROR;
        ws->pathBuf[len++] = cur;
        if (cur == start) break;
        cur = ws->prevF[cur];
    }
    if (len == 0 || ws->pathBuf[len - 1] != start) return ROUTE_ALLOC_ERROR;

    int* finalPath = (int*)malloc((size_t)len * sizeof(int));
    if (!finalPath) return ROUTE_ALLOC_ERROR;

    double totalDist = 0.0, totalTime = 0.0, totalFuel = 0.0;
    for (int i = 0; i < len; i++) {
        finalPath[i] = ws->pathBuf[len - 1 - i];
    }
    for (int i = 1; i < len; i++) {
        int eIdx = ws->prevEdgeF[finalPath[i]];
        if (eIdx < 0 || eIdx >= csr->edgeCount) { free(finalPath); return ROUTE_ALLOC_ERROR; }
        double bt = csr->edgeBaseTime[eIdx];
        double fa = csr->edgeFuelAmount[eIdx];
        if (bt == DBL_MAX || fa == DBL_MAX) { free(finalPath); return ROUTE_OVERFLOW; }
        totalDist += csr->edgeDistance[eIdx];
        totalTime += bt;
        totalFuel += fa;
    }
    if (!isfinite(totalDist) || !isfinite(totalTime) || !isfinite(totalFuel)) {
        free(finalPath);
        return ROUTE_OVERFLOW;
    }

    result->path = finalPath;
    result->pathLength = len;
    result->totalDistance = totalDist;
    result->estimatedTime = totalTime;
    result->totalFuel = totalFuel;
    return ROUTE_OK;
}

/* ------------------ 1. Array Dijkstra (CSR + Workspace) ------------------ */
DijkstraResult dijkstraArrayCSR(const CSRGraph* csr, RouteWorkspace* ws, int start, int target, RouteMode mode) {
    if (!validateCSRArgs(csr, ws, start, target, mode)) {
        return createEmptyResult(ROUTE_INVALID_INPUT);
    }

    int n = csr->vertexCount;
    uint32_t stamp = nextWorkspaceStamp(ws);
    double* dist = ws->distF;
    int* prev = ws->prevF;
    int* prevEdge = ws->prevEdgeF;
    uint32_t* seen = ws->seenF;
    uint32_t* settled = ws->settledF;
    const int* offsets = csr->fwdOffsets;
    const int* dest = csr->fwdDest;
    const double* costs = csr->precomputedCost[mode];

    for (int i = 0; i < n; i++) {
        dist[i] = DBL_MAX;
    }
    seen[start] = stamp;
    dist[start] = 0.0;
    prev[start] = -1;
    prevEdge[start] = -1;

    DijkstraResult result = createEmptyResult(ROUTE_OK);
    int overflowDetected = 0;

    for (int iter = 0; iter < n; iter++) {
        int u = -1;
        double minVal = DBL_MAX;
        for (int i = 0; i < n; i++) {
            if (settled[i] != stamp && dist[i] < minVal) {
                minVal = dist[i];
                u = i;
            }
        }
        if (u == -1) break;

        settled[u] = stamp;
        result.metrics.settledNodes++;
        result.visitedNodeCount++;

        if (u == target) break;

        int eStart = offsets[u];
        int eEnd = offsets[u + 1];
        double du = dist[u];
        for (int ei = eStart; ei < eEnd; ei++) {
            int v = dest[ei];
            result.metrics.inspectedEdges++;
            if (settled[v] == stamp) continue;

            double c = costs[ei];
            if (c == DBL_MAX) continue;
            if (c > DBL_MAX - du) { overflowDetected = 1; continue; }
            double nd = du + c;
            if (!isfinite(nd) || nd >= DBL_MAX) { overflowDetected = 1; continue; }

            result.relaxationCount++;
            if (seen[v] != stamp || nd < dist[v]) {
                seen[v] = stamp;
                dist[v] = nd;
                prev[v] = u;
                prevEdge[v] = ei;
                result.metrics.successfulRelaxations++;
            }
        }
    }

    if (seen[target] != stamp || dist[target] == DBL_MAX) {
        AlgorithmMetrics m = result.metrics;
        int vis = result.visitedNodeCount, rel = result.relaxationCount;
        result = createEmptyResult(overflowDetected ? ROUTE_OVERFLOW : ROUTE_UNREACHABLE);
        result.metrics = m; result.visitedNodeCount = vis; result.relaxationCount = rel;
        return result;
    }

    result.totalCost = dist[target];
    RouteStatus st = reconstructCSRPath(csr, ws, start, target, &result);
    if (st != ROUTE_OK) {
        AlgorithmMetrics m = result.metrics;
        int vis = result.visitedNodeCount, rel = result.relaxationCount;
        result = createEmptyResult(st);
        result.metrics = m; result.visitedNodeCount = vis; result.relaxationCount = rel;
    }
    return result;
}

/* ------------------ 2. Lazy Heap Dijkstra (CSR + Workspace) ------------------ */
DijkstraResult dijkstraHeapCSR(const CSRGraph* csr, RouteWorkspace* ws, int start, int target, RouteMode mode) {
    if (!validateCSRArgs(csr, ws, start, target, mode)) {
        return createEmptyResult(ROUTE_INVALID_INPUT);
    }

    uint32_t stamp = nextWorkspaceStamp(ws);
    double* dist = ws->distF;
    int* prev = ws->prevF;
    int* prevEdge = ws->prevEdgeF;
    uint32_t* seen = ws->seenF;
    uint32_t* settled = ws->settledF;
    const int* offsets = csr->fwdOffsets;
    const int* dest = csr->fwdDest;
    const double* costs = csr->precomputedCost[mode];
    MinHeap* heap = ws->lazyHeap;
    heap->size = 0;

    seen[start] = stamp;
    dist[start] = 0.0;
    prev[start] = -1;
    prevEdge[start] = -1;

    DijkstraResult result = createEmptyResult(ROUTE_OK);
    if (!lazyPushHole(heap, start, 0.0)) return createEmptyResult(ROUTE_ALLOC_ERROR);
    result.metrics.heapPushes = 1;
    result.metrics.maxHeapSize = 1;

    int overflowDetected = 0;
    int allocFailed = 0;

    while (heap->size > 0) {
        HeapNode cur = lazyPopHole(heap);
        result.metrics.heapPops++;
        int u = cur.vertex;

        if (settled[u] == stamp || cur.distance > dist[u]) {
            result.metrics.stalePops++;
            continue;
        }

        settled[u] = stamp;
        result.metrics.settledNodes++;
        result.visitedNodeCount++;

        if (u == target) break;

        int eStart = offsets[u];
        int eEnd = offsets[u + 1];
        double du = dist[u];
        for (int ei = eStart; ei < eEnd; ei++) {
            int v = dest[ei];
            result.metrics.inspectedEdges++;
            if (settled[v] == stamp) continue;

            double c = costs[ei];
            if (c == DBL_MAX) continue;
            if (c > DBL_MAX - du) { overflowDetected = 1; continue; }
            double nd = du + c;
            if (!isfinite(nd) || nd >= DBL_MAX) { overflowDetected = 1; continue; }

            result.relaxationCount++;
            if (seen[v] != stamp || nd < dist[v]) {
                seen[v] = stamp;
                dist[v] = nd;
                prev[v] = u;
                prevEdge[v] = ei;
                result.metrics.successfulRelaxations++;
                if (!lazyPushHole(heap, v, nd)) { allocFailed = 1; break; }
                result.metrics.heapPushes++;
                if ((uint64_t)heap->size > result.metrics.maxHeapSize) {
                    result.metrics.maxHeapSize = (uint64_t)heap->size;
                }
            }
        }
        if (allocFailed) break;
    }

    if (allocFailed) return createEmptyResult(ROUTE_ALLOC_ERROR);
    if (seen[target] != stamp || dist[target] == DBL_MAX) {
        AlgorithmMetrics m = result.metrics;
        int vis = result.visitedNodeCount, rel = result.relaxationCount;
        result = createEmptyResult(overflowDetected ? ROUTE_OVERFLOW : ROUTE_UNREACHABLE);
        result.metrics = m; result.visitedNodeCount = vis; result.relaxationCount = rel;
        return result;
    }

    result.totalCost = dist[target];
    RouteStatus st = reconstructCSRPath(csr, ws, start, target, &result);
    if (st != ROUTE_OK) {
        AlgorithmMetrics m = result.metrics;
        int vis = result.visitedNodeCount, rel = result.relaxationCount;
        result = createEmptyResult(st);
        result.metrics = m; result.visitedNodeCount = vis; result.relaxationCount = rel;
    }
    return result;
}

/* ------------------ 3. Indexed Min-Heap Dijkstra (CSR + Workspace) ------------------ */
DijkstraResult dijkstraIndexedCSR(const CSRGraph* csr, RouteWorkspace* ws, int start, int target, RouteMode mode) {
    if (!validateCSRArgs(csr, ws, start, target, mode)) {
        return createEmptyResult(ROUTE_INVALID_INPUT);
    }

    uint32_t stamp = nextWorkspaceStamp(ws);
    double* dist = ws->distF;
    int* prev = ws->prevF;
    int* prevEdge = ws->prevEdgeF;
    uint32_t* seen = ws->seenF;
    uint32_t* settled = ws->settledF;
    const int* offsets = csr->fwdOffsets;
    const int* dest = csr->fwdDest;
    const double* costs = csr->precomputedCost[mode];
    IndexedMinHeap* heap = ws->idxHeapF;
    int* touched = ws->touchedF;
    int touchedCount = 0;

    seen[start] = stamp;
    dist[start] = 0.0;
    prev[start] = -1;
    prevEdge[start] = -1;
    touched[touchedCount++] = start;

    heap->size = 1;
    heap->nodes[0].vertex = start;
    heap->nodes[0].distance = 0.0;
    heap->position[start] = 0;

    DijkstraResult result = createEmptyResult(ROUTE_OK);
    result.metrics.heapPushes = 1;
    result.metrics.maxHeapSize = 1;

    int overflowDetected = 0;

    while (heap->size > 0) {
        IndexedHeapNode cur = ihPopHole(heap);
        result.metrics.heapPops++;
        int u = cur.vertex;

        if (settled[u] == stamp) continue;
        settled[u] = stamp;
        result.metrics.settledNodes++;
        result.visitedNodeCount++;

        if (u == target) break;

        int eStart = offsets[u];
        int eEnd = offsets[u + 1];
        double du = dist[u];
        for (int ei = eStart; ei < eEnd; ei++) {
            int v = dest[ei];
            result.metrics.inspectedEdges++;
            if (settled[v] == stamp) continue;

            double c = costs[ei];
            if (c == DBL_MAX) continue;
            if (c > DBL_MAX - du) { overflowDetected = 1; continue; }
            double nd = du + c;
            if (!isfinite(nd) || nd >= DBL_MAX) { overflowDetected = 1; continue; }

            result.relaxationCount++;
            if (seen[v] != stamp || nd < dist[v]) {
                int wasSeen = (seen[v] == stamp);
                seen[v] = stamp;
                dist[v] = nd;
                prev[v] = u;
                prevEdge[v] = ei;
                result.metrics.successfulRelaxations++;

                int pos = heap->position[v];
                if (pos == -1) {
                    if (!wasSeen) touched[touchedCount++] = v;
                    int idx = heap->size++;
                    ihSiftUpHole(heap, idx, v, nd);
                    result.metrics.heapPushes++;
                    if ((uint64_t)heap->size > result.metrics.maxHeapSize) {
                        result.metrics.maxHeapSize = (uint64_t)heap->size;
                    }
                } else {
                    ihSiftUpHole(heap, pos, v, nd);
                    result.metrics.decreaseKeys++;
                }
            }
        }
    }

    ihClearFast(heap, touched, touchedCount);

    if (seen[target] != stamp || dist[target] == DBL_MAX) {
        AlgorithmMetrics m = result.metrics;
        int vis = result.visitedNodeCount, rel = result.relaxationCount;
        result = createEmptyResult(overflowDetected ? ROUTE_OVERFLOW : ROUTE_UNREACHABLE);
        result.metrics = m; result.visitedNodeCount = vis; result.relaxationCount = rel;
        return result;
    }

    result.totalCost = dist[target];
    RouteStatus st = reconstructCSRPath(csr, ws, start, target, &result);
    if (st != ROUTE_OK) {
        AlgorithmMetrics m = result.metrics;
        int vis = result.visitedNodeCount, rel = result.relaxationCount;
        result = createEmptyResult(st);
        result.metrics = m; result.visitedNodeCount = vis; result.relaxationCount = rel;
    }
    return result;
}

/* ------------------ 4. Bidirectional Dijkstra (CSR + Workspace) ------------------ */
static RouteStatus reconstructBiCSRPath(
    const CSRGraph* csr,
    RouteWorkspace* ws,
    int start,
    int target,
    int meetNode,
    DijkstraResult* result
) {
    int n = csr->vertexCount;
    int fwdLen = 0;
    int cur = meetNode;
    while (cur != -1) {
        if (cur < 0 || cur >= n || fwdLen >= n) return ROUTE_ALLOC_ERROR;
        ws->pathBuf[fwdLen++] = cur;
        if (cur == start) break;
        cur = ws->prevF[cur];
    }
    if (fwdLen == 0 || ws->pathBuf[fwdLen - 1] != start) return ROUTE_ALLOC_ERROR;

    int bwdLen = 0;
    cur = meetNode;
    while (cur != target) {
        int next = ws->prevB[cur];
        if (next < 0 || next >= n || bwdLen >= n) return ROUTE_ALLOC_ERROR;
        ws->pathBufB[bwdLen++] = next;
        cur = next;
    }

    int totalLen = fwdLen + bwdLen;
    if (totalLen <= 0 || totalLen > n) return ROUTE_ALLOC_ERROR;

    int* finalPath = (int*)malloc((size_t)totalLen * sizeof(int));
    if (!finalPath) return ROUTE_ALLOC_ERROR;

    for (int i = 0; i < fwdLen; i++) finalPath[i] = ws->pathBuf[fwdLen - 1 - i];
    for (int i = 0; i < bwdLen; i++) finalPath[fwdLen + i] = ws->pathBufB[i];

    double totalDist = 0.0, totalTime = 0.0, totalFuel = 0.0;
    for (int i = 1; i < fwdLen; i++) {
        int eIdx = ws->prevEdgeF[finalPath[i]];
        if (eIdx < 0 || eIdx >= csr->edgeCount) { free(finalPath); return ROUTE_ALLOC_ERROR; }
        double bt = csr->edgeBaseTime[eIdx];
        double fa = csr->edgeFuelAmount[eIdx];
        if (bt == DBL_MAX || fa == DBL_MAX) { free(finalPath); return ROUTE_OVERFLOW; }
        totalDist += csr->edgeDistance[eIdx];
        totalTime += bt;
        totalFuel += fa;
    }
    for (int i = fwdLen - 1; i < totalLen - 1; i++) {
        int eIdx = ws->prevEdgeB[finalPath[i]];
        if (eIdx < 0 || eIdx >= csr->edgeCount) { free(finalPath); return ROUTE_ALLOC_ERROR; }
        double bt = csr->edgeBaseTime[eIdx];
        double fa = csr->edgeFuelAmount[eIdx];
        if (bt == DBL_MAX || fa == DBL_MAX) { free(finalPath); return ROUTE_OVERFLOW; }
        totalDist += csr->edgeDistance[eIdx];
        totalTime += bt;
        totalFuel += fa;
    }
    if (!isfinite(totalDist) || !isfinite(totalTime) || !isfinite(totalFuel)) {
        free(finalPath);
        return ROUTE_OVERFLOW;
    }

    result->path = finalPath;
    result->pathLength = totalLen;
    result->totalDistance = totalDist;
    result->estimatedTime = totalTime;
    result->totalFuel = totalFuel;
    return ROUTE_OK;
}

DijkstraResult dijkstraBidirectionalCSR(const CSRGraph* csr, RouteWorkspace* ws, int start, int target, RouteMode mode) {
    if (!validateCSRArgs(csr, ws, start, target, mode) || !csr->hasReverse) {
        return createEmptyResult(ROUTE_INVALID_INPUT);
    }

    if (start == target) {
        DijkstraResult res = createEmptyResult(ROUTE_OK);
        res.path = (int*)malloc(sizeof(int));
        if (!res.path) return createEmptyResult(ROUTE_ALLOC_ERROR);
        res.path[0] = start;
        res.pathLength = 1;
        res.totalCost = 0.0;
        res.visitedNodeCount = 1;
        res.metrics.settledNodes = 1;
        return res;
    }

    uint32_t stamp = nextWorkspaceStamp(ws);
    double* distF = ws->distF;
    double* distB = ws->distB;
    int* prevF = ws->prevF;
    int* prevB = ws->prevB;
    int* prevEdgeF = ws->prevEdgeF;
    int* prevEdgeB = ws->prevEdgeB;
    uint32_t* seenF = ws->seenF;
    uint32_t* seenB = ws->seenB;
    uint32_t* settledF = ws->settledF;
    uint32_t* settledB = ws->settledB;

    const int* fwdOff = csr->fwdOffsets;
    const int* fwdDst = csr->fwdDest;
    const int* revOff = csr->revOffsets;
    const int* revDst = csr->revDest;
    const int* revEIdx = csr->revEdgeIndex;
    const double* costs = csr->precomputedCost[mode];

    IndexedMinHeap* hf = ws->idxHeapF;
    IndexedMinHeap* hb = ws->idxHeapB;
    int* touchedF = ws->touchedF;
    int* touchedB = ws->touchedB;
    int tcF = 0, tcB = 0;

    seenF[start] = stamp; distF[start] = 0.0; prevF[start] = -1; prevEdgeF[start] = -1;
    seenB[target] = stamp; distB[target] = 0.0; prevB[target] = -1; prevEdgeB[target] = -1;
    touchedF[tcF++] = start;
    touchedB[tcB++] = target;

    hf->size = 1; hf->nodes[0].vertex = start;  hf->nodes[0].distance = 0.0; hf->position[start] = 0;
    hb->size = 1; hb->nodes[0].vertex = target; hb->nodes[0].distance = 0.0; hb->position[target] = 0;

    DijkstraResult result = createEmptyResult(ROUTE_OK);
    result.metrics.heapPushes = 2;
    result.metrics.maxHeapSize = 2;

    double mu = DBL_MAX;
    int meetNode = -1;
    int overflowDetected = 0;

    while (1) {
        if (mu == DBL_MAX) {
            if (hf->size == 0 || hb->size == 0) break;
        } else {
            if (hf->size == 0 || hb->size == 0) break;
            double minF = hf->nodes[0].distance;
            double minB = hb->nodes[0].distance;
            if (minF > DBL_MAX - minB || minF + minB >= mu) break;
        }

        if (hf->nodes[0].distance <= hb->nodes[0].distance) {
            IndexedHeapNode cur = ihPopHole(hf);
            result.metrics.heapPops++;
            int u = cur.vertex;
            if (settledF[u] == stamp) continue;
            settledF[u] = stamp;
            result.metrics.settledNodes++;
            result.visitedNodeCount++;

            if (seenB[u] == stamp) {
                if (distF[u] > DBL_MAX - distB[u]) overflowDetected = 1;
                else {
                    double cand = distF[u] + distB[u];
                    if (isfinite(cand) && cand < mu) { mu = cand; meetNode = u; }
                }
            }

            int eStart = fwdOff[u], eEnd = fwdOff[u + 1];
            double du = distF[u];
            for (int ei = eStart; ei < eEnd; ei++) {
                int v = fwdDst[ei];
                result.metrics.inspectedEdges++;
                if (settledF[v] == stamp) continue;

                double c = costs[ei];
                if (c == DBL_MAX) continue;
                if (c > DBL_MAX - du) { overflowDetected = 1; continue; }
                double nd = du + c;
                if (!isfinite(nd) || nd >= DBL_MAX) { overflowDetected = 1; continue; }

                result.relaxationCount++;
                if (seenF[v] != stamp || nd < distF[v]) {
                    int wasSeen = (seenF[v] == stamp);
                    seenF[v] = stamp; distF[v] = nd; prevF[v] = u; prevEdgeF[v] = ei;
                    result.metrics.successfulRelaxations++;

                    int pos = hf->position[v];
                    if (pos == -1) {
                        if (!wasSeen) touchedF[tcF++] = v;
                        ihSiftUpHole(hf, hf->size++, v, nd);
                        result.metrics.heapPushes++;
                        uint64_t ch = (uint64_t)hf->size + (uint64_t)hb->size;
                        if (ch > result.metrics.maxHeapSize) result.metrics.maxHeapSize = ch;
                    } else {
                        ihSiftUpHole(hf, pos, v, nd);
                        result.metrics.decreaseKeys++;
                    }

                    if (seenB[v] == stamp) {
                        if (nd > DBL_MAX - distB[v]) overflowDetected = 1;
                        else {
                            double cand = nd + distB[v];
                            if (isfinite(cand) && cand < mu) { mu = cand; meetNode = v; }
                        }
                    }
                }
            }
        } else {
            IndexedHeapNode cur = ihPopHole(hb);
            result.metrics.heapPops++;
            int v = cur.vertex;
            if (settledB[v] == stamp) continue;
            settledB[v] = stamp;
            result.metrics.settledNodes++;
            result.visitedNodeCount++;

            if (seenF[v] == stamp) {
                if (distF[v] > DBL_MAX - distB[v]) overflowDetected = 1;
                else {
                    double cand = distF[v] + distB[v];
                    if (isfinite(cand) && cand < mu) { mu = cand; meetNode = v; }
                }
            }

            int eStart = revOff[v], eEnd = revOff[v + 1];
            double dv = distB[v];
            for (int ri = eStart; ri < eEnd; ri++) {
                int u = revDst[ri];
                int origIdx = revEIdx[ri];
                result.metrics.inspectedEdges++;
                if (settledB[u] == stamp) continue;

                double c = costs[origIdx];
                if (c == DBL_MAX) continue;
                if (c > DBL_MAX - dv) { overflowDetected = 1; continue; }
                double nd = dv + c;
                if (!isfinite(nd) || nd >= DBL_MAX) { overflowDetected = 1; continue; }

                result.relaxationCount++;
                if (seenB[u] != stamp || nd < distB[u]) {
                    int wasSeen = (seenB[u] == stamp);
                    seenB[u] = stamp; distB[u] = nd; prevB[u] = v; prevEdgeB[u] = origIdx;
                    result.metrics.successfulRelaxations++;

                    int pos = hb->position[u];
                    if (pos == -1) {
                        if (!wasSeen) touchedB[tcB++] = u;
                        ihSiftUpHole(hb, hb->size++, u, nd);
                        result.metrics.heapPushes++;
                        uint64_t ch = (uint64_t)hf->size + (uint64_t)hb->size;
                        if (ch > result.metrics.maxHeapSize) result.metrics.maxHeapSize = ch;
                    } else {
                        ihSiftUpHole(hb, pos, u, nd);
                        result.metrics.decreaseKeys++;
                    }

                    if (seenF[u] == stamp) {
                        if (distF[u] > DBL_MAX - nd) overflowDetected = 1;
                        else {
                            double cand = distF[u] + nd;
                            if (isfinite(cand) && cand < mu) { mu = cand; meetNode = u; }
                        }
                    }
                }
            }
        }
    }

    ihClearFast(hf, touchedF, tcF);
    ihClearFast(hb, touchedB, tcB);

    if (mu == DBL_MAX || meetNode < 0 || !isfinite(mu)) {
        AlgorithmMetrics m = result.metrics;
        int vis = result.visitedNodeCount, rel = result.relaxationCount;
        result = createEmptyResult(overflowDetected ? ROUTE_OVERFLOW : ROUTE_UNREACHABLE);
        result.metrics = m; result.visitedNodeCount = vis; result.relaxationCount = rel;
        return result;
    }

    result.totalCost = mu;
    RouteStatus st = reconstructBiCSRPath(csr, ws, start, target, meetNode, &result);
    if (st != ROUTE_OK) {
        AlgorithmMetrics m = result.metrics;
        int vis = result.visitedNodeCount, rel = result.relaxationCount;
        result = createEmptyResult(st);
        result.metrics = m; result.visitedNodeCount = vis; result.relaxationCount = rel;
    }
    return result;
}
