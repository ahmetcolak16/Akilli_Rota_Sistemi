#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <stdio.h>
#include <math.h>
#include "graph.h"
#include "route_mode.h"
#include "result.h"

typedef DijkstraResult (*ShortestPathFn)(Graph* graph, int start, int target, RouteMode mode);

typedef struct AlgorithmEntry {
    const char* name;
    ShortestPathFn fn;
} AlgorithmEntry;

typedef struct TestStats {
    int passed;
    int failed;
} TestStats;

extern TestStats g_test_stats;

#define T_CHECK(cond, msg) do { \
    if (cond) { \
        g_test_stats.passed++; \
    } else { \
        g_test_stats.failed++; \
        fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); \
    } \
} while (0)

static inline int t_approx_eq(double a, double b, double eps) {
    if (!isfinite(a) || !isfinite(b)) return 0;
    double diff = fabs(a - b);
    if (diff <= eps) return 1;
    double scale = fabs(a) > fabs(b) ? fabs(a) : fabs(b);
    return diff <= eps * scale;
}

#endif
