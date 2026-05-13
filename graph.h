#ifndef GRAPH_H
#define GRAPH_H

typedef struct Edge {
    int destination; // Kenarin gittigi hedef dugum

    double distance;         // Yolun kilometre cinsinden uzunlugu
    double averageSpeed;     // Yol uzerindeki ortalama hiz
    double trafficDensity;   // Trafik yogunlugu, 0.0 ile 1.0 arasi
    int roadWork;            // Yol calismasi durumu, 0 yok 1 var
    double accidentRisk;     // Kaza riski, 0.0 ile 1.0 arasi
    double fuelConsumption;  // Tahmini yakit tuketimi

    struct Edge* next; // Komsuluk listesindeki sonraki kenar
} Edge;

typedef struct Graph {
    int vertexCount;      // Graftaki toplam dugum sayisi
    Edge** adjacencyList; // Her dugumun komsuluk listesini tutar
} Graph;

// Belirtilen dugum sayisiyla graf olusturur.
Graph* createGraph(int vertexCount);

// Kaynak dugumden hedef dugume tek yonlu kenar ekler.
void addEdge(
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

// Iki dugum arasina cift yonlu kenar ekler.
void addUndirectedEdge(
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
