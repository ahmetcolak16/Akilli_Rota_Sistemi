# Akıllı Rota Sistemi

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

Proje GitHub Linki: https://github.com/ahmetcolak16/Akilli_Rota_Sistemi

Şehir içi rota planlama problemini graf veri yapısı ve dört farklı Dijkstra yaklaşımıyla çözen **C99** tabanlı ve **HTML/CSS/JS** görselleştiricili bir veri yapıları projesidir. **35 düğüm ve 80 yönsüz (160 yönlü) kenarlı** Ankara haritası ile üç rota modu (`FASTEST`, `ECONOMICAL`, `SAFEST`) korunarak doğruluk, bellek güvenliği, test edilebilirlik, performans ve görselleştirme açısından geliştirilmiştir.

## Görselleştirici Önizleme

| Çift Yönlü (Bidirectional) Dijkstra — `FASTEST` | Indexed Min-Heap Dijkstra — `SAFEST` |
| :---: | :---: |
| ![Bidirectional Dijkstra](docs/screenshots/visualizer_bidirectional.png) | ![Indexed Min-Heap Dijkstra](docs/screenshots/visualizer_indexed_safest.png) |

![C Bilimsel Benchmark Paneli](docs/screenshots/visualizer_benchmark_panel.png)

## Algoritmalar ve Teorik Karmaşıklık

| Algoritma | Modül | En Kötü Zaman ($V \ge 2$) | Ek Çalışma Belleği | Öne Çıktığı Koşul |
| --- | --- | --- | --- | --- |
| Dizi Tabanlı Dijkstra | `dijkstra_array.c` | $O(V^2 + E)$ | $O(V)$ | Küçük graflar |
| Min-Heap Dijkstra (Lazy Deletion) | `dijkstra_heap.c` | $O(V + E \log(E+1))$ | $O(V + E)$ | 1B zincir gibi düşük decrease-key ihtiyacı |
| Indexed Min-Heap Dijkstra (Decrease-Key) | `dijkstra_indexed.c`, `indexed_heap.c` | $O((V + E) \log V)$ | $O(V)$ | Sınırlı heap belleği ($\le V$), bağlantısız sorgular |
| Çift Yönlü (Bidirectional) Dijkstra | `dijkstra_bidirectional.c` | $O((V + E) \log V)$ | $O(V)$ (+ ters graf $O(V+E)$) | Tekrarlı sorgularda büyük seyrek ve yoğun graflar |

- **CSR + Önceden Hesaplanmış Maliyetler (`csr_graph.h/.c`):** Toplam saklama $O(V + E)$; üç rota modu için ön hesaplama ek maliyeti $O(E)$; ters CSR `revEdgeIndex` ile kenar özelliklerini kopyalamaz.
- **Yeniden Kullanılabilir Çalışma Belleği (`route_workspace.h/.c`):** `uint32_t` generation counter ile çoğu sorguda $O(1)$ mantıksal sıfırlama (`2^{32}` taşmada güvenli `memset`).
- **Terminal Uygulaması (`main.c`):** Başlangıçta `CSRGraph` (3 mod + ters CSR) ve `RouteWorkspace` oluşturur; dört algoritmayı optimize edilmiş CSR yoluyla çalıştırır ve çıkışta tüm kaynakları serbest bırakır.

## Performans Özeti

Ortam: **Intel i5-12450H · 8 GB RAM · Windows 11 · `gcc.exe (tdm64-1) 9.2.0` · `-std=c99 -O2` · `QueryPerformanceCounter` · `seed=42`, `FASTEST`**.

### 1. Orijinal (`65c0831`) vs Nihai CSR+WS Eşit Koşullu Karşılaştırma (Sıcak Medyan, ms)

*Aynı graf, aynı kaynak-hedef çiftleri, aynı `seed=42` ve `cost_sum` birebir eşit. Hazırlama maliyeti (`CSR Build + WS Init`) tabloda ayrı gösterilmiştir.*

| Senaryo | CSR Build + WS (ms) | Array (`65c0831` → Nihai) | Lazy Heap (`65c0831` → Nihai) |
| --- | ---: | ---: | ---: |
| `ankara_35` | 0.0704 | 0.0019 → **0.0015** (1.21×) | 0.0016 → **0.0008** (1.98×) |
| `sparse_1000` | 0.7877 | 0.7410 → **0.6727** (1.10×) | 0.1467 → **0.1065** (1.38×) |
| `sparse_10000` | 11.5091 | 86.2398 → **61.7424** (1.40×) | 4.1294 → **1.1166** (3.70×) |
| `dense_500_p05` | 34.0219 | 5.8254 → **0.6433** (9.06×) | 5.3437 → **0.5313** (10.06×) |
| `dense_1000_p05`* | 167.7908 | 12.0098 → **0.9285** (12.94×) | 11.9084 → **0.7619** (15.63×) |

### 2. Dört Algoritma Karşılaştırması (Aşama 6, Sıcak Sorgu **Ortalama**, ms, Hazırlama Hariç)

*Not: Bu tablo, `docs/performance/charts/` grafikleri ve görselleştiricideki `generated_data.js` / `benchmark_summary.json` verileri Aşama 6 (`5688064`) kontrollü ölçüm serisine aittir. Farklı ölçüm koşullarındaki sonuçları karıştırmamak için son `dijkstraArrayCSR` iyileştirmesi yalnızca yukarıdaki Tablo 1'de ayrı olarak raporlanmıştır.*

Ayrıntılı **medyan, P95, CV, soğuk/sıcak, başabaş ve bellek** verileri: [`docs/performance/BENCHMARK_REPORT.md`](docs/performance/BENCHMARK_REPORT.md) · [`break_even_results.csv`](docs/performance/break_even_results.csv) · [`memory_results.csv`](docs/performance/memory_results.csv)

