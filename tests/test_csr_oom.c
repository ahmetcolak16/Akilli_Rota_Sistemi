#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include <math.h>
#include <float.h>

#include "graph.h"
#include "data.h"
#include "csr_graph.h"
#include "route_workspace.h"
#include "dijkstra_csr.h"

static int g_oom_fail = -1;
static int g_oom_cur = 0;
static void oom_off(void) { g_oom_fail = -1; }
static void oom_at(int i) { g_oom_cur = 0; g_oom_fail = i; }

void* test_malloc(size_t sz) {
    if (g_oom_fail >= 0) { if (g_oom_cur++ == g_oom_fail) return NULL; }
    return malloc(sz);
}
void* test_calloc(size_t n, size_t sz) {
    if (g_oom_fail >= 0) { if (g_oom_cur++ == g_oom_fail) return NULL; }
    return calloc(n, sz);
}
void* test_realloc(void* p, size_t sz) {
    if (g_oom_fail >= 0) { if (g_oom_cur++ == g_oom_fail) return NULL; }
    return realloc(p, sz);
}

static int g_pass = 0, g_fail = 0;
#define CHECK(c, m) do { if (c) g_pass++; else { g_fail++; fprintf(stderr, "FAIL: %s\n", m); } } while (0)

int main(void) {
    Graph* g = createGraph(10);
    for (int i = 0; i < 9; i++) {
        addUndirectedEdge(g, i, i + 1, 2.0 + i, 50.0, 0.2, 0, 0.1, 6.0);
    }

    /* 1. Sweep all allocations inside buildCSRGraph(g, 7, 1) */
    oom_at(10000);
    CSRGraph* ok = buildCSRGraph(g, 7, 1);
    int csrAllocs = g_oom_cur;
    oom_off();
    CHECK(ok != NULL && csrAllocs > 0, "baseline CSR build");
    freeCSRGraph(ok);

    for (int k = 0; k < csrAllocs; k++) {
        oom_at(k);
        CSRGraph* bad = buildCSRGraph(g, 7, 1);
        oom_off();
        CHECK(bad == NULL, "CSR build OOM returns NULL cleanly");
    }

    /* 2. Sweep all allocations inside createRouteWorkspace(10) */
    oom_at(10000);
    RouteWorkspace* wsOk = createRouteWorkspace(10);
    int wsAllocs = g_oom_cur;
    oom_off();
    CHECK(wsOk != NULL && wsAllocs > 0, "baseline Workspace build");
    freeRouteWorkspace(wsOk);

    for (int k = 0; k < wsAllocs; k++) {
        oom_at(k);
        RouteWorkspace* bad = createRouteWorkspace(10);
        oom_off();
        CHECK(bad == NULL, "Workspace build OOM returns NULL cleanly");
    }

    /* 3. CSR is independent snapshot: safe even AFTER freeGraph(g)! */
    CSRGraph* snap = buildCSRGraph(g, 7, 1);
    RouteWorkspace* ws = createRouteWorkspace(10);
    freeGraph(g); /* Free original graph BEFORE querying CSR */
    DijkstraResult r1 = dijkstraIndexedCSR(snap, ws, 0, 9, FASTEST);
    DijkstraResult r2 = dijkstraBidirectionalCSR(snap, ws, 0, 9, SAFEST);
    CHECK(r1.status == ROUTE_OK && r2.status == ROUTE_OK, "CSR snapshot works after freeGraph");
    freeResult(&r1);
    freeResult(&r2);

    /* 4. Generation counter wraparound test (UINT32_MAX -> 0 -> 1) */
    ws->currentStamp = UINT32_MAX;
    uint32_t nextS = nextWorkspaceStamp(ws);
    CHECK(nextS == 1 && ws->currentStamp == 1, "generation counter wraps safely to 1");
    DijkstraResult r3 = dijkstraArrayCSR(snap, ws, 0, 9, ECONOMICAL);
    DijkstraResult r4 = dijkstraHeapCSR(snap, ws, 0, 9, ECONOMICAL);
    CHECK(r3.status == ROUTE_OK && r4.status == ROUTE_OK && fabs(r3.totalCost - r4.totalCost) < 1e-8,
          "repeated query after stamp wraparound is valid");
    freeResult(&r3);
    freeResult(&r4);

    /* 5. ensureRouteWorkspaceCapacity preserves old ws on OOM */
    int oldCap = ws->capacity;
    oom_at(0);
    int grown = ensureRouteWorkspaceCapacity(ws, 100);
    oom_off();
    CHECK(grown == 0 && ws->capacity == oldCap, "failed workspace grow preserves old workspace");

    freeRouteWorkspace(ws);
    freeCSRGraph(snap);

    printf("CSR/WS OOM & Safety: csrAllocs=%d, wsAllocs=%d, passed=%d, failed=%d\n",
           csrAllocs, wsAllocs, g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
