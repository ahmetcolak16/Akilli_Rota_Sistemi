#include "data.h"
#include <stddef.h>

static const char* locationNames[] = {
    "Kizilay",
    "Ulus",
    "Sihhiye",
    "Tandogan",
    "Bestepe",
    "Sogutozu",
    "ASTI",
    "Emek",
    "Bahcelievler",
    "Besevler",
    "Gazi",
    "Demetevler",
    "Yenimahalle",
    "Batikent",
    "Ostim",
    "Ivedik",
    "Etimesgut",
    "Eryaman",
    "Cankaya",
    "Dikimevi",
    "Ayranci",
    "GOP",
    "Kavaklidere",
    "Kolej",
    "Kurtulus",
    "Cebeci",
    "Mamak",
    "Siteler",
    "Akkopru",
    "Kecioren",
    "Pursaklar",
    "Bilkent",
    "ODTU",
    "Incek",
    "Golbasi"
};

/*
    Dugum numarasina karsilik gelen konum adini dondurur.
*/
const char* getLocationName(int vertex) {
    int locationCount = sizeof(locationNames) / sizeof(locationNames[0]);

    if (vertex < 0 || vertex >= locationCount) {
        return "Bilinmeyen Konum";
    }

    return locationNames[vertex];
}

/*
    Ornek harita verilerini grafa yukler.

    Parametre sirasi:
    graph, source, destination,
    distance, averageSpeed, trafficDensity,
    roadWork, accidentRisk, fuelConsumption
*/
void loadSampleMap(Graph* graph) {
    if (graph == NULL) {
        return;
    }

    /*
        35 dugumlu test haritasi.
        Deger sirasi:
        distance, averageSpeed, trafficDensity, roadWork, accidentRisk, fuelConsumption

        Onerilen testler:
        Kizilay -> Golbasi, Ulus -> Incek, Gazi -> Cankaya,
        ASTI -> Pursaklar, Dikimevi -> Ostim, Etimesgut -> Mamak,
        Batikent -> Bilkent, Eryaman -> Cebeci, Kecioren -> ODTU,
        Sogutozu -> Golbasi
    */

    /* Merkez ve eski 20 dugum */
    addUndirectedEdge(graph, 0, 1, 2.4, 35.0, 0.75, 0, 0.30, 5.8);
    addUndirectedEdge(graph, 0, 2, 1.2, 28.0, 0.82, 0, 0.18, 4.3);
    addUndirectedEdge(graph, 0, 18, 4.5, 45.0, 0.20, 0, 0.01, 5.0);
    addUndirectedEdge(graph, 0, 19, 3.0, 80.0, 0.10, 0, 0.90, 9.2);
    addUndirectedEdge(graph, 1, 2, 2.0, 32.0, 0.80, 1, 0.35, 5.7);
    addUndirectedEdge(graph, 1, 11, 5.5, 55.0, 0.45, 0, 0.22, 6.2);
    addUndirectedEdge(graph, 2, 3, 1.7, 35.0, 0.70, 0, 0.20, 4.9);
    addUndirectedEdge(graph, 2, 19, 2.6, 30.0, 0.50, 0, 0.10, 4.4);
    addUndirectedEdge(graph, 3, 9, 2.2, 35.0, 0.72, 0, 0.22, 5.4);
    addUndirectedEdge(graph, 3, 4, 4.0, 55.0, 0.40, 0, 0.16, 6.4);
    addUndirectedEdge(graph, 4, 5, 2.6, 65.0, 0.35, 0, 0.20, 7.4);
    addUndirectedEdge(graph, 5, 6, 2.1, 55.0, 0.28, 0, 0.08, 5.0);
    addUndirectedEdge(graph, 6, 16, 7.8, 95.0, 0.16, 0, 0.05, 10.0);
    addUndirectedEdge(graph, 16, 17, 4.6, 85.0, 0.18, 0, 0.38, 8.4);
    addUndirectedEdge(graph, 5, 7, 2.4, 42.0, 0.40, 0, 0.06, 4.7);
    addUndirectedEdge(graph, 7, 8, 1.9, 35.0, 0.65, 0, 0.10, 4.5);
    addUndirectedEdge(graph, 8, 9, 1.4, 32.0, 0.70, 0, 0.09, 4.3);
    addUndirectedEdge(graph, 9, 10, 2.8, 40.0, 0.60, 1, 0.18, 5.5);
    addUndirectedEdge(graph, 10, 12, 3.4, 48.0, 0.35, 0, 0.06, 4.6);
    addUndirectedEdge(graph, 11, 12, 3.0, 45.0, 0.58, 0, 0.18, 5.1);
    addUndirectedEdge(graph, 12, 13, 5.2, 62.0, 0.24, 0, 0.14, 3.8);
    addUndirectedEdge(graph, 13, 14, 3.6, 65.0, 0.35, 0, 0.24, 6.5);
    addUndirectedEdge(graph, 14, 15, 2.2, 55.0, 0.48, 0, 0.20, 5.8);
    addUndirectedEdge(graph, 15, 11, 4.1, 60.0, 0.42, 0, 0.16, 5.7);
    addUndirectedEdge(graph, 14, 16, 9.0, 78.0, 0.25, 0, 0.12, 6.2);
    addUndirectedEdge(graph, 13, 17, 8.4, 75.0, 0.24, 0, 0.18, 6.9);
    addUndirectedEdge(graph, 18, 7, 6.0, 48.0, 0.18, 0, 0.02, 4.6);
    addUndirectedEdge(graph, 18, 8, 5.4, 70.0, 0.15, 0, 0.50, 8.8);
    addUndirectedEdge(graph, 19, 18, 3.5, 42.0, 0.18, 0, 0.01, 4.5);
    addUndirectedEdge(graph, 19, 1, 3.1, 36.0, 0.62, 0, 0.12, 4.9);
    addUndirectedEdge(graph, 7, 12, 4.8, 50.0, 0.22, 0, 0.16, 3.9);
    addUndirectedEdge(graph, 8, 10, 3.3, 75.0, 0.15, 0, 0.60, 8.7);
    addUndirectedEdge(graph, 4, 14, 8.5, 95.0, 0.18, 0, 0.42, 8.9);
    addUndirectedEdge(graph, 6, 13, 10.2, 105.0, 0.08, 0, 0.90, 9.5);
    addUndirectedEdge(graph, 15, 17, 11.0, 90.0, 0.20, 1, 0.36, 8.2);

    /* Cankaya, merkez dogu ve kuzey baglantilari */
    addUndirectedEdge(graph, 18, 20, 2.2, 38.0, 0.35, 0, 0.02, 8.0);
    addUndirectedEdge(graph, 20, 21, 2.8, 42.0, 0.30, 0, 0.05, 4.7);
    addUndirectedEdge(graph, 21, 22, 1.9, 35.0, 0.55, 0, 0.08, 4.9);
    addUndirectedEdge(graph, 22, 0, 2.1, 32.0, 0.65, 0, 0.12, 5.2);
    addUndirectedEdge(graph, 22, 23, 2.0, 30.0, 0.70, 0, 0.15, 5.1);
    addUndirectedEdge(graph, 23, 24, 1.6, 32.0, 0.62, 0, 0.10, 4.6);
    addUndirectedEdge(graph, 24, 25, 2.4, 34.0, 0.58, 0, 0.09, 4.5);
    addUndirectedEdge(graph, 25, 26, 4.8, 45.0, 0.42, 0, 0.12, 5.4);
    addUndirectedEdge(graph, 26, 27, 5.0, 55.0, 0.38, 0, 0.28, 6.5);
    addUndirectedEdge(graph, 27, 1, 4.4, 60.0, 0.45, 0, 0.34, 7.2);
    addUndirectedEdge(graph, 27, 28, 3.5, 60.0, 0.48, 1, 0.30, 7.0);
    addUndirectedEdge(graph, 28, 29, 4.2, 55.0, 0.50, 0, 0.18, 6.2);
    addUndirectedEdge(graph, 29, 30, 8.0, 55.0, 0.18, 0, 0.03, 5.0);
    addUndirectedEdge(graph, 30, 17, 11.5, 90.0, 0.18, 0, 0.55, 9.4);
    addUndirectedEdge(graph, 28, 11, 3.3, 45.0, 0.55, 0, 0.14, 5.3);
    addUndirectedEdge(graph, 29, 11, 5.2, 48.0, 0.52, 0, 0.10, 5.0);
    addUndirectedEdge(graph, 30, 15, 9.0, 85.0, 0.20, 0, 0.35, 8.1);

    /* Guney bati, kampus ve Golbasi akslari */
    addUndirectedEdge(graph, 5, 31, 5.6, 65.0, 0.18, 0, 0.08, 4.8);
    addUndirectedEdge(graph, 31, 32, 3.0, 45.0, 0.25, 0, 0.04, 4.4);
    addUndirectedEdge(graph, 32, 3, 6.5, 65.0, 0.35, 0, 0.18, 6.0);
    addUndirectedEdge(graph, 31, 33, 8.5, 75.0, 0.18, 0, 0.45, 3.2);
    addUndirectedEdge(graph, 33, 34, 10.0, 70.0, 0.12, 0, 0.03, 8.0);
    addUndirectedEdge(graph, 18, 33, 9.0, 60.0, 0.20, 0, 0.55, 3.0);
    addUndirectedEdge(graph, 20, 33, 5.5, 55.0, 0.18, 0, 0.01, 9.0);
    addUndirectedEdge(graph, 18, 34, 13.0, 90.0, 0.10, 0, 0.95, 15.0);
    addUndirectedEdge(graph, 31, 34, 16.0, 95.0, 0.12, 0, 0.06, 12.0);
    addUndirectedEdge(graph, 32, 34, 14.5, 70.0, 0.14, 0, 0.04, 9.0);
    addUndirectedEdge(graph, 5, 32, 6.0, 55.0, 0.24, 0, 0.20, 3.8);
    addUndirectedEdge(graph, 6, 31, 6.2, 65.0, 0.28, 0, 0.18, 6.5);

    /* Ek alternatifler ve cevre dagilimi */
    addUndirectedEdge(graph, 1, 28, 3.8, 50.0, 0.62, 1, 0.25, 6.5);
    addUndirectedEdge(graph, 2, 23, 2.5, 30.0, 0.75, 0, 0.12, 4.7);
    addUndirectedEdge(graph, 19, 25, 3.2, 40.0, 0.50, 0, 0.08, 4.4);
    addUndirectedEdge(graph, 25, 0, 5.0, 45.0, 0.48, 0, 0.10, 5.2);
    addUndirectedEdge(graph, 26, 30, 12.0, 85.0, 0.20, 0, 0.48, 8.9);
    addUndirectedEdge(graph, 10, 28, 5.0, 60.0, 0.35, 0, 0.18, 6.1);
    addUndirectedEdge(graph, 12, 29, 7.2, 55.0, 0.38, 0, 0.22, 4.1);
    addUndirectedEdge(graph, 13, 31, 11.0, 90.0, 0.18, 0, 0.55, 3.5);
    addUndirectedEdge(graph, 16, 31, 10.5, 80.0, 0.22, 0, 0.06, 10.5);
    addUndirectedEdge(graph, 21, 34, 15.0, 85.0, 0.12, 0, 0.42, 8.7);

    /* Hedef testler icin hizli ama riskli/yakitli direkt koridorlar */
    addUndirectedEdge(graph, 1, 33, 15.0, 105.0, 0.08, 0, 0.60, 3.5);
    addUndirectedEdge(graph, 29, 32, 13.0, 100.0, 0.10, 0, 0.62, 3.2);
    addUndirectedEdge(graph, 30, 34, 18.0, 105.0, 0.08, 0, 0.03, 20.0);
    addUndirectedEdge(graph, 16, 26, 20.0, 110.0, 0.08, 0, 0.02, 18.0);
    addUndirectedEdge(graph, 17, 25, 19.0, 105.0, 0.09, 0, 0.04, 18.0);
    addUndirectedEdge(graph, 18, 14, 12.0, 100.0, 0.08, 0, 0.03, 16.0);
}


