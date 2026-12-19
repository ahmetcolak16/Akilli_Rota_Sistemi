#ifndef INDEXED_HEAP_H
#define INDEXED_HEAP_H

typedef struct IndexedHeapNode {
    int vertex;      // Dugum indeksi (0 .. capacity-1)
    double distance; // Dugumun guncel en kucuk maliyet tahmini
} IndexedHeapNode;

/*
 * Decrease-key destekli indeksli Min-Heap.
 * Her dugum heap icinde en fazla bir kez bulunabilir.
 * position[v]: v dugumunun nodes[] icindeki indeksi, heap'te degilse -1.
 */
typedef struct IndexedMinHeap {
    IndexedHeapNode* nodes; // Heap elemanlari
    int* position;          // Dugum -> heap indeksi haritasi (O(1) arama)
    int size;               // Mevcut aktif eleman sayisi
    int capacity;           // Maksimum dugum sayisi (V)
} IndexedMinHeap;

// Belirtilen dugum kapasitesinde indeksli Min-Heap olusturur. Hata durumunda NULL doner.
IndexedMinHeap* createIndexedMinHeap(int vertexCapacity);

// Dugumun heap icinde olup olmadigini O(1) zamanda kontrol eder.
int indexedHeapContains(const IndexedMinHeap* heap, int vertex);

// Heap'in bos olup olmadigini kontrol eder.
int isIndexedHeapEmpty(const IndexedMinHeap* heap);

// Heap'e yeni dugum ekler; dugum zaten varsa basarisiz (0) doner.
// Gecerli eklemede 1, gecersiz girdi/kapasite durumunda 0 doner.
int indexedHeapInsert(IndexedMinHeap* heap, int vertex, double distance);

// Heap'teki mevcut bir dugumun maliyetini dusurur (decrease-key).
// Dugum yoksa veya yeni deger eskisinden buyuk/gecersizse 0 doner.
int indexedHeapDecreaseKey(IndexedMinHeap* heap, int vertex, double newDistance);

// Dugum heap'te degilse ekler, varsa ve newDistance daha kucukse decrease-key yapar.
// Donus: 1 = insert yapildi, 2 = decrease-key yapildi, 0 = hata veya degisiklik yok.
int indexedHeapPushOrDecrease(IndexedMinHeap* heap, int vertex, double newDistance);

// Minimum elemani cikarmadan O(1) zamanda goruntuler. Bos heap'te {-1, DBL_MAX} doner.
IndexedHeapNode indexedHeapPeekMin(const IndexedMinHeap* heap);

// Minimum elemani heap'ten O(log V) zamanda cikarir. Bos heap'te {-1, DBL_MAX} doner.
IndexedHeapNode indexedHeapExtractMin(IndexedMinHeap* heap);

// Heap invariant'larini dogrular (test ve hata ayiklama icin; 1: gecerli, 0: bozuk).
int indexedHeapValidateInvariants(const IndexedMinHeap* heap);

// Heap icin ayrilan tum bellegi guvenle serbest birakir.
void freeIndexedMinHeap(IndexedMinHeap* heap);

#endif
