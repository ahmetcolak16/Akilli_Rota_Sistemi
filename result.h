#ifndef RESULT_H
#define RESULT_H

#include <stdint.h>

typedef enum RouteStatus {
    ROUTE_OK = 0,            // Rota basariyla bulundu
    ROUTE_UNREACHABLE = 1,   // Hedefe ulasan yol yok
    ROUTE_INVALID_INPUT = 2, // Gecersiz graf, dugum veya rota modu
    ROUTE_ALLOC_ERROR = 3,   // Bellek tahsisi veya heap genisletme hatasi
    ROUTE_OVERFLOW = 4       // Maliyet hesaplamasinda aritmetik tasma / sonlu olmayan deger
} RouteStatus;

/* Ortak algoritma performans sayaclari (docs/architecture/ALGORITHM_METRICS.md) */
typedef struct AlgorithmMetrics {
    uint64_t settledNodes;          // Kesinlestirilen benzersiz dugum sayisi
    uint64_t inspectedEdges;        // Incelenen toplam komsu kenar sayisi
    uint64_t successfulRelaxations; // Mesafe iyilestiren gevsetme sayisi
    uint64_t heapPushes;            // Oncelik kuyruguna ekleme sayisi
    uint64_t heapPops;              // Oncelik kuyrugundan cikarma sayisi
    uint64_t stalePops;             // Lazy-deletion ile atlanan eski kayit sayisi
    uint64_t decreaseKeys;          // Indexed heap decrease-key sayisi
    uint64_t maxHeapSize;           // Eszamanli maksimum heap eleman sayisi
} AlgorithmMetrics;

typedef struct DijkstraResult {
    RouteStatus status;    // Rota hesaplama sonucu durumu
    double totalCost;      // Rotanin toplam maliyeti
    double totalDistance;  // Rotanin toplam mesafesi
    double estimatedTime;  // Rotanin tahmini suresi
    double totalFuel;      // Rotanin toplam yakit tuketimi

    int* path;       // Rotadaki dugumleri tutan dinamik dizi
    int pathLength;  // Rotadaki dugum sayisi

    int visitedNodeCount;     // Algoritmanin ziyaret ettigi dugum sayisi (geriye uyumlu)
    int relaxationCount;      // Kenar gevsetme/inceleme islem sayisi (geriye uyumlu)
    double executionTimeMs;   // Algoritmanin calisma suresi
    AlgorithmMetrics metrics; // Ayrintili ortak sayaclar
} DijkstraResult;

// Tutarli bir bos/hata DijkstraResult nesnesi olusturur.
DijkstraResult createEmptyResult(RouteStatus status);

// RouteStatus degerini okunabilir metne cevirir.
const char* getRouteStatusName(RouteStatus status);

// Tek bir algoritmanin rota sonucunu ekrana yazdirir.
void printResult(DijkstraResult result, const char* algorithmName);

// Dizi ve heap tabanli Dijkstra sonuclarini karsilastirir.
void compareResults(DijkstraResult arrayResult, DijkstraResult heapResult);

// DijkstraResult icindeki dinamik bellegi guvenle ve tekrarlanabilir sekilde temizler.
void freeResult(DijkstraResult* result);

#endif
