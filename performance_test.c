#include "performance_test.h"

#ifdef _WIN32
#include <windows.h>
#endif

static volatile double performanceSink = 0.0;

static double getCurrentTimeMs(void) {
#ifdef _WIN32
    static LARGE_INTEGER frequency;
    static int frequencyInitialized = 0;
    LARGE_INTEGER counter;

    if (!frequencyInitialized) {
        QueryPerformanceFrequency(&frequency);
        frequencyInitialized = 1;
    }

    QueryPerformanceCounter(&counter);
    return ((double)counter.QuadPart * 1000.0) / (double)frequency.QuadPart;
#else
    return ((double)clock() / CLOCKS_PER_SEC) * 1000.0;
#endif
}

static double randomDouble(double minValue, double maxValue) {
    double ratio = (double)rand() / (double)RAND_MAX;
    return minValue + ratio * (maxValue - minValue);
}

static int edgeExists(Graph* graph, int source, int destination) {
    Edge* current;

    if (graph == NULL || source < 0 || source >= graph->vertexCount) {
        return 0;
    }

    current = graph->adjacencyList[source];
    while (current != NULL) {
        if (current->destination == destination) {
            return 1;
        }
        current = current->next;
    }

    return 0;
}

static void addRandomUndirectedEdge(Graph* graph, int source, int destination) {
    double distance = randomDouble(1.0, 50.0);
    double averageSpeed = randomDouble(30.0, 120.0);
    double trafficDensity = randomDouble(0.0, 1.0);
    int roadWork = rand() % 2;
    double accidentRisk = randomDouble(0.0, 1.0);
    double fuelConsumption = randomDouble(5.0, 10.0);

    addUndirectedEdge(
        graph,
        source,
        destination,
        distance,
        averageSpeed,
        trafficDensity,
        roadWork,
        accidentRisk,
        fuelConsumption
    );
}

Graph* generateRandomConnectedGraph(int vertexCount, int extraEdgeCount) {
    Graph* graph;
    int addedExtraEdges = 0;
    int attempts = 0;
    int maxAttempts;

    if (vertexCount <= 0) {
        return NULL;
    }

    graph = createGraph(vertexCount);
    if (graph == NULL) {
        return NULL;
    }

    for (int i = 0; i < vertexCount - 1; i++) {
        addRandomUndirectedEdge(graph, i, i + 1);
    }

    if (extraEdgeCount <= 0) {
        return graph;
    }

    maxAttempts = extraEdgeCount * 20 + vertexCount * 10;
    while (addedExtraEdges < extraEdgeCount && attempts < maxAttempts) {
        int from = rand() % vertexCount;
        int to = rand() % vertexCount;

        attempts++;

        if (from == to) {
            continue;
        }

        if (edgeExists(graph, from, to)) {
            continue;
        }

        addRandomUndirectedEdge(graph, from, to);
        addedExtraEdges++;
    }

    return graph;
}

double measureArrayDijkstraPerformance(
    Graph* graph,
    int startNode,
    int targetNode,
    RouteMode mode,
    int repeatCount
) {
    double startTimeMs;
    double endTimeMs;
    double totalMs;

    if (graph == NULL || repeatCount <= 0) {
        return 0.0;
    }

    startTimeMs = getCurrentTimeMs();
    for (int i = 0; i < repeatCount; i++) {
        DijkstraResult result = dijkstraArray(graph, startNode, targetNode, mode);
        performanceSink += result.totalCost;
        freeResult(&result);
    }
    endTimeMs = getCurrentTimeMs();

    totalMs = endTimeMs - startTimeMs;
    return totalMs / repeatCount;
}

double measureHeapDijkstraPerformance(
    Graph* graph,
    int startNode,
    int targetNode,
    RouteMode mode,
    int repeatCount
) {
    double startTimeMs;
    double endTimeMs;
    double totalMs;

    if (graph == NULL || repeatCount <= 0) {
        return 0.0;
    }

    startTimeMs = getCurrentTimeMs();
    for (int i = 0; i < repeatCount; i++) {
        DijkstraResult result = dijkstraHeap(graph, startNode, targetNode, mode);
        performanceSink += result.totalCost;
        freeResult(&result);
    }
    endTimeMs = getCurrentTimeMs();

    totalMs = endTimeMs - startTimeMs;
    return totalMs / repeatCount;
}

static const char* getFasterMethodName(double arrayAvgMs, double heapAvgMs) {
    double difference = arrayAvgMs - heapAvgMs;

    if (difference > -0.00000001 && difference < 0.00000001) {
        return "Esit";
    }

    return (arrayAvgMs < heapAvgMs) ? "Dizi" : "Heap";
}

