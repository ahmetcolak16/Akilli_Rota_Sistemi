#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "graph.h"
#include "data.h"
#include "csr_graph.h"
#include "route_workspace.h"
#include "dijkstra_array.h"
#include "dijkstra_heap.h"
#include "dijkstra_indexed.h"
#include "dijkstra_bidirectional.h"
#include "dijkstra_csr.h"

/* Real allocation tracker linked via -include tests/alloc_tracker.h on core objs */
typedef struct Header {
    size_t sz;
    uint64_t magic;
} Header;

#define MAGIC 0xA110C7A1B2C3D4E5ULL

static uint64_t g_alloc_cnt = 0;
static uint64_t g_total_bytes = 0;
static uint64_t g_live_bytes = 0;
static uint64_t g_peak_live = 0;

void tracker_reset(void) {
    g_alloc_cnt = 0;
    g_total_bytes = 0;
    g_live_bytes = 0;
    g_peak_live = 0;
}
uint64_t tracker_alloc_count(void) { return g_alloc_cnt; }
uint64_t tracker_total_bytes(void) { return g_total_bytes; }
uint64_t tracker_live_bytes(void)  { return g_live_bytes; }
uint64_t tracker_peak_live_bytes(void) { return g_peak_live; }

static void record_alloc(size_t sz) {
    g_alloc_cnt++;
    g_total_bytes += sz;
    g_live_bytes += sz;
    if (g_live_bytes > g_peak_live) g_peak_live = g_live_bytes;
}

void* tracked_malloc(size_t sz) {
    Header* h = (Header*)malloc(sizeof(Header) + sz);
    if (!h) return NULL;
    h->sz = sz; h->magic = MAGIC;
    record_alloc(sz);
    return (void*)(h + 1);
}
void* tracked_calloc(size_t n, size_t sz) {
    size_t tot = n * sz;
    Header* h = (Header*)calloc(1, sizeof(Header) + tot);
    if (!h) return NULL;
    h->sz = tot; h->magic = MAGIC;
    record_alloc(tot);
    return (void*)(h + 1);
}
void* tracked_realloc(void* p, size_t sz) {
    if (!p) return tracked_malloc(sz);
    Header* oh = ((Header*)p) - 1;
    size_t oldSz = (oh->magic == MAGIC) ? oh->sz : 0;
    Header* nh = (Header*)realloc(oh, sizeof(Header) + sz);
    if (!nh) return NULL;
    nh->sz = sz; nh->magic = MAGIC;
    g_alloc_cnt++;
    g_total_bytes += sz;
    g_live_bytes = g_live_bytes - oldSz + sz;
    if (g_live_bytes > g_peak_live) g_peak_live = g_live_bytes;
    return (void*)(nh + 1);
}
void tracked_free(void* p) {
    if (!p) return;
    Header* h = ((Header*)p) - 1;
    if (h->magic == MAGIC) {
        g_live_bytes -= h->sz;
        h->magic = 0;
        free(h);
    } else {
        free(p);
    }
}

static uint64_t rs = 42ULL;
static uint64_t rn(void) { uint64_t x = rs; x ^= x>>12; x ^= x<<25; x ^= x>>27; rs = x; return x * 2685821657736338717ULL; }
static double rd(double a, double b) { return a + (double)(rn()>>11) * (1.0/9007199254740992.0) * (b - a); }

