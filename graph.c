#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include "graph.h"

static int isValidVertex(const Graph* graph, int v) {
    return (graph != NULL &&
            graph->vertexCount > 0 &&
            graph->adjacencyList != NULL &&
            v >= 0 &&
            v < graph->vertexCount);
}

int validateEdgeParams(
    double distance,
    double averageSpeed,
    double trafficDensity,
    int roadWork,
    double accidentRisk,
    double fuelConsumption
) {
    if (!isfinite(distance) || distance < 0.0) return 0;
    if (!isfinite(averageSpeed) || averageSpeed <= 0.0) return 0;
    if (!isfinite(trafficDensity) || trafficDensity < 0.0 || trafficDensity > 1.0) return 0;
    if (roadWork != 0 && roadWork != 1) return 0;
    if (!isfinite(accidentRisk) || accidentRisk < 0.0 || accidentRisk > 1.0) return 0;
    if (!isfinite(fuelConsumption) || fuelConsumption < 0.0) return 0;
    return 1;
}

static Edge* allocateEdge(
    int destination,
    double distance,
    double averageSpeed,
    double trafficDensity,
    int roadWork,
    double accidentRisk,
    double fuelConsumption
) {
    Edge* newEdge = (Edge*)malloc(sizeof(Edge));
    if (!newEdge) {
        fprintf(stderr, "Kenar icin bellek ayrilamadi...\n");
        return NULL;
    }

    newEdge->destination     = destination;
    newEdge->distance        = distance;
    newEdge->averageSpeed    = averageSpeed;
    newEdge->trafficDensity  = trafficDensity;
    newEdge->roadWork        = roadWork;
    newEdge->accidentRisk    = accidentRisk;
    newEdge->fuelConsumption = fuelConsumption;
    newEdge->next            = NULL;
    return newEdge;
}

Graph* createGraph(int vertexCount) {
    if (vertexCount <= 0) {
        fprintf(stderr, "Gecersiz dugum sayisi: %d\n", vertexCount);
        return NULL;
    }

    if ((size_t)vertexCount > SIZE_MAX / sizeof(Edge*)) {
        fprintf(stderr, "Komsuluk listesi boyutu tasma riski tasiyor...\n");
        return NULL;
    }

    Graph* graph = (Graph*)malloc(sizeof(Graph));
    if (!graph) {
        fprintf(stderr, "Graf icin bellek ayrilamadi...\n");
        return NULL;
    }

    graph->vertexCount = vertexCount;
    graph->version = 1ULL;
    graph->adjacencyList = (Edge**)calloc((size_t)vertexCount, sizeof(Edge*));
    if (!graph->adjacencyList) {
        fprintf(stderr, "Komsuluk listesi icin bellek ayrilamadi...\n");
        free(graph);
        return NULL;
    }

    return graph;
}

int addEdge(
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
    if (!isValidVertex(graph, source) || !isValidVertex(graph, destination)) {
        fprintf(stderr, "Gecersiz kenar uclari (%d -> %d).\n", source, destination);
        return 0;
    }

    if (!validateEdgeParams(distance, averageSpeed, trafficDensity,
                            roadWork, accidentRisk, fuelConsumption)) {
        fprintf(stderr, "Gecersiz kenar parametresi (%d -> %d).\n", source, destination);
        return 0;
    }

    Edge* newEdge = allocateEdge(
        destination, distance, averageSpeed, trafficDensity,
        roadWork, accidentRisk, fuelConsumption
    );
    if (!newEdge) {
        return 0;
    }

    newEdge->next = graph->adjacencyList[source];
    graph->adjacencyList[source] = newEdge;
    graph->version++;
    return 1;
}

int addUndirectedEdge(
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
    if (!isValidVertex(graph, source) || !isValidVertex(graph, destination)) {
        fprintf(stderr, "Gecersiz yonsuz kenar uclari (%d <-> %d).\n", source, destination);
        return 0;
    }

    if (!validateEdgeParams(distance, averageSpeed, trafficDensity,
                            roadWork, accidentRisk, fuelConsumption)) {
        fprintf(stderr, "Gecersiz yonsuz kenar parametresi (%d <-> %d).\n", source, destination);
        return 0;
    }

    /* Atomik ekleme: her iki kenar da ayrilmadan hicbiri listeye baglanmaz. */
    Edge* forwardEdge = allocateEdge(
        destination, distance, averageSpeed, trafficDensity,
        roadWork, accidentRisk, fuelConsumption
    );
    if (!forwardEdge) {
        return 0;
    }

    Edge* reverseEdge = allocateEdge(
        source, distance, averageSpeed, trafficDensity,
        roadWork, accidentRisk, fuelConsumption
    );
    if (!reverseEdge) {
        free(forwardEdge);
        return 0;
    }

    forwardEdge->next = graph->adjacencyList[source];
    graph->adjacencyList[source] = forwardEdge;

    reverseEdge->next = graph->adjacencyList[destination];
    graph->adjacencyList[destination] = reverseEdge;

    graph->version++;
    return 1;
}

void printGraph(Graph* graph) {
    if (!graph || graph->vertexCount <= 0 || !graph->adjacencyList) {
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

    if (graph->adjacencyList && graph->vertexCount > 0) {
        for (int i = 0; i < graph->vertexCount; i++) {
            Edge* current = graph->adjacencyList[i];
            while (current) {
                Edge* temp = current;
                current = current->next;
                free(temp);
            }
        }
    }

    free(graph->adjacencyList);
    free(graph);
}
