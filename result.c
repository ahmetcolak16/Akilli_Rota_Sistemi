#include "result.h"
#include "data.h"

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

/*
    Tek bir Dijkstra sonucunu okunabilir sekilde ekrana yazdirir.

    result:
    Algoritmanin dondurdugu rota ve performans bilgileri.

    algorithmName:
    "Dizi Tabanli Dijkstra" veya "Heap Tabanli Dijkstra" gibi baslikta belirtmek icin.
*/
void printResult(DijkstraResult result, const char* algorithmName) {
    int i;

    printf("\n========================================\n");
    printf("%s\n", algorithmName);
    printf("========================================\n");

    if (result.path == NULL || result.pathLength <= 0) {
        printf("Rota bulunamadi.\n");
        printf("Toplam Maliyet: %.2f\n", result.totalCost);
        return;
    }

    printf("Rota:\n");

    for (i = 0; i < result.pathLength; i++) {
        printf("%s", getLocationName(result.path[i]));

        if (i < result.pathLength - 1) {
            printf(" -> ");
        }
    }

    printf("\n\n");

    printf("Toplam Maliyet       : %.2f\n", result.totalCost);
    printf("Toplam Mesafe        : %.2f km\n", result.totalDistance);
    printf("Tahmini Sure         : %.2f dakika\n", result.estimatedTime);
    printf("Toplam Yakit         : %.2f litre\n", result.totalFuel);
    printf("Ziyaret Edilen Dugum : %d\n", result.visitedNodeCount);
    printf("Gevsetme Sayisi      : %d\n", result.relaxationCount);
    printf("Calisma Suresi       : %.8f ms (tek calistirma)\n", result.executionTimeMs);
}

/*
    Dizi tabanli ve heap tabanli Dijkstra sonuclarini karsilastirir.
*/
void compareResults(DijkstraResult arrayResult, DijkstraResult heapResult) {
    double costDifference;
    double timeDifference;

    costDifference = fabs(arrayResult.totalCost - heapResult.totalCost);
    timeDifference = arrayResult.executionTimeMs - heapResult.executionTimeMs;

    printf("\n========================================\n");
    printf("Algoritma Karsilastirmasi\n");
    printf("========================================\n");

    printf("Dizi Tabanli Dijkstra\n");
    printf("- Teorik Karmasiklik : O(V^2)\n");
    printf("- Toplam Maliyet     : %.2f\n", arrayResult.totalCost);
    printf("- Calisma Suresi     : %.8f ms\n", arrayResult.executionTimeMs);
    printf("- Ziyaret Edilen     : %d\n", arrayResult.visitedNodeCount);
    printf("- Gevsetme Sayisi    : %d\n", arrayResult.relaxationCount);

    printf("\n");

    printf("Heap Tabanli Dijkstra\n");
    printf("- Teorik Karmasiklik : O((V + E) log V)\n");
    printf("- Toplam Maliyet     : %.2f\n", heapResult.totalCost);
    printf("- Calisma Suresi     : %.8f ms\n", heapResult.executionTimeMs);
    printf("- Ziyaret Edilen     : %d\n", heapResult.visitedNodeCount);
    printf("- Gevsetme Sayisi    : %d\n", heapResult.relaxationCount);

    printf("\n");

    if (costDifference < 0.0001) {
        printf("Sonuc: Iki algoritma ayni toplam maliyeti buldu.\n");
    } else {
        printf("Uyari: Iki algoritmanin toplam maliyetleri farkli.\n");
        printf("Maliyet farki: %.6f\n", costDifference);
    }

    if (timeDifference > 0) {
        printf("Performans Yorumu: Heap tabanli yontem bu testte daha hizli calisti.\n");
    } else if (timeDifference < 0) {
        printf("Performans Yorumu: Dizi tabanli yontem bu testte daha hizli calisti.\n");
        printf("Not: Kucuk graflarda olcum farklari normal olabilir.\n");
    } else {
        printf("Performans Yorumu: Iki yontemin calisma suresi ayni.\n");
    }

    printf("\nGenel Yorum:\n");
    printf("Dizi tabanli yontem daha basit uygulanir.\n");
    printf("Heap tabanli yontem, minimum dugum secimini daha verimli yaptigi icin buyuk graflarda avantajlidir.\n");
}

/*
    DijkstraResult icindeki dinamik path dizisini temizler.
*/
void freeResult(DijkstraResult* result) {
    if (result == NULL) {
        return;
    }

    if (result->path != NULL) {
        free(result->path);
        result->path = NULL;
    }

    result->pathLength = 0;
}