static void measure_scenario(FILE* csv, const char* name, int n, int extra, int is_ankara) {
    tracker_reset();
    Graph* g = createGraph(is_ankara ? 35 : n);
    if (is_ankara) {
        loadSampleMap(g);
    } else {
        for (int i = 0; i < n - 1; i++) {
            addUndirectedEdge(g, i, i + 1, rd(1,50), rd(30,120), rd(0,1), (int)(rn()&1), rd(0,1), rd(5,10));
        }
        for (int e = 0; e < extra; e++) {
            int u = (int)(rn() % (uint64_t)n), v = (int)(rn() % (uint64_t)n);
            if (u != v) addUndirectedEdge(g, u, v, rd(1,50), rd(30,120), rd(0,1), (int)(rn()&1), rd(0,1), rd(5,10));
        }
    }
    uint64_t gBytes = tracker_live_bytes();
    uint64_t gAllocs = tracker_alloc_count();
    fprintf(csv, "%s,%d,Graph_AdjList,build,%llu,%llu,%llu,%llu\n",
            name, g->vertexCount,
            (unsigned long long)gAllocs, (unsigned long long)gBytes,
            (unsigned long long)tracker_peak_live_bytes(), (unsigned long long)gBytes);

    /* CSR build while graph is alive (measures combined peak!) */
    uint64_t beforeCSR = tracker_live_bytes();
    CSRGraph* csr = buildCSRGraph(g, 7, 1);
    uint64_t csrBytes = tracker_live_bytes() - beforeCSR;
    uint64_t peakBoth = tracker_peak_live_bytes();
    fprintf(csv, "%s,%d,CSR_3Mode_Rev,build,1,%llu,%llu,%llu\n",
            name, g->vertexCount,
            (unsigned long long)csrBytes, (unsigned long long)peakBoth,
            (unsigned long long)tracker_live_bytes());

    uint64_t beforeWS = tracker_live_bytes();
    RouteWorkspace* ws = createRouteWorkspace(g->vertexCount);
    uint64_t wsBytes = tracker_live_bytes() - beforeWS;
    fprintf(csv, "%s,%d,RouteWorkspace,build,1,%llu,%llu,%llu\n",
            name, g->vertexCount,
            (unsigned long long)wsBytes, (unsigned long long)tracker_peak_live_bytes(),
            (unsigned long long)tracker_live_bytes());

    /* Per-query allocation tracking for Phase 4 vs Phase 5 */
    int s = 0, t = g->vertexCount - 1;
    const char* algos[4] = {"Array", "LazyHeap", "IndexedHeap", "Bidirectional"};
    for (int a = 0; a < 4; a++) {
        uint64_t baseLive = tracker_live_bytes();
        tracker_reset();
        g_live_bytes = baseLive; g_peak_live = baseLive;
        DijkstraResult r;
        if (a == 0) r = dijkstraArray(g, s, t, FASTEST);
        else if (a == 1) r = dijkstraHeap(g, s, t, FASTEST);
        else if (a == 2) r = dijkstraIndexed(g, s, t, FASTEST);
        else r = dijkstraBidirectional(g, s, t, FASTEST);
        uint64_t liveAfter = tracker_live_bytes() - baseLive;
        uint64_t peakQ = tracker_peak_live_bytes() - baseLive;
        fprintf(csv, "%s,%d,%s,phase4_query,%llu,%llu,%llu,%llu\n",
                name, g->vertexCount, algos[a],
                (unsigned long long)tracker_alloc_count(), (unsigned long long)tracker_total_bytes(),
                (unsigned long long)peakQ, (unsigned long long)liveAfter);
        freeResult(&r);

        baseLive = tracker_live_bytes();
        tracker_reset();
        g_live_bytes = baseLive; g_peak_live = baseLive;
        if (a == 0) r = dijkstraArrayCSR(csr, ws, s, t, FASTEST);
        else if (a == 1) r = dijkstraHeapCSR(csr, ws, s, t, FASTEST);
        else if (a == 2) r = dijkstraIndexedCSR(csr, ws, s, t, FASTEST);
        else r = dijkstraBidirectionalCSR(csr, ws, s, t, FASTEST);
        liveAfter = tracker_live_bytes() - baseLive;
        peakQ = tracker_peak_live_bytes() - baseLive;
        fprintf(csv, "%s,%d,%s,phase5_csr_query,%llu,%llu,%llu,%llu\n",
                name, g->vertexCount, algos[a],
                (unsigned long long)tracker_alloc_count(), (unsigned long long)tracker_total_bytes(),
                (unsigned long long)peakQ, (unsigned long long)liveAfter);
        freeResult(&r);
    }

    freeRouteWorkspace(ws);
    freeCSRGraph(csr);
    freeGraph(g);
    /* Verify zero leak after all frees */
    if (tracker_live_bytes() != 0) {
        fprintf(stderr, "LEAK DETECTED in %s: %llu bytes\n", name, (unsigned long long)tracker_live_bytes());
    }
}

int main(void) {
    FILE* csv = fopen("docs/performance/memory_results.csv", "w");
    if (!csv) return 1;
    fprintf(csv, "scenario,vertices,component,phase,alloc_count,total_alloc_bytes,peak_live_bytes,live_after_bytes\n");
    measure_scenario(csv, "ankara_35", 35, 0, 1);
    measure_scenario(csv, "sparse_1000", 1000, 2000, 0);
    measure_scenario(csv, "sparse_10000", 10000, 20000, 0);
    measure_scenario(csv, "dense_500_p05", 500, 62000, 0);
    fclose(csv);
    printf("Wrote docs/performance/memory_results.csv (live bytes at exit=%llu)\n",
           (unsigned long long)tracker_live_bytes());
    return tracker_live_bytes() == 0 ? 0 : 1;
}
