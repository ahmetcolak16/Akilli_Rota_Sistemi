# Aşama 1 — Referans (Baseline) Teknik ve Performans Raporu

## 1. Depo ve Güvenli Çalışma Ortamı

- **Orijinal klasör:** `C:\Users\AHMET ÇOLAK\Desktop\Akilli_Rota_Sistemi` (değiştirilmedi; `.git` deposu içermiyor).
- **Çalışma kopyası:** `C:\Users\AHMET ÇOLAK\Desktop\Akilli_Rota_Sistemi_dev`
- **Başlangıç commit:** `65c083106057c771dd92ae522eefe7b5153a811f` (`Proje guncellendi`)
- **Geliştirme dalı:** `develop/route-system-enhancement`
- **Push koruması:** `git remote set-url --push origin DISABLED_NO_PUSH`
- **Orijinal ile klon farkı:** Tüm ikili dosyalar (`akilli_rota.exe`, `AkilliRotaSimulasyonuLogo.png`, `Veri_Yapilari_Sunum.pptx`) birebir aynı (SHA-256). Tüm metin dosyalarında yalnızca satır sonu farkı (LF vs Windows CRLF) vardır; içerik farkı `0`'dır.

## 2. Mevcut Mimari ve Algoritmalar

- **Graf temsili:** Komşuluk listesi (`Graph` -> `Edge** adjacencyList`). Her yönsüz kenar iki yönlü `Edge` düğümü olarak bağlı listenin başına eklenir (`malloc`).
- **Veri seti:** `data.c` içinde 35 düğümlü Ankara haritası ve **80 yönsüz (160 yönlü) kenar**.
- **Mevcut iki algoritma:**
  1. `dijkstraArray` (`dijkstra_array.c`): Her adımda `findMinDistVertex` ile doğrusal tarama (`O(V^2)`).
  2. `dijkstraHeap` (`dijkstra_heap.c` + `heap.c`): İkili Min-Heap + lazy deletion (`current.distance > dist[u]`), `decrease-key` yok (`O((V + E) log V)`).
- **C – JS ilişkisi:** `Akilli_Rota_Sistemi_HTML/map_viewer.js` dosyasında `data.c`'den elle kopyalanmış 35 düğüm ve 80 kenar bulunur. Python kontrolü ile 80 kenarın tamamının sıra ve değer olarak birebir eşleştiği doğrulandı.

## 3. Üç Rota Modunun Maliyet Formülleri (`cost.c`)

- `baseTime = (distance / averageSpeed) * 60.0` (dakika)
- `trafficPenalty = baseTime * trafficDensity * trafficCoefficient`
- `accidentPenalty = accidentRisk * accidentCoefficient`
- `fuelAmount = (distance * fuelConsumption) / 100.0`
- `fuelPenalty = fuelAmount * fuelCoefficient`
- `totalCost = baseTime * timeCoefficient + trafficPenalty + (roadWork ? roadWorkPenalty : 0.0) + accidentPenalty + fuelPenalty`

| Mod | `timeCoeff` | `trafficCoeff` | `roadWorkPenalty` | `accidentCoeff` | `fuelCoeff` |
| --- | ---: | ---: | ---: | ---: | ---: |
| `FASTEST` | 8.0 | 3.0 | 4.0 | 1.0 | 5.0 |
| `ECONOMICAL` | 1.0 | 0.5 | 1.0 | 0.3 | 100.0 |
| `SAFEST` | 1.0 | 0.5 | 25.0 | 35.0 | 1.0 |

## 4. Referans Derleme ve Doğruluk Sonuçları

- `-std=c99`: Başarılı (hata=0, uyarı=0).
- `-std=c99 -Wall -Wextra -Wpedantic`: Başarılı (hata=0, uyarı=0).
- `-std=c99 -O2`: Başarılı (hata=0, uyarı=0).
- **35 × 35 × 3 = 3.675 Ankara haritası kontrolü:**
  - Maliyet uyuşmazlığı: `0`
  - Metrik uyuşmazlığı: `0`
  - Geçersiz yol: `0`
  - Eşit maliyetli farklı geçerli yol: `0`

## 5. Tespit Edilen Doğruluk ve Bellek Güvenliği Sorunları

