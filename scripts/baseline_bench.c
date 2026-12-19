#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <float.h>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#endif

#include "graph.h"
#include "data.h"
#include "cost.h"
#include "heap.h"
#include "dijkstra_array.h"
#include "dijkstra_heap.h"
#include "result.h"
#include "route_mode.h"

/* Deterministic PRNG (xorshift64*) with fixed seed */
static uint64_t rng_state = 42ULL;

static void rng_seed(uint64_t s) {
    rng_state = s ? s : 42ULL;
}

static uint64_t rng_next(void) {
    uint64_t x = rng_state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    rng_state = x;
    return x * 2685821657736338717ULL;
}

static double rng_double(double lo, double hi) {
    double u = (double)(rng_next() >> 11) * (1.0 / 9007199254740992.0);
    return lo + u * (hi - lo);
}

static int rng_int(int bound) {
    return (int)(rng_next() % (uint64_t)bound);
}

static double now_ms(void) {
#ifdef _WIN32
    static LARGE_INTEGER freq;
    static int init = 0;
    LARGE_INTEGER c;
    if (!init) {
        QueryPerformanceFrequency(&freq);
        init = 1;
    }
    QueryPerformanceCounter(&c);
    return ((double)c.QuadPart * 1000.0) / (double)freq.QuadPart;
#else
    return 0.0;
#endif
}

static size_t get_working_set_bytes(void) {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return (size_t)pmc.WorkingSetSize;
    }
#endif
    return 0;
}

static size_t get_peak_working_set_bytes(void) {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return (size_t)pmc.PeakWorkingSetSize;
    }
#endif
    return 0;
}

static int cmp_double(const void* a, const void* b) {
    double da = *(const double*)a;
    double db = *(const double*)b;
    if (da < db) return -1;
    if (da > db) return 1;
    return 0;
}

typedef struct {
    double mean;
    double median;
    double stddev;
    double min_val;
    double max_val;
    double p95;
} Stats;

static Stats compute_stats(double* vals, int n) {
    Stats st = {0, 0, 0, 0, 0, 0};
    if (n <= 0) return st;

    double sum = 0.0;
    for (int i = 0; i < n; i++) sum += vals[i];
    st.mean = sum / n;

    double sq = 0.0;
    for (int i = 0; i < n; i++) {
        double d = vals[i] - st.mean;
        sq += d * d;
    }
    st.stddev = (n > 1) ? sqrt(sq / (n - 1)) : 0.0;

    double* sorted = (double*)malloc((size_t)n * sizeof(double));
    if (!sorted) return st;
    memcpy(sorted, vals, (size_t)n * sizeof(double));
    qsort(sorted, (size_t)n, sizeof(double), cmp_double);

    st.min_val = sorted[0];
    st.max_val = sorted[n - 1];
    if (n % 2 == 1) st.median = sorted[n / 2];
    else st.median = 0.5 * (sorted[n / 2 - 1] + sorted[n / 2]);

    int p95_idx = (int)ceil(0.95 * (double)n) - 1;
    if (p95_idx < 0) p95_idx = 0;
    if (p95_idx >= n) p95_idx = n - 1;
    st.p95 = sorted[p95_idx];

    free(sorted);
    return st;
}

static void add_rand_edge(Graph* g, int u, int v) {
    double dist = rng_double(1.0, 50.0);
    double speed = rng_double(30.0, 120.0);
    double traffic = rng_double(0.0, 1.0);
    int roadWork = (int)(rng_next() & 1ULL);
    double risk = rng_double(0.0, 1.0);
    double fuel = rng_double(5.0, 10.0);
    addUndirectedEdge(g, u, v, dist, speed, traffic, roadWork, risk, fuel);
}

/* Fast sparse connected graph generator using hash-set of packed edges */
typedef struct {
    uint64_t* keys;
    int cap;
} EdgeSet;

static EdgeSet* es_create(int expected) {
    int cap = 16;
    while (cap < expected * 2) cap <<= 1;
    EdgeSet* s = (EdgeSet*)malloc(sizeof(EdgeSet));
    s->cap = cap;
    s->keys = (uint64_t*)malloc((size_t)cap * sizeof(uint64_t));
    for (int i = 0; i < cap; i++) s->keys[i] = UINT64_MAX;
    return s;
}

static void es_free(EdgeSet* s) {
    free(s->keys);
    free(s);
}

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

