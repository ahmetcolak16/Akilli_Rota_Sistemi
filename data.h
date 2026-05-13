#ifndef DATA_H
#define DATA_H

#include "graph.h"

// Ornek harita verilerini grafa yukler.
void loadSampleMap(Graph* graph);

// Dugum numarasina karsilik gelen konum adini dondurur.
const char* getLocationName(int vertex);

#endif
