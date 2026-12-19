#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <float.h>
#include <limits.h>
#include <time.h>

#include "graph.h"
#include "data.h"
#include "cost.h"
#include "heap.h"
#include "result.h"
#include "route_mode.h"
#include "dijkstra_array.h"
#include "dijkstra_heap.h"
#include "indexed_heap.h"
#include "dijkstra_indexed.h"
#include "dijkstra_bidirectional.h"

#include "test_framework.h"
#include "reference_oracle.h"

TestStats g_test_stats = {0, 0};

/* Plug-in algorithm registry (4 algorithms) */
static const AlgorithmEntry g_algorithms[] = {
    { "dijkstraArray",         dijkstraArray         },
    { "dijkstraHeap",          dijkstraHeap          },
    { "dijkstraIndexed",       dijkstraIndexed       },
    { "dijkstraBidirectional", dijkstraBidirectional }
};
static const int g_algorithm_count = (int)(sizeof(g_algorithms) / sizeof(g_algorithms[0]));

/* Optional deterministic OOM allocator hook */
#ifdef ENABLE_OOM_HOOK
static int g_oom_fail_idx = -1;
static int g_oom_cur_idx = 0;

static void oom_disable(void) { g_oom_fail_idx = -1; }
static void oom_enable_fail_at(int idx) { g_oom_cur_idx = 0; g_oom_fail_idx = idx; }
static int oom_count(void) { return g_oom_cur_idx; }

void* test_malloc(size_t sz) {
    if (g_oom_fail_idx >= 0) {
        if (g_oom_cur_idx == g_oom_fail_idx) {
            g_oom_cur_idx++;
            return NULL;
        }
        g_oom_cur_idx++;
    }
    return malloc(sz);
}

void* test_calloc(size_t nmemb, size_t sz) {
    if (g_oom_fail_idx >= 0) {
        if (g_oom_cur_idx == g_oom_fail_idx) {
            g_oom_cur_idx++;
            return NULL;
        }
        g_oom_cur_idx++;
    }
    return calloc(nmemb, sz);
}

void* test_realloc(void* ptr, size_t sz) {
    if (g_oom_fail_idx >= 0) {
        if (g_oom_cur_idx == g_oom_fail_idx) {
            g_oom_cur_idx++;
            return NULL;
        }
        g_oom_cur_idx++;
    }
    return realloc(ptr, sz);
}
#endif

/* Deterministic PRNG (xorshift64*) */
static uint64_t g_rng = 42ULL;
static void rng_seed(uint64_t s) { g_rng = s ? s : 42ULL; }
static uint64_t rng_next(void) {
    uint64_t x = g_rng;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    g_rng = x;
    return x * 2685821657736338717ULL;
}
static double rng_double(double lo, double hi) {
    double u = (double)(rng_next() >> 11) * (1.0 / 9007199254740992.0);
    return lo + u * (hi - lo);
}
static int rng_int(int bound) { return (int)(rng_next() % (uint64_t)bound); }

static int count_directed_edges(const Graph* g) {
    int total = 0;
    for (int i = 0; i < g->vertexCount; i++) {
        Edge* e = g->adjacencyList[i];
        while (e) { total++; e = e->next; }
    }
    return total;
}

/* Validate path continuity, optimality cost against oracle, and physical metrics */
static int validate_route(
    const Graph* g,
    const DijkstraResult* r,
    int s,
    int t,
    RouteMode m,
    double oracleCost
) {
    if (oracleCost == DBL_MAX) {
        return (r->status == ROUTE_UNREACHABLE || r->status == ROUTE_OVERFLOW) &&
               r->path == NULL && r->pathLength == 0 && r->totalCost == DBL_MAX;
    }

    if (r->status != ROUTE_OK || !r->path || r->pathLength <= 0) return 0;
    if (r->path[0] != s || r->path[r->pathLength - 1] != t) return 0;
    if (!t_approx_eq(r->totalCost, oracleCost, 1e-8)) return 0;

    double minEdgeCostSum = 0.0;
    for (int i = 0; i < r->pathLength - 1; i++) {
        int u = r->path[i];
        int v = r->path[i + 1];
        if (u < 0 || u >= g->vertexCount || v < 0 || v >= g->vertexCount) return 0;
        double best = DBL_MAX;
        Edge* e = g->adjacencyList[u];
        while (e) {
            if (e->destination == v) {
                double c = oracleEdgeCost(e, m);
                if (c < best) best = c;
            }
            e = e->next;
        }
        if (best == DBL_MAX) return 0;
        minEdgeCostSum += best;
    }

    if (!t_approx_eq(minEdgeCostSum, r->totalCost, 1e-8)) return 0;
    if (!isfinite(r->totalDistance) || r->totalDistance < 0.0) return 0;
    if (!isfinite(r->estimatedTime) || r->estimatedTime < 0.0) return 0;
    if (!isfinite(r->totalFuel) || r->totalFuel < 0.0) return 0;
    return 1;
}

static void print_group_summary(const char* name, int before_pass, int before_fail) {
    printf("  [%-24s] passed=%5d, failed=%d\n",
           name, g_test_stats.passed - before_pass, g_test_stats.failed - before_fail);
}