static Graph* gen_sparse_graph(int n, int extra_edges, int* out_undirected_edges, double* out_gen_ms) {
    double t0 = now_ms();
    Graph* g = createGraph(n);
    EdgeSet* seen = es_create((n - 1) + extra_edges + 16);
    int edges = 0;

    for (int i = 0; i < n - 1; i++) {
        if (es_insert(seen, i, i + 1)) {
            add_rand_edge(g, i, i + 1);
            edges++;
        }
    }

    int added = 0;
    while (added < extra_edges) {
        int u = rng_int(n);
        int v = rng_int(n);
        if (u == v) continue;
        if (es_insert(seen, u, v)) {
            add_rand_edge(g, u, v);
            edges++;
            added++;
        }
    }

    es_free(seen);
    *out_undirected_edges = edges;
    *out_gen_ms = now_ms() - t0;
    return g;
}

static Graph* gen_dense_graph(int n, double density, int* out_undirected_edges, double* out_gen_ms) {
    double t0 = now_ms();
    Graph* g = createGraph(n);
    int edges = 0;

    /* Connected backbone first */
    for (int i = 0; i < n - 1; i++) {
        add_rand_edge(g, i, i + 1);
        edges++;
    }

    for (int i = 0; i < n; i++) {
        for (int j = i + 2; j < n; j++) {
            if (rng_double(0.0, 1.0) < density) {
                add_rand_edge(g, i, j);
                edges++;
            }
        }
    }

    *out_undirected_edges = edges;
    *out_gen_ms = now_ms() - t0;
    return g;
}

static int count_undirected_edges_approx(Graph* g) {
    long total_dir = 0;
    for (int i = 0; i < g->vertexCount; i++) {
        Edge* e = g->adjacencyList[i];
        while (e) { total_dir++; e = e->next; }
    }
    return (int)(total_dir / 2);
}

/* Validate path continuity and recompute min-cost sum along chosen vertices */
static int validate_path(Graph* g, const DijkstraResult* r, int start, int target, RouteMode mode, double* out_min_edge_sum) {
    if (!r->path || r->pathLength <= 0) return 0;
    if (r->path[0] != start || r->path[r->pathLength - 1] != target) return 0;

    double sum = 0.0;
    for (int i = 0; i < r->pathLength - 1; i++) {
        int u = r->path[i];
        int v = r->path[i + 1];
        double best = DBL_MAX;
        Edge* e = g->adjacencyList[u];
        while (e) {
            if (e->destination == v) {
                double c = calculateCost(e, mode);
                if (c < best) best = c;
            }
            e = e->next;
        }
        if (best == DBL_MAX) return 0;
        sum += best;
    }
    *out_min_edge_sum = sum;
    return 1;
}

static const char* mode_name(RouteMode m) {
    if (m == FASTEST) return "FASTEST";
    if (m == ECONOMICAL) return "ECONOMICAL";
    return "SAFEST";
}

static void run_ankara_all_pairs_check(void) {
    Graph* g = createGraph(35);
    loadSampleMap(g);

    int total_checks = 0;
    int cost_mismatches = 0;
    int metric_mismatches = 0;
    int path_invalid = 0;
    int diff_valid_paths = 0;

    RouteMode modes[3] = {FASTEST, ECONOMICAL, SAFEST};
    for (int mi = 0; mi < 3; mi++) {
        RouteMode m = modes[mi];
        for (int s = 0; s < 35; s++) {
            for (int t = 0; t < 35; t++) {
                total_checks++;
                DijkstraResult ra = dijkstraArray(g, s, t, m);
                DijkstraResult rh = dijkstraHeap(g, s, t, m);

                double sum_a = 0.0, sum_h = 0.0;
                int va = validate_path(g, &ra, s, t, m, &sum_a);
                int vh = validate_path(g, &rh, s, t, m, &sum_h);
                if (!va || !vh || fabs(sum_a - ra.totalCost) > 1e-9 || fabs(sum_h - rh.totalCost) > 1e-9) {
                    path_invalid++;
                }

                if (fabs(ra.totalCost - rh.totalCost) > 1e-9) {
                    cost_mismatches++;
                }

                if (fabs(ra.totalDistance - rh.totalDistance) > 1e-9 ||
                    fabs(ra.estimatedTime - rh.estimatedTime) > 1e-9 ||
                    fabs(ra.totalFuel - rh.totalFuel) > 1e-9) {
                    metric_mismatches++;
                }

                int same_path = (ra.pathLength == rh.pathLength);
                if (same_path) {
                    for (int k = 0; k < ra.pathLength; k++) {
                        if (ra.path[k] != rh.path[k]) { same_path = 0; break; }
                    }
                }
                if (!same_path && fabs(ra.totalCost - rh.totalCost) <= 1e-9 && va && vh) {
                    diff_valid_paths++;
                }

                freeResult(&ra);
                freeResult(&rh);
            }
        }
    }

    printf("=== ANKARA 35x35x3 ALL-PAIRS CHECK ===\n");
    printf("Total checks        : %d\n", total_checks);
    printf("Undirected edges    : %d\n", count_undirected_edges_approx(g));
    printf("Cost mismatches     : %d\n", cost_mismatches);
    printf("Metric mismatches   : %d\n", metric_mismatches);
    printf("Invalid paths       : %d\n", path_invalid);
    printf("Equal-cost diff path: %d\n", diff_valid_paths);

    freeGraph(g);
}

