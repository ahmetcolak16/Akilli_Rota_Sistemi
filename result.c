#include "result.h"
#include "data.h"

#include <stdio.h>
#include <stdlib.h>
#include <float.h>
#include <math.h>

DijkstraResult createEmptyResult(RouteStatus status) {
    DijkstraResult result;
    result.status           = status;
    result.totalCost        = DBL_MAX;
    result.totalDistance    = 0.0;
    result.estimatedTime    = 0.0;
    result.totalFuel        = 0.0;
    result.path             = NULL;
    result.pathLength       = 0;
    result.visitedNodeCount = 0;
    result.relaxationCount  = 0;
    result.executionTimeMs  = 0.0;
    result.metrics.settledNodes          = 0;
    result.metrics.inspectedEdges        = 0;
    result.metrics.successfulRelaxations = 0;
    result.metrics.heapPushes            = 0;
    result.metrics.heapPops              = 0;
    result.metrics.stalePops             = 0;
    result.metrics.decreaseKeys          = 0;
    result.metrics.maxHeapSize           = 0;
    return result;
}

const char* getRouteStatusName(RouteStatus status) {
    switch (status) {
        case ROUTE_OK:            return "Basarili";
        case ROUTE_UNREACHABLE:   return "Hedefe ulasilamiyor";
        case ROUTE_INVALID_INPUT: return "Gecersiz girdi";
        case ROUTE_ALLOC_ERROR:   return "Bellek tahsis hatasi";
        case ROUTE_OVERFLOW:      return "Maliyet tasma hatasi";
        default:                  return "Bilinmeyen durum";
    }
}

static int isResultValid(const DijkstraResult* result) {
    return (result != NULL &&
            result->status == ROUTE_OK &&
            result->path != NULL &&
            result->pathLength > 0 &&
            isfinite(result->totalCost) &&
            result->totalCost >= 0.0 &&
            result->totalCost < DBL_MAX);
}

void printResult(DijkstraResult result, const char* algorithmName) {
    int i;

    printf("\n========================================\n");
    printf("%s\n", algorithmName ? algorithmName : "Dijkstra");
    printf("========================================\n");

    if (!isResultValid(&result)) {
        printf("Rota bulunamadi (%s).\n", getRouteStatusName(result.status));
        if (isfinite(result.totalCost) && result.totalCost < DBL_MAX) {
            printf("Toplam Maliyet: %.2f\n", result.totalCost);
        } else {
            printf("Toplam Maliyet: Tanimsiz\n");
        }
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

void compareResults(DijkstraResult arrayResult, DijkstraResult heapResult) {
    int arrayValid = isResultValid(&arrayResult);
    int heapValid  = isResultValid(&heapResult);

    printf("\n========================================\n");
    printf("Algoritma Karsilastirmasi\n");
    printf("========================================\n");

    printf("Dizi Tabanli Dijkstra\n");
    printf("- Teorik Karmasiklik : O(V^2)\n");
    printf("- Durum              : %s\n", getRouteStatusName(arrayResult.status));
    if (arrayValid) {
        printf("- Toplam Maliyet     : %.2f\n", arrayResult.totalCost);
    } else {
        printf("- Toplam Maliyet     : Tanimsiz\n");
    }
    printf("- Calisma Suresi     : %.8f ms\n", arrayResult.executionTimeMs);
    printf("- Ziyaret Edilen     : %d\n", arrayResult.visitedNodeCount);
    printf("- Gevsetme Sayisi    : %d\n", arrayResult.relaxationCount);

    printf("\n");

    printf("Heap Tabanli Dijkstra\n");
    printf("- Teorik Karmasiklik : O((V + E) log V)\n");
    printf("- Durum              : %s\n", getRouteStatusName(heapResult.status));
    if (heapValid) {
        printf("- Toplam Maliyet     : %.2f\n", heapResult.totalCost);
    } else {
        printf("- Toplam Maliyet     : Tanimsiz\n");
    }
    printf("- Calisma Suresi     : %.8f ms\n", heapResult.executionTimeMs);
    printf("- Ziyaret Edilen     : %d\n", heapResult.visitedNodeCount);
    printf("- Gevsetme Sayisi    : %d\n", heapResult.relaxationCount);

    printf("\n");

    if (!arrayValid || !heapValid) {
        if (arrayResult.status == ROUTE_UNREACHABLE && heapResult.status == ROUTE_UNREACHABLE) {
            printf("Sonuc: Iki algoritma da hedefin ulasilamaz oldugunu bildirdi.\n");
        } else {
            printf("Uyari: Sonuclar karsilastirilamiyor (en az bir algoritma basarisiz).\n");
        }
        return;
    }

    double costDifference = fabs(arrayResult.totalCost - heapResult.totalCost);
    double timeDifference = arrayResult.executionTimeMs - heapResult.executionTimeMs;

    if (isfinite(costDifference) && costDifference < 0.0001) {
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
