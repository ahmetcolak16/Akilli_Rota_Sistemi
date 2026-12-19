# Algoritma Ölçüm Sayaçları ve Teorik Karmaşıklık Sözleşmesi

Bu belge, Aşama 4'te eklenecek iki yeni algoritma ve Aşama 6'daki bilimsel performans karşılaştırması için ortak metrik tanımlarını belirler.

## 1. Ortak Sayaç Tanımları

| Sayaç | Kesin Tanım |
| --- | --- |
| **Kesinleştirilen düğüm sayısı (`settledNodes`)** | En kısa yol maliyeti nihai olarak kesinleştirilen ve genişletilen (expanded) benzersiz düğüm sayısı. |
| **İncelenen kenar sayısı (`inspectedEdges`)** | Kesinleştirilen düğümlerden çıkarken değerlendirilen toplam komşu kenar sayısı (maliyeti geçerli/geçersiz tüm geçişler). |
| **Başarılı gevşetme sayısı (`successfulRelaxations`)** | `dist[u] + w(u, v) < dist[v]` koşulunu sağlayıp mesafe tablosunu güncelleyen işlem sayısı. |
| **Heap ekleme sayısı (`heapPushes`)** | Öncelik kuyruğuna yapılan toplam `insert` çağrısı sayısı. |
| **Heap çıkarma sayısı (`heapPops`)** | Öncelik kuyruğundan yapılan toplam `extractMin` çağrısı sayısı. |
| **Güncelliğini kaybetmiş heap kaydı (`stalePops`)** | Lazy-deletion kullanan heap'lerde çıkarıldığında `settled[u]` veya `d > dist[u]` nedeniyle atlanan kayıt sayısı. |
| **Decrease-key işlem sayısı (`decreaseKeys`)** | Indexed Min-Heap'te mevcut düğüm önceliğini yerinde düşüren `decreaseKey` çağrısı sayısı. |
| **Maksimum heap boyutu (`maxHeapSize`)** | Arama boyunca öncelik kuyruğunun ulaştığı en yüksek eşzamanlı eleman sayısı. |

> Not: Aşama 1–3'teki mevcut `relaxationCount` alanı **geçerli kenar incelemelerini** saymaktadır. Aşama 4/6 karşılaştırmasında yukarıdaki ayrıştırılmış tanımlar esas alınacaktır.

## 2. Dört Algoritmanın Teorik Karmaşıklıkları

| Algoritma | Zaman Karmaşıklığı | Bellek Karmaşıklığı | Not |
| --- | --- | --- | --- |
| **Dizi Tabanlı Dijkstra** | $O(V^2 + E)$ | $O(V)$ ek | Küçük veya çok yoğun graflarda rekabetçi. |
| **Binary Heap (Lazy Deletion) Dijkstra** | $O((V + E) \log E)$ | $O(V + E)$ ek | Paralel kenarlı genel graflarda heap boyutu **$O(E)$** seviyesine ulaşabilir. |
| **Indexed Min-Heap Dijkstra** *(Aşama 4)* | $O((V + E) \log V)$ | $O(V)$ ek | `decrease-key` ile her düğüm heap'te en fazla 1 kez bulunur. |
| **Bidirectional Dijkstra** *(Aşama 4)* | En kötü durumda Dijkstra ile aynı; pratikte arama alanını küçültür | $O(V)$ (indexed heap) veya $O(V + E)$ (lazy heap) | İki yönlü arama ve matematiksel durdurma koşulu (`topF + topB >= bestPath`). |
