#include "csr_graph.h"
#include "cost.h"
#include <stdlib.h>
#include <limits.h>
#include <float.h>
#include <math.h>

static int checkMulOverflow(size_t a, size_t b) {
    return (b != 0 && a > SIZE_MAX / b);
}

CSRGraph* buildCSRGraph(const Graph* graph, int precomputeMask, int buildReverse) {
    if (!graph || graph->vertexCount <= 0 || !graph->adjacencyList) {
        return NULL;
    }

    int n = graph->vertexCount;
    if (n >= INT_MAX) {
        return NULL;
    }

    /* 1. Yonlu kenar sayisini say (int tasma kontroluyle) */
    int totalEdges = 0;
    for (int u = 0; u < n; u++) {
        Edge* e = graph->adjacencyList[u];
        while (e) {
            if (e->destination >= 0 && e->destination < n) {
                if (totalEdges == INT_MAX) {
                    return NULL;
                }
                totalEdges++;
            }
            e = e->next;
        }
    }

    size_t v1 = (size_t)n + 1;
    size_t ec = (totalEdges > 0) ? (size_t)totalEdges : 1;

    if (checkMulOverflow(v1, sizeof(int)) ||
        checkMulOverflow(ec, sizeof(int)) ||
        checkMulOverflow(ec, sizeof(double))) {
        return NULL;
    }

    CSRGraph* csr = (CSRGraph*)calloc(1, sizeof(CSRGraph));
    if (!csr) return NULL;

    csr->vertexCount   = n;
    csr->edgeCount     = totalEdges;
    csr->sourceVersion = graph->version;
    csr->hasReverse    = buildReverse ? 1 : 0;

    csr->fwdOffsets     = (int*)calloc(v1, sizeof(int));
    csr->fwdDest        = (int*)malloc(ec * sizeof(int));
    csr->edgeDistance   = (double*)malloc(ec * sizeof(double));
    csr->edgeBaseTime   = (double*)malloc(ec * sizeof(double));
    csr->edgeFuelAmount = (double*)malloc(ec * sizeof(double));

    if (!csr->fwdOffsets || !csr->fwdDest || !csr->edgeDistance ||
        !csr->edgeBaseTime || !csr->edgeFuelAmount) {
        freeCSRGraph(csr);
        return NULL;
    }

    for (int m = 0; m < 3; m++) {
        if (precomputeMask & (1 << m)) {
            csr->precomputedCost[m] = (double*)malloc(ec * sizeof(double));
            if (!csr->precomputedCost[m]) {
                freeCSRGraph(csr);
                return NULL;
            }
        }
    }

    /* 2. Ileri CSR ofsetlerini doldur */
    for (int u = 0; u < n; u++) {
        int deg = 0;
        Edge* e = graph->adjacencyList[u];
        while (e) {
            if (e->destination >= 0 && e->destination < n) deg++;
            e = e->next;
        }
        csr->fwdOffsets[u + 1] = csr->fwdOffsets[u] + deg;
    }

    /* 3. Ileri kenar verilerini ve istenen maliyetleri doldur */
    int pos = 0;
    for (int u = 0; u < n; u++) {
        Edge* e = graph->adjacencyList[u];
        while (e) {
            int v = e->destination;
            if (v >= 0 && v < n) {
                csr->fwdDest[pos]      = v;
                csr->edgeDistance[pos] = e->distance;
                double bt = calculateBaseTime(e);
                csr->edgeBaseTime[pos] = bt;
                double fa = (e->distance * e->fuelConsumption) / 100.0;
                csr->edgeFuelAmount[pos] = (isfinite(fa) && fa >= 0.0) ? fa : DBL_MAX;

                if (csr->precomputedCost[FASTEST]) {
                    csr->precomputedCost[FASTEST][pos] = calculateCost(e, FASTEST);
                }
                if (csr->precomputedCost[ECONOMICAL]) {
                    csr->precomputedCost[ECONOMICAL][pos] = calculateCost(e, ECONOMICAL);
                }
                if (csr->precomputedCost[SAFEST]) {
                    csr->precomputedCost[SAFEST][pos] = calculateCost(e, SAFEST);
                }
                pos++;
            }
            e = e->next;
        }
    }

    /* 4. Ters CSR (sifir ozellik kopyalama, yalnizca revEdgeIndex) */
    if (buildReverse) {
        csr->revOffsets   = (int*)calloc(v1, sizeof(int));
        csr->revDest      = (int*)malloc(ec * sizeof(int));
        csr->revEdgeIndex = (int*)malloc(ec * sizeof(int));
        int* cursor       = (int*)malloc(v1 * sizeof(int));

        if (!csr->revOffsets || !csr->revDest || !csr->revEdgeIndex || !cursor) {
            free(cursor);
            freeCSRGraph(csr);
            return NULL;
        }

        /* Giren dereceleri say */
        for (int idx = 0; idx < totalEdges; idx++) {
            int v = csr->fwdDest[idx];
            csr->revOffsets[v + 1]++;
        }
        /* Prefix sum */
        for (int v = 0; v < n; v++) {
            csr->revOffsets[v + 1] += csr->revOffsets[v];
            cursor[v] = csr->revOffsets[v];
        }
        cursor[n] = csr->revOffsets[n];

        /* Ters kenarlari yerlestir */
        for (int u = 0; u < n; u++) {
            int start = csr->fwdOffsets[u];
            int end   = csr->fwdOffsets[u + 1];
            for (int idx = start; idx < end; idx++) {
                int v = csr->fwdDest[idx];
                int dst = cursor[v]++;
                csr->revDest[dst] = u;
                csr->revEdgeIndex[dst] = idx;
            }
        }
        free(cursor);
    }

    return csr;
}

int isCSRGraphValid(const CSRGraph* csr, const Graph* graph) {
    if (!csr || !graph) return 0;
    return (csr->vertexCount == graph->vertexCount &&
            csr->sourceVersion == graph->version);
}

double csrEdgeCost(const CSRGraph* csr, int edgeIdx, RouteMode mode) {
    if (!csr || edgeIdx < 0 || edgeIdx >= csr->edgeCount) return DBL_MAX;
    if (mode != FASTEST && mode != ECONOMICAL && mode != SAFEST) return DBL_MAX;
    if (csr->precomputedCost[mode]) {
        return csr->precomputedCost[mode][edgeIdx];
    }
    return DBL_MAX;
}

void freeCSRGraph(CSRGraph* csr) {
    if (!csr) return;
    free(csr->fwdOffsets);
    free(csr->fwdDest);
    free(csr->edgeDistance);
    free(csr->edgeBaseTime);
    free(csr->edgeFuelAmount);
    for (int m = 0; m < 3; m++) {
        free(csr->precomputedCost[m]);
    }
    free(csr->revOffsets);
    free(csr->revDest);
    free(csr->revEdgeIndex);
    free(csr);
}
