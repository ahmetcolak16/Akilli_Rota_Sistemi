#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <float.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "graph.h"
#include "data.h"
#include "cost.h"
#include "csr_graph.h"
#include "route_workspace.h"
#include "dijkstra_array.h"
#include "dijkstra_heap.h"
#include "dijkstra_indexed.h"
#include "dijkstra_bidirectional.h"
#include "dijkstra_csr.h"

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

static int cmp_double(const void* a, const void* b) {
    double da = *(const double*)a, db = *(const double*)b;
    return (da > db) - (da < db);
}

typedef struct { double mean, median, stddev, p95; } Stats;
static Stats calc_stats(double* vals, int n) {
    Stats st = {0, 0, 0, 0};
    if (n <= 0) return st;
    double sum = 0;
    for (int i = 0; i < n; i++) sum += vals[i];
    st.mean = sum / n;
    double sq = 0;
    for (int i = 0; i < n; i++) { double d = vals[i] - st.mean; sq += d * d; }
    st.stddev = (n > 1) ? sqrt(sq / (n - 1)) : 0.0;
    double* s = (double*)malloc((size_t)n * sizeof(double));
    memcpy(s, vals, (size_t)n * sizeof(double));
    qsort(s, (size_t)n, sizeof(double), cmp_double);
    st.median = (n % 2) ? s[n / 2] : 0.5 * (s[n / 2 - 1] + s[n / 2]);
    int p95i = (int)ceil(0.95 * n) - 1;
    if (p95i < 0) p95i = 0;
    if (p95i >= n) p95i = n - 1;
    st.p95 = s[p95i];
    free(s);
    return st;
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

static int count_dir_edges(const Graph* g) {
    int c = 0;
    for (int i = 0; i < g->vertexCount; i++) {
        for (Edge* e = g->adjacencyList[i]; e; e = e->next) c++;
    }
    return c;
}

static volatile double sink = 0.0;

static void record_csv(
    FILE* csv, const char* exp, const char* scenario,
    int n, int dirE, const char* algo, double build_ms, int runs,
    Stats st, int ok
) {
    fprintf(csv, "%s,%s,%d,%d,%s,%.4f,%d,%.6f,%.6f,%.6f,%.6f,%d\n",
            exp, scenario, n, dirE, algo, build_ms, runs,
            st.mean, st.median, st.stddev, st.p95, ok);
}

static void run_scenario(FILE* csv, const char* name, Graph* g, int pairs, int warmup, int runs) {
    int n = g->vertexCount;
    int dirE = count_dir_edges(g);

    int* srcs = (int*)malloc((size_t)pairs * sizeof(int));
    int* dsts = (int*)malloc((size_t)pairs * sizeof(int));
    for (int i = 0; i < pairs; i++) {
        srcs[i] = rng_int(n);
        do { dsts[i] = rng_int(n); } while (dsts[i] == srcs[i]);
    }

    /* Measure CSR build times separately: E02/E03 */
    double tb0 = now_ms();
    CSRGraph* csrNoRev = buildCSRGraph(g, 1 /* FASTEST only */, 0);
    double csr1ModeMs = now_ms() - tb0;

    double tb1 = now_ms();
    CSRGraph* csr3ModeRev = buildCSRGraph(g, 7 /* all 3 modes */, 1);
    double csr3ModeRevMs = now_ms() - tb1;

    RouteWorkspace* ws = createRouteWorkspace(n);

    /* Theoretical memory breakdown (KB) */
    double adjKb = (double)(sizeof(Graph) + (size_t)n * sizeof(Edge*) + (size_t)dirE * sizeof(Edge)) / 1024.0;
    double csr3RevKb = (double)(sizeof(CSRGraph) +
        (size_t)(n + 1) * sizeof(int) * 2 +
        (size_t)dirE * (sizeof(int) * 3 + sizeof(double) * 6)) / 1024.0;
    double wsKb = (double)(sizeof(RouteWorkspace) +
        (size_t)n * (sizeof(double) * 2 + sizeof(int) * 8 + sizeof(uint32_t) * 4) +
        (size_t)(n * 2) * sizeof(HeapNode) +
        (size_t)n * 2 * (sizeof(IndexedHeapNode) + sizeof(int))) / 1024.0;

    /* Warmup */
    for (int w = 0; w < warmup; w++) {
        int pi = w % pairs;
        DijkstraResult r;
        r = dijkstraArray(g, srcs[pi], dsts[pi], FASTEST); freeResult(&r);
        r = dijkstraHeap(g, srcs[pi], dsts[pi], FASTEST); freeResult(&r);
        r = dijkstraIndexed(g, srcs[pi], dsts[pi], FASTEST); freeResult(&r);
        r = dijkstraBidirectional(g, srcs[pi], dsts[pi], FASTEST); freeResult(&r);
        r = dijkstraArrayCSR(csr3ModeRev, ws, srcs[pi], dsts[pi], FASTEST); freeResult(&r);
        r = dijkstraHeapCSR(csr3ModeRev, ws, srcs[pi], dsts[pi], FASTEST); freeResult(&r);
        r = dijkstraIndexedCSR(csr3ModeRev, ws, srcs[pi], dsts[pi], FASTEST); freeResult(&r);
        r = dijkstraBidirectionalCSR(csr3ModeRev, ws, srcs[pi], dsts[pi], FASTEST); freeResult(&r);
    }

    double* tBase[4];
    double* tOpt[4];
    for (int a = 0; a < 4; a++) {
        tBase[a] = (double*)malloc((size_t)runs * sizeof(double));
        tOpt[a]  = (double*)malloc((size_t)runs * sizeof(double));
    }

    int allOk = 1;
    for (int r = 0; r < runs; r++) {
        int pi = r % pairs;
        int s = srcs[pi], t = dsts[pi];
        double refCost = 0.0;

        for (int k = 0; k < 4; k++) {
            int a = (r + k) % 4;
            double t0, t1;
            DijkstraResult rb, ro;

            /* Alternate Base vs Opt order */
            if ((r & 1) == 0) {
                t0 = now_ms();
                if (a == 0) rb = dijkstraArray(g, s, t, FASTEST);
                else if (a == 1) rb = dijkstraHeap(g, s, t, FASTEST);
                else if (a == 2) rb = dijkstraIndexed(g, s, t, FASTEST);
                else rb = dijkstraBidirectional(g, s, t, FASTEST);
                t1 = now_ms();
                tBase[a][r] = t1 - t0;

                t0 = now_ms();
                if (a == 0) ro = dijkstraArrayCSR(csr3ModeRev, ws, s, t, FASTEST);
                else if (a == 1) ro = dijkstraHeapCSR(csr3ModeRev, ws, s, t, FASTEST);
                else if (a == 2) ro = dijkstraIndexedCSR(csr3ModeRev, ws, s, t, FASTEST);
                else ro = dijkstraBidirectionalCSR(csr3ModeRev, ws, s, t, FASTEST);
                t1 = now_ms();
                tOpt[a][r] = t1 - t0;
            } else {
                t0 = now_ms();
                if (a == 0) ro = dijkstraArrayCSR(csr3ModeRev, ws, s, t, FASTEST);
                else if (a == 1) ro = dijkstraHeapCSR(csr3ModeRev, ws, s, t, FASTEST);
                else if (a == 2) ro = dijkstraIndexedCSR(csr3ModeRev, ws, s, t, FASTEST);
                else ro = dijkstraBidirectionalCSR(csr3ModeRev, ws, s, t, FASTEST);
                t1 = now_ms();
                tOpt[a][r] = t1 - t0;

                t0 = now_ms();
                if (a == 0) rb = dijkstraArray(g, s, t, FASTEST);
                else if (a == 1) rb = dijkstraHeap(g, s, t, FASTEST);
                else if (a == 2) rb = dijkstraIndexed(g, s, t, FASTEST);
                else rb = dijkstraBidirectional(g, s, t, FASTEST);
                t1 = now_ms();
                tBase[a][r] = t1 - t0;
            }

            if (k == 0) refCost = rb.totalCost;
            if (fabs(rb.totalCost - ro.totalCost) > 1e-8 || fabs(rb.totalCost - refCost) > 1e-8) {
                allOk = 0;
            }
            sink += rb.totalCost + ro.totalCost;
            freeResult(&rb);
            freeResult(&ro);
        }
    }

    const char* names[4] = {"Array", "LazyHeap", "IndexedHeap", "Bidirectional"};
    printf("\n[%s] V=%d, dirE=%d | adj=%.1f KB, csr3+rev=%.1f KB (build=%.3f ms, 1modeNoRev=%.3f ms), ws=%.1f KB | ok=%d\n",
           name, n, dirE, adjKb, csr3RevKb, csr3ModeRevMs, csr1ModeMs, wsKb, allOk);

    for (int a = 0; a < 4; a++) {
        Stats sb = calc_stats(tBase[a], runs);
        Stats so = calc_stats(tOpt[a], runs);
        double speedup = (so.mean > 0.0) ? (sb.mean / so.mean) : 0.0;
        printf("  %-13s | Phase4=%8.4f ms (med=%8.4f p95=%8.4f) | E08_CSR+WS=%8.4f ms (med=%8.4f p95=%8.4f) | %.2fx\n",
               names[a], sb.mean, sb.median, sb.p95, so.mean, so.median, so.p95, speedup);
        record_csv(csv, "Phase4_AdjList", name, n, dirE, names[a], 0.0, runs, sb, allOk);
        record_csv(csv, "E08_CSR_Pre_WS", name, n, dirE, names[a], csr3ModeRevMs, runs, so, allOk);
    }

    /* Multi-query break-even for Bidirectional (including CSR build cost) */
    Stats biBase = calc_stats(tBase[3], runs);
    Stats biOpt  = calc_stats(tOpt[3], runs);
    printf("  Bi break-even: 1q_incl_build=%.4f vs %.4f | 10q=%.4f vs %.4f | 100q=%.4f vs %.4f | 1000q=%.4f vs %.4f ms\n",
           biBase.mean, csr3ModeRevMs + biOpt.mean,
           biBase.mean * 10, csr3ModeRevMs + biOpt.mean * 10,
           biBase.mean * 100, csr3ModeRevMs + biOpt.mean * 100,
           biBase.mean * 1000, csr3ModeRevMs + biOpt.mean * 1000);

    for (int a = 0; a < 4; a++) { free(tBase[a]); free(tOpt[a]); }
    freeRouteWorkspace(ws);
    freeCSRGraph(csrNoRev);
    freeCSRGraph(csr3ModeRev);
    free(srcs); free(dsts);
}

int main(void) {
    FILE* csv = fopen("docs/performance/OPTIMIZATION_RESULTS.csv", "w");
    if (!csv) { fprintf(stderr, "Cannot open CSV output\n"); return 1; }
    fprintf(csv, "experiment,scenario,vertices,directed_edges,algorithm,build_ms,runs,mean_ms,median_ms,stddev_ms,p95_ms,cost_match\n");

    printf("=== Phase 5 Controlled Experiments (seed=42, mode=FASTEST, -O2, QPC) ===\n");
    rng_state = 42ULL;

    Graph* ank = createGraph(35);
    loadSampleMap(ank);
    run_scenario(csv, "ankara_35", ank, 20, 10, 100);
    freeGraph(ank);

    Graph* s100 = gen_sparse(100, 200);
    run_scenario(csv, "sparse_100", s100, 20, 10, 100);
    freeGraph(s100);

    Graph* s1k = gen_sparse(1000, 2000);
    run_scenario(csv, "sparse_1000", s1k, 20, 6, 60);
    freeGraph(s1k);

    Graph* s10k = gen_sparse(10000, 20000);
    run_scenario(csv, "sparse_10000", s10k, 10, 3, 20);
    freeGraph(s10k);

    Graph* d100 = gen_dense(100, 0.5);
    run_scenario(csv, "dense_100_p05", d100, 20, 6, 60);
    freeGraph(d100);

    Graph* d500 = gen_dense(500, 0.5);
    run_scenario(csv, "dense_500_p05", d500, 10, 3, 20);
    freeGraph(d500);

    Graph* d1k = gen_dense(1000, 0.5);
    run_scenario(csv, "dense_1000_p05", d1k, 10, 2, 12);
    freeGraph(d1k);

    fclose(csv);
    printf("\nWrote docs/performance/OPTIMIZATION_RESULTS.csv (sink=%.2f)\n", sink);
    return 0;
}
