#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include <float.h>
#include <math.h>
#include "heap.h"

/* Indeks hesaplamalari */
static inline int parentIdx(int i)     { return (i - 1) / 2; }
static inline int leftChildIdx(int i)  { return 2 * i + 1;   }
static inline int rightChildIdx(int i) { return 2 * i + 2;   }

/* Iki HeapNode'u yer degistir */
static void swapNodes(HeapNode* a, HeapNode* b) {
    HeapNode temp = *a;
    *a = *b;
    *b = temp;
}

/* Ekleme sonrasi heap duzenleme */
static void heapifyUp(MinHeap* heap, int index) {
    while (index > 0) {
        int parent = parentIdx(index);
        if (heap->nodes[parent].distance > heap->nodes[index].distance) {
            swapNodes(&heap->nodes[parent], &heap->nodes[index]);
            index = parent;
        } else {
            break;
        }
    }
}

/* Cikarma sonrasi iteratif heap duzenleme */
static void heapifyDown(MinHeap* heap, int index) {
    int size = heap->size;
    while (1) {
        int smallest = index;
        if (index <= (INT_MAX - 1) / 2) {
            int left = leftChildIdx(index);
            if (left < size &&
                heap->nodes[left].distance < heap->nodes[smallest].distance) {
                smallest = left;
            }
            if (index <= (INT_MAX - 2) / 2) {
                int right = rightChildIdx(index);
                if (right < size &&
                    heap->nodes[right].distance < heap->nodes[smallest].distance) {
                    smallest = right;
                }
            }
        }
        if (smallest != index) {
            swapNodes(&heap->nodes[smallest], &heap->nodes[index]);
            index = smallest;
        } else {
            break;
        }
    }
}

/* Disa acik heap fonksiyonlari */

MinHeap* createMinHeap(int capacity) {
    if (capacity <= 0) {
        fprintf(stderr, "Gecersiz heap kapasitesi: %d\n", capacity);
        return NULL;
    }

    if ((size_t)capacity > SIZE_MAX / sizeof(HeapNode)) {
        fprintf(stderr, "Heap kapasitesi boyut tasma riski tasiyor...\n");
        return NULL;
    }

    MinHeap* heap = (MinHeap*)malloc(sizeof(MinHeap));
    if (!heap) {
        fprintf(stderr, "MinHeap icin bellek ayrilamadi...\n");
        return NULL;
    }

    heap->nodes = (HeapNode*)malloc((size_t)capacity * sizeof(HeapNode));
    if (!heap->nodes) {
        fprintf(stderr, "Heap dugum dizisi icin bellek ayrilamadi...\n");
        free(heap);
        return NULL;
    }

    heap->size     = 0;
    heap->capacity = capacity;
    return heap;
}

int insertHeap(MinHeap* heap, int vertex, double distance) {
    if (!heap || !heap->nodes || heap->capacity <= 0 || vertex < 0) {
        fprintf(stderr, "Gecersiz heap ekleme parametresi...\n");
        return 0;
    }

    if (!isfinite(distance) || distance < 0.0 || distance >= DBL_MAX) {
        fprintf(stderr, "Heap'e gecersiz oncelik degeri eklenemez...\n");
        return 0;
    }

    if (heap->size >= heap->capacity) {
        if (heap->capacity > INT_MAX / 2) {
            fprintf(stderr, "Heap kapasitesi maksimum int sinirina ulasti...\n");
            return 0;
        }
        int newCapacity = heap->capacity * 2;
        if ((size_t)newCapacity > SIZE_MAX / sizeof(HeapNode)) {
            fprintf(stderr, "Heap kapasitesi boyut tasma riski tasiyor...\n");
            return 0;
        }
        HeapNode* newNodes = (HeapNode*)realloc(
            heap->nodes, (size_t)newCapacity * sizeof(HeapNode));
        if (!newNodes) {
            fprintf(stderr, "Heap kapasitesi genisletilemedi...\n");
            return 0;
        }
        heap->nodes    = newNodes;
        heap->capacity = newCapacity;
    }

    int insertPos = heap->size;
    heap->nodes[insertPos].vertex   = vertex;
    heap->nodes[insertPos].distance = distance;
    heap->size++;
    heapifyUp(heap, insertPos);
    return 1;
}

HeapNode extractMin(MinHeap* heap) {
    HeapNode empty = {-1, DBL_MAX};

    if (!heap || !heap->nodes || heap->size <= 0) {
        fprintf(stderr, "Bos heap'ten cikarma yapildi!!\n");
        return empty;
    }

    HeapNode minNode = heap->nodes[0];

    heap->size--;
    if (heap->size > 0) {
        heap->nodes[0] = heap->nodes[heap->size];
        heapifyDown(heap, 0);
    }

    return minNode;
}

int isHeapEmpty(MinHeap* heap) {
    return (!heap || !heap->nodes || heap->size <= 0) ? 1 : 0;
}

void freeHeap(MinHeap* heap) {
    if (!heap) return;
    free(heap->nodes);
    free(heap);
}