static void run_edge_case_probes(void) {
    printf("\n=== BASELINE EDGE-CASE PROBES ===\n");

    /* 1. Parallel edge metric bug probe */
    Graph* pg = createGraph(2);
    /* Add slow/long/expensive edge FIRST (list head will be the second added, so add cheap first to push it deeper) */
    addUndirectedEdge(pg, 0, 1, 1.0, 100.0, 0.0, 0, 0.0, 5.0);  /* Cheap edge, inserted first -> second in list */
    addUndirectedEdge(pg, 0, 1, 10.0, 20.0, 0.9, 1, 0.8, 15.0); /* Expensive edge, inserted second -> head of list */
    DijkstraResult pa = dijkstraArray(pg, 0, 1, FASTEST);
    DijkstraResult ph = dijkstraHeap(pg, 0, 1, FASTEST);
    printf("Parallel edge probe (expected dist=1.00 km):\n");
    printf("  Array: totalCost=%.4f, totalDistance=%.2f km, estimatedTime=%.2f min, totalFuel=%.4f L\n",
           pa.totalCost, pa.totalDistance, pa.estimatedTime, pa.totalFuel);
    printf("  Heap : totalCost=%.4f, totalDistance=%.2f km, estimatedTime=%.2f min, totalFuel=%.4f L\n",
           ph.totalCost, ph.totalDistance, ph.estimatedTime, ph.totalFuel);
    freeResult(&pa);
    freeResult(&ph);
    freeGraph(pg);

    /* 2. Disconnected graph probe */
    Graph* dg = createGraph(3);
    addUndirectedEdge(dg, 0, 1, 2.0, 50.0, 0.1, 0, 0.1, 5.0);
    DijkstraResult da = dijkstraArray(dg, 0, 2, FASTEST);
    DijkstraResult dh = dijkstraHeap(dg, 0, 2, FASTEST);
    printf("Disconnected probe (0->2):\n");
    printf("  Array: reachable=%d, pathLen=%d, totalCost==DBL_MAX:%d\n",
           da.path != NULL, da.pathLength, da.totalCost == DBL_MAX);
    printf("  Heap : reachable=%d, pathLen=%d, totalCost==DBL_MAX:%d\n",
           dh.path != NULL, dh.pathLength, dh.totalCost == DBL_MAX);
    freeResult(&da);
    freeResult(&dh);
    freeGraph(dg);

    /* 3. Negative speed / invalid cost probe */
    Graph* cg = createGraph(2);
    addUndirectedEdge(cg, 0, 1, -5.0, 50.0, 0.0, 0, 0.0, 5.0);
    Edge* e = cg->adjacencyList[0];
    double c = calculateCost(e, FASTEST);
    printf("Negative distance probe (-5.0 km): accepted by addEdge=%d, calculateCost=%.4f\n",
           e != NULL, c);
    freeGraph(cg);

    /* 4. Zero-length / same node probe */
    Graph* sg = createGraph(3);
    addUndirectedEdge(sg, 0, 1, 2.0, 50.0, 0.1, 0, 0.1, 5.0);
    DijkstraResult sa = dijkstraArray(sg, 0, 0, FASTEST);
    DijkstraResult sh = dijkstraHeap(sg, 0, 0, FASTEST);
    printf("Same-node probe (0->0): Array cost=%.2f len=%d, Heap cost=%.2f len=%d\n",
           sa.totalCost, sa.pathLength, sh.totalCost, sh.pathLength);
    freeResult(&sa);
    freeResult(&sh);
    freeGraph(sg);
}

