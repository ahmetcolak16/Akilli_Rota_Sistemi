#include "route_workspace.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>

static int checkMulOverflow(size_t a, size_t b) {
    return (b != 0 && a > SIZE_MAX / b);
}

RouteWorkspace* createRouteWorkspace(int vertexCapacity) {
    if (vertexCapacity <= 0) return NULL;
    if (checkMulOverflow((size_t)vertexCapacity, sizeof(double)) ||
        checkMulOverflow((size_t)vertexCapacity, sizeof(int)) ||
        checkMulOverflow((size_t)vertexCapacity, sizeof(uint32_t))) {
        return NULL;
    }

    size_t v = (size_t)vertexCapacity;
    RouteWorkspace* ws = (RouteWorkspace*)calloc(1, sizeof(RouteWorkspace));
    if (!ws) return NULL;

    ws->capacity = vertexCapacity;
    ws->currentStamp = 0;

    ws->distF     = (double*)malloc(v * sizeof(double));
    ws->distB     = (double*)malloc(v * sizeof(double));
    ws->prevF     = (int*)malloc(v * sizeof(int));
    ws->prevB     = (int*)malloc(v * sizeof(int));
    ws->prevEdgeF = (int*)malloc(v * sizeof(int));
    ws->prevEdgeB = (int*)malloc(v * sizeof(int));

    ws->seenF     = (uint32_t*)calloc(v, sizeof(uint32_t));
    ws->seenB     = (uint32_t*)calloc(v, sizeof(uint32_t));
    ws->settledF  = (uint32_t*)calloc(v, sizeof(uint32_t));
    ws->settledB  = (uint32_t*)calloc(v, sizeof(uint32_t));

    ws->pathBuf   = (int*)malloc(v * sizeof(int));
    ws->pathBufB  = (int*)malloc(v * sizeof(int));
    ws->touchedF  = (int*)malloc(v * sizeof(int));
    ws->touchedB  = (int*)malloc(v * sizeof(int));

    int lazyCap = (vertexCapacity <= INT_MAX / 2) ? (vertexCapacity * 2) : vertexCapacity;
    ws->lazyHeap = createMinHeap(lazyCap);
    ws->idxHeapF = createIndexedMinHeap(vertexCapacity);
    ws->idxHeapB = createIndexedMinHeap(vertexCapacity);

    if (!ws->distF || !ws->distB || !ws->prevF || !ws->prevB ||
        !ws->prevEdgeF || !ws->prevEdgeB || !ws->seenF || !ws->seenB ||
        !ws->settledF || !ws->settledB || !ws->pathBuf || !ws->pathBufB ||
        !ws->touchedF || !ws->touchedB || !ws->lazyHeap ||
        !ws->idxHeapF || !ws->idxHeapB) {
        freeRouteWorkspace(ws);
        return NULL;
    }

    return ws;
}

int ensureRouteWorkspaceCapacity(RouteWorkspace* ws, int requiredVertices) {
    if (!ws || requiredVertices <= 0) return 0;
    if (requiredVertices <= ws->capacity) return 1;

    /* Yeni alan tamamen ayrilmadan eski ws alanlari degistirilmez. */
    RouteWorkspace* fresh = createRouteWorkspace(requiredVertices);
    if (!fresh) return 0;

    free(ws->distF); free(ws->distB);
    free(ws->prevF); free(ws->prevB);
    free(ws->prevEdgeF); free(ws->prevEdgeB);
    free(ws->seenF); free(ws->seenB);
    free(ws->settledF); free(ws->settledB);
    free(ws->pathBuf); free(ws->pathBufB);
    free(ws->touchedF); free(ws->touchedB);
    freeHeap(ws->lazyHeap);
    freeIndexedMinHeap(ws->idxHeapF);
    freeIndexedMinHeap(ws->idxHeapB);

    *ws = *fresh;
    free(fresh);
    return 1;
}

uint32_t nextWorkspaceStamp(RouteWorkspace* ws) {
    ws->currentStamp++;
    if (ws->currentStamp == 0) {
        /* 32-bit tasma korumasi (2^32 sorguda bir kez) */
        size_t v = (size_t)ws->capacity;
        memset(ws->seenF, 0, v * sizeof(uint32_t));
        memset(ws->seenB, 0, v * sizeof(uint32_t));
        memset(ws->settledF, 0, v * sizeof(uint32_t));
        memset(ws->settledB, 0, v * sizeof(uint32_t));
        ws->currentStamp = 1;
    }
    return ws->currentStamp;
}

void freeRouteWorkspace(RouteWorkspace* ws) {
    if (!ws) return;
    free(ws->distF); free(ws->distB);
    free(ws->prevF); free(ws->prevB);
    free(ws->prevEdgeF); free(ws->prevEdgeB);
    free(ws->seenF); free(ws->seenB);
    free(ws->settledF); free(ws->settledB);
    free(ws->pathBuf); free(ws->pathBufB);
    free(ws->touchedF); free(ws->touchedB);
    freeHeap(ws->lazyHeap);
    freeIndexedMinHeap(ws->idxHeapF);
    freeIndexedMinHeap(ws->idxHeapB);
    free(ws);
}
