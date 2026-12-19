# Algoritma Mimarisi, İnvaryantlar ve Ölçüm Sayaçları (Aşama 4)

## 1. Ortak Sayaç Tanımları (`AlgorithmMetrics`, `uint64_t`)

| Sayaç | Kesin Tanım |
| --- | --- |
| `settledNodes` | Nihai maliyeti kesinleştirilen ve genişletilen benzersiz düğüm sayısı. |
| `inspectedEdges` | Kesinleştirilen düğümlerden çıkarken değerlendirilen toplam komşu kenar sayısı. |
| `successfulRelaxations` | `dist[u] + w(u, v) < dist[v]` koşulunu sağlayıp mesafe tablosunu güncelleyen işlem sayısı. |
| `heapPushes` | Öncelik kuyruğuna yapılan toplam ekleme (`insert`) sayısı. |
| `heapPops` | Öncelik kuyruğundan yapılan toplam `extractMin` sayısı. |
| `stalePops` | Lazy-deletion heap'te `settled[u]` veya `d > dist[u]` nedeniyle atlanan eski kayıt sayısı. |
| `decreaseKeys` | Indexed Min-Heap'te mevcut düğüm önceliğini yerinde düşüren işlem sayısı. |
| `maxHeapSize` | Arama boyunca öncelik kuyruğunun ulaştığı **eşzamanlı** maksimum eleman sayısı (Bidirectional için `heapF->size + heapB->size`). |

## 2. Indexed Min-Heap Mimarisi ve İnvaryantları (`indexed_heap.h/.c`)

- **Veri yapısı:** `nodes[V]` (`{vertex, distance}`) ve `position[V]` (`O(1)` konum haritası).
- **Kapasite:** Düğüm sayısı `V` ile kesin sınırlıdır; aynı düğüm heap'te en fazla 1 kez bulunur.
- **İnvaryantlar (`indexedHeapValidateInvariants`):**
  1. `0 <= size <= capacity`
  2. `position[v] == -1` ⇔ `v` heap içinde değil.
  3. `0 <= i < size` için `position[nodes[i].vertex] == i`.
  4. Her `i > 0` için `nodes[(i - 1) / 2].distance <= nodes[i].distance`.
  5. Her `swapAt(i, j)` işlemi `nodes[]` ve `position[]` dizilerini birlikte günceller.
- **Decrease-key:** `position[v]` ile `O(1)` konum bulunur, öncelik düşürülür ve `siftUp` ile `O(log V)` zamanda heap düzeni korunur.

## 3. Bidirectional Dijkstra Mimarisi ve Durdurma Koşulu (`dijkstra_bidirectional.h/.c`)

- **İleri arama:** `start` düğümünden `graph` üzerinde (`distF`, `settledF`, `prevF`, `prevEdgeF`, `heapF`).
- **Geri arama:** `target` düğümünden `buildReverseGraph(graph)` üzerinde (`distB`, `settledB`, `prevB`, `prevEdgeB`, `heapB`). Her ters kenar `(v -> u)`, orijinal `(u -> v)` kenarının tüm fiziksel özelliklerini korur.
- **Durdurma koşulu (`shouldStopSearch`):** Geçerli tam yol maliyeti $\mu < \text{DBL\_MAX}$ olduğunda, heap tepeleri $m_f$ ve $m_b$ için taşma korumalı biçimde `minF > DBL_MAX - minB || minF + minB >= mu` sağlandığında arama durur. İlk karşılaşmada durulmaz.
- **Yol birleştirme:** `prevF[]` ile `start -> ... -> meetNode` (ters çevrilerek), `prevB[]` ile `meetNode -> ... -> target` (`meetNode` tekrarlanmadan) birleştirilir; fiziksel metrikler `prevEdgeF` ve `prevEdgeB` üzerinden hesaplanır.

## 4. Dört Algoritmanın Teorik Karmaşıklıkları

| Algoritma | Zaman Karmaşıklığı | Ek Bellek | Not |
| --- | --- | --- | --- |
| Dizi Tabanlı Dijkstra | $O(V^2 + E)$ | $O(V)$ | Küçük / çok yoğun graflarda basit ve kararlı. |
| Lazy Min-Heap Dijkstra | $O((V + E) \log E)$ | $O(V + E)$ | Paralel kenarlı graflarda heap boyutu $O(E)$ olabilir. |
| Indexed Min-Heap Dijkstra | $O((V + E) \log V)$ | $O(V)$ | `decrease-key` ile heap boyutu $\le V$. |
| Bidirectional Dijkstra | En kötü durumda Dijkstra ile aynı; pratikte çok daha az düğüm | $O(V)$ heap + ters graf $O(V + E)$ | Aşama 4'te ters graf her sorguda oluşturulduğu için ek süre maliyeti taşır (Aşama 5'te ele alınacak). |

## 5. Bilinen Sınırlamalar

- `dijkstraBidirectional()` bu aşamada her çağrıda `buildReverseGraph()` ile ters grafı yeniden kurmaktadır; CSR/önceden kurulmuş ters graf optimizasyonu Aşama 5 kapsamındadır.
- Windows TDM-GCC 9.2.0 ortamında ASan/UBSan/Valgrind mevcut değildir; Linux/CI için `scripts/run_sanitizers.sh` dört algoritmayı kapsayacak şekilde güncellenmiştir.
