#ifndef ROUTE_WORKSPACE_H
#define ROUTE_WORKSPACE_H

#include <stdint.h>
#include "heap.h"
#include "indexed_heap.h"

/*
 * Yeniden kullanilabilir algoritma calisma bellegi.
 * Global durum icermez; sahipligi cagirandadir.
 * seenStamp / settledStamp nesil sayaclari (generation counter) sayesinde
 * ardisik sorgularda O(V) sifirlama yerine O(1) sayac artisi kullanilir.
 */
typedef struct RouteWorkspace {
    int capacity;            // Ayrilmis maksimum dugum sayisi (V)
    uint32_t currentStamp;   // Aktif sorgu nesli

    double* distF;
    double* distB;
    int* prevF;
    int* prevB;
    int* prevEdgeF;          // CSR kenar indeksi
    int* prevEdgeB;          // CSR kenar indeksi

    uint32_t* seenF;
    uint32_t* seenB;
    uint32_t* settledF;
    uint32_t* settledB;

    int* pathBuf;            // Yol yeniden olusturma gecici tamponu [V]
    int* pathBufB;           // Bidirectional geri yol tamponu [V]

    /* Yeniden kullanilabilir heap yapilari */
    MinHeap* lazyHeap;
    IndexedMinHeap* idxHeapF;
    IndexedMinHeap* idxHeapB;
    int* touchedF;           // idxHeapF konum sifirlama icin
    int* touchedB;           // idxHeapB konum sifirlama icin
} RouteWorkspace;

/* Belirtilen dugum sayisi icin calisma alani olusturur. Hata durumunda NULL doner. */
RouteWorkspace* createRouteWorkspace(int vertexCapacity);

/* Calisma alaninin en az requiredVertices kapasitesinde oldugunu garanti eder.
 * Basarisizlikta eski calisma alani bozulmadan korunur ve 0 doner. */
int ensureRouteWorkspaceCapacity(RouteWorkspace* ws, int requiredVertices);

/* Yeni sorgu icin O(1) nesil sayaci artisi yapar. */
uint32_t nextWorkspaceStamp(RouteWorkspace* ws);

void freeRouteWorkspace(RouteWorkspace* ws);

#endif