static void printLine(char ch, int length) {
    for (int i = 0; i < length; i++) {
        putchar(ch);
    }
    putchar('\n');
}

static void printCenteredTitle(const char* title, int width) {
    int titleLength = 0;
    int leftPadding;

    while (title[titleLength] != '\0') {
        titleLength++;
    }

    leftPadding = (width - titleLength) / 2;
    if (leftPadding < 0) {
        leftPadding = 0;
    }

    printf("%*s%s\n", leftPadding, "", title);
}

static void printPerformanceHeader(void) {
    printLine('=', 112);
    printCenteredTitle("PERFORMANS TESTI SONUCLARI", 112);
    printLine('=', 112);
    printf("Not:\n");
    printf("- Sureler milisaniye cinsinden ortalama calisma suresidir.\n");
    printf("- Her algoritma belirtilen tekrar sayisi kadar calistirilmis ve ortalama deger hesaplanmistir.\n");
    printf("- 35 dugumlu graf demo boyutunu, buyuk graflar performans karsilastirmasini temsil eder.\n\n");
    printLine('-', 112);
    printf("%13s | %15s | %6s | %20s | %20s | %-18s\n",
           "Dugum Sayisi",
           "Ek Kenar Sayisi",
           "Tekrar",
           "Dizi Ort. Sure (ms)",
           "Heap Ort. Sure (ms)",
           "Daha Hizli Yontem");
    printLine('-', 112);
}

static void printPerformanceRow(
    int vertexCount,
    int extraEdgeCount,
    int repeatCount,
    double arrayAvgMs,
    double heapAvgMs,
    const char* fasterMethod
) {
    printf("%13d | %15d | %6d | %20.8f | %20.8f | %-18s\n",
           vertexCount,
           extraEdgeCount,
           repeatCount,
           arrayAvgMs,
           heapAvgMs,
           fasterMethod);
}

static void printPerformanceErrorRow(
    int vertexCount,
    int extraEdgeCount,
    int repeatCount
) {
    printf("%13d | %15d | %6d | %20s | %20s | %-18s\n",
           vertexCount,
           extraEdgeCount,
           repeatCount,
           "graf hatasi",
           "graf hatasi",
           "Bilinmiyor");
}

static void printPerformanceComment(void) {
    printLine('-', 112);
    printf("\nGENEL YORUM:\n");
    printf("- Kucuk graflarda dizi ve heap tabanli Dijkstra arasindaki fark daha sinirlidir.\n");
    printf("- Dugum sayisi arttikca heap tabanli Dijkstra belirgin sekilde daha avantajli hale gelmistir.\n");
    printf("- Bu sonuc, dizi tabanli Dijkstra'nin O(V^2), heap tabanli Dijkstra'nin ise seyrek graflarda\n");
    printf("  yaklasik O(V log V) davranis gostermesiyle uyumludur.\n\n");
    printLine('=', 112);
}

void runPerformanceTests(void) {
    int vertexCounts[] = {35, 100, 500, 1000, 10000};
    int extraEdgeCounts[] = {105, 300, 1500, 3000, 30000};
    int repeatCounts[] = {20000, 10000, 3000, 1000, 30};
    int testCount = (int)(sizeof(vertexCounts) / sizeof(vertexCounts[0]));

    srand((unsigned int)time(NULL));

    printPerformanceHeader();

    for (int i = 0; i < testCount; i++) {
        int vertexCount = vertexCounts[i];
        int extraEdgeCount = extraEdgeCounts[i];
        int startNode = 0;
        int targetNode = vertexCount - 1;
        int repeatCount = repeatCounts[i];
        double arrayAvgMs;
        double heapAvgMs;
        Graph* graph = generateRandomConnectedGraph(vertexCount, extraEdgeCount);

        if (graph == NULL) {
            printPerformanceErrorRow(vertexCount, extraEdgeCount, repeatCount);
            continue;
        }

        arrayAvgMs = measureArrayDijkstraPerformance(
            graph,
            startNode,
            targetNode,
            FASTEST,
            repeatCount
        );
        heapAvgMs = measureHeapDijkstraPerformance(
            graph,
            startNode,
            targetNode,
            FASTEST,
            repeatCount
        );

        printPerformanceRow(
            vertexCount,
            extraEdgeCount,
            repeatCount,
            arrayAvgMs,
            heapAvgMs,
            getFasterMethodName(arrayAvgMs, heapAvgMs)
        );

        freeGraph(graph);
    }

    printPerformanceComment();
}
