# Changelog

## [2.0.0] — 2026-12-19 (`develop/route-system-enhancement`)

### Aşama 1 — Referans Ortamı
- Orijinal sürüm (`65c0831`) korundu, push devre dışı bırakıldı (`DISABLED_NO_PUSH`).
- Referans derleme, Ankara doğruluk ve performans ölçümleri kaydedildi (`docs/baseline/`).

### Aşama 2 — Doğruluk ve Bellek Güvenliği (`74e7f98`)
- `prevEdge` takibiyle paralel kenar rota metriği hatası düzeltildi.
- `graph.c` / `cost.c` girdi doğrulamaları, `NaN`/`Inf`/negatif reddi ve atomik `addUndirectedEdge()` eklendi.
- `heap.c` taşma korumalı büyütme, `insertHeap` hata dönüşü ve iteratif `heapifyDown`.
- `RouteStatus` sözleşmesi (`ROUTE_OK`, `ROUTE_UNREACHABLE`, `ROUTE_INVALID_INPUT`, `ROUTE_ALLOC_ERROR`, `ROUTE_OVERFLOW`).

### Aşama 3 — Test Altyapısı (`072d304`)
- Modüler C99 test çatısı, bağımsız Floyd-Warshall oracle (`tests/reference_oracle.c`).
- Kapsamlı deterministik OOM taraması (`tests/oom_hook.h`), `gcov` kapsam ölçümü ve `scripts/run_sanitizers.sh`.

### Aşama 4 — İki Yeni Algoritma (`44f1ba3`)
- `indexed_heap.h/.c` + `dijkstra_indexed.h/.c` (gerçek `decrease-key`, $\le V$ aktif kayıt).
- `dijkstra_bidirectional.h/.c` (yönlü ters graf, taşma korumalı $m_f + m_b \ge \mu$ durdurma koşulu).
- Ortak `AlgorithmMetrics` sayaçları ve **40.620** bağımsız oracle karşılaştırması.

### Aşama 5 — Performans Optimizasyonları (`46726bc`)
- Sürüm kontrollü `CSRGraph` (3 mod ön hesaplama + `revEdgeIndex` ters CSR), `RouteWorkspace` (`O(1)` generation counter), `pathBuf` ve hole-shifting heap işlemleri.
- E01–E08 kontrollü deneyleri ve **40.620** CSR oracle testi.

### Aşama 6 — Bilimsel Benchmark (`5688064`)
- 3 seed × 10 senaryo × 3 rota modu × 4 algoritma; gerçek tahsis izleme (`live bytes at exit = 0`), CSR/WS OOM taraması (**42/42**), 7 grafik (`matplotlib`) ve Aşama 7 JSON özeti.

### Aşama 7 — Görselleştirici (`670cb1e`)
- `data.c` / `cost.c` → `generated_data.js` tek-kaynak üretici.
- `algorithms.js` içinde 4 gerçek JavaScript algoritması, iki renkli çift yönlü animasyon, `activeRunId` iptal koruması ve Aşama 6 C benchmark paneli.
- Node.js üzerinde **14.700** C–JS çapraz doğrulama + **27** regresyon testi.

### Aşama 8 — Yayın Hazırlığı
- `CMakeLists.txt`, `.github/workflows/ci.yml` (yerel), `main.c` optimize CSR/Workspace entegrasyonu, `README.md`, `CHANGELOG.md` ve nihai rapor belgeleri.