| Senaryo | V | dirE | CSR Build (ms) | Array Ort. (ms) | Lazy Heap Ort. (ms) | Indexed Heap Ort. (ms) | Bidirectional Ort. (ms) | Başabaş Sorgu (Bi) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `ankara_35` | 35 | 160 | 0.0524 | 0.0020 | 0.0012 | 0.0013 | **0.0010** | 3 |
| `sparse_1000` | 1.000 | 5.998 | 1.3880 | 0.9440 | 0.1500 | 0.1371 | **0.0268** | 2 |
| `sparse_10000` | 10.000 | 59.998 | 15.8064 | 109.7757 | 2.2126 | 2.1718 | **0.1994** | 1 |
| `dense_500_p05` | 500 | 125.628 | 43.4609 | 1.3546 | 0.9936 | 1.0262 | **0.3466** | 1 |
| `dense_1000_p05`* | 1.000 | 500.140 | 262.1050 | 3.4037 | 3.5166 | 3.6909 | **0.7973** | 2 |

*\*`dense_1000_p05` sınırlı örneklem (`seed=42`, 10 çift) ile ölçülmüştür. Bidirectional büyük seyrek/yoğun graflarda çok daha az düğüm kesinleştirir; 1B zincir (`chain_1000`) ve bağlantısız graflarda (`disconnected_1000`) tek yönlü varyantlardan yavaştır.*

- **Toplam bellek (`memory_results.csv`):** `sparse_10000` için hazırlama dahil `CSR (3 mod + rev)` `3.68 MB` + `RouteWorkspace` `1.36 MB`; sorgu başına ek canlı tahsis `60.017` → **`1`** (`56 bayt`, yalnızca dönen `result.path`). Çıkışta canlı bellek: **`0 bayt`**.

## Derleme ve Çalıştırma

### CMake (önerilen, taşınabilir)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Çok yapılandırmalı derleyicilerde (ör. MSVC):

```bash
cmake -S . -B build -DAKILLI_ROTA_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

> Not: Windows TDM-GCC `mingw32-make.exe` Türkçe karakter içeren yollarda kural hatası verebilir; ASCII/8.3 kısa yol veya doğrudan `gcc` kullanılabilir (bkz. `docs/KNOWN_LIMITATIONS.md`).

### Doğrudan GCC ile

```bash
gcc -std=c99 -O2 -Wall -Wextra -Wpedantic \
  main.c performance_test.c graph.c data.c cost.c heap.c indexed_heap.c result.c \
  dijkstra_array.c dijkstra_heap.c dijkstra_indexed.c dijkstra_bidirectional.c \
  csr_graph.c route_workspace.c dijkstra_csr.c -o akilli_rota -lm
```

## Testler

- **C test paketi, OOM taraması ve `gcov`:** `powershell -ExecutionPolicy Bypass -File scripts\run_tests.ps1`
- **C–JS çapraz doğrulama (14.700 karşılaştırma + 27 regresyon):** `node tests\test_js_cross_validation.js`
- **Linux/CI Sanitizer (ASan/UBSan/Valgrind):** `bash scripts/run_sanitizers.sh`
- **JS veri senkronizasyonu (`data.c` → `generated_data.js`):** `python scripts/export_js_data.py`

## HTML Görselleştirici

Sunucu gerektirmeden doğrudan tarayıcıda açılabilir:

- `Akilli_Rota_Sistemi_HTML/map_viewer.html`

Dört gerçek JavaScript algoritması, iki renkli çift yönlü arama animasyonu, iptal korumalı zamanlayıcı ve Aşama 6 C benchmark karşılaştırma paneli içerir.

## Dokümantasyon

- [Nihai Geliştirme Raporu](docs/FINAL_REPORT.md)
- [Bilinen Sınırlamalar](docs/KNOWN_LIMITATIONS.md)
- [Yayın Hazırlığı](docs/RELEASE_READINESS.md)
- [Değişiklik Günlüğü](CHANGELOG.md)
- [Test Stratejisi](docs/testing/TEST_STRATEGY.md) · [Test Sonuçları](docs/testing/TEST_RESULTS.md) · [Kapsam](docs/testing/COVERAGE_REPORT.md) · [Bellek Güvenliği](docs/testing/MEMORY_SAFETY.md)
- [Algoritma Mimarisi](docs/architecture/ALGORITHM_METRICS.md) · [CSR Graf](docs/architecture/GRAPH_REPRESENTATION.md) · [Workspace](docs/architecture/WORKSPACE_MANAGEMENT.md)
- [Benchmark Raporu](docs/performance/BENCHMARK_REPORT.md) · [Metodoloji](docs/performance/BENCHMARK_METHODOLOGY.md) · [Optimizasyon Deneyleri](docs/performance/OPTIMIZATION_EXPERIMENTS.md)

## Katkıda Bulunanlar ve Lisans

Orijinal proje sahibi ve tüm Git commit katkıları: **Ahmet Colak** (https://github.com/ahmetcolak16/Akilli_Rota_Sistemi).

Bu proje **[MIT Lisansı](LICENSE)** altında lisanslanmıştır (`Copyright (c) 2026 Ahmet Colak`).

## Bilinen Sınırlamalar

- Windows TDM-GCC 9.2.0 ortamında ASan/UBSan/Valgrind çalıştırılamamıştır (`.github/workflows/ci.yml` ve `scripts/run_sanitizers.sh` Linux/CI için hazırdır).
- `1024px` dar ekranda yaklaşık `31px` yatay taşma kalmıştır; `1440x900` masaüstü görünümünde sıfır taşma ve sıfır konsol hatasıyla doğrulanmıştır.
