#ifndef RESULT_H
#define RESULT_H

typedef struct DijkstraResult {
    double totalCost;      // Rotanin toplam maliyeti
    double totalDistance;  // Rotanin toplam mesafesi
    double estimatedTime;  // Rotanin tahmini suresi
    double totalFuel;      // Rotanin toplam yakit tuketimi

    int* path;       // Rotadaki dugumleri tutan dinamik dizi
    int pathLength;  // Rotadaki dugum sayisi

    int visitedNodeCount;   // Algoritmanin ziyaret ettigi dugum sayisi
    int relaxationCount;    // Kenar gevsetme islem sayisi
    double executionTimeMs; // Algoritmanin calisma suresi
} DijkstraResult;

// Tek bir algoritmanin rota sonucunu ekrana yazdirir.
void printResult(DijkstraResult result, const char* algorithmName);

// Dizi ve heap tabanli Dijkstra sonuclarini karsilastirir.
void compareResults(DijkstraResult arrayResult, DijkstraResult heapResult);

// DijkstraResult icindeki dinamik bellegi temizler.
void freeResult(DijkstraResult* result);

#endif
