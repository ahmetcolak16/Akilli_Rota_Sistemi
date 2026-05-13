
#include <stdio.h>
#include <stdlib.h>
#include "graph.h"

Graph* createGraph(int vertexCount) {
    Graph* graph = (Graph*)malloc(sizeof(Graph));
    if (!graph) {
        fprintf(stderr, "Graf icin bellek ayrilamadi...\n");
        return NULL;
    }

    graph->vertexCount = vertexCount;
    graph->adjacencyList = (Edge**)malloc(vertexCount * sizeof(Edge*));
    if (!graph->adjacencyList) {
        fprintf(stderr, "Komsuluk listesi icin bellek ayrilamadi...\n");
        free(graph);
        return NULL;
    }

    for (int i = 0; i < vertexCount; i++) {
        graph->adjacencyList[i] = NULL;
    }

    return graph;
}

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
) {
    if (!graph || source < 0 || source >= graph->vertexCount ||
        destination < 0 || destination >= graph->vertexCount) {
        fprintf(stderr, "Gecersiz kenar parametresi...\n");
        return;
    }

    Edge* newEdge = (Edge*)malloc(sizeof(Edge));
    if (!newEdge) {
        fprintf(stderr, "Kenar icin bellek ayrilamadi...\n");
        return;
    }

    newEdge->destination    = destination;
    newEdge->distance       = distance;
    newEdge->averageSpeed   = averageSpeed;
    newEdge->trafficDensity = trafficDensity;
    newEdge->roadWork       = roadWork;
    newEdge->accidentRisk   = accidentRisk;
    newEdge->fuelConsumption = fuelConsumption;
    newEdge->next           = NULL;

    newEdge->next = graph->adjacencyList[source];
    graph->adjacencyList[source] = newEdge;
}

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
) {
    addEdge(graph, source, destination,
            distance, averageSpeed, trafficDensity,
            roadWork, accidentRisk, fuelConsumption);

    addEdge(graph, destination, source,
            distance, averageSpeed, trafficDensity,
            roadWork, accidentRisk, fuelConsumption);
}

void printGraph(Graph* graph) {
    if (!graph) {
        printf("Graf bos.\n");
        return;
    }

    printf("GRAF KOMSULUK LISTESI\n");
    for (int i = 0; i < graph->vertexCount; i++) {
        printf("Dugum %d -> ", i);
        Edge* current = graph->adjacencyList[i];
        if (!current) {
            printf("(bos)");
        }
        while (current) {
            printf("[Hedef:%d | Mesafe:%.2f km | Hiz:%.1f km/h | "
                   "Trafik:%.2f | Yol Calismasi:%s | "
                   "Kaza Riski:%.2f | Yakit:%.2f L]",
                   current->destination,
                   current->distance,
                   current->averageSpeed,
                   current->trafficDensity,
                   current->roadWork ? "VAR" : "YOK",
                   current->accidentRisk,
                   current->fuelConsumption);
            if (current->next) printf(" -> ");
            current = current->next;
        }
        printf("\n");
    }
}

void freeGraph(Graph* graph) {
    if (!graph) return;

    for (int i = 0; i < graph->vertexCount; i++) {
        Edge* current = graph->adjacencyList[i];
        while (current) {
            Edge* temp = current;
            current = current->next;
            free(temp);
        }
    }

    free(graph->adjacencyList);
    free(graph);
}
