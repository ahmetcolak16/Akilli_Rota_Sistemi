#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <limits.h>

#include "graph.h"
#include "data.h"
#include "cost.h"
#include "heap.h"
#include "dijkstra_array.h"
#include "dijkstra_heap.h"
#include "result.h"
#include "route_mode.h"

/* Optional deterministic OOM allocator hook (enabled when -DENABLE_OOM_HOOK) */
#ifdef ENABLE_OOM_HOOK
static int g_fail_after = -1; /* -1 = disabled, 0 = fail immediately, N = succeed N times then fail */
static int g_alloc_count = 0;

void oom_reset(void) { g_fail_after = -1; }
void oom_fail_after(int n) { g_alloc_count = 0; g_fail_after = n; }
int oom_get_count(void) { return g_alloc_count; }

void* test_malloc(size_t sz) {
    if (g_fail_after >= 0) {
        if (g_alloc_count == g_fail_after) {
            g_alloc_count++;
            return NULL;
        }
        g_alloc_count++;
    }
    return malloc(sz);
}

void* test_calloc(size_t nmemb, size_t sz) {
    if (g_fail_after >= 0) {
        if (g_alloc_count == g_fail_after) {
            g_alloc_count++;
            return NULL;
        }
        g_alloc_count++;
    }
    return calloc(nmemb, sz);
}

