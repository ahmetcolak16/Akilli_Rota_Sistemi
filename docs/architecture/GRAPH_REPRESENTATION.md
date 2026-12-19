# CSR Graf Temsili (`csr_graph.h/.c`)

## 1. Veri Düzeni (SoA — Structure of Arrays)

- **İleri CSR:**
  - `fwdOffsets[V + 1]`: `u` düğümünden çıkan kenarların `[fwdOffsets[u], fwdOffsets[u + 1])` aralığı.
  - `fwdDest[E]`: Hedef düğüm indeksi.
  - `edgeDistance[E]`, `edgeBaseTime[E]`, `edgeFuelAmount[E]`: Fiziksel metrikler.
  - `precomputedCost[3][E]`: `FASTEST`, `ECONOMICAL`, `SAFEST` modları için isteğe bağlı ön hesaplanmış maliyetler.
- **Ters CSR (sıfır özellik kopyalama):**
  - `revOffsets[V + 1]`: `v` düğümüne giren kenarların aralığı.
  - `revDest[E]`: Orijinal kaynak düğüm `u`.
  - `revEdgeIndex[E]`: Orijinal ileri kenar indeksi. Fiziksel özellikler ve maliyetler doğrudan ileri dizilerden okunur.

## 2. Güvenlik ve Önbellek Geçersiz Kılma

- `Graph->version` her başarılı `addEdge()` / `addUndirectedEdge()` çağrısında artırılır.
- `isCSRGraphValid(csr, graph)` çağrısı `vertexCount` ve `sourceVersion` eşleşmesini denetler; graf değiştirildiğinde eski CSR geçersiz sayılır.
- Paralel kenarlar birleştirilmez veya silinmez; her yönlü kenar kaydı ayrı indekse sahiptir.
