#include "cost.h"
#include <float.h>   // DBL_MAX gibi cok buyuk sayilari kullanmak icin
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
        return DBL_MAX; // Yol yok ise o kenarin degerini cok buyuk say.
    }

    if (edge->averageSpeed <= 0) {
        return DBL_MAX; // Ortalama hiz 0 veya negatifse o kenarin degerini cok buyuk say.
    }

    return (edge->distance / edge->averageSpeed) * 60.0;
}

/*
    Secilen rota moduna gore maliyet hesaplar.

    Maliyet fonksiyonu sunlari icerir:
    - Temel sure
    - Trafik cezasi
    - Yol calismasi cezasi
    - Kaza riski cezasi
    - Yakit tuketimi cezasi

    Not:
    Bu fonksiyonun urettigi deger fiziksel sure/yakit degil,
    Dijkstra algoritmasinin rota secmek icin kullandigi agirlikli maliyettir.
*/
double calculateCost(Edge *edge, RouteMode mode) {
    double baseTime;

    double timeCoefficient;       // Zaman katsayisi
    double trafficCoefficient;    // Trafik katsayisi
    double roadWorkPenalty;       // Yol calismasi cezasi
    double accidentCoefficient;   // Kaza riski katsayisi
    double fuelCoefficient;       // Yakit katsayisi

    double trafficPenalty;        // Trafik cezasi
    double accidentPenalty;       // Kaza riski cezasi
    double fuelAmount;            // Bu kenarda harcanan tahmini yakit miktari
    double fuelPenalty;           // Yakit cezasi
    double totalCost;             // Toplam maliyet

    if (edge == NULL) {
        return DBL_MAX;
    }

    baseTime = calculateBaseTime(edge);

    if (baseTime == DBL_MAX) {
        return DBL_MAX;
    }

    /*
        Rota moduna gore katsayilar belirlenir.

        FASTEST:
        Sure en baskin kriterdir.
        Trafik de onemlidir.
        Kaza riski ve yakit ikincil kalir.

        ECONOMICAL:
        Yakit tuketimi en baskin kriterdir.
        Sure, trafik ve kaza riski daha dusuk agirlikta kalir.

        SAFEST:
        Kaza riski ve yol calismasi en baskin kriterdir.
        Sure ve yakit ikincil kalir.
    */
    if (mode == FASTEST) {
        timeCoefficient = 8.0;
        trafficCoefficient = 3.0;
        roadWorkPenalty = 4.0;
        accidentCoefficient = 1.0;
        fuelCoefficient = 5.0;
    }

    else if (mode == ECONOMICAL) {
        timeCoefficient = 1.0;
        trafficCoefficient = 0.5;
        roadWorkPenalty = 1.0;
        accidentCoefficient = 0.3;
        fuelCoefficient = 100.0;
    }

    else if (mode == SAFEST) {
        timeCoefficient = 1.0;
        trafficCoefficient = 0.5;
        roadWorkPenalty = 25.0;
        accidentCoefficient = 35.0;
        fuelCoefficient = 1.0;
    }

    else {
        return DBL_MAX;
    }

    /*
        Trafik cezasi:
        Yolun temel suresi trafik yogunluguna gore cezalandirilir.
    */
    trafficPenalty = baseTime * edge->trafficDensity * trafficCoefficient;

    /*
        Kaza riski cezasi:
        accidentRisk degeri yuksekse maliyet artar.
    */
    accidentPenalty = edge->accidentRisk * accidentCoefficient;

    /*
        Yakit hesabi:
        fuelConsumption degeri 100 km'deki litre tuketimi gibi dusunulurse,
        bu kenarda yaklasik harcanan yakit:

        fuelAmount = distance * fuelConsumption / 100
    */
    fuelAmount = (edge->distance * edge->fuelConsumption) / 100.0;
    fuelPenalty = fuelAmount * fuelCoefficient;

    /*
        Toplam maliyet:
        Bu deger gercek sure veya gercek yakit degildir.
        Dijkstra'nin secim yaparken kullandigi agirlikli karar puanidir.
    */
    totalCost = (baseTime * timeCoefficient)
              + trafficPenalty
              + (edge->roadWork ? roadWorkPenalty : 0.0)
              + accidentPenalty
              + fuelPenalty;

    return totalCost;
}
