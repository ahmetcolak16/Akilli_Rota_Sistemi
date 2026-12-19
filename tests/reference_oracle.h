#ifndef REFERENCE_ORACLE_H
#define REFERENCE_ORACLE_H

#include "graph.h"
#include "route_mode.h"

/*
 * YALNIZCA TEST ALTYAPISINDA KULLANILIR.
 * Uretim ikilisine baglanmaz, yeni algoritma olarak sunulmaz.
 * Maliyet hesaplamasini ve tum-ciftler en kisa yolunu mevcut
 * cost.c / Dijkstra uygulamalarindan bagimsiz olarak Floyd-Warshall ile hesaplar.
 */
typedef struct ReferenceOracle {
    int vertexCount;
    double* dist; /* vertexCount * vertexCount satir-baskin matris */
} ReferenceOracle;

double oracleEdgeCost(const Edge* edge, RouteMode mode);
ReferenceOracle* buildReferenceOracle(const Graph* graph, RouteMode mode);
double queryReferenceOracle(const ReferenceOracle* oracle, int start, int target);
void freeReferenceOracle(ReferenceOracle* oracle);

#endif