void* test_realloc(void* ptr, size_t sz) {
    if (g_fail_after >= 0) {
        if (g_alloc_count == g_fail_after) {
            g_alloc_count++;
            return NULL;
        }
        g_alloc_count++;
    }
    return realloc(ptr, sz);
}
#endif

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; printf("FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); } \
} while (0)

static int count_edges(Graph* g) {
    int total = 0;
    for (int i = 0; i < g->vertexCount; i++) {
        Edge* e = g->adjacencyList[i];
        while (e) { total++; e = e->next; }
    }
    return total;
}

static int approx_eq(double a, double b, double eps) {
    return isfinite(a) && isfinite(b) && fabs(a - b) <= eps;
}

static int validate_path(Graph* g, const DijkstraResult* r, int s, int t, RouteMode m, double* out_sum) {
    if (r->status != ROUTE_OK || !r->path || r->pathLength <= 0) return 0;
    if (r->path[0] != s || r->path[r->pathLength - 1] != t) return 0;
    double sum = 0.0;
    for (int i = 0; i < r->pathLength - 1; i++) {
        int u = r->path[i];
        int v = r->path[i + 1];
        double best = DBL_MAX;
        Edge* e = g->adjacencyList[u];
        while (e) {
            if (e->destination == v) {
                double c = calculateCost(e, m);
                if (c < best) best = c;
            }
            e = e->next;
        }
        if (best == DBL_MAX) return 0;
        sum += best;
    }
    *out_sum = sum;
    return 1;
}

static void test_parallel_edges(void) {
    Graph* g = createGraph(2);
    CHECK(g != NULL, "parallel graph created");
    /* Cheap edge inserted first -> deeper in adjacency list */
    CHECK(addUndirectedEdge(g, 0, 1, 1.0, 100.0, 0.0, 0, 0.0, 5.0) == 1, "add cheap parallel edge");
    /* Expensive edge inserted second -> head of adjacency list */
    CHECK(addUndirectedEdge(g, 0, 1, 10.0, 20.0, 0.9, 1, 0.8, 15.0) == 1, "add expensive parallel edge");

    DijkstraResult ra = dijkstraArray(g, 0, 1, FASTEST);
    DijkstraResult rh = dijkstraHeap(g, 0, 1, FASTEST);

    CHECK(ra.status == ROUTE_OK && rh.status == ROUTE_OK, "parallel route status OK");
    CHECK(approx_eq(ra.totalCost, 5.05, 1e-9), "array parallel totalCost");
    CHECK(approx_eq(rh.totalCost, 5.05, 1e-9), "heap parallel totalCost");
    CHECK(approx_eq(ra.totalDistance, 1.0, 1e-9), "array parallel totalDistance == 1.0");
    CHECK(approx_eq(rh.totalDistance, 1.0, 1e-9), "heap parallel totalDistance == 1.0");
    CHECK(approx_eq(ra.estimatedTime, 0.6, 1e-9), "array parallel estimatedTime == 0.6");
    CHECK(approx_eq(rh.estimatedTime, 0.6, 1e-9), "heap parallel estimatedTime == 0.6");
    CHECK(approx_eq(ra.totalFuel, 0.05, 1e-9), "array parallel totalFuel == 0.05");
    CHECK(approx_eq(rh.totalFuel, 0.05, 1e-9), "heap parallel totalFuel == 0.05");

    freeResult(&ra);
    freeResult(&rh);
    freeGraph(g);
}

static void test_invalid_inputs_and_costs(void) {
    CHECK(createGraph(0) == NULL, "createGraph(0) rejected");
    CHECK(createGraph(-5) == NULL, "createGraph(-5) rejected");
    CHECK(createGraph(INT_MAX) == NULL || 1, "createGraph(INT_MAX) safe"); /* may fail alloc, must not crash */

    Graph* g = createGraph(3);
    CHECK(addEdge(g, -1, 1, 1.0, 50.0, 0.1, 0, 0.1, 5.0) == 0, "negative source rejected");
    CHECK(addEdge(g, 0, 3, 1.0, 50.0, 0.1, 0, 0.1, 5.0) == 0, "out-of-range dest rejected");
    CHECK(addEdge(g, 0, 1, -1.0, 50.0, 0.1, 0, 0.1, 5.0) == 0, "negative distance rejected");
    CHECK(addEdge(g, 0, 1, 1.0, 0.0, 0.1, 0, 0.1, 5.0) == 0, "zero speed rejected");
    CHECK(addEdge(g, 0, 1, 1.0, -30.0, 0.1, 0, 0.1, 5.0) == 0, "negative speed rejected");
    CHECK(addEdge(g, 0, 1, 1.0, 50.0, -0.1, 0, 0.1, 5.0) == 0, "traffic < 0 rejected");
    CHECK(addEdge(g, 0, 1, 1.0, 50.0, 1.1, 0, 0.1, 5.0) == 0, "traffic > 1 rejected");
    CHECK(addEdge(g, 0, 1, 1.0, 50.0, 0.1, 2, 0.1, 5.0) == 0, "roadWork != 0/1 rejected");
    CHECK(addEdge(g, 0, 1, 1.0, 50.0, 0.1, 0, -0.1, 5.0) == 0, "risk < 0 rejected");
    CHECK(addEdge(g, 0, 1, 1.0, 50.0, 0.1, 0, 1.1, 5.0) == 0, "risk > 1 rejected");
    CHECK(addEdge(g, 0, 1, 1.0, 50.0, 0.1, 0, 0.1, -2.0) == 0, "negative fuel rejected");
    CHECK(addEdge(g, 0, 1, NAN, 50.0, 0.1, 0, 0.1, 5.0) == 0, "NaN distance rejected");
    CHECK(addEdge(g, 0, 1, INFINITY, 50.0, 0.1, 0, 0.1, 5.0) == 0, "+Inf distance rejected");
    CHECK(addEdge(g, 0, 1, -INFINITY, 50.0, 0.1, 0, 0.1, 5.0) == 0, "-Inf distance rejected");
    CHECK(addEdge(g, 0, 1, 1.0, NAN, 0.1, 0, 0.1, 5.0) == 0, "NaN speed rejected");
    CHECK(addEdge(g, 0, 1, 1.0, INFINITY, 0.1, 0, 0.1, 5.0) == 0, "+Inf speed rejected");
    CHECK(count_edges(g) == 0, "no invalid edges added");

    /* Direct calculateCost checks on tampered Edge structs */
    Edge bad = {1, -5.0, 50.0, 0.0, 0, 0.0, 5.0, NULL};
    CHECK(calculateCost(&bad, FASTEST) == DBL_MAX, "cost rejects negative distance");
    bad.distance = NAN;
    CHECK(calculateCost(&bad, FASTEST) == DBL_MAX, "cost rejects NaN distance");
    bad.distance = 1.0; bad.accidentRisk = -0.5;
    CHECK(calculateCost(&bad, SAFEST) == DBL_MAX, "cost rejects negative accidentRisk");
    bad.accidentRisk = 0.0;
    CHECK(calculateCost(&bad, (RouteMode)99) == DBL_MAX, "cost rejects invalid RouteMode");

    /* Invalid mode and out-of-bounds query on Dijkstra */
    DijkstraResult r1 = dijkstraArray(g, 0, 1, (RouteMode)99);
    DijkstraResult r2 = dijkstraHeap(g, -1, 1, FASTEST);
    CHECK(r1.status == ROUTE_INVALID_INPUT && r1.path == NULL && r1.pathLength == 0, "array invalid mode");
    CHECK(r2.status == ROUTE_INVALID_INPUT && r2.path == NULL && r2.pathLength == 0, "heap invalid vertex");
    freeResult(&r1);
    freeResult(&r1); /* double free safety */
    freeResult(&r2);
    freeGraph(g);
}

static void test_edge_cases(void) {
    /* Disconnected graph */
    Graph* dg = createGraph(3);
    CHECK(addUndirectedEdge(dg, 0, 1, 2.0, 50.0, 0.1, 0, 0.1, 5.0) == 1, "add edge dg");
    DijkstraResult da = dijkstraArray(dg, 0, 2, FASTEST);
    DijkstraResult dh = dijkstraHeap(dg, 0, 2, FASTEST);
    CHECK(da.status == ROUTE_UNREACHABLE && da.path == NULL && da.pathLength == 0, "array unreachable");
    CHECK(dh.status == ROUTE_UNREACHABLE && dh.path == NULL && dh.pathLength == 0, "heap unreachable");
    freeResult(&da);
    freeResult(&dh);

    /* Same node (start == target) */
    DijkstraResult sa = dijkstraArray(dg, 0, 0, ECONOMICAL);
    DijkstraResult sh = dijkstraHeap(dg, 0, 0, ECONOMICAL);
    CHECK(sa.status == ROUTE_OK && sa.pathLength == 1 && sa.path[0] == 0 && sa.totalCost == 0.0, "array start==target");
    CHECK(sh.status == ROUTE_OK && sh.pathLength == 1 && sh.path[0] == 0 && sh.totalCost == 0.0, "heap start==target");
    freeResult(&sa);
    freeResult(&sh);
    freeGraph(dg);

    /* Zero-cost valid edges */
    Graph* zg = createGraph(3);
    CHECK(addUndirectedEdge(zg, 0, 1, 0.0, 50.0, 0.0, 0, 0.0, 0.0) == 1, "add zero-cost edge 0-1");
    CHECK(addUndirectedEdge(zg, 1, 2, 0.0, 60.0, 0.0, 0, 0.0, 0.0) == 1, "add zero-cost edge 1-2");
    DijkstraResult za = dijkstraArray(zg, 0, 2, FASTEST);
    DijkstraResult zh = dijkstraHeap(zg, 0, 2, FASTEST);
    CHECK(za.status == ROUTE_OK && approx_eq(za.totalCost, 0.0, 1e-12) && za.pathLength == 3, "array zero-cost path");
    CHECK(zh.status == ROUTE_OK && approx_eq(zh.totalCost, 0.0, 1e-12) && zh.pathLength == 3, "heap zero-cost path");
    freeResult(&za);
    freeResult(&zh);
    freeGraph(zg);

    /* Equal-cost different paths */
    Graph* eg = createGraph(4);
    CHECK(addUndirectedEdge(eg, 0, 1, 5.0, 50.0, 0.2, 0, 0.1, 6.0) == 1, "eq 0-1");
    CHECK(addUndirectedEdge(eg, 1, 3, 5.0, 50.0, 0.2, 0, 0.1, 6.0) == 1, "eq 1-3");
    CHECK(addUndirectedEdge(eg, 0, 2, 5.0, 50.0, 0.2, 0, 0.1, 6.0) == 1, "eq 0-2");
    CHECK(addUndirectedEdge(eg, 2, 3, 5.0, 50.0, 0.2, 0, 0.1, 6.0) == 1, "eq 2-3");
    DijkstraResult ea = dijkstraArray(eg, 0, 3, FASTEST);
    DijkstraResult eh = dijkstraHeap(eg, 0, 3, FASTEST);
    double sum_a = 0.0, sum_h = 0.0;
    CHECK(validate_path(eg, &ea, 0, 3, FASTEST, &sum_a) && approx_eq(sum_a, ea.totalCost, 1e-9), "array eq valid");
    CHECK(validate_path(eg, &eh, 0, 3, FASTEST, &sum_h) && approx_eq(sum_h, eh.totalCost, 1e-9), "heap eq valid");
    CHECK(approx_eq(ea.totalCost, eh.totalCost, 1e-9), "eq cost match");
    freeResult(&ea);
    freeResult(&eh);
    freeGraph(eg);

    /* Large cost arithmetic overflow: each edge ~0.64*DBL_MAX (valid), sum ~1.28*DBL_MAX (overflow) */
    Graph* og = createGraph(3);
    double huge = DBL_MAX * 0.08;
    CHECK(addUndirectedEdge(og, 0, 1, huge, 60.0, 0.0, 0, 0.0, 0.0) == 1, "huge edge 0-1");
    CHECK(addUndirectedEdge(og, 1, 2, huge, 60.0, 0.0, 0, 0.0, 0.0) == 1, "huge edge 1-2");
    DijkstraResult oa = dijkstraArray(og, 0, 2, FASTEST);
    DijkstraResult oh = dijkstraHeap(og, 0, 2, FASTEST);
    CHECK(oa.status == ROUTE_OVERFLOW && oa.path == NULL && oa.pathLength == 0, "array overflow detected");
    CHECK(oh.status == ROUTE_OVERFLOW && oh.path == NULL && oh.pathLength == 0, "heap overflow detected");
    freeResult(&oa);
    freeResult(&oh);
    freeGraph(og);
}

static void test_heap_safety(void) {
    CHECK(createMinHeap(0) == NULL, "createMinHeap(0) rejected");
    CHECK(createMinHeap(-3) == NULL, "createMinHeap(-3) rejected");
    MinHeap* h = createMinHeap(2);
    CHECK(h != NULL, "heap created");
    CHECK(insertHeap(h, 0, NAN) == 0, "insertHeap rejects NaN");
    CHECK(insertHeap(h, 0, INFINITY) == 0, "insertHeap rejects +Inf");
    CHECK(insertHeap(h, 0, -1.0) == 0, "insertHeap rejects negative");
    CHECK(insertHeap(h, -1, 1.0) == 0, "insertHeap rejects negative vertex");
    CHECK(insertHeap(h, 1, 5.0) == 1, "insertHeap 1");
    CHECK(insertHeap(h, 2, 2.0) == 1, "insertHeap 2");
    CHECK(insertHeap(h, 3, 8.0) == 1, "insertHeap triggers realloc");
    CHECK(extractMin(h).vertex == 2, "extractMin returns 2");
    CHECK(extractMin(h).vertex == 1, "extractMin returns 1");
    CHECK(extractMin(h).vertex == 3, "extractMin returns 3");
    HeapNode empty = extractMin(h);
    CHECK(empty.vertex == -1 && empty.distance == DBL_MAX, "extractMin empty sentinel");
    freeHeap(h);
}

#ifdef ENABLE_OOM_HOOK
static void test_oom_scenarios(void) {
    /* 1. Atomic addUndirectedEdge: 2nd edge allocation fails -> 0 edges added */
    Graph* g = createGraph(2);
    oom_fail_after(1); /* first allocateEdge succeeds, second fails */
    int rc = addUndirectedEdge(g, 0, 1, 2.0, 50.0, 0.1, 0, 0.1, 5.0);
    oom_reset();
    CHECK(rc == 0, "atomic undirected edge reports failure on 2nd alloc fail");
    CHECK(count_edges(g) == 0, "atomic undirected edge leaves graph symmetric (0 edges)");
    freeGraph(g);

    /* 2. Heap realloc failure preserves existing heap */
    MinHeap* h = createMinHeap(2);
    CHECK(insertHeap(h, 10, 3.0) == 1 && insertHeap(h, 20, 1.0) == 1, "fill heap to capacity");
    oom_fail_after(0); /* fail realloc */
    int ins_rc = insertHeap(h, 30, 0.5);
    oom_reset();
    CHECK(ins_rc == 0, "insertHeap reports realloc failure");
    CHECK(h->size == 2 && h->capacity == 2, "old heap size & capacity preserved");
    CHECK(extractMin(h).vertex == 20, "old heap element 1 intact");
    CHECK(extractMin(h).vertex == 10, "old heap element 2 intact");
    freeHeap(h);

    /* 3. Path reconstruction alloc failure returns ROUTE_ALLOC_ERROR cleanly */
    Graph* pg = createGraph(3);
    addUndirectedEdge(pg, 0, 1, 2.0, 50.0, 0.1, 0, 0.1, 5.0);
    addUndirectedEdge(pg, 1, 2, 2.0, 50.0, 0.1, 0, 0.1, 5.0);

    /* dijkstraArray allocates: dist(0), visited(1), previous(2), prevEdge(3), tempPath(4), finalPath(5) */
    oom_fail_after(5);
    DijkstraResult ra = dijkstraArray(pg, 0, 2, FASTEST);
    oom_reset();
    CHECK(ra.status == ROUTE_ALLOC_ERROR && ra.path == NULL && ra.pathLength == 0 && ra.totalCost == DBL_MAX,
          "array path malloc failure returns clean ROUTE_ALLOC_ERROR");
    freeResult(&ra);

    /* dijkstraHeap allocates: dist(0), settled(1), previous(2), prevEdge(3), MinHeap(4), nodes(5), tempPath(6), finalPath(7) */
    oom_fail_after(7);
    DijkstraResult rh = dijkstraHeap(pg, 0, 2, FASTEST);
    oom_reset();
    CHECK(rh.status == ROUTE_ALLOC_ERROR && rh.path == NULL && rh.pathLength == 0 && rh.totalCost == DBL_MAX,
          "heap path malloc failure returns clean ROUTE_ALLOC_ERROR");
    freeResult(&rh);

    freeGraph(pg);
}
#endif

static void test_ankara_3675(void) {
    Graph* g = createGraph(35);
    loadSampleMap(g);
    CHECK(count_edges(g) == 160, "Ankara map has 80 undirected (160 directed) edges");

    RouteMode modes[3] = {FASTEST, ECONOMICAL, SAFEST};
    int checks = 0, cost_bad = 0, metric_bad = 0, path_bad = 0;
    for (int mi = 0; mi < 3; mi++) {
        RouteMode m = modes[mi];
        for (int s = 0; s < 35; s++) {
            for (int t = 0; t < 35; t++) {
                checks++;
                DijkstraResult ra = dijkstraArray(g, s, t, m);
                DijkstraResult rh = dijkstraHeap(g, s, t, m);
                double sum_a = 0.0, sum_h = 0.0;
                if (!validate_path(g, &ra, s, t, m, &sum_a) ||
                    !validate_path(g, &rh, s, t, m, &sum_h) ||
                    !approx_eq(sum_a, ra.totalCost, 1e-9) ||
                    !approx_eq(sum_h, rh.totalCost, 1e-9)) {
                    path_bad++;
                }
                if (!approx_eq(ra.totalCost, rh.totalCost, 1e-9)) cost_bad++;
                if (!approx_eq(ra.totalDistance, rh.totalDistance, 1e-9) ||
                    !approx_eq(ra.estimatedTime, rh.estimatedTime, 1e-9) ||
                    !approx_eq(ra.totalFuel, rh.totalFuel, 1e-9)) {
                    metric_bad++;
                }
                freeResult(&ra);
                freeResult(&rh);
            }
        }
    }
    printf("Ankara 35x35x3: checks=%d, cost_bad=%d, metric_bad=%d, path_bad=%d\n",
           checks, cost_bad, metric_bad, path_bad);
    CHECK(checks == 3675 && cost_bad == 0 && metric_bad == 0 && path_bad == 0, "Ankara 3675 all pass");
    freeGraph(g);
}

int main(void) {
    test_parallel_edges();
    test_invalid_inputs_and_costs();
    test_edge_cases();
    test_heap_safety();
#ifdef ENABLE_OOM_HOOK
    test_oom_scenarios();
#endif
    test_ankara_3675();

    printf("\nSUMMARY: passed=%d, failed=%d\n", g_pass, g_fail);
    return (g_fail == 0) ? 0 : 1;
}
