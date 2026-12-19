#ifndef HEAP_H
#define HEAP_H

typedef struct HeapNode {
    int vertex;      // Dugum numarasi
    double distance; // Dugumun mevcut en dusuk maliyet degeri
} HeapNode;

typedef struct MinHeap {
    HeapNode* nodes; // Heap dugumlerini tutan dizi
    int size;        // Heap icindeki mevcut eleman sayisi
    int capacity;    // Heap kapasitesi
} MinHeap;

// Belirtilen kapasitede Min-Heap olusturur. Hata durumunda NULL doner.
MinHeap* createMinHeap(int capacity);

// Heap'e yeni dugum-maliyet kaydi ekler. Basariliysa 1, hata durumunda 0 doner.
// realloc basarisiz olursa mevcut heap icerigi korunur.
int insertHeap(MinHeap* heap, int vertex, double distance);

// En dusuk maliyetli dugumu heap'ten cikarir.
// Bos veya NULL heap icin vertex = -1 ve distance = DBL_MAX doner.
HeapNode extractMin(MinHeap* heap);

// Heap'in bos olup olmadigini kontrol eder.
int isHeapEmpty(MinHeap* heap);

// Heap icin ayrilan bellegi temizler.
void freeHeap(MinHeap* heap);

#endif