/* ---------------- GROUP 1: Graph operations ---------------- */
static void test_group_graph(void) {
    int bp = g_test_stats.passed, bf = g_test_stats.failed;

    T_CHECK(createGraph(0) == NULL, "createGraph(0)");
    T_CHECK(createGraph(-10) == NULL, "createGraph(-10)");
    freeGraph(NULL);

    Graph* g = createGraph(4);
    T_CHECK(g != NULL && g->vertexCount == 4, "createGraph(4)");
    T_CHECK(addEdge(NULL, 0, 1, 1, 50, 0.1, 0, 0.1, 5) == 0, "addEdge NULL graph");
    T_CHECK(addEdge(g, -1, 1, 1, 50, 0.1, 0, 0.1, 5) == 0, "addEdge neg src");
    T_CHECK(addEdge(g, 0, 4, 1, 50, 0.1, 0, 0.1, 5) == 0, "addEdge oob dst");
    T_CHECK(addEdge(g, 0, 1, -1, 50, 0.1, 0, 0.1, 5) == 0, "addEdge neg dist");
    T_CHECK(addEdge(g, 0, 1, 1, 0, 0.1, 0, 0.1, 5) == 0, "addEdge zero speed");
    T_CHECK(addEdge(g, 0, 1, 1, -10, 0.1, 0, 0.1, 5) == 0, "addEdge neg speed");
    T_CHECK(addEdge(g, 0, 1, 1, 50, -0.01, 0, 0.1, 5) == 0, "addEdge traffic<0");
    T_CHECK(addEdge(g, 0, 1, 1, 50, 1.01, 0, 0.1, 5) == 0, "addEdge traffic>1");
    T_CHECK(addEdge(g, 0, 1, 1, 50, 0.1, 2, 0.1, 5) == 0, "addEdge roadWork=2");
    T_CHECK(addEdge(g, 0, 1, 1, 50, 0.1, -1, 0.1, 5) == 0, "addEdge roadWork=-1");
    T_CHECK(addEdge(g, 0, 1, 1, 50, 0.1, 0, -0.01, 5) == 0, "addEdge risk<0");
    T_CHECK(addEdge(g, 0, 1, 1, 50, 0.1, 0, 1.01, 5) == 0, "addEdge risk>1");
    T_CHECK(addEdge(g, 0, 1, 1, 50, 0.1, 0, 0.1, -0.1) == 0, "addEdge neg fuel");
    T_CHECK(addEdge(g, 0, 1, NAN, 50, 0.1, 0, 0.1, 5) == 0, "addEdge NaN dist");
    T_CHECK(addEdge(g, 0, 1, INFINITY, 50, 0.1, 0, 0.1, 5) == 0, "addEdge +Inf dist");
    T_CHECK(addEdge(g, 0, 1, -INFINITY, 50, 0.1, 0, 0.1, 5) == 0, "addEdge -Inf dist");
    T_CHECK(addUndirectedEdge(g, 0, 4, 1, 50, 0.1, 0, 0.1, 5) == 0, "addUndirected oob");
    T_CHECK(addUndirectedEdge(g, 0, 1, 1, 50, NAN, 0, 0.1, 5) == 0, "addUndirected NaN");
    T_CHECK(count_directed_edges(g) == 0, "no invalid edges stored");

    T_CHECK(addEdge(g, 0, 1, 2.0, 60.0, 0.5, 1, 0.2, 6.0) == 1, "valid directed edge");
    T_CHECK(addUndirectedEdge(g, 1, 2, 3.0, 45.0, 0.0, 0, 0.0, 5.0) == 1, "valid undirected edge");
    T_CHECK(count_directed_edges(g) == 3, "directed edge count == 3");

    freeGraph(g);
    print_group_summary("1. Graph ops", bp, bf);
}

