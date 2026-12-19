#include <stdio.h>
#include "graph.h"
#include "data.h"
#include "dijkstra_indexed.h"

int main(void) {
    Graph* g = createGraph(35);
    loadSampleMap(g);
    const char* modeNames[3] = {"FASTEST", "ECONOMICAL", "SAFEST"};
    RouteMode modes[3] = {FASTEST, ECONOMICAL, SAFEST};

    FILE* f = fopen("build/c_ankara_ref.json", "w");
    if (!f) return 1;
    fprintf(f, "[\n");
    int first = 1;
    for (int mi = 0; mi < 3; mi++) {
        for (int s = 0; s < 35; s++) {
            for (int t = 0; t < 35; t++) {
                DijkstraResult r = dijkstraIndexed(g, s, t, modes[mi]);
                if (!first) fprintf(f, ",\n");
                first = 0;
                fprintf(f, "  {\"m\":\"%s\",\"s\":%d,\"t\":%d,\"ok\":%d,\"c\":%.12f,\"d\":%.12f,\"tm\":%.12f,\"fl\":%.12f}",
                        modeNames[mi], s, t, r.status == ROUTE_OK ? 1 : 0,
                        r.totalCost, r.totalDistance, r.estimatedTime, r.totalFuel);
                freeResult(&r);
            }
        }
    }
    fprintf(f, "\n]\n");
    fclose(f);
    freeGraph(g);
    printf("Exported 3675 C reference rows to build/c_ankara_ref.json\n");
    return 0;
}
