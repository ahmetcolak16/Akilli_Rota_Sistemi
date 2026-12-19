#include "cost.h"
#include <float.h>   // DBL_MAX gibi cok buyuk sayilari kullanmak icin
#include <math.h>    // isfinite() kontrolu icin
#include <stddef.h>

/*
    Yolun temel suresini dakika cinsinden hesaplar.

    Formul:
    sure = mesafe / ortalama hiz * 60

    distance = km, averageSpeed = km/h oldugu icin sonuc saat olur.
    Sonucu 60 ile carpip dakikaya ceviririz.
*/
double calculateBaseTime(Edge *edge) {
    if (edge == NULL) {
        return DBL_MAX;
    }

    if (!isfinite(edge->distance) || edge->distance < 0.0) {
        return DBL_MAX;
    }

    if (!isfinite(edge->averageSpeed) || edge->averageSpeed <= 0.0) {
        return DBL_MAX;
    }

    double baseTime = (edge->distance / edge->averageSpeed) * 60.0;
    if (!isfinite(baseTime) || baseTime < 0.0 || baseTime >= DBL_MAX) {
        return DBL_MAX;
    }

    return baseTime;
}

/*
    Secilen rota moduna gore maliyet hesaplar.

    Not:
    Uc rota modunun katsayilari ve gecerli girdiler icin formulleri
    orijinal surumle birebir aynidir.
    Gecersiz kenar alanlari, negatif agirliklar, NaN veya sonsuz degerler
    durumunda DBL_MAX dondurulur.
*/
double calculateCost(Edge *edge, RouteMode mode) {
    double baseTime;

    double timeCoefficient;       // Zaman katsayisi
    double trafficCoefficient;    // Trafik katsayisi
    double roadWorkPenalty;       // Yol calismasi cezasi
    double accidentCoefficient;   // Kaza riski katsayisi
    double fuelCoefficient;       // Yakit katsayisi

    double timePenalty;
    double trafficPenalty;        // Trafik cezasi
    double workPenalty;
    double accidentPenalty;       // Kaza riski cezasi
    double fuelAmount;            // Bu kenarda harcanan tahmini yakit miktari
    double fuelPenalty;           // Yakit cezasi
    double totalCost;             // Toplam maliyet

    if (edge == NULL) {
        return DBL_MAX;
    }

    if (!validateEdgeParams(edge->distance,
                            edge->averageSpeed,
                            edge->trafficDensity,
                            edge->roadWork,
                            edge->accidentRisk,
                            edge->fuelConsumption)) {
        return DBL_MAX;
    }

    baseTime = calculateBaseTime(edge);
    if (baseTime == DBL_MAX) {
        return DBL_MAX;
    }

    if (mode == FASTEST) {
        timeCoefficient = 8.0;
        trafficCoefficient = 3.0;
        roadWorkPenalty = 4.0;
        accidentCoefficient = 1.0;
        fuelCoefficient = 5.0;
    } else if (mode == ECONOMICAL) {
        timeCoefficient = 1.0;
        trafficCoefficient = 0.5;
        roadWorkPenalty = 1.0;
        accidentCoefficient = 0.3;
        fuelCoefficient = 100.0;
    } else if (mode == SAFEST) {
        timeCoefficient = 1.0;
        trafficCoefficient = 0.5;
        roadWorkPenalty = 25.0;
        accidentCoefficient = 35.0;
        fuelCoefficient = 1.0;
    } else {
        return DBL_MAX;
    }

    timePenalty = baseTime * timeCoefficient;
    trafficPenalty = baseTime * edge->trafficDensity * trafficCoefficient;
    workPenalty = edge->roadWork ? roadWorkPenalty : 0.0;
    accidentPenalty = edge->accidentRisk * accidentCoefficient;
    fuelAmount = (edge->distance * edge->fuelConsumption) / 100.0;
    fuelPenalty = fuelAmount * fuelCoefficient;

    if (!isfinite(timePenalty) || !isfinite(trafficPenalty) ||
        !isfinite(workPenalty) || !isfinite(accidentPenalty) ||
        !isfinite(fuelAmount) || !isfinite(fuelPenalty)) {
        return DBL_MAX;
    }

    totalCost = timePenalty
              + trafficPenalty
              + workPenalty
              + accidentPenalty
              + fuelPenalty;

    if (!isfinite(totalCost) || totalCost < 0.0 || totalCost >= DBL_MAX) {
        return DBL_MAX;
    }

    return totalCost;
}