static volatile double sink = 0.0;

static void bench_scenario(
    FILE* csv,
    const char* name,
    const char* category,
    Graph* g,
    int undirected_edges,
    double gen_ms,
    int num_pairs,
    int warmup_runs,
    int timed_runs
) {
    int n = g->vertexCount;
    int* srcs = (int*)malloc((size_t)num_pairs * sizeof(int));
    int* dsts = (int*)malloc((size_t)num_pairs * sizeof(int));
    for (int i = 0; i < num_pairs; i++) {
        srcs[i] = rng_int(n);
        do { dsts[i] = rng_int(n); } while (dsts[i] == srcs[i]);
    }

    RouteMode mode = FASTEST;

    /* Algorithmic counts from 1st pair (un-timed) */
    DijkstraResult ra0 = dijkstraArray(g, srcs[0], dsts[0], mode);
    DijkstraResult rh0 = dijkstraHeap(g, srcs[0], dsts[0], mode);
    int arr_visited = ra0.visitedNodeCount;
    int arr_relax = ra0.relaxationCount;
    int heap_visited = rh0.visitedNodeCount;
    int heap_relax = rh0.relaxationCount;
    int ok = (fabs(ra0.totalCost - rh0.totalCost) <= 1e-9);
    freeResult(&ra0);
    freeResult(&rh0);

    /* Warmup */
    for (int w = 0; w < warmup_runs; w++) {
        int pi = w % num_pairs;
        DijkstraResult a = dijkstraArray(g, srcs[pi], dsts[pi], mode);
        sink += a.totalCost;
        freeResult(&a);
        DijkstraResult h = dijkstraHeap(g, srcs[pi], dsts[pi], mode);
        sink += h.totalCost;
        freeResult(&h);
    }

    double* t_arr = (double*)malloc((size_t)timed_runs * sizeof(double));
    double* t_heap = (double*)malloc((size_t)timed_runs * sizeof(double));

    size_t ws_before = get_working_set_bytes();

    /* Balanced order: alternate Array->Heap and Heap->Array */
    for (int r = 0; r < timed_runs; r++) {
        int pi = r % num_pairs;
        int s = srcs[pi];
        int t = dsts[pi];
        if ((r & 1) == 0) {
            double t0 = now_ms();
            DijkstraResult a = dijkstraArray(g, s, t, mode);
            double t1 = now_ms();
            sink += a.totalCost;
            freeResult(&a);
            t_arr[r] = t1 - t0;

            double t2 = now_ms();
            DijkstraResult h = dijkstraHeap(g, s, t, mode);
            double t3 = now_ms();
            sink += h.totalCost;
            freeResult(&h);
            t_heap[r] = t3 - t2;
        } else {
            double t2 = now_ms();
            DijkstraResult h = dijkstraHeap(g, s, t, mode);
            double t3 = now_ms();
            sink += h.totalCost;
            freeResult(&h);
            t_heap[r] = t3 - t2;

            double t0 = now_ms();
            DijkstraResult a = dijkstraArray(g, s, t, mode);
            double t1 = now_ms();
            sink += a.totalCost;
            freeResult(&a);
            t_arr[r] = t1 - t0;
        }
    }

    size_t ws_after = get_working_set_bytes();
    size_t ws_peak = get_peak_working_set_bytes();
    double graph_struct_kb = (double)(sizeof(Graph) + (size_t)n * sizeof(Edge*) + (size_t)undirected_edges * 2 * sizeof(Edge)) / 1024.0;

    Stats sa = compute_stats(t_arr, timed_runs);
    Stats sh = compute_stats(t_heap, timed_runs);

    printf("%-16s | V=%5d | E=%6d | gen=%7.2fms | Arr mean=%.4f med=%.4f sd=%.4f p95=%.4f ms | Heap mean=%.4f med=%.4f sd=%.4f p95=%.4f ms | ok=%d\n",
           name, n, undirected_edges, gen_ms,
           sa.mean, sa.median, sa.stddev, sa.p95,
           sh.mean, sh.median, sh.stddev, sh.p95, ok);

    fprintf(csv, "%s,%s,%d,%d,%d,%.4f,%s,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d,%d,%.2f,%.2f,%.2f,%d\n",
            name, category, n, undirected_edges, undirected_edges * 2, gen_ms,
            "dijkstraArray", timed_runs, warmup_runs,
            sa.mean, sa.median, sa.stddev, sa.min_val, sa.max_val, sa.p95,
            arr_visited, arr_relax, graph_struct_kb,
            (double)ws_after / 1024.0, (double)ws_peak / 1024.0, ok);

    fprintf(csv, "%s,%s,%d,%d,%d,%.4f,%s,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%d,%d,%.2f,%.2f,%.2f,%d\n",
            name, category, n, undirected_edges, undirected_edges * 2, gen_ms,
            "dijkstraHeap", timed_runs, warmup_runs,
            sh.mean, sh.median, sh.stddev, sh.min_val, sh.max_val, sh.p95,
            heap_visited, heap_relax, graph_struct_kb,
            (double)ws_after / 1024.0, (double)ws_peak / 1024.0, ok);

    (void)ws_before;
    free(t_arr);
    free(t_heap);
    free(srcs);
    free(dsts);
}

