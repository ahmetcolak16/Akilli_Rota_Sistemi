#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <float.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "graph.h"
#include "data.h"
#include "dijkstra_array.h"
#include "dijkstra_heap.h"
#include "dijkstra_indexed.h"
#include "dijkstra_bidirectional.h"
#include "result.h"
#include "route_mode.h"

static uint64_t rng_state = 42ULL;
static uint64_t rng_next(void) {
    uint64_t x = rng_state;
    x ^= x >> 12; x ^= x << 25; x ^= x >> 27;
    rng_state = x;
    return x * 2685821657736338717ULL;
}
static double rng_double(double lo, double hi) {
    double u = (double)(rng_next() >> 11) * (1.0 / 9007199254740992.0);
    return lo + u * (hi - lo);
}
static int rng_int(int bound) { return (int)(rng_next() % (uint64_t)bound); }

static double now_ms(void) {
#ifdef _WIN32
    static LARGE_INTEGER freq;
    static int init = 0;
    LARGE_INTEGER c;
    if (!init) { QueryPerformanceFrequency(&freq); init = 1; }
    QueryPerformanceCounter(&c);
    return ((double)c.QuadPart * 1000.0) / (double)freq.QuadPart;
#else
    return 0.0;
#endif
}

typedef struct { uint64_t* keys; int cap; } EdgeSet;
static EdgeSet* es_create(int exp_n) {
    int cap = 16; while (cap < exp_n * 2) cap <<= 1;
    EdgeSet* s = (EdgeSet*)malloc(sizeof(EdgeSet));
    s->cap = cap;
    s->keys = (uint64_t*)malloc((size_t)cap * sizeof(uint64_t));
    for (int i = 0; i < cap; i++) s->keys[i] = UINT64_MAX;
    return s;
}
static void es_free(EdgeSet* s) { free(s->keys); free(s); }
static int es_insert(EdgeSet* s, int u, int v) {
    if (u > v) { int t = u; u = v; v = t; }
    uint64_t key = ((uint64_t)(uint32_t)u << 32) | (uint32_t)v;
    uint64_t h = (key * 11400714819323198485ULL) & (uint64_t)(s->cap - 1);
    while (s->keys[h] != UINT64_MAX) {
        if (s->keys[h] == key) return 0;
        h = (h + 1) & (uint64_t)(s->cap - 1);
    }
    s->keys[h] = key;
    return 1;
}

static void add_rand_edge(Graph* g, int u, int v) {
    addUndirectedEdge(g, u, v,
        rng_double(1.0, 50.0), rng_double(30.0, 120.0),
        rng_double(0.0, 1.0), (int)(rng_next() & 1ULL),
        rng_double(0.0, 1.0), rng_double(5.0, 10.0));
}

static Graph* gen_sparse(int n, int extra) {
    Graph* g = createGraph(n);
    EdgeSet* seen = es_create(n + extra + 16);
    for (int i = 0; i < n - 1; i++) {
        if (es_insert(seen, i, i + 1)) add_rand_edge(g, i, i + 1);
    }
    int added = 0;
    while (added < extra) {
        int u = rng_int(n), v = rng_int(n);
        if (u != v && es_insert(seen, u, v)) { add_rand_edge(g, u, v); added++; }
    }
    es_free(seen);
    return g;
}

static Graph* gen_dense(int n, double p) {
    Graph* g = createGraph(n);
    for (int i = 0; i < n - 1; i++) add_rand_edge(g, i, i + 1);
    for (int i = 0; i < n; i++) {
        for (int j = i + 2; j < n; j++) {
            if (rng_double(0.0, 1.0) < p) add_rand_edge(g, i, j);
        }
    }
    return g;
}

static volatile double sink = 0.0;

typedef DijkstraResult (*AlgoFn)(Graph*, int, int, RouteMode);