/* ---------------- GROUP 2: Cost calculations (hand-verified) ---------------- */
static void test_group_cost(void) {
    int bp = g_test_stats.passed, bf = g_test_stats.failed;

    /*
     * Hand calculation for:
     * distance = 10 km, speed = 60 km/h -> baseTime = 10.0 min
     * trafficDensity = 0.5, roadWork = 1, accidentRisk = 0.2, fuelConsumption = 8.0 L/100km -> fuelAmount = 0.8 L
     *
     * FASTEST:    10*8 + 10*0.5*3 + 4  + 0.2*1   + 0.8*5   = 80 + 15 + 4 + 0.2 + 4    = 103.20
     * ECONOMICAL: 10*1 + 10*0.5*0.5 + 1 + 0.2*0.3 + 0.8*100 = 10 + 2.5 + 1 + 0.06 + 80 = 93.56
     * SAFEST:     10*1 + 10*0.5*0.5 + 25 + 0.2*35 + 0.8*1  = 10 + 2.5 + 25 + 7 + 0.8  = 45.30
     */
    Edge e = {1, 10.0, 60.0, 0.5, 1, 0.2, 8.0, NULL};
    T_CHECK(t_approx_eq(calculateBaseTime(&e), 10.0, 1e-12), "baseTime hand calc");
    T_CHECK(t_approx_eq(calculateCost(&e, FASTEST), 103.20, 1e-12), "FASTEST hand calc");
    T_CHECK(t_approx_eq(calculateCost(&e, ECONOMICAL), 93.56, 1e-12), "ECONOMICAL hand calc");
    T_CHECK(t_approx_eq(calculateCost(&e, SAFEST), 45.30, 1e-12), "SAFEST hand calc");

    /* Check oracle agrees with hand calc */
    T_CHECK(t_approx_eq(oracleEdgeCost(&e, FASTEST), 103.20, 1e-12), "oracle FASTEST hand calc");
    T_CHECK(t_approx_eq(oracleEdgeCost(&e, ECONOMICAL), 93.56, 1e-12), "oracle ECONOMICAL hand calc");
    T_CHECK(t_approx_eq(oracleEdgeCost(&e, SAFEST), 45.30, 1e-12), "oracle SAFEST hand calc");

    T_CHECK(calculateBaseTime(NULL) == DBL_MAX, "baseTime NULL");
    T_CHECK(calculateCost(NULL, FASTEST) == DBL_MAX, "cost NULL");
    T_CHECK(calculateCost(&e, (RouteMode)42) == DBL_MAX, "cost invalid mode");

    Edge bad = {1, 10.0, 0.0, 0.5, 1, 0.2, 8.0, NULL};
    T_CHECK(calculateBaseTime(&bad) == DBL_MAX, "baseTime zero speed");
    T_CHECK(calculateCost(&bad, FASTEST) == DBL_MAX, "cost zero speed");
    bad.averageSpeed = 60.0; bad.distance = -1.0;
    T_CHECK(calculateBaseTime(&bad) == DBL_MAX, "baseTime neg dist");
    bad.distance = 10.0; bad.fuelConsumption = INFINITY;
    T_CHECK(calculateCost(&bad, ECONOMICAL) == DBL_MAX, "cost Inf fuel");
    bad.fuelConsumption = 8.0; bad.trafficDensity = NAN;
    T_CHECK(calculateCost(&bad, SAFEST) == DBL_MAX, "cost NaN traffic");

    print_group_summary("2. Cost calc", bp, bf);
}

