
#include <stdio.h>
#include <stdlib.h>
#include "heap.h"

/* Indeks hesaplamalari */
static inline int parentIdx(int i)    { return (i - 1) / 2; }
static inline int leftChildIdx(int i) { return 2 * i + 1;   }
static inline int rightChildIdx(int i){ return 2 * i + 2;   }

/* iki HeapNode'u yer degistir */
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

/* Cikarma sonrasi heap duzenleme */
static void heapifyDown(MinHeap* heap, int index) {
    int smallest = index;
    int left  = leftChildIdx(index);
    int right = rightChildIdx(index);

    if (left < heap->size &&
        heap->nodes[left].distance < heap->nodes[smallest].distance) {
        smallest = left;
    }
    if (right < heap->size &&
        heap->nodes[right].distance < heap->nodes[smallest].distance) {
        smallest = right;
    }
    if (smallest != index) {
        swapNodes(&heap->nodes[smallest], &heap->nodes[index]);
        heapifyDown(heap, smallest);
    }
}

/* Disa acik heap fonksiyonlari */

MinHeap* createMinHeap(int capacity) {
    if (capacity <= 0) {
        fprintf(stderr, "Gecersiz heap kapasitesi...\n");
        return NULL;
    }

    MinHeap* heap = (MinHeap*)malloc(sizeof(MinHeap));
    if (!heap) {
        fprintf(stderr, "MinHeap icin bellek ayrilamadi...\n");
        return NULL;
    }

    heap->nodes = (HeapNode*)malloc(capacity * sizeof(HeapNode));
    if (!heap->nodes) {
        fprintf(stderr, "Heap dugum dizisi icin bellek ayrilamadi...\n");
        free(heap);
        return NULL;
    }

    heap->size     = 0;
    heap->capacity = capacity;
    return heap;
}

void insertHeap(MinHeap* heap, int vertex, double distance) {
    if (!heap) {
        fprintf(stderr, "NULL heap'e ekleme yapilamaz...\n");
        return;
    }
    if (heap->size >= heap->capacity) {
        /* Kapasiteyi iki katina cikar */
        int newCapacity = heap->capacity * 2;
        HeapNode* newNodes = (HeapNode*)realloc(
            heap->nodes, newCapacity * sizeof(HeapNode));
        if (!newNodes) {
            fprintf(stderr, "Heap kapasitesi genisletilemedi...\n");
            return;
        }
        heap->nodes    = newNodes;
        heap->capacity = newCapacity;
    }

    heap->nodes[heap->size].vertex   = vertex;
    heap->nodes[heap->size].distance = distance;
    heapifyUp(heap, heap->size);
    heap->size++;
}

HeapNode extractMin(MinHeap* heap) {
    HeapNode empty = {-1, 0.0};

    if (!heap || heap->size == 0) {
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
    return (!heap || heap->size == 0) ? 1 : 0;
}

void freeHeap(MinHeap* heap) {
    if (!heap) return;
    free(heap->nodes);
    free(heap);
}
