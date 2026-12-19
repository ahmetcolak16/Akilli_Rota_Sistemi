#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <float.h>

#include "graph.h"
#include "data.h"
#include "csr_graph.h"
#include "route_workspace.h"
#include "dijkstra_csr.h"
#include "reference_oracle.h"

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, msg) do { if (cond) g_pass++; else { g_fail++; fprintf(stderr, "FAIL: %s\n", msg); } } while (0)

static int approx_eq(double a, double b) {
    if (!isfinite(a) || !isfinite(b)) return 0;
    double d = fabs(a - b);
    double s = fabs(a) > fabs(b) ? fabs(a) : fabs(b);
    return d <= 1e-8 || d <= 1e-8 * s;
}

static uint64_t g_rng = 42ULL;
static uint64_t rng_next(void) {
    uint64_t x = g_rng; x ^= x >> 12; x ^= x << 25; x ^= x >> 27; g_rng = x;
    return x * 2685821657736338717ULL;
}
static double rng_d(double lo, double hi) {
    return lo + (double)(rng_next() >> 11) * (1.0 / 9007199254740992.0) * (hi - lo);
}
static int rng_i(int b) { return (int)(rng_next() % (uint64_t)b); }

typedef DijkstraResult (*CSRFn)(const CSRGraph*, RouteWorkspace*, int, int, RouteMode);

int main(void) {
    CSRFn fns[4] = { dijkstraArrayCSR, dijkstraHeapCSR, dijkstraIndexedCSR, dijkstraBidirectionalCSR };
    RouteMode modes[3] = { FASTEST, ECONOMICAL, SAFEST };

    /* 1. Ankara 35x35x3 x 4 CSR algos = 14,700 oracle comparisons */
    Graph* ank = createGraph(35);
    loadSampleMap(ank);
    CSRGraph* acsr = buildCSRGraph(ank, 7, 1);
    RouteWorkspace* ws = createRouteWorkspace(35);
    CHECK(acsr != NULL && ws != NULL && isCSRGraphValid(acsr, ank), "Ankara CSR built & valid");

    int ankChecks = 0;
    for (int mi = 0; mi < 3; mi++) {
        ReferenceOracle* o = buildReferenceOracle(ank, modes[mi]);
        for (int s = 0; s < 35; s++) {
            for (int t = 0; t < 35; t++) {
                double expCost = queryReferenceOracle(o, s, t);
                for (int ai = 0; ai < 4; ai++) {
                    ankChecks++;
                    DijkstraResult r = fns[ai](acsr, ws, s, t, modes[mi]);
                    CHECK(r.status == ROUTE_OK && approx_eq(r.totalCost, expCost), "Ankara CSR matches oracle");
                    freeResult(&r);
                }
            }
        }
        freeReferenceOracle(o);
    }

    /* 2. Cache invalidation test when graph changes */
    CHECK(addEdge(ank, 0, 1, 1.0, 60.0, 0.0, 0, 0.0, 5.0) == 1, "mutate graph");
    CHECK(isCSRGraphValid(acsr, ank) == 0, "CSR invalidated after graph mutation");
    freeCSRGraph(acsr);
    freeGraph(ank);

    /* 3. Random fuzzing (directed/undirected, parallel edges, disconnected, 3 modes) */
    uint64_t seeds[3] = {42ULL, 123ULL, 2026ULL};
    int sizes[4] = {5, 10, 25, 50};
    double dens[3] = {0.15, 0.45, 0.80};
    int fuzzChecks = 0;
    for (int si = 0; si < 3; si++) {
        g_rng = seeds[si];
        for (int ni = 0; ni < 4; ni++) {
            int n = sizes[ni];
            for (int di = 0; di < 3; di++) {
                for (int dir = 0; dir <= 1; dir++) {
                    Graph* g = createGraph(n);
                    if ((si + ni + di) % 2 == 0) {
                        for (int i = 0; i < n - 1; i++) {
                            if (dir) addEdge(g, i, i + 1, rng_d(0.5, 40), rng_d(20, 120), rng_d(0, 1), (int)(rng_next() & 1), rng_d(0, 1), rng_d(3, 12));
                            else addUndirectedEdge(g, i, i + 1, rng_d(0.5, 40), rng_d(20, 120), rng_d(0, 1), (int)(rng_next() & 1), rng_d(0, 1), rng_d(3, 12));
                        }
                    }
                    int ex = (int)(dens[di] * n * (n - 1) / 2.0);
                    if (ex > 250) ex = 250;
                    for (int e = 0; e < ex; e++) {
                        int u = rng_i(n), v = rng_i(n);
                        if (dir) addEdge(g, u, v, rng_d(0, 40), rng_d(20, 120), rng_d(0, 1), (int)(rng_next() & 1), rng_d(0, 1), rng_d(0, 12));
                        else addUndirectedEdge(g, u, v, rng_d(0, 40), rng_d(20, 120), rng_d(0, 1), (int)(rng_next() & 1), rng_d(0, 1), rng_d(0, 12));
                    }
                    CSRGraph* csr = buildCSRGraph(g, 7, 1);
                    for (int mi = 0; mi < 3; mi++) {
                        ReferenceOracle* o = buildReferenceOracle(g, modes[mi]);
                        for (int q = 0; q < 30; q++) {
                            int s = rng_i(n), t = rng_i(n);
                            double expCost = queryReferenceOracle(o, s, t);
                            for (int ai = 0; ai < 4; ai++) {
                                fuzzChecks++;
                                DijkstraResult r = fns[ai](csr, ws, s, t, modes[mi]);
                                if (expCost == DBL_MAX) {
                                    CHECK((r.status == ROUTE_UNREACHABLE || r.status == ROUTE_OVERFLOW) && r.path == NULL, "fuzz unreach");
                                } else {
                                    CHECK(r.status == ROUTE_OK && approx_eq(r.totalCost, expCost), "fuzz cost match");
                                }
                                freeResult(&r);
                            }
                        }
                        freeReferenceOracle(o);
                    }
                    freeCSRGraph(csr);
                    freeGraph(g);
                }
            }
        }
    }

    freeRouteWorkspace(ws);
    printf("CSR Oracle Checks: Ankara=%d, Fuzz=%d, Total=%d, passed=%d, failed=%d\n",
           ankChecks, fuzzChecks, ankChecks + fuzzChecks, g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