/* ---------------- GROUP 3: Heap operations ---------------- */
static void test_group_heap(void) {
    int bp = g_test_stats.passed, bf = g_test_stats.failed;

    T_CHECK(createMinHeap(0) == NULL, "heap cap 0");
    T_CHECK(createMinHeap(-5) == NULL, "heap cap -5");
    T_CHECK(isHeapEmpty(NULL) == 1, "isHeapEmpty(NULL)");
    freeHeap(NULL);

    MinHeap* h = createMinHeap(2);
    T_CHECK(h != NULL && isHeapEmpty(h) == 1, "new heap empty");
    T_CHECK(insertHeap(NULL, 0, 1.0) == 0, "insert NULL heap");
    T_CHECK(insertHeap(h, -1, 1.0) == 0, "insert neg vertex");
    T_CHECK(insertHeap(h, 0, -0.5) == 0, "insert neg dist");
    T_CHECK(insertHeap(h, 0, NAN) == 0, "insert NaN");
    T_CHECK(insertHeap(h, 0, INFINITY) == 0, "insert +Inf");
    T_CHECK(insertHeap(h, 0, DBL_MAX) == 0, "insert DBL_MAX");

    double vals[] = {9.0, 3.0, 7.0, 1.0, 5.0, 2.0, 8.0, 4.0, 6.0, 0.0};
    for (int i = 0; i < 10; i++) {
        T_CHECK(insertHeap(h, i, vals[i]) == 1, "insert valid item");
    }
    double prev = -1.0;
    for (int i = 0; i < 10; i++) {
        HeapNode n = extractMin(h);
        T_CHECK(n.vertex >= 0 && n.distance >= prev, "extractMin sorted order");
        prev = n.distance;
    }
    T_CHECK(isHeapEmpty(h) == 1, "heap empty after extracts");
    HeapNode empty = extractMin(h);
    T_CHECK(empty.vertex == -1 && empty.distance == DBL_MAX, "empty extract sentinel");

    freeHeap(h);

    /* Dedicated IndexedMinHeap tests */
    T_CHECK(createIndexedMinHeap(0) == NULL, "iheap cap 0");
    T_CHECK(createIndexedMinHeap(-2) == NULL, "iheap cap -2");
    T_CHECK(isIndexedHeapEmpty(NULL) == 1, "iheap empty NULL");
    T_CHECK(indexedHeapValidateInvariants(NULL) == 0, "iheap invariants NULL");
    freeIndexedMinHeap(NULL);

    IndexedMinHeap* ih = createIndexedMinHeap(16);
    T_CHECK(ih != NULL && isIndexedHeapEmpty(ih) == 1, "iheap created");
    T_CHECK(indexedHeapPeekMin(ih).vertex == -1, "iheap peek empty");
    T_CHECK(indexedHeapExtractMin(ih).vertex == -1, "iheap extract empty");
    T_CHECK(indexedHeapInsert(ih, -1, 1.0) == 0, "iheap insert neg vertex");
    T_CHECK(indexedHeapInsert(ih, 16, 1.0) == 0, "iheap insert oob vertex");
    T_CHECK(indexedHeapInsert(ih, 0, NAN) == 0, "iheap insert NaN");
    T_CHECK(indexedHeapInsert(ih, 0, 10.0) == 1, "iheap insert 0");
    T_CHECK(indexedHeapInsert(ih, 0, 5.0) == 0, "iheap reject duplicate insert");
    T_CHECK(indexedHeapContains(ih, 0) == 1 && indexedHeapContains(ih, 1) == 0, "iheap contains");
    T_CHECK(indexedHeapDecreaseKey(ih, 0, 12.0) == 0, "iheap reject increase");
    T_CHECK(indexedHeapDecreaseKey(ih, 0, 10.0) == 0, "iheap reject equal decrease");
    T_CHECK(indexedHeapDecreaseKey(ih, 0, 2.0) == 1, "iheap decrease-key succeeds");
    T_CHECK(indexedHeapPeekMin(ih).distance == 2.0, "iheap peek after decrease-key");
    T_CHECK(indexedHeapValidateInvariants(ih) == 1, "iheap invariants after decrease-key");
    T_CHECK(indexedHeapPushOrDecrease(ih, 0, 1.0) == 2, "iheap pushOrDecrease decrease");
    T_CHECK(indexedHeapPushOrDecrease(ih, 1, 1.0) == 1, "iheap pushOrDecrease equal priority insert");
    T_CHECK(indexedHeapPushOrDecrease(ih, 1, 5.0) == 0, "iheap pushOrDecrease no-op");

    for (int i = 2; i < 16; i++) {
        T_CHECK(indexedHeapInsert(ih, i, (double)(20 - i)) == 1, "iheap fill to capacity");
    }
    T_CHECK(ih->size == 16 && indexedHeapValidateInvariants(ih) == 1, "iheap full invariants");
    double last = -1.0;
    while (!isIndexedHeapEmpty(ih)) {
        IndexedHeapNode mn = indexedHeapExtractMin(ih);
        T_CHECK(mn.distance >= last && indexedHeapValidateInvariants(ih) == 1, "iheap sorted extract + invariant");
        last = mn.distance;
    }
    freeIndexedMinHeap(ih);

    /* Check maxHeapSize <= V for Indexed Dijkstra on a parallel-edge graph */
    Graph* pg = createGraph(5);
    for (int k = 0; k < 20; k++) {
        addUndirectedEdge(pg, k % 5, (k + 1) % 5, 1.0 + k * 0.5, 50.0, 0.2, 0, 0.1, 5.0);
    }
    DijkstraResult ir = dijkstraIndexed(pg, 0, 4, FASTEST);
    T_CHECK(ir.status == ROUTE_OK && ir.metrics.maxHeapSize <= 5, "indexed dijkstra maxHeapSize <= V");
    freeResult(&ir);
    freeGraph(pg);

    print_group_summary("3. Heap ops", bp, bf);
}

