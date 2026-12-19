#ifndef CSR_GRAPH_H
#define CSR_GRAPH_H

#include <stdint.h>
#include "graph.h"
#include "route_mode.h"

/*
 * Compressed Sparse Row (CSR) hazirlanmis graf temsili.
 * Paralel kenarlar birlestirilmez; tum yonlu kenar kayitlari korunur.
 * Ters CSR, orijinal ileri kenar indeksini (revEdgeIndex) sakladigi icin
 * fiziksel ozellikler ve maliyetler iki kez cogaltilmaz.
 */
typedef struct CSRGraph {
    int vertexCount;
    int edgeCount;            // Yonlu kenar sayisi (E)
    uint64_t sourceVersion;   // Olusturuldugu Graph->version degeri

    /* Ileri CSR */
    int* fwdOffsets;          // [V + 1]
    int* fwdDest;             // [E]
    double* edgeDistance;     // [E]
    double* edgeBaseTime;     // [E] (dakika, gecersizse DBL_MAX)
    double* edgeFuelAmount;   // [E] (litre)
    double* precomputedCost[3]; // FASTEST, ECONOMICAL, SAFEST (istege bagli [E])

    /* Ters CSR (Bidirectional Dijkstra icin) */
    int hasReverse;
    int* revOffsets;          // [V + 1]
    int* revDest;             // [E] (orijinal kenarin baslangic dugumu u)
    int* revEdgeIndex;        // [E] (orijinal ileri kenar indeksi)
} CSRGraph;

/*
 * Bagli komsuluk listeli Graph'tan CSRGraph olusturur.
 * precomputeMask: bit 0=FASTEST, bit 1=ECONOMICAL, bit 2=SAFEST (7 = ucu birden, 0 = yok)
 * buildReverse: 1 ise ters CSR dizileri de olusturulur.
 */
CSRGraph* buildCSRGraph(const Graph* graph, int precomputeMask, int buildReverse);

/* CSRGraph'in kaynak Graph ile hala guncel olup olmadigini kontrol eder. */
int isCSRGraphValid(const CSRGraph* csr, const Graph* graph);

/* Belirli bir ileri kenar indeksinin maliyetini dondurur (onceden hesaplandiysa O(1)). */
double csrEdgeCost(const CSRGraph* csr, int edgeIdx, RouteMode mode);

void freeCSRGraph(CSRGraph* csr);

#endif
