#ifndef GRAPH_H
#define GRAPH_H

#include <stdint.h>

typedef struct Edge {
    int destination; // Kenarin gittigi hedef dugum

    double distance;         // Yolun kilometre cinsinden uzunlugu (>= 0)
    double averageSpeed;     // Yol uzerindeki ortalama hiz (> 0)
    double trafficDensity;   // Trafik yogunlugu, 0.0 ile 1.0 arasi
    int roadWork;            // Yol calismasi durumu, 0 yok 1 var
    double accidentRisk;     // Kaza riski, 0.0 ile 1.0 arasi
    double fuelConsumption;  // Tahmini yakit tuketimi (>= 0)

    struct Edge* next; // Komsuluk listesindeki sonraki kenar
} Edge;

typedef struct Graph {
    int vertexCount;      // Graftaki toplam dugum sayisi
    Edge** adjacencyList; // Her dugumun komsuluk listesini tutar
    uint64_t version;     // Graf her degistiginde artirilir (onbellek gecersiz kilma)
} Graph;

// Kenar parametrelerinin gecerli olup olmadigini dogrular (1: gecerli, 0: gecersiz).
int validateEdgeParams(
    double distance,
    double averageSpeed,
    double trafficDensity,
    int roadWork,
    double accidentRisk,
    double fuelConsumption
);

// Belirtilen dugum sayisiyla graf olusturur. Gecersiz boyut veya bellek hatasinda NULL doner.
Graph* createGraph(int vertexCount);

// Kaynak dugumden hedef dugume tek yonlu kenar ekler. Basariliysa 1, hata durumunda 0 doner.
int addEdge(
    Graph* graph,
    int source,
    int destination,
    double distance,
    double averageSpeed,
    double trafficDensity,
    int roadWork,
    double accidentRisk,
    double fuelConsumption
);

// Iki dugum arasina atomik olarak cift yonlu kenar ekler.
// Iki kenar icin de bellek ayrilmadan hicbiri grafa baglanmaz.
// Basariliysa 1, hata durumunda 0 doner.
int addUndirectedEdge(
    Graph* graph,
    int source,
    int destination,
    double distance,
    double averageSpeed,
    double trafficDensity,
    int roadWork,
    double accidentRisk,
    double fuelConsumption
);

// Grafin komsuluk listesini ekrana yazdirir.
void printGraph(Graph* graph);

// Graf icin ayrilan bellegi temizler.
void freeGraph(Graph* graph);

#endif