/* ---------------- GROUP 4: Deterministic Dijkstra correctness ---------------- */
static void test_group_dijkstra_deterministic(void) {
    int bp = g_test_stats.passed, bf = g_test_stats.failed;
    RouteMode modes[3] = {FASTEST, ECONOMICAL, SAFEST};

    /* 4a. Single-node graph */
    {
        Graph* g = createGraph(1);
        for (int mi = 0; mi < 3; mi++) {
            for (int ai = 0; ai < g_algorithm_count; ai++) {
                DijkstraResult r = g_algorithms[ai].fn(g, 0, 0, modes[mi]);
                T_CHECK(r.status == ROUTE_OK && r.pathLength == 1 && r.path[0] == 0 && r.totalCost == 0.0, "1-node");
                freeResult(&r);
            }
        }
        freeGraph(g);
    }

    /* 4b. Two-node + parallel edges (all 3 modes) */
    {
        Graph* g = createGraph(2);
        addUndirectedEdge(g, 0, 1, 1.0, 100.0, 0.0, 0, 0.0, 5.0);  /* cheaper, deeper in list */
        addUndirectedEdge(g, 0, 1, 10.0, 20.0, 0.9, 1, 0.8, 15.0); /* expensive, head of list */
        for (int mi = 0; mi < 3; mi++) {
            ReferenceOracle* o = buildReferenceOracle(g, modes[mi]);
            double expCost = queryReferenceOracle(o, 0, 1);
            for (int ai = 0; ai < g_algorithm_count; ai++) {
                DijkstraResult r = g_algorithms[ai].fn(g, 0, 1, modes[mi]);
                T_CHECK(validate_route(g, &r, 0, 1, modes[mi], expCost), "parallel edge route");
                T_CHECK(t_approx_eq(r.totalDistance, 1.0, 1e-9), "parallel edge dist");
                T_CHECK(t_approx_eq(r.totalFuel, 0.05, 1e-9), "parallel edge fuel");
                freeResult(&r);
            }
            freeReferenceOracle(o);
        }
        freeGraph(g);
    }

    /* 4c. Zero-cost edges and zero-cost cycle */
    {
        Graph* g = createGraph(4);
        addEdge(g, 0, 1, 0.0, 60.0, 0.0, 0, 0.0, 0.0);
        addEdge(g, 1, 2, 0.0, 60.0, 0.0, 0, 0.0, 0.0);
        addEdge(g, 2, 0, 0.0, 60.0, 0.0, 0, 0.0, 0.0); /* zero-cost cycle */
        addEdge(g, 2, 3, 2.0, 60.0, 0.0, 0, 0.0, 5.0);
        for (int mi = 0; mi < 3; mi++) {
            ReferenceOracle* o = buildReferenceOracle(g, modes[mi]);
            double expCost = queryReferenceOracle(o, 0, 3);
            for (int ai = 0; ai < g_algorithm_count; ai++) {
                DijkstraResult r = g_algorithms[ai].fn(g, 0, 3, modes[mi]);
                T_CHECK(validate_route(g, &r, 0, 3, modes[mi], expCost), "zero-cost cycle");
                freeResult(&r);
            }
            freeReferenceOracle(o);
        }
        freeGraph(g);
    }

    /* 4d. Directed graph asymmetry + disconnected + self-loop */
    {
        Graph* g = createGraph(4);
        addEdge(g, 0, 1, 2.0, 50.0, 0.1, 0, 0.1, 5.0);
        addEdge(g, 1, 1, 0.5, 50.0, 0.0, 0, 0.0, 5.0); /* self-loop */
        addEdge(g, 1, 2, 3.0, 50.0, 0.1, 0, 0.1, 5.0);
        /* Reverse 2 -> 0 should be unreachable, node 3 disconnected */
        for (int mi = 0; mi < 3; mi++) {
            ReferenceOracle* o = buildReferenceOracle(g, modes[mi]);
            for (int ai = 0; ai < g_algorithm_count; ai++) {
                DijkstraResult r1 = g_algorithms[ai].fn(g, 0, 2, modes[mi]);
                T_CHECK(validate_route(g, &r1, 0, 2, modes[mi], queryReferenceOracle(o, 0, 2)), "directed 0->2");
                freeResult(&r1);

                DijkstraResult r2 = g_algorithms[ai].fn(g, 2, 0, modes[mi]);
                T_CHECK(r2.status == ROUTE_UNREACHABLE && r2.path == NULL, "directed rev unreachable");
                freeResult(&r2);

                DijkstraResult r3 = g_algorithms[ai].fn(g, 0, 3, modes[mi]);
                T_CHECK(r3.status == ROUTE_UNREACHABLE && r3.path == NULL, "disconnected 0->3");
                freeResult(&r3);
            }
            freeReferenceOracle(o);
        }
        freeGraph(g);
    }

    /* 4e. Equal-cost alternative paths */
    {
        Graph* g = createGraph(4);
        addUndirectedEdge(g, 0, 1, 4.0, 60.0, 0.2, 0, 0.1, 5.0);
        addUndirectedEdge(g, 1, 3, 4.0, 60.0, 0.2, 0, 0.1, 5.0);
        addUndirectedEdge(g, 0, 2, 4.0, 60.0, 0.2, 0, 0.1, 5.0);
        addUndirectedEdge(g, 2, 3, 4.0, 60.0, 0.2, 0, 0.1, 5.0);
        for (int mi = 0; mi < 3; mi++) {
            ReferenceOracle* o = buildReferenceOracle(g, modes[mi]);
            double expCost = queryReferenceOracle(o, 0, 3);
            for (int ai = 0; ai < g_algorithm_count; ai++) {
                DijkstraResult r = g_algorithms[ai].fn(g, 0, 3, modes[mi]);
                T_CHECK(validate_route(g, &r, 0, 3, modes[mi], expCost), "equal-cost paths");
                freeResult(&r);
            }
            freeReferenceOracle(o);
        }
        freeGraph(g);
    }

    /* 4f. Overflow scenarios explicitly requested */
    {
        /* (1) Overflowing alternative path + valid short path -> MUST return ROUTE_OK */
        Graph* g = createGraph(4);
        double huge = DBL_MAX * 0.08;
        addEdge(g, 0, 1, huge, 60.0, 0.0, 0, 0.0, 0.0);
        addEdge(g, 1, 3, huge, 60.0, 0.0, 0, 0.0, 0.0); /* overflows */
        addEdge(g, 0, 2, 2.0, 60.0, 0.0, 0, 0.0, 5.0);
        addEdge(g, 2, 3, 3.0, 60.0, 0.0, 0, 0.0, 5.0);   /* valid short path */
        ReferenceOracle* o = buildReferenceOracle(g, FASTEST);
        for (int ai = 0; ai < g_algorithm_count; ai++) {
            DijkstraResult r = g_algorithms[ai].fn(g, 0, 3, FASTEST);
            T_CHECK(r.status == ROUTE_OK && validate_route(g, &r, 0, 3, FASTEST, queryReferenceOracle(o, 0, 3)),
                    "overflow alt path does not break valid path");
            freeResult(&r);
        }
        freeReferenceOracle(o);
        freeGraph(g);
    }
    {
        /* (2) All paths to target overflow -> ROUTE_OVERFLOW */
        Graph* g = createGraph(3);
        double huge = DBL_MAX * 0.08;
        addEdge(g, 0, 1, huge, 60.0, 0.0, 0, 0.0, 0.0);
        addEdge(g, 1, 2, huge, 60.0, 0.0, 0, 0.0, 0.0);
        for (int ai = 0; ai < g_algorithm_count; ai++) {
            DijkstraResult r = g_algorithms[ai].fn(g, 0, 2, FASTEST);
            T_CHECK(r.status == ROUTE_OVERFLOW && r.path == NULL && r.pathLength == 0,
                    "all paths overflow returns ROUTE_OVERFLOW");
            freeResult(&r);
        }
        freeGraph(g);
    }
    {
        /* (3) Physical metric overflow (fuel overflows while cost is finite) */
        Graph* g = createGraph(2);
        addEdge(g, 0, 1, 1e200, 1e200, 0.0, 0, 0.0, 1e200);
        for (int ai = 0; ai < g_algorithm_count; ai++) {
            DijkstraResult r = g_algorithms[ai].fn(g, 0, 1, FASTEST);
            T_CHECK(r.status != ROUTE_OK && r.path == NULL && r.pathLength == 0,
                    "metric/cost overflow never returns corrupt ROUTE_OK");
            freeResult(&r);
        }
        freeGraph(g);
    }

    /* 4g. Mandatory Bidirectional regression: first meeting node is NOT optimal!
     * Path A (meets first at node 1): 0 -> 1 (cost ~26) -> 4 (cost ~26) => total ~52
     * Path B (optimal via 2,3):       0 -> 2 (cost ~16) -> 3 (cost ~16) -> 4 (cost ~16) => total ~48
     * Stopping at first meeting node (1) would return ~52 instead of ~48!
     */
    {
        Graph* g = createGraph(5);
        addUndirectedEdge(g, 0, 1, 2.0, 60.0, 0.0, 1, 0.0, 0.0); /* 16 + 4 = 20 */
        addUndirectedEdge(g, 1, 4, 2.0, 60.0, 0.0, 1, 0.0, 0.0); /* 16 + 4 = 20 -> total 40 */
        addUndirectedEdge(g, 0, 2, 1.5, 60.0, 0.0, 0, 0.0, 0.0); /* 12 */
        addUndirectedEdge(g, 2, 3, 1.5, 60.0, 0.0, 0, 0.0, 0.0); /* 12 */
        addUndirectedEdge(g, 3, 4, 1.5, 60.0, 0.0, 0, 0.0, 0.0); /* 12 -> total 36 */

        ReferenceOracle* o = buildReferenceOracle(g, FASTEST);
        double expCost = queryReferenceOracle(o, 0, 4); /* 36.0 */
        DijkstraResult rb = dijkstraBidirectional(g, 0, 4, FASTEST);
        T_CHECK(t_approx_eq(expCost, 36.0, 1e-9), "first-meet test oracle == 36.0");
        T_CHECK(validate_route(g, &rb, 0, 4, FASTEST, expCost), "bidirectional does not stop at suboptimal first meet");
        T_CHECK(rb.pathLength == 4 && rb.path[1] == 2 && rb.path[2] == 3, "bidirectional picks optimal 0-2-3-4");
        freeResult(&rb);
        freeReferenceOracle(o);
        freeGraph(g);
    }

    /* 4h. Bidirectional long linear chain (100 nodes) + asymmetric directed graph */
    {
        Graph* lg = createGraph(100);
        for (int i = 0; i < 99; i++) {
            addEdge(lg, i, i + 1, 1.0 + (i % 5) * 0.5, 60.0, 0.1, 0, 0.05, 5.0);
        }
        DijkstraResult ra = dijkstraArray(lg, 0, 99, FASTEST);
        DijkstraResult ri = dijkstraIndexed(lg, 0, 99, FASTEST);
        DijkstraResult rb = dijkstraBidirectional(lg, 0, 99, FASTEST);
        DijkstraResult rrev = dijkstraBidirectional(lg, 99, 0, FASTEST);
        T_CHECK(ra.status == ROUTE_OK && ri.status == ROUTE_OK && rb.status == ROUTE_OK, "long chain OK");
        T_CHECK(t_approx_eq(ra.totalCost, rb.totalCost, 1e-8) && rb.pathLength == 100, "long chain cost & len");
        T_CHECK(rrev.status == ROUTE_UNREACHABLE && rrev.path == NULL, "long chain reverse unreachable");
        freeResult(&ra); freeResult(&ri); freeResult(&rb); freeResult(&rrev);
        freeGraph(lg);
    }

    print_group_summary("4. Dijkstra determ.", bp, bf);
}

