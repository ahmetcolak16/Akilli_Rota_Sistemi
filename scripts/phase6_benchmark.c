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
static void rng_seed(uint64_t s) { rng_state = s ? s : 42ULL; }
static uint64_t rng_next(void) {
    uint64_t x = rng_state;
    x ^= x >> 12; x ^= x << 25; x ^= x >> 27;
    rng_state = x;
    return x * 2685821657736338717ULL;
}
static double rng_d(double lo, double hi) {
    return lo + (double)(rng_next() >> 11) * (1.0 / 9007199254740992.0) * (hi - lo);
}
static int rng_i(int b) { return (int)(rng_next() % (uint64_t)b); }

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

typedef struct {
    double mean, median, stddev, min_v, max_v, p95, cv;
} Stats;

static Stats calc_stats(double* vals, int n) {
    Stats st = {0, 0, 0, 0, 0, 0, 0};
    if (n <= 0) return st;
    double sum = 0.0;
    for (int i = 0; i < n; i++) sum += vals[i];
    st.mean = sum / n;
    double sq = 0.0;
    for (int i = 0; i < n; i++) { double d = vals[i] - st.mean; sq += d * d; }
    st.stddev = (n > 1) ? sqrt(sq / (n - 1)) : 0.0;
    st.cv = (st.mean > 0.0) ? (st.stddev / st.mean) : 0.0;
    double* s = (double*)malloc((size_t)n * sizeof(double));
    memcpy(s, vals, (size_t)n * sizeof(double));
    qsort(s, (size_t)n, sizeof(double), cmp_double);
    st.min_v = s[0];
    st.max_v = s[n - 1];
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
static int es_insert(EdgeSet* s, int u, int v, int directed) {
    if (!directed && u > v) { int t = u; u = v; v = t; }
    uint64_t key = ((uint64_t)(uint32_t)u << 32) | (uint32_t)v;
    uint64_t h = (key * 11400714819323198485ULL) & (uint64_t)(s->cap - 1);
    while (s->keys[h] != UINT64_MAX) {
        if (s->keys[h] == key) return 0;
        h = (h + 1) & (uint64_t)(s->cap - 1);
    }
    s->keys[h] = key;
    return 1;
}

static void add_re(Graph* g, int u, int v, int directed) {
    double dist = rng_d(1.0, 50.0), spd = rng_d(30.0, 120.0);
    double trf = rng_d(0.0, 1.0), risk = rng_d(0.0, 1.0), fuel = rng_d(5.0, 10.0);
    int rw = (int)(rng_next() & 1ULL);
    if (directed) addEdge(g, u, v, dist, spd, trf, rw, risk, fuel);
    else addUndirectedEdge(g, u, v, dist, spd, trf, rw, risk, fuel);
}

static Graph* gen_sparse(int n, int extra, int directed) {
    Graph* g = createGraph(n);
    EdgeSet* seen = es_create(n + extra + 16);
    for (int i = 0; i < n - 1; i++) {
        if (es_insert(seen, i, i + 1, directed)) add_re(g, i, i + 1, directed);
    }
    int added = 0;
    while (added < extra) {
        int u = rng_i(n), v = rng_i(n);
        if (u != v && es_insert(seen, u, v, directed)) { add_re(g, u, v, directed); added++; }
    }
    es_free(seen);
    return g;
}

static Graph* gen_dense(int n, double p) {
    Graph* g = createGraph(n);
    for (int i = 0; i < n - 1; i++) add_re(g, i, i + 1, 0);
    for (int i = 0; i < n; i++) {
        for (int j = i + 2; j < n; j++) {
            if (rng_d(0.0, 1.0) < p) add_re(g, i, j, 0);
        }
    }
    return g;
}

static Graph* gen_chain(int n) {
    Graph* g = createGraph(n);
    for (int i = 0; i < n - 1; i++) add_re(g, i, i + 1, 0);
    return g;
}

static Graph* gen_disconnected(int n) {
    Graph* g = createGraph(n);
    int half = n / 2;
    EdgeSet* seen = es_create(n * 4);
    for (int i = 0; i < half - 1; i++) {
        if (es_insert(seen, i, i + 1, 0)) add_re(g, i, i + 1, 0);
    }
    for (int i = half; i < n - 1; i++) {
        if (es_insert(seen, i, i + 1, 0)) add_re(g, i, i + 1, 0);
    }
    int added = 0;
    while (added < n) {
        int comp = (int)(rng_next() & 1ULL);
        int base = comp ? half : 0;
        int len = comp ? (n - half) : half;
        int u = base + rng_i(len), v = base + rng_i(len);
        if (u != v && es_insert(seen, u, v, 0)) { add_re(g, u, v, 0); added++; }
    }
    es_free(seen);
    return g;
}

static int count_dir_edges(const Graph* g) {
    int c = 0;
    for (int i = 0; i < g->vertexCount; i++) {
        for (Edge* e = g->adjacencyList[i]; e; e = e->next) c++;
    }
    return c;
}

static uint64_t graph_checksum(const Graph* g) {
    uint64_t h = 1469598103934665603ULL;
    for (int u = 0; u < g->vertexCount; u++) {
        for (Edge* e = g->adjacencyList[u]; e; e = e->next) {
            h ^= (uint64_t)e->destination; h *= 1099511628211ULL;
            uint64_t db; memcpy(&db, &e->distance, sizeof(db));
            h ^= db; h *= 1099511628211ULL;
        }
    }
    return h;
}

static const char* mode_name(RouteMode m) {
    if (m == FASTEST) return "FASTEST";
    if (m == ECONOMICAL) return "ECONOMICAL";
    return "SAFEST";
}

static volatile double sink = 0.0;

static void bench_one_scenario(
    FILE* fRaw, FILE* fSum, FILE* fOps, FILE* fBE,
    const char* name, const char* category,
    Graph* g, uint64_t seed, int pairs, int batchInner, int warmup
) {
    int n = g->vertexCount;
    int dirE = count_dir_edges(g);
    uint64_t cksum = graph_checksum(g);

    int* srcs = (int*)malloc((size_t)pairs * sizeof(int));
    int* dsts = (int*)malloc((size_t)pairs * sizeof(int));
    for (int i = 0; i < pairs; i++) {
        srcs[i] = rng_i(n);
        do { dsts[i] = rng_i(n); } while (dsts[i] == srcs[i]);
    }

    /* Separate build timings */
    double t0 = now_ms();
    CSRGraph* csr = buildCSRGraph(g, 7, 1);
    double csrBuildMs = now_ms() - t0;

    t0 = now_ms();
    RouteWorkspace* ws = createRouteWorkspace(n);
    double wsInitMs = now_ms() - t0;

    const char* algos[4] = {"Array", "LazyHeap", "IndexedHeap", "Bidirectional"};
    RouteMode modes[3] = {FASTEST, ECONOMICAL, SAFEST};

    /* For seed=42 record FASTEST operation counts across all pairs (averaged) */
    if (seed == 42ULL) {
        for (int a = 0; a < 4; a++) {
            uint64_t sSet = 0, sInsp = 0, sRel = 0, sPush = 0, sPop = 0, sStale = 0, sDec = 0, sMaxH = 0;
            for (int p = 0; p < pairs; p++) {
                DijkstraResult r;
                if (a == 0) r = dijkstraArrayCSR(csr, ws, srcs[p], dsts[p], FASTEST);
                else if (a == 1) r = dijkstraHeapCSR(csr, ws, srcs[p], dsts[p], FASTEST);
                else if (a == 2) r = dijkstraIndexedCSR(csr, ws, srcs[p], dsts[p], FASTEST);
                else r = dijkstraBidirectionalCSR(csr, ws, srcs[p], dsts[p], FASTEST);
                sSet   += r.metrics.settledNodes;
                sInsp  += r.metrics.inspectedEdges;
                sRel   += r.metrics.successfulRelaxations;
                sPush  += r.metrics.heapPushes;
                sPop   += r.metrics.heapPops;
                sStale += r.metrics.stalePops;
                sDec   += r.metrics.decreaseKeys;
                if (r.metrics.maxHeapSize > sMaxH) sMaxH = r.metrics.maxHeapSize;
                freeResult(&r);
            }
            fprintf(fOps, "%s,%d,%d,%s,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%llu\n",
                    name, n, dirE, algos[a],
                    (double)sSet / pairs, (double)sInsp / pairs, (double)sRel / pairs,
                    (double)sPush / pairs, (double)sPop / pairs, (double)sStale / pairs,
                    (double)sDec / pairs, (unsigned long long)sMaxH);
        }
    }

    for (int mi = 0; mi < 3; mi++) {
        RouteMode m = modes[mi];
        const char* mn = mode_name(m);

        /* Warmup */
        for (int w = 0; w < warmup; w++) {
            int pi = w % pairs;
            DijkstraResult r;
            r = dijkstraArray(g, srcs[pi], dsts[pi], m); freeResult(&r);
            r = dijkstraHeap(g, srcs[pi], dsts[pi], m); freeResult(&r);
            r = dijkstraIndexed(g, srcs[pi], dsts[pi], m); freeResult(&r);
            r = dijkstraBidirectional(g, srcs[pi], dsts[pi], m); freeResult(&r);
            r = dijkstraArrayCSR(csr, ws, srcs[pi], dsts[pi], m); freeResult(&r);
            r = dijkstraHeapCSR(csr, ws, srcs[pi], dsts[pi], m); freeResult(&r);
            r = dijkstraIndexedCSR(csr, ws, srcs[pi], dsts[pi], m); freeResult(&r);
            r = dijkstraBidirectionalCSR(csr, ws, srcs[pi], dsts[pi], m); freeResult(&r);
        }

        double* tP4[4];
        double* tCSR[4];
        for (int a = 0; a < 4; a++) {
            tP4[a]  = (double*)malloc((size_t)pairs * sizeof(double));
            tCSR[a] = (double*)malloc((size_t)pairs * sizeof(double));
        }

        int allOk = 1;
        for (int p = 0; p < pairs; p++) {
            int s = srcs[p], t = dsts[p];
            double refCost = 0.0;
            int refStatus = -1;

            for (int k = 0; k < 4; k++) {
                int a = (p + k) % 4;
                double s0, s1;
                DijkstraResult r4, rc;

                /* Phase 4 AdjList timing */
                s0 = now_ms();
                for (int b = 0; b < batchInner; b++) {
                    if (a == 0) r4 = dijkstraArray(g, s, t, m);
                    else if (a == 1) r4 = dijkstraHeap(g, s, t, m);
                    else if (a == 2) r4 = dijkstraIndexed(g, s, t, m);
                    else r4 = dijkstraBidirectional(g, s, t, m);
                    if (b < batchInner - 1) freeResult(&r4);
                }
                s1 = now_ms();
                tP4[a][p] = (s1 - s0) / batchInner;

                /* Phase 5 CSR+WS timing */
                s0 = now_ms();
                for (int b = 0; b < batchInner; b++) {
                    if (a == 0) rc = dijkstraArrayCSR(csr, ws, s, t, m);
                    else if (a == 1) rc = dijkstraHeapCSR(csr, ws, s, t, m);
                    else if (a == 2) rc = dijkstraIndexedCSR(csr, ws, s, t, m);
                    else rc = dijkstraBidirectionalCSR(csr, ws, s, t, m);
                    if (b < batchInner - 1) freeResult(&rc);
                }
                s1 = now_ms();
                tCSR[a][p] = (s1 - s0) / batchInner;

                if (k == 0) { refCost = r4.totalCost; refStatus = (int)r4.status; }
                if ((int)r4.status != refStatus || (int)rc.status != refStatus) allOk = 0;
                else if (refStatus == ROUTE_OK && (fabs(r4.totalCost - refCost) > 1e-8 || fabs(rc.totalCost - refCost) > 1e-8)) allOk = 0;

                if (seed == 42ULL && mi == 0) {
                    fprintf(fRaw, "%s,%llu,%s,%s,%s,%d,%.6f,%.6f\n",
                            name, (unsigned long long)seed, mn, algos[a], "pair", p, tP4[a][p], tCSR[a][p]);
                }

                sink += (refStatus == ROUTE_OK) ? (r4.totalCost + rc.totalCost) : 0.0;
                freeResult(&r4);
                freeResult(&rc);
            }
        }

        for (int a = 0; a < 4; a++) {
            Stats sp4 = calc_stats(tP4[a], pairs);
            Stats scs = calc_stats(tCSR[a], pairs);
            double speedMean = (scs.mean > 0.0) ? (sp4.mean / scs.mean) : 0.0;
            double speedMed  = (scs.median > 0.0) ? (sp4.median / scs.median) : 0.0;

            fprintf(fSum, "%s,%s,%llu,%llu,%d,%d,%s,%s,%d,%d,%.4f,%.4f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.4f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.4f,%.4f,%.4f,%d\n",
                    name, category, (unsigned long long)seed, (unsigned long long)cksum, n, dirE, mn, algos[a],
                    pairs, batchInner, csrBuildMs, wsInitMs,
                    sp4.mean, sp4.median, sp4.stddev, sp4.min_v, sp4.max_v, sp4.p95, sp4.cv,
                    scs.mean, scs.median, scs.stddev, scs.min_v, scs.max_v, scs.p95, scs.cv,
                    speedMean, speedMed, allOk);

            if (seed == 42ULL && mi == 0) {
                double deltaQ = sp4.mean - scs.mean;
                double prepTotal = csrBuildMs + wsInitMs;
                long be = (deltaQ > 0.0 && prepTotal > 0.0) ? (long)ceil(prepTotal / deltaQ) : -1;
                fprintf(fBE, "%s,%d,%d,%s,%.4f,%.4f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%ld\n",
                        name, n, dirE, algos[a], csrBuildMs, wsInitMs,
                        sp4.mean, scs.mean,
                        prepTotal + scs.mean,
                        prepTotal + 10.0 * scs.mean,
                        prepTotal + 100.0 * scs.mean,
                        prepTotal + 1000.0 * scs.mean,
                        be);
            }
        }

        for (int a = 0; a < 4; a++) { free(tP4[a]); free(tCSR[a]); }
    }

    printf("  done: %-18s seed=%-4llu V=%5d dirE=%6d csrBuild=%7.3f ms wsInit=%.3f ms\n",
           name, (unsigned long long)seed, n, dirE, csrBuildMs, wsInitMs);
    freeRouteWorkspace(ws);
    freeCSRGraph(csr);
    free(srcs); free(dsts);
}

int main(void) {
    FILE* fRaw = fopen("docs/performance/benchmark_raw.csv", "w");
    FILE* fSum = fopen("docs/performance/benchmark_summary.csv", "w");
    FILE* fOps = fopen("docs/performance/operation_counts.csv", "w");
    FILE* fBE  = fopen("docs/performance/break_even_results.csv", "w");
    if (!fRaw || !fSum || !fOps || !fBE) {
        fprintf(stderr, "Failed to open CSV outputs\n");
        return 1;
    }

    fprintf(fRaw, "scenario,seed,mode,algorithm,kind,pair_index,phase4_adj_ms,phase5_csr_ws_ms\n");
    fprintf(fSum, "scenario,category,seed,checksum,vertices,directed_edges,mode,algorithm,pairs,batch_inner,csr_build_ms,ws_init_ms,p4_mean_ms,p4_median_ms,p4_stddev_ms,p4_min_ms,p4_max_ms,p4_p95_ms,p4_cv,p5_mean_ms,p5_median_ms,p5_stddev_ms,p5_min_ms,p5_max_ms,p5_p95_ms,p5_cv,speedup_mean,speedup_median,cost_match\n");
    fprintf(fOps, "scenario,vertices,directed_edges,algorithm,avg_settled_nodes,avg_inspected_edges,avg_successful_relaxations,avg_heap_pushes,avg_heap_pops,avg_stale_pops,avg_decrease_keys,max_heap_size\n");
    fprintf(fBE,  "scenario,vertices,directed_edges,algorithm,csr_build_ms,ws_init_ms,p4_query_ms,p5_query_ms,p5_1q_cold_ms,p5_10q_ms,p5_100q_ms,p5_1000q_ms,break_even_queries\n");

    uint64_t seeds[3] = {42ULL, 123ULL, 2026ULL};
    printf("=== Phase 6 Scientific Benchmark (3 seeds x 10 scenarios x 3 modes x 4 algos) ===\n");

    for (int si = 0; si < 3; si++) {
        uint64_t seed = seeds[si];
        rng_seed(seed);

        Graph* ank = createGraph(35); loadSampleMap(ank);
        bench_one_scenario(fRaw, fSum, fOps, fBE, "ankara_35", "real_map", ank, seed, 30, 20, 6);
        freeGraph(ank);

        Graph* s100 = gen_sparse(100, 200, 0);
        bench_one_scenario(fRaw, fSum, fOps, fBE, "sparse_100", "sparse", s100, seed, 30, 10, 4);
        freeGraph(s100);

        Graph* s1k = gen_sparse(1000, 2000, 0);
        bench_one_scenario(fRaw, fSum, fOps, fBE, "sparse_1000", "sparse", s1k, seed, 30, 2, 3);
        freeGraph(s1k);

        Graph* d100 = gen_dense(100, 0.5);
        bench_one_scenario(fRaw, fSum, fOps, fBE, "dense_100_p05", "dense", d100, seed, 30, 5, 3);
        freeGraph(d100);

        Graph* ch = gen_chain(1000);
        bench_one_scenario(fRaw, fSum, fOps, fBE, "chain_1000", "special", ch, seed, 20, 2, 2);
        freeGraph(ch);

        Graph* ds = gen_sparse(1000, 2000, 1);
        bench_one_scenario(fRaw, fSum, fOps, fBE, "dir_sparse_1000", "special", ds, seed, 20, 2, 2);
        freeGraph(ds);

        Graph* disc = gen_disconnected(1000);
        bench_one_scenario(fRaw, fSum, fOps, fBE, "disconnected_1000", "special", disc, seed, 20, 2, 2);
        freeGraph(disc);

        /* Larger graphs: run full 30 pairs on seed 42, 10 pairs on seeds 123/2026 for runtime balance */
        int largePairs = (seed == 42ULL) ? 15 : 10;

        Graph* s10k = gen_sparse(10000, 20000, 0);
        bench_one_scenario(fRaw, fSum, fOps, fBE, "sparse_10000", "sparse", s10k, seed, largePairs, 1, 2);
        freeGraph(s10k);

        Graph* d500 = gen_dense(500, 0.5);
        bench_one_scenario(fRaw, fSum, fOps, fBE, "dense_500_p05", "dense", d500, seed, largePairs, 1, 2);
        freeGraph(d500);

        if (seed == 42ULL) {
            Graph* d1k = gen_dense(1000, 0.5);
            bench_one_scenario(fRaw, fSum, fOps, fBE, "dense_1000_p05", "dense", d1k, seed, 10, 1, 2);
            freeGraph(d1k);
        }
    }

    fclose(fRaw); fclose(fSum); fclose(fOps); fclose(fBE);
    printf("Phase 6 benchmark complete (sink=%.2f)\n", sink);
    return 0;
}
