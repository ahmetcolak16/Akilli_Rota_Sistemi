#include "indexed_heap.h"
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include <float.h>
#include <math.h>

static inline int parentIdx(int i)     { return (i - 1) / 2; }
static inline int leftChildIdx(int i)  { return 2 * i + 1;   }
static inline int rightChildIdx(int i) { return 2 * i + 2;   }

static inline void swapAt(IndexedMinHeap* heap, int i, int j) {
    if (i == j) return;
    IndexedHeapNode tmp = heap->nodes[i];
    heap->nodes[i] = heap->nodes[j];
    heap->nodes[j] = tmp;
    heap->position[heap->nodes[i].vertex] = i;
    heap->position[heap->nodes[j].vertex] = j;
}

static void siftUp(IndexedMinHeap* heap, int idx) {
    while (idx > 0) {
        int parent = parentIdx(idx);
        if (heap->nodes[parent].distance > heap->nodes[idx].distance) {
            swapAt(heap, parent, idx);
            idx = parent;
        } else {
            break;
        }
    }
}

static void siftDown(IndexedMinHeap* heap, int idx) {
    int size = heap->size;
    while (1) {
        int smallest = idx;
        if (idx <= (INT_MAX - 1) / 2) {
            int left = leftChildIdx(idx);
            if (left < size && heap->nodes[left].distance < heap->nodes[smallest].distance) {
                smallest = left;
            }
            if (idx <= (INT_MAX - 2) / 2) {
                int right = rightChildIdx(idx);
                if (right < size && heap->nodes[right].distance < heap->nodes[smallest].distance) {
                    smallest = right;
                }
            }
        }
        if (smallest != idx) {
            swapAt(heap, smallest, idx);
            idx = smallest;
        } else {
            break;
        }
    }
}

static inline int isValidPriority(double d) {
    return isfinite(d) && d >= 0.0 && d < DBL_MAX;
}

static inline int isValidVertex(const IndexedMinHeap* heap, int vertex) {
    return (heap != NULL && heap->nodes != NULL && heap->position != NULL &&
            vertex >= 0 && vertex < heap->capacity);
}

IndexedMinHeap* createIndexedMinHeap(int vertexCapacity) {
    if (vertexCapacity <= 0) {
        return NULL;
    }
    if ((size_t)vertexCapacity > SIZE_MAX / sizeof(IndexedHeapNode) ||
        (size_t)vertexCapacity > SIZE_MAX / sizeof(int)) {
        return NULL;
    }

    IndexedMinHeap* heap = (IndexedMinHeap*)malloc(sizeof(IndexedMinHeap));
    if (!heap) {
        return NULL;
    }

    heap->nodes = (IndexedHeapNode*)malloc((size_t)vertexCapacity * sizeof(IndexedHeapNode));
    if (!heap->nodes) {
        free(heap);
        return NULL;
    }

    heap->position = (int*)malloc((size_t)vertexCapacity * sizeof(int));
    if (!heap->position) {
        free(heap->nodes);
        free(heap);
        return NULL;
    }

    for (int i = 0; i < vertexCapacity; i++) {
        heap->position[i] = -1;
    }
    heap->size = 0;
    heap->capacity = vertexCapacity;
    return heap;
}

int indexedHeapContains(const IndexedMinHeap* heap, int vertex) {
    if (!isValidVertex(heap, vertex)) {
        return 0;
    }
    return heap->position[vertex] != -1;
}

int isIndexedHeapEmpty(const IndexedMinHeap* heap) {
    return (!heap || !heap->nodes || !heap->position || heap->size <= 0) ? 1 : 0;
}

int indexedHeapInsert(IndexedMinHeap* heap, int vertex, double distance) {
    if (!isValidVertex(heap, vertex) || !isValidPriority(distance)) {
        return 0;
    }
    if (heap->position[vertex] != -1 || heap->size >= heap->capacity) {
        return 0;
    }

    int idx = heap->size;
    heap->nodes[idx].vertex = vertex;
    heap->nodes[idx].distance = distance;
    heap->position[vertex] = idx;
    heap->size++;
    siftUp(heap, idx);
    return 1;
}

int indexedHeapDecreaseKey(IndexedMinHeap* heap, int vertex, double newDistance) {
    if (!isValidVertex(heap, vertex) || !isValidPriority(newDistance)) {
        return 0;
    }
    int idx = heap->position[vertex];
    if (idx < 0 || idx >= heap->size) {
        return 0;
    }
    if (newDistance >= heap->nodes[idx].distance) {
        return 0;
    }

    heap->nodes[idx].distance = newDistance;
    siftUp(heap, idx);
    return 1;
}

int indexedHeapPushOrDecrease(IndexedMinHeap* heap, int vertex, double newDistance) {
    if (!isValidVertex(heap, vertex) || !isValidPriority(newDistance)) {
        return 0;
    }
    if (heap->position[vertex] == -1) {
        return indexedHeapInsert(heap, vertex, newDistance) ? 1 : 0;
    }
    return indexedHeapDecreaseKey(heap, vertex, newDistance) ? 2 : 0;
}

IndexedHeapNode indexedHeapPeekMin(const IndexedMinHeap* heap) {
    IndexedHeapNode empty = {-1, DBL_MAX};
    if (isIndexedHeapEmpty(heap)) {
        return empty;
    }
    return heap->nodes[0];
}

IndexedHeapNode indexedHeapExtractMin(IndexedMinHeap* heap) {
    IndexedHeapNode empty = {-1, DBL_MAX};
    if (isIndexedHeapEmpty(heap)) {
        return empty;
    }

    IndexedHeapNode minNode = heap->nodes[0];
    heap->position[minNode.vertex] = -1;
    heap->size--;

    if (heap->size > 0) {
        heap->nodes[0] = heap->nodes[heap->size];
        heap->position[heap->nodes[0].vertex] = 0;
        siftDown(heap, 0);
    }

    return minNode;
}

int indexedHeapValidateInvariants(const IndexedMinHeap* heap) {
    if (!heap || heap->capacity <= 0 || !heap->nodes || !heap->position) {
        return 0;
    }
    if (heap->size < 0 || heap->size > heap->capacity) {
        return 0;
    }

    int inHeapCount = 0;
    for (int v = 0; v < heap->capacity; v++) {
        int pos = heap->position[v];
        if (pos != -1) {
            if (pos < 0 || pos >= heap->size) return 0;
            if (heap->nodes[pos].vertex != v) return 0;
            inHeapCount++;
        }
    }
    if (inHeapCount != heap->size) {
        return 0;
    }

    for (int i = 0; i < heap->size; i++) {
        int v = heap->nodes[i].vertex;
        if (v < 0 || v >= heap->capacity) return 0;
        if (heap->position[v] != i) return 0;
        if (!isValidPriority(heap->nodes[i].distance)) return 0;
        if (i > 0 && heap->nodes[parentIdx(i)].distance > heap->nodes[i].distance) {
            return 0;
        }
    }
    return 1;
}

void freeIndexedMinHeap(IndexedMinHeap* heap) {
    if (!heap) return;
    free(heap->nodes);
    free(heap->position);
    free(heap);
}