/* ---------------- GROUP 5: Result object & memory management ---------------- */
static void test_group_result(void) {
    int bp = g_test_stats.passed, bf = g_test_stats.failed;

    DijkstraResult r1 = createEmptyResult(ROUTE_UNREACHABLE);
    DijkstraResult r2 = createEmptyResult(ROUTE_ALLOC_ERROR);
    T_CHECK(r1.status == ROUTE_UNREACHABLE && r1.path == NULL && r1.pathLength == 0 && r1.totalCost == DBL_MAX,
            "empty result unreachable");
    T_CHECK(r2.status == ROUTE_ALLOC_ERROR && r2.path == NULL && r2.pathLength == 0,
            "empty result alloc error");
    T_CHECK(getRouteStatusName(ROUTE_OK) != NULL, "status name OK");
    T_CHECK(getRouteStatusName(ROUTE_OVERFLOW) != NULL, "status name OVERFLOW");
    T_CHECK(getRouteStatusName((RouteStatus)99) != NULL, "status name unknown");

    freeResult(NULL);
    freeResult(&r1);
    freeResult(&r1); /* repeated freeResult */

    print_group_summary("5. Result & mem", bp, bf);
}

/* ---------------- GROUP 6: Ankara 35x35x3 integration vs Oracle ---------------- */
static void test_group_ankara(void) {
    int bp = g_test_stats.passed, bf = g_test_stats.failed;
    Graph* g = createGraph(35);
    loadSampleMap(g);
    T_CHECK(count_directed_edges(g) == 160, "Ankara has 80 undirected edges");

    RouteMode modes[3] = {FASTEST, ECONOMICAL, SAFEST};
    int checks = 0;
    for (int mi = 0; mi < 3; mi++) {
        ReferenceOracle* o = buildReferenceOracle(g, modes[mi]);
        for (int s = 0; s < 35; s++) {
            for (int t = 0; t < 35; t++) {
                double expCost = queryReferenceOracle(o, s, t);
                for (int ai = 0; ai < g_algorithm_count; ai++) {
                    checks++;
                    DijkstraResult r = g_algorithms[ai].fn(g, s, t, modes[mi]);
                    T_CHECK(validate_route(g, &r, s, t, modes[mi], expCost), "Ankara route vs oracle");
                    freeResult(&r);
                }
            }
        }
        freeReferenceOracle(o);
    }
    freeGraph(g);
    printf("    (Ankara algorithm-vs-oracle comparisons: %d)\n", checks);
    print_group_summary("6. Ankara 35x35x3", bp, bf);
}