static void bench(const char* name, Graph* g, int pairs, int runs) {
    AlgoFn fns[4] = { dijkstraArray, dijkstraHeap, dijkstraIndexed, dijkstraBidirectional };
    double sums[4] = {0, 0, 0, 0};

    int* srcs = (int*)malloc((size_t)pairs * sizeof(int));
    int* dsts = (int*)malloc((size_t)pairs * sizeof(int));
    for (int i = 0; i < pairs; i++) {
        srcs[i] = rng_int(g->vertexCount);
        do { dsts[i] = rng_int(g->vertexCount); } while (dsts[i] == srcs[i]);
    }

    /* Warmup */
    for (int w = 0; w < 4; w++) {
        for (int a = 0; a < 4; a++) {
            DijkstraResult r = fns[a](g, srcs[w % pairs], dsts[w % pairs], FASTEST);
            sink += r.totalCost;
            freeResult(&r);
        }
    }

    /* Verify exact cost equality + sample settled nodes on pair 0 */
    uint64_t settled0[4] = {0}, maxH0[4] = {0}, dec0[4] = {0};
    double cost0[4] = {0};
    for (int a = 0; a < 4; a++) {
        DijkstraResult r = fns[a](g, srcs[0], dsts[0], FASTEST);
        cost0[a] = r.totalCost;
        settled0[a] = r.metrics.settledNodes;
        maxH0[a] = r.metrics.maxHeapSize;
        dec0[a] = r.metrics.decreaseKeys;
        freeResult(&r);
    }
    int ok = (fabs(cost0[0] - cost0[1]) < 1e-8 &&
              fabs(cost0[0] - cost0[2]) < 1e-8 &&
              fabs(cost0[0] - cost0[3]) < 1e-8);

    /* Balanced rotation timing */
    for (int r = 0; r < runs; r++) {
        int pi = r % pairs;
        int s = srcs[pi], t = dsts[pi];
        for (int k = 0; k < 4; k++) {
            int a = (r + k) % 4;
            double t0 = now_ms();
            DijkstraResult res = fns[a](g, s, t, FASTEST);
            double t1 = now_ms();
            sums[a] += (t1 - t0);
            sink += res.totalCost;
            freeResult(&res);
        }
    }

    printf("%-14s | V=%5d | Arr=%8.4f ms | Lazy=%8.4f ms | Idx=%8.4f ms | Bi=%8.4f ms | ok=%d\n",
           name, g->vertexCount, sums[0]/runs, sums[1]/runs, sums[2]/runs, sums[3]/runs, ok);
    printf("   sample pair 0 settled: Arr=%llu Lazy=%llu(maxH=%llu) Idx=%llu(maxH=%llu,dec=%llu) Bi=%llu(maxH=%llu,dec=%llu)\n",
           (unsigned long long)settled0[0],
           (unsigned long long)settled0[1], (unsigned long long)maxH0[1],
           (unsigned long long)settled0[2], (unsigned long long)maxH0[2], (unsigned long long)dec0[2],
           (unsigned long long)settled0[3], (unsigned long long)maxH0[3], (unsigned long long)dec0[3]);

    free(srcs); free(dsts);
}

int main(void) {
    printf("=== Phase 4 Preliminary Benchmark (seed=42, mode=FASTEST, -O2, QPC) ===\n");
    rng_state = 42ULL;

    Graph* ank = createGraph(35);
    loadSampleMap(ank);
    bench("ankara_35", ank, 20, 100);
    freeGraph(ank);

    Graph* s1k = gen_sparse(1000, 2000);
    bench("sparse_1000", s1k, 20, 60);
    freeGraph(s1k);

    Graph* s10k = gen_sparse(10000, 20000);
    bench("sparse_10000", s10k, 10, 20);
    freeGraph(s10k);

    Graph* d500 = gen_dense(500, 0.5);
    bench("dense_500", d500, 10, 20);
    freeGraph(d500);

    printf("(sink=%.2f)\n", sink);
    return 0;
}