int main(void) {
    printf("sizeof(Graph)=%zu, sizeof(Edge)=%zu, sizeof(HeapNode)=%zu\n",
           sizeof(Graph), sizeof(Edge), sizeof(HeapNode));

    run_ankara_all_pairs_check();
    run_edge_case_probes();

    FILE* csv = fopen("docs/baseline/benchmark_results.csv", "w");
    if (!csv) {
        fprintf(stderr, "Failed to open docs/baseline/benchmark_results.csv\n");
        return 1;
    }
    fprintf(csv, "scenario,category,vertices,undirected_edges,directed_edges,graph_gen_ms,algorithm,runs,warmup,mean_ms,median_ms,stddev_ms,min_ms,max_ms,p95_ms,sample_visited_nodes,sample_edge_checks,est_graph_kb,ws_after_kb,ws_peak_kb,cost_match\n");

    printf("\n=== BASELINE PERFORMANCE BENCHMARKS (seed=42, mode=FASTEST) ===\n");
    rng_seed(42ULL);

    /* 1. Original Ankara map (V=35) */
    {
        double t0 = now_ms();
        Graph* g = createGraph(35);
        loadSampleMap(g);
        double gen_ms = now_ms() - t0;
        int e = count_undirected_edges_approx(g);
        bench_scenario(csv, "ankara_35", "real_map", g, e, gen_ms, 20, 20, 200);
        freeGraph(g);
    }

    /* 2. Sparse synthetic graphs (E ~= 3*V undirected) */
    {
        int e = 0; double gm = 0.0;
        Graph* g = gen_sparse_graph(100, 200, &e, &gm);
        bench_scenario(csv, "sparse_100", "sparse", g, e, gm, 20, 20, 200);
        freeGraph(g);
    }
    {
        int e = 0; double gm = 0.0;
        Graph* g = gen_sparse_graph(1000, 2000, &e, &gm);
        bench_scenario(csv, "sparse_1000", "sparse", g, e, gm, 20, 10, 100);
        freeGraph(g);
    }
    {
        int e = 0; double gm = 0.0;
        Graph* g = gen_sparse_graph(10000, 20000, &e, &gm);
        bench_scenario(csv, "sparse_10000", "sparse", g, e, gm, 10, 3, 25);
        freeGraph(g);
    }

    /* 3. Dense synthetic graphs (p = 0.5) */
    {
        int e = 0; double gm = 0.0;
        Graph* g = gen_dense_graph(100, 0.5, &e, &gm);
        bench_scenario(csv, "dense_100_p05", "dense", g, e, gm, 20, 10, 100);
        freeGraph(g);
    }
    {
        int e = 0; double gm = 0.0;
        Graph* g = gen_dense_graph(500, 0.5, &e, &gm);
        bench_scenario(csv, "dense_500_p05", "dense", g, e, gm, 10, 3, 25);
        freeGraph(g);
    }
    {
        int e = 0; double gm = 0.0;
        Graph* g = gen_dense_graph(1000, 0.5, &e, &gm);
        bench_scenario(csv, "dense_1000_p05", "dense", g, e, gm, 5, 2, 15);
        freeGraph(g);
    }

    fclose(csv);
    printf("\nWrote docs/baseline/benchmark_results.csv (sink=%.4f)\n", sink);
    return 0;
}