/* ---------------- GROUP 7: Exhaustive OOM injection sweep ---------------- */
static void test_group_oom(void) {
    int bp = g_test_stats.passed, bf = g_test_stats.failed;
#ifdef ENABLE_OOM_HOOK
    Graph* g = createGraph(6);
    addUndirectedEdge(g, 0, 1, 2.0, 50.0, 0.2, 0, 0.1, 5.0);
    addUndirectedEdge(g, 1, 2, 3.0, 60.0, 0.1, 0, 0.05, 6.0);
    addUndirectedEdge(g, 2, 3, 2.5, 45.0, 0.4, 1, 0.2, 7.0);
    addUndirectedEdge(g, 0, 4, 4.0, 70.0, 0.1, 0, 0.1, 8.0);
    addUndirectedEdge(g, 4, 3, 1.5, 50.0, 0.2, 0, 0.1, 5.5);
    addUndirectedEdge(g, 1, 5, 2.0, 40.0, 0.3, 0, 0.15, 6.0);
    addUndirectedEdge(g, 5, 3, 2.0, 40.0, 0.3, 0, 0.15, 6.0);

    /* Sweep every allocation inside addUndirectedEdge */
    int edgesBefore = count_directed_edges(g);
    for (int k = 0; k < 2; k++) {
        oom_enable_fail_at(k);
        int rc = addUndirectedEdge(g, 0, 5, 1.0, 50.0, 0.1, 0, 0.1, 5.0);
        oom_disable();
        T_CHECK(rc == 0 && count_directed_edges(g) == edgesBefore, "OOM addUndirectedEdge atomic");
    }

    /* Sweep every allocation inside each Dijkstra algorithm */
    for (int ai = 0; ai < g_algorithm_count; ai++) {
        oom_enable_fail_at(1000000); /* count allocations during full run */
        DijkstraResult okRun = g_algorithms[ai].fn(g, 0, 3, FASTEST);
        int totalAllocs = oom_count();
        oom_disable();
        T_CHECK(okRun.status == ROUTE_OK && totalAllocs > 0, "OOM baseline run");
        freeResult(&okRun);

        for (int k = 0; k < totalAllocs; k++) {
            oom_enable_fail_at(k);
            DijkstraResult r = g_algorithms[ai].fn(g, 0, 3, FASTEST);
            oom_disable();
            T_CHECK(r.status == ROUTE_ALLOC_ERROR && r.path == NULL &&
                    r.pathLength == 0 && r.totalCost == DBL_MAX,
                    "OOM sweep returns clean ROUTE_ALLOC_ERROR");
            freeResult(&r);
        }
    }

    /* Sweep realloc failure on MinHeap */
    MinHeap* h = createMinHeap(2);
    insertHeap(h, 1, 10.0);
    insertHeap(h, 2, 2.0);
    oom_enable_fail_at(0);
    int ins_rc = insertHeap(h, 3, 1.0);
    oom_disable();
    T_CHECK(ins_rc == 0 && h->size == 2 && h->capacity == 2, "OOM heap realloc preserves state");
    T_CHECK(extractMin(h).vertex == 2, "OOM heap item 1 preserved");
    T_CHECK(extractMin(h).vertex == 1, "OOM heap item 2 preserved");
    freeHeap(h);

    freeGraph(g);
#else
    printf("    (Skipped: compile with -DENABLE_OOM_HOOK to run exhaustive OOM sweep)\n");
#endif
    print_group_summary("7. OOM sweep", bp, bf);
}

