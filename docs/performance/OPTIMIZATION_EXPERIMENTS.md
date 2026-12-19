# Optimizasyon Deneyleri ve Karar Raporu (Aşama 5)

- **Seed:** `42`, **Mod:** `FASTEST` (doğruluk 3 modda da 40.620 oracle kontrolüyle doğrulandı), **Derleyici:** `gcc.exe (tdm64-1) 9.2.0 -std=c99 -O2`, **Zamanlayıcı:** `QueryPerformanceCounter`
- **Ham sonuçlar:** [`OPTIMIZATION_RESULTS.csv`](OPTIMIZATION_RESULTS.csv)

## 1. Deney Kararları (E01–E08)

| Deney | Karar | Gerekçe |
| --- | --- | --- |
| E01 — Önceden kurulmuş ters graf (CSR `revEdgeIndex`) | **KABUL** | Bidirectional sorgu süresini **10.9× – 185.9×** düşürür; özellik kopyalamadığı için ek bellek minimaldir. |
| E02 — Ön hesaplanmış kenar maliyetleri (3 mod) | **KABUL** | Her kenar incelemesinde `calculateCost` çağrısını `O(1)` okumaya indirir; CSR ile birlikte komşuluk listesinden **%6 daha az bellek** kullanır. |
| E03 — CSR graf temsili | **KABUL** | 500k kenarlı yoğun grafta **10×–13×** hızlanma sağlar ve bağlı listeden daha küçüktür (`29.3 MB` vs `31.3 MB`). |
| E04 — Yeniden kullanılabilir `RouteWorkspace` | **KABUL** | Generation counter ile `O(1)` sıfırlama, tekrarlanan sorgularda sıfır heap/dizi `malloc`'u. |
| E05 — Yol yeniden oluşturma (`pathBuf`) | **KABUL** | Geçici `tempPath` tahsisini kaldırır; paralel kenar ve döngü korumalarını korur. |
| E06 — Heap hole-shifting | **KABUL** | `siftUp`/`siftDown` içinde 3-atamalı swap yerine tek yazımlı kaydırma; 4 algoritmanın temel farkını korur. |
| E07 — Sıcak döngüde `clock()` ve tekrar doğrulama | **KABUL** | Hazırlanmış CSR üzerinde doğrulama zaten yapıldığı için sıcak döngü sadeleşti. |
| E08 — Birleşik (CSR + Precomputed + Workspace) | **KABUL** | Tüm 7 senaryoda **4/4 algoritmada** belirgin ve tekrarlanabilir hızlanma; `40.620/40.620` oracle kontrolü başarılı. |

## 2. Birleşik Performans Özeti (Aşama 4 vs E08 CSR+WS, Ortalama ms)

| Senaryo | V | dirE | Array (P4 → E08) | LazyHeap (P4 → E08) | IndexedHeap (P4 → E08) | Bidirectional (P4 → E08) | `adj` vs `csr3+rev` (KB) |
| --- | ---: | ---: | --- | --- | --- | --- | --- |
| `ankara_35` | 35 | 160 | 0.0052 → 0.0039 (**1.35×**) | 0.0042 → 0.0018 (**2.38×**) | 0.0051 → 0.0019 (**2.77×**) | 0.0149 → 0.0014 (**10.86×**) | 10.3 vs **9.8** |
| `sparse_100` | 100 | 598 | 0.0272 → 0.0214 (**1.27×**) | 0.0186 → 0.0090 (**2.07×**) | 0.0182 → 0.0086 (**2.10×**) | 0.0493 → 0.0040 (**12.29×**) | 38.2 vs **35.9** |
| `sparse_1000` | 1.000 | 5.998 | 1.0198 → 0.7070 (**1.44×**) | 0.1969 → 0.1019 (**1.93×**) | 0.1764 → 0.0927 (**1.90×**) | 0.5414 → 0.0180 (**30.06×**) | 382.7 vs **359.4** |
| `sparse_10000` | 10.000 | 59.998 | 188.88 → 176.03 (**1.07×**) | 7.7864 → 2.6303 (**2.96×**) | 6.9319 → 2.0074 (**3.45×**) | 19.9475 → 0.2481 (**80.40×**) | 3828.0 vs **3593.8** |
| `dense_100_p05` | 100 | 4.992 | 0.1782 → 0.0514 (**3.47×**) | 0.1895 → 0.0394 (**4.81×**) | 0.1568 → 0.0378 (**4.15×**) | 0.9020 → 0.0247 (**36.57×**) | 312.8 vs **293.4** |
| `dense_500_p05` | 500 | 125.564 | 11.1508 → 0.9251 (**12.05×**) | 9.1371 → 0.8797 (**10.39×**) | 8.5266 → 0.8019 (**10.63×**) | 44.4744 → 0.2393 (**185.88×**) | 7851.7 vs **7361.3** |
| `dense_1000_p05` | 1.000 | 500.310 | 53.3749 → 4.2719 (**12.49×**) | 52.8091 → 4.0346 (**13.09×**) | 50.1331 → 3.8383 (**13.06×**) | 195.1662 → 1.1440 (**170.60×**) | 31277.2 vs **29323.0** |

## 3. Bidirectional Break-Even Analizi (CSR Kurulum Maliyeti Dahil, ms)

| Senaryo | CSR Build (3 mod + rev) | 1 Sorgu (P4 vs CSR+1q) | 10 Sorgu (P4 vs CSR+10q) | 100 Sorgu | 1.000 Sorgu |
| --- | ---: | --- | --- | --- | --- |
| `ankara_35` | 0.027 | 0.0149 vs 0.0284 | 0.1490 vs **0.0407** | 1.4897 vs **0.1642** | 14.8970 vs **1.3990** |
| `sparse_1000` | 0.752 | 0.5414 vs 0.7704 | 5.4137 vs **0.9325** | 54.1370 vs **2.5536** | 541.3700 vs **18.7641** |
| `sparse_10000` | 12.934 | 19.9475 vs **13.1824** | 199.4751 vs **15.4153** | 1994.7510 vs **37.7443** | 19947.5100 vs **261.0343** |
| `dense_500_p05` | 58.499 | 44.4744 vs 58.7386 | 444.7439 vs **60.8920** | 4447.4395 vs **82.4263** | 44474.3950 vs **297.7693** |
| `dense_1000_p05` | 270.421 | 195.1662 vs 271.5652 | 1951.6615 vs **281.8609** | 19516.6150 vs **384.8179** | 195166.1500 vs **1414.3879** |

- **Sonuç:** `sparse_10000` ölçeğinde **tek sorguda bile** hazırlama dahil Bidirectional CSR daha hızlıdır. Tüm diğer senaryolarda **2–10 sorgudan itibaren** CSR belirgin avantaj sağlar.

## 4. Doğruluk Doğrulaması

- `tests/test_csr_oracle.c`: **40.620 / 40.620** bağımsız oracle karşılaştırması (**14.700 Ankara + 25.920 rastgele fuzz**), **0 uyuşmazlık**, graf mutasyonu sonrası `isCSRGraphValid() == 0` doğrulandı.