1. **Paralel kenar metrik hatası (doğrulandı):** `dijkstra_array.c` ve `dijkstra_heap.c` yol metriklerini hesaplarken komşuluk listesindeki ilk eşleşen `destination == to` kenarını alır. Test probunda ucuz kenar `1.0 km / cost=5.0500` iken her iki algoritma `totalDistance=10.00 km`, `estimatedTime=30.00 min`, `totalFuel=1.5000 L` döndürdü.
2. **Negatif/geçersiz kenar parametresi denetimsizliği (doğrulandı):** `addEdge` `-5.0 km` mesafeyi kabul etti; `calculateCost` `-49.2500` döndürdü (Dijkstra önkoşulunu bozar). Ayrıca `NaN`/`Inf`, negatif trafik/kaza/yakıt ve `averageSpeed <= 0` kenarlarının graf ekleme aşamasında denetlenmemesi mevcuttur.
3. **Heap genişletme ve taşma riski (`heap.c`):** `capacity * 2` ve `capacity * sizeof(HeapNode)` taşma koruması yok; `realloc` başarısız olduğunda `insertHeap` sessizce geri dönerek düğüm kaybına yol açar.
4. **`createGraph(vertexCount)` denetimsizliği (`graph.c`):** `vertexCount <= 0` kontrolü yok; `addUndirectedEdge` ikinci `addEdge` başarısızlığını raporlamadığı için asimetrik graf oluşturabilir.
5. **Yol oluşturma hata durumu (`dijkstra_array.c`, `dijkstra_heap.c`):** `result.path` için `malloc` başarısız olursa `result.pathLength` sıfırdan büyük kalabilir.
6. **Zamanlama ve metrik sınırlamaları:** Algoritmalar içinde `clock()` kullanılıyor (Windows'ta düşük çözünürlük). `relaxationCount` yalnızca iyileştirmeleri değil, her uygun kenar incelemesini sayıyor.
7. **`performance_test.c` metodoloji eksikleri:** `time(NULL)` seed, ısınma yok, sabit ölçüm sırası, yalnızca ortalama değer ve yalnızca `FASTEST` / `(0 -> n-1)`.

## 6. Referans Performans Tablosu (`seed=42`, `mode=FASTEST`, `-O2`)

Ayrıntılı ham veriler: [`docs/baseline/benchmark_results.csv`](benchmark_results.csv)

| Senaryo | V | E (yönsüz) | Graf üretimi (ms) | Array Ort. (ms) | Array Medyan (ms) | Array P95 (ms) | Heap Ort. (ms) | Heap Medyan (ms) | Heap P95 (ms) | Tahmini Graf (KB) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `ankara_35` | 35 | 80 | 0.0179 | 0.001918 | 0.001800 | 0.003400 | 0.001443 | 0.001500 | 0.002400 | 10.29 |
| `sparse_100` | 100 | 299 | 0.0495 | 0.014875 | 0.013750 | 0.025600 | 0.010363 | 0.009850 | 0.016100 | 38.17 |
| `sparse_1000` | 1000 | 2999 | 0.4691 | 0.725059 | 0.688350 | 1.427200 | 0.151906 | 0.151050 | 0.285700 | 382.70 |
| `sparse_10000` | 10000 | 29999 | 4.7278 | 90.335892 | 75.029700 | 180.719200 | 3.273600 | 2.908700 | 5.582600 | 3828.02 |
| `dense_100_p05` | 100 | 2496 | 0.3419 | 0.044166 | 0.044300 | 0.079400 | 0.041393 | 0.039050 | 0.073400 | 312.80 |
| `dense_500_p05` | 500 | 62782 | 8.9219 | 4.047124 | 3.752900 | 7.541000 | 4.017532 | 4.116700 | 8.212400 | 7851.67 |
| `dense_1000_p05` | 1000 | 250155 | 55.5530 | 15.674180 | 3.713900 | 48.793900 | 15.385033 | 3.978700 | 46.445700 | 31277.20 |

> Not: `dense_1000_p05` senaryosunda 5 rastgele `(s, t)` çiftinin bazıları erken sonlandığı için medyan (~3,7–4,0 ms) ile ortalama (~15,4–15,7 ms) arasında yüksek varyans gözlenmiştir.

## 7. Ölçüm Sınırlamaları

- Orijinal `dijkstraArray` ve `dijkstraHeap` içindeki `executionTimeMs` alanı düşük çözünürlüklü `clock()` kullandığı için dışarıdan `QueryPerformanceCounter` ile ölçüldü.
- Tüm senaryolar `-O2` ile derlenmiş `scripts/baseline_bench.c` üzerinden `FASTEST` modunda ölçüldü; `ECONOMICAL` ve `SAFEST` modları Ankara 35×35 doğruluk testinde doğrulandı.
- `sample_visited_nodes` ve `sample_edge_checks` değerleri ilk `(s, t)` çifti üzerinden zamanlamadan ayrı alındı.
- Süreç çalışma belleği (`ws_after_kb`, `ws_peak_kb`) işletim sistemi tahsisçisini ve önceki senaryoların tepe değerini yansıtabilir.

## 8. Aşama 2 İçin Önerilen Düzeltme Sırası

1. `graph.c` / `graph.h`: `createGraph(vertexCount <= 0)` kontrolü, `addEdge` / `addUndirectedEdge` parametre doğrulaması ve hata dönüş kodu (asimetrik graf önleme).
2. `cost.c`: `NaN`/`Inf` ve negatif parametre denetimleri (negatif kenar ağırlığını engelleme).
3. `heap.c` / `heap.h`: Taşma korumalı kapasite büyütme, `insertHeap` hata dönüşü, güvenli `createMinHeap`, iteratif `heapifyDown`.
4. `dijkstra_array.c` ve `dijkstra_heap.c`: Paralel kenar metrik hatasının `prevEdge` takibiyle düzeltilmesi, taşma/NaN korumaları, tutarlı `path == NULL` / `pathLength == 0` hata temizliği.
5. `result.c`: `compareResults` ve `freeResult` sınır/NaN güvenliği.
