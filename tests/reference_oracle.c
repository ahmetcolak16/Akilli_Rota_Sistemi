#include "reference_oracle.h"
#include <stdlib.h>
#include <float.h>
#include <math.h>

/* Bagimsiz maliyet formulu (cost.c cagirmaz) */
double oracleEdgeCost(const Edge* edge, RouteMode mode) {
    if (!edge) return DBL_MAX;
    if (!isfinite(edge->distance) || edge->distance < 0.0) return DBL_MAX;
    if (!isfinite(edge->averageSpeed) || edge->averageSpeed <= 0.0) return DBL_MAX;
    if (!isfinite(edge->trafficDensity) || edge->trafficDensity < 0.0 || edge->trafficDensity > 1.0) return DBL_MAX;
    if (edge->roadWork != 0 && edge->roadWork != 1) return DBL_MAX;
    if (!isfinite(edge->accidentRisk) || edge->accidentRisk < 0.0 || edge->accidentRisk > 1.0) return DBL_MAX;
    if (!isfinite(edge->fuelConsumption) || edge->fuelConsumption < 0.0) return DBL_MAX;

    double wTime, wTraffic, pWork, wAcc, wFuel;
    switch (mode) {
        case FASTEST:    wTime = 8.0; wTraffic = 3.0; pWork = 4.0;  wAcc = 1.0;  wFuel = 5.0;   break;
        case ECONOMICAL: wTime = 1.0; wTraffic = 0.5; pWork = 1.0;  wAcc = 0.3;  wFuel = 100.0; break;
        case SAFEST:     wTime = 1.0; wTraffic = 0.5; pWork = 25.0; wAcc = 35.0; wFuel = 1.0;   break;
        default: return DBL_MAX;
    }

    double baseMin = (edge->distance / edge->averageSpeed) * 60.0;
    double fuelL = (edge->distance * edge->fuelConsumption) / 100.0;
    double cost = baseMin * (wTime + edge->trafficDensity * wTraffic)
                + (edge->roadWork ? pWork : 0.0)
                + edge->accidentRisk * wAcc
                + fuelL * wFuel;

    if (!isfinite(cost) || cost < 0.0 || cost >= DBL_MAX) return DBL_MAX;
    return cost;
}

ReferenceOracle* buildReferenceOracle(const Graph* graph, RouteMode mode) {
    if (!graph || graph->vertexCount <= 0 || !graph->adjacencyList) return NULL;
    int n = graph->vertexCount;
    ReferenceOracle* oracle = (ReferenceOracle*)malloc(sizeof(ReferenceOracle));
    if (!oracle) return NULL;
    oracle->vertexCount = n;
    oracle->dist = (double*)malloc((size_t)n * (size_t)n * sizeof(double));
    if (!oracle->dist) {
        free(oracle);
        return NULL;
    }

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            oracle->dist[(size_t)i * n + j] = (i == j) ? 0.0 : DBL_MAX;
        }
    }

    for (int u = 0; u < n; u++) {
        Edge* e = graph->adjacencyList[u];
        while (e) {
            int v = e->destination;
            if (v >= 0 && v < n) {
                double c = oracleEdgeCost(e, mode);
                if (c < oracle->dist[(size_t)u * n + v]) {
                    oracle->dist[(size_t)u * n + v] = c;
                }
            }
            e = e->next;
        }
    }

    /* Floyd-Warshall */
    for (int k = 0; k < n; k++) {
        for (int i = 0; i < n; i++) {
            double dik = oracle->dist[(size_t)i * n + k];
            if (dik == DBL_MAX) continue;
            for (int j = 0; j < n; j++) {
                double dkj = oracle->dist[(size_t)k * n + j];
                if (dkj == DBL_MAX) continue;
                if (dkj > DBL_MAX - dik) continue;
                double cand = dik + dkj;
                if (isfinite(cand) && cand < oracle->dist[(size_t)i * n + j]) {
                    oracle->dist[(size_t)i * n + j] = cand;
                }
            }
        }
    }

    return oracle;
}

double queryReferenceOracle(const ReferenceOracle* oracle, int start, int target) {
    if (!oracle || !oracle->dist || start < 0 || target < 0 ||
        start >= oracle->vertexCount || target >= oracle->vertexCount) {
        return DBL_MAX;
    }
    return oracle->dist[(size_t)start * oracle->vertexCount + target];
}

void freeReferenceOracle(ReferenceOracle* oracle) {
    if (!oracle) return;
    free(oracle->dist);
    free(oracle);
}