/* ---------------- GROUP 8: Random graph fuzzing vs independent Oracle ---------------- */
static void test_group_random_fuzz(void) {
    int bp = g_test_stats.passed, bf = g_test_stats.failed;

    uint64_t seeds[3] = {42ULL, 123ULL, 2026ULL};
    int sizes[4] = {5, 10, 25, 50};
    double densities[3] = {0.15, 0.45, 0.80};
    RouteMode modes[3] = {FASTEST, ECONOMICAL, SAFEST};

    long comparisons = 0;

    for (int si = 0; si < 3; si++) {
        rng_seed(seeds[si]);
        for (int ni = 0; ni < 4; ni++) {
            int n = sizes[ni];
            for (int di = 0; di < 3; di++) {
                double p = densities[di];
                for (int directed = 0; directed <= 1; directed++) {
                    Graph* g = createGraph(n);
                    /* Mix connected/disconnected by skipping backbone on some graphs */
                    if ((si + ni + di) % 2 == 0) {
                        for (int i = 0; i < n - 1; i++) {
                            double dist = rng_double(0.5, 40.0);
                            double spd  = rng_double(20.0, 120.0);
                            double trf  = rng_double(0.0, 1.0);
                            int rw      = (int)(rng_next() & 1ULL);
                            double risk = rng_double(0.0, 1.0);
                            double fuel = rng_double(3.0, 12.0);
                            if (directed) addEdge(g, i, i + 1, dist, spd, trf, rw, risk, fuel);
                            else addUndirectedEdge(g, i, i + 1, dist, spd, trf, rw, risk, fuel);
                        }
                    }

                    int extraTarget = (int)(p * n * (n - 1) / 2.0);
                    if (extraTarget > 250) extraTarget = 250;
                    /* Intentionally allow parallel edges */
                    for (int e = 0; e < extraTarget; e++) {
                        int u = rng_int(n);
                        int v = rng_int(n);
                        double dist = rng_double(0.0, 40.0);
                        double spd  = rng_double(20.0, 120.0);
                        double trf  = rng_double(0.0, 1.0);
                        int rw      = (int)(rng_next() & 1ULL);
                        double risk = rng_double(0.0, 1.0);
                        double fuel = rng_double(0.0, 12.0);
                        if (directed) addEdge(g, u, v, dist, spd, trf, rw, risk, fuel);
                        else addUndirectedEdge(g, u, v, dist, spd, trf, rw, risk, fuel);
                    }

                    for (int mi = 0; mi < 3; mi++) {
                        ReferenceOracle* o = buildReferenceOracle(g, modes[mi]);
                        int queries = 30;
                        for (int q = 0; q < queries; q++) {
                            int s = rng_int(n);
                            int t = rng_int(n);
                            double expCost = queryReferenceOracle(o, s, t);
                            for (int ai = 0; ai < g_algorithm_count; ai++) {
                                comparisons++;
                                DijkstraResult r = g_algorithms[ai].fn(g, s, t, modes[mi]);
                                if (!validate_route(g, &r, s, t, modes[mi], expCost)) {
                                    fprintf(stderr,
                                            "FUZZ MISMATCH: seed=%lu n=%d p=%.2f dir=%d mode=%d algo=%s s=%d t=%d exp=%.6f got=%.6f status=%d\n",
                                            (unsigned long)seeds[si], n, p, directed,
                                            (int)modes[mi], g_algorithms[ai].name,
                                            s, t, expCost, r.totalCost, (int)r.status);
                                    g_test_stats.failed++;
                                } else {
                                    g_test_stats.passed++;
                                }
                                freeResult(&r);
                            }
                        }
                        freeReferenceOracle(o);
                    }

                    freeGraph(g);
                }
            }
        }
    }

    printf("    (Random fuzz algorithm-vs-oracle comparisons: %ld)\n", comparisons);
    T_CHECK(comparisons >= 10000, "at least 10,000 random comparisons");
    print_group_summary("8. Random fuzz", bp, bf);
}

int main(void) {
    clock_t t0 = clock();
    printf("=== Akilli Rota Sistemi - Automated Test Suite (algorithms=%d) ===\n", g_algorithm_count);

    test_group_graph();
    test_group_cost();
    test_group_heap();
    test_group_dijkstra_deterministic();
    test_group_result();
    test_group_ankara();
    test_group_oom();
    test_group_random_fuzz();

    double elapsed_s = (double)(clock() - t0) / CLOCKS_PER_SEC;
    printf("\nTOTAL: passed=%d, failed=%d, elapsed=%.3f s\n",
           g_test_stats.passed, g_test_stats.failed, elapsed_s);
    return (g_test_stats.failed == 0) ? 0 : 1;
}
