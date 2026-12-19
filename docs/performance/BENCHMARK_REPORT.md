# Bilimsel Performans Karşılaştırma Raporu (Aşama 6)

## 1. Veri Dosyaları ve Grafikler

- Ham veriler: [`benchmark_raw.csv`](benchmark_raw.csv)
- Özet istatistikler (3 seed × 10 senaryo × 3 mod × 4 algoritma): [`benchmark_summary.csv`](benchmark_summary.csv)
- Gerçek tahsis ve bellek: [`memory_results.csv`](memory_results.csv)
- İşlem sayaçları: [`operation_counts.csv`](operation_counts.csv)
- Soğuk/sıcak ve başabaş: [`break_even_results.csv`](break_even_results.csv)
- Aşama 7 JSON özeti: [`benchmark_summary.json`](benchmark_summary.json)
- Grafikler (`docs/performance/charts/`): `sparse_runtime.png`, `dense_runtime.png`, `speedup_p4_vs_p5.png`, `settled_nodes.png`, `memory_comparison.png`, `cold_vs_warm.png`, `break_even.png`

## 2. Aşama 5 Eksiklerinin Giderilme Durumu

1. **Birim ve sayı formatı:** Tüm CSV'lerde nokta (`.`) ondalık ayırıcı ve sütun adlarında açık birim (`_ms`, `_bytes`) kullanıldı.
2. **CSR/Workspace güvenliği ve OOM (`tests/test_csr_oom.c`):** `buildCSRGraph` (13 tahsis) ve `createRouteWorkspace` (23 tahsis) noktalarının tamamı OOM taramasından geçti (**42/42 başarılı**). `freeGraph(g)` sonrası `CSRGraph` anlık görüntüsünün bağımsız çalıştığı, `UINT32_MAX` generation counter taşmasının güvenli sıfırlama yaptığı ve `ensureRouteWorkspaceCapacity` OOM durumunda eski çalışma alanını koruduğu doğrulandı.
3. **Gerçek bellek izleme (`memory_results.csv`):** Çıkışta canlı bellek **`0 bayt`** (sıfır sızıntı).

## 3. Çoklu Sorgu ve Başabaş Özeti (`seed=42`, `FASTEST`, `Bidirectional`, ms)

| Senaryo | V | dirE | CSR Build (ms) | WS Init (ms) | P4 Tek Sorgu | P5 Soğuk (1q) | P5 Sıcak (1q) | P5 100q | Başabaş Sorgu |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `ankara_35` | 35 | 160 | 0.0524 | 0.0115 | 0.0267 | 0.0649 | 0.0010 | 0.1673 | **3** |
| `sparse_100` | 100 | 598 | 0.1317 | 0.0172 | 0.0811 | 0.1519 | 0.0030 | 0.4444 | **2** |
| `sparse_1000` | 1000 | 5998 | 1.3880 | 0.1071 | 1.2035 | 1.5219 | 0.0268 | 4.1734 | **2** |
| `sparse_10000` | 10000 | 59998 | 15.8064 | 0.3287 | 20.2470 | 16.3345 | 0.1994 | 36.0738 | **1** |
| `dense_100_p05` | 100 | 5058 | 1.1593 | 0.0149 | 0.7013 | 1.1909 | 0.0167 | 2.8425 | **2** |
| `dense_500_p05` | 500 | 125628 | 43.4609 | 0.0878 | 47.0468 | 43.8953 | 0.3466 | 78.2067 | **1** |
| `dense_1000_p05` | 1000 | 500140 | 262.1050 | 0.1420 | 211.4143 | 263.0443 | 0.7973 | 341.9800 | **2** |

## 4. Sorgu Başına Gerçek Tahsisler (`memory_results.csv`)

| Senaryo | Algoritma | Aşama 4 Tahsis Sayısı | Aşama 4 Tepe (bayt) | Aşama 5 CSR+WS Tahsis Sayısı | Aşama 5 Tepe (bayt) |
| --- | --- | ---: | ---: | ---: | ---: |
| `sparse_10000` | `Array` | 6 | 280.056 | **1** | **56** |
| `sparse_10000` | `LazyHeap` | 8 | 560.016 | **1** | **56** |
| `sparse_10000` | `IndexedHeap` | 9 | 440.024 | **1** | **56** |
| `sparse_10000` | `Bidirectional` | 60.017 | 4.799.944 | **1** | **56** |
| `dense_500_p05` | `Bidirectional` | 124.795 | 8.033.736 | **1** | **12** |

> Aşama 5 sorgularındaki tek tahsis yalnızca döndürülen `result.path` dizisidir. `CSR_3Mode_Rev` + `RouteWorkspace` bir kez ayrılır (`sparse_10000` için `7.599.896` bayt tepe `adj+CSR`, bağlı liste bırakıldıktan sonra CSR `~3.68 MB` + WS `~1.36 MB`).

## 5. Bilimsel Yorum — Hangi Algoritma Nerede Avantajlı?

1. **Array Dijkstra ($O(V^2+E)$):** Küçük graflarda (`ankara_35`, `dense_100_p05`) basittir ve CSR ile `0.0020–0.0403 ms` düzeyindedir; ancak `sparse_10000`'de `109.78 ms` ile belirgin şekilde geride kalır.
2. **Lazy Min-Heap ($O(V + E\log(E+1))$):** `decrease-key` maliyeti olmadığından **doğrusal zincirde (`chain_1000`)** en hızlıdır (`0.0171 ms` vs Indexed `0.0254 ms`, Bidirectional `0.0297 ms`). Yoğun/paralel kenarlı graflarda heap boyutu büyür (`dense_1000_p05`: `maxHeap=4144`).
3. **Indexed Min-Heap ($O((V+E)\log V)$):** Heap boyutunu kesin olarak $\le V$ tutar (`dense_500_p05`: `493` vs Lazy `1879`; `dense_1000_p05`: `991` vs Lazy `4144`). Bağlantısız sorgularda (`disconnected_1000`) **en hızlıdır** (`0.0686 ms` vs Bidirectional `0.1162 ms`).
4. **Bidirectional Dijkstra ($O((V+E)\log V)$):** Tekrarlı sorgularda (özellikle büyük seyrek ve yoğun graflarda) arama alanını **14×–17×** daraltır (`sparse_10000`: `246.47` vs `4161.07` düğüm, **`0.1994 ms`**; `dense_1000_p05`: `27.40` vs `398.20` düğüm, **`0.7973 ms`**). Buna karşılık **1B zincirde (`chain_1000`)** ve **bağlantısız graflarda (`disconnected_1000`)** daha fazla düğüm (`608.10` ve `514.95`) kesinleştirdiği için tek yönlü varyantlardan yavaştır.
5. **Üç rota modu:** `FASTEST`, `ECONOMICAL` ve `SAFEST` modları aynı algoritmik sıralamayı korumuştur; CSR'de maliyetler ön hesaplandığı için mod farkı arama süresini değiştirmez.
6. **Tekrarlanabilirlik ve sınırlamalar:** `dense_1000_p05` yalnızca `seed=42` üzerinde `10` çiftle ölçüldü. ASan/UBSan/Valgrind bu Windows TDM-GCC 9.2.0 ortamında mevcut değildir.
