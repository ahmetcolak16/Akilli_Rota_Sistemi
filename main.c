#include <stdio.h>
#include <stdlib.h>

#include "graph.h"
#include "data.h"
#include "dijkstra_array.h"
#include "dijkstra_heap.h"
#include "dijkstra_indexed.h"
#include "dijkstra_bidirectional.h"
#include "csr_graph.h"
#include "route_workspace.h"
#include "dijkstra_csr.h"
#include "result.h"
#include "route_mode.h"
#include "cost.h"
#include "heap.h"
#include "performance_test.h"

#define VERTEX_COUNT 35

static const char* getRouteModeName(RouteMode mode) {
    switch (mode) {
        case FASTEST:
            return "En Hizli Rota";
        case ECONOMICAL:
            return "En Ekonomik Rota";
        case SAFEST:
            return "En Guvenli Rota";
        default:
            return "Bilinmeyen Rota Modu";
    }
}

static void printLocations(void) {
    printf("Kullanilabilir Konumlar:\n");
    for (int i = 0; i < VERTEX_COUNT; i++) {
        printf("%d - %s\n", i, getLocationName(i));
    }
    printf("\n");
}

static void printSampleRoutes(void) {
    printf("Ornek testler: Kizilay -> Golbasi, Ulus -> Incek, Gazi -> Cankaya,\n");
    printf("ASTI -> Pursaklar, Dikimevi -> Ostim, Etimesgut -> Mamak,\n");
    printf("Batikent -> Bilkent, Eryaman -> Cebeci, Kecioren -> ODTU,\n");
    printf("Sogutozu -> Golbasi\n\n");
}

static void clearInputBuffer(void) {
    int ch;

    while ((ch = getchar()) != '\n' && ch != EOF) {
    }
}

static void printEmptyLine(void) {
    printf("\n");
}

static int readInteger(const char* prompt, int* value) {
    printf("%s", prompt);
    if (scanf("%d", value) != 1) {
        clearInputBuffer();
        return 0;
    }

    return 1;
}

static void printMainMenu(void) {
    printf("\nAna Menu\n");
    printf("========================================\n");
    printf("1. Rota hesapla\n");
    printf("2. Grafi yazdir\n");
    printf("3. Konumlari yazdir\n");
    printf("4. Ornek rota bilgisini yazdir\n");
    printf("5. Performans testi calistir\n");
    printf("0. Cikis\n");
}

static void runRouteComparison(
    Graph* graph,
    const CSRGraph* csr,
    RouteWorkspace* ws,
    int start,
    int target,
    RouteMode mode
) {
    printf("\n========================================\n");
    printf("%s\n", getRouteModeName(mode));
    printf("Baslangic: %s\n", getLocationName(start));
    printf("Hedef    : %s\n", getLocationName(target));
    printf("========================================\n");

    int useOptimized = (csr != NULL && ws != NULL && isCSRGraphValid(csr, graph));
    DijkstraResult arrayResult   = useOptimized ? dijkstraArrayCSR(csr, ws, start, target, mode)
                                                : dijkstraArray(graph, start, target, mode);
    DijkstraResult heapResult    = useOptimized ? dijkstraHeapCSR(csr, ws, start, target, mode)
                                                : dijkstraHeap(graph, start, target, mode);
    DijkstraResult indexedResult = useOptimized ? dijkstraIndexedCSR(csr, ws, start, target, mode)
                                                : dijkstraIndexed(graph, start, target, mode);
    DijkstraResult biResult      = useOptimized ? dijkstraBidirectionalCSR(csr, ws, start, target, mode)
                                                : dijkstraBidirectional(graph, start, target, mode);

    printResult(arrayResult, "Dizi Tabanli Dijkstra");
    printResult(heapResult, "Heap Tabanli Dijkstra (Lazy Deletion)");
    printResult(indexedResult, "Indexed Min-Heap Dijkstra (Decrease-Key)");
    printResult(biResult, "Bidirectional Dijkstra");
    compareResults(arrayResult, heapResult);

    freeResult(&arrayResult);
    freeResult(&heapResult);
    freeResult(&indexedResult);
    freeResult(&biResult);
}

static void runRouteMenu(Graph* graph, const CSRGraph* csr, RouteWorkspace* ws) {
    int start = 0;
    int target = 34;

    printLocations();

    if (!readInteger("Baslangic dugumunu girin (0-34): ", &start) ||
        start < 0 || start >= VERTEX_COUNT) {
        printf("Gecersiz secim. Varsayilan baslangic kullaniliyor: 0 - %s\n",
               getLocationName(0));
        start = 0;
    }

    if (!readInteger("Hedef dugumu girin (0-34): ", &target) ||
        target < 0 || target >= VERTEX_COUNT) {
        printf("Gecersiz secim. Varsayilan hedef kullaniliyor: 34 - %s\n",
               getLocationName(34));
        target = 34;
    }

    printf("\nSecilen rota: %s -> %s\n", getLocationName(start), getLocationName(target));

    runRouteComparison(graph, csr, ws, start, target, FASTEST);
    runRouteComparison(graph, csr, ws, start, target, ECONOMICAL);
    runRouteComparison(graph, csr, ws, start, target, SAFEST);
}

int main(void) {
    int choice = -1;
    int isRunning = 1;

    Graph* graph = createGraph(VERTEX_COUNT);
    if (graph == NULL) {
        fprintf(stderr, "Program baslatilamadi: graf olusturulamadi.\n");
        return EXIT_FAILURE;
    }

    loadSampleMap(graph);

    /* Optimize edilmis CSR (3 mod + ters CSR) ve yeniden kullanilabilir calisma bellegi */
    CSRGraph* csr = buildCSRGraph(graph, 7, 1);
    RouteWorkspace* ws = createRouteWorkspace(VERTEX_COUNT);

    printf("Akilli Rota Sistemi\n");
    printf("========================================\n\n");

    if (csr != NULL && ws != NULL) {
        printf("Ornek harita ve optimize CSR/Workspace altyapisi yuklendi.\n");
    } else {
        printf("Ornek harita yuklendi (bagli liste yedek yolu aktif).\n");
    }

    while (isRunning) {
        printMainMenu();

        if (!readInteger("Seciminizi girin: ", &choice)) {
            printf("Gecersiz giris. Lutfen sayi girin.\n");
            continue;
        }

        printEmptyLine();

        switch (choice) {
            case 1:
                runRouteMenu(graph, csr, ws);
                break;
            case 2:
                printGraph(graph);
                break;
            case 3:
                printLocations();
                break;
            case 4:
                printSampleRoutes();
                break;
            case 5:
                runPerformanceTests();
                break;
            case 0:
                isRunning = 0;
                break;
            default:
                printf("Gecersiz secim. Lutfen tekrar deneyin.\n");
                break;
        }
    }

    freeRouteWorkspace(ws);
    freeCSRGraph(csr);
    freeGraph(graph);

    return EXIT_SUCCESS;
}
