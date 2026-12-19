# Kod Kapsamı Raporu (Aşama 3 — gcov)

- **Araç:** `gcov (tdm64-1) 9.2.0` (`-O0 -g --coverage`, `-b` dal kapsamı açık)
- **Kapsam kaynağı:** `build/coverage/test_cov_oom.exe` (tüm deterministik + Ankara + fuzz + OOM taraması dahil)
- **Hariç tutulanlar:** Test dosyaları (`tests/*`), benchmark yardımcıları (`scripts/*`), `main.c` ve `performance_test.c`.

## Modül Bazında Sonuçlar

| Modül | Satır Sayısı | Satır Kapsamı | Dal Sayısı | Dal Yürütülen | Dal Alınan (Taken ≥ 1) | Not |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `cost.c` | 55 | **94.55%** | 48 | 100.00% | 70.83% | Kalan dallar ara işlem sonlu-olmayan savunma kontrolleri |
| `heap.c` | 98 | **93.88%** | 64 | 100.00% | 84.38% | Kalan satırlar `INT_MAX/2` / `SIZE_MAX` taşma korumaları |
| `dijkstra_array.c` | 150 | **88.00%** | 124 | 100.00% | 71.77% | Kalan dallar `SIZE_MAX`, döngü ve bozuk `previous[]` savunmaları |
| `dijkstra_heap.c` | 172 | **80.81%** | 134 | 100.00% | 69.40% | Kalan dallar `SIZE_MAX`, bozuk `ExtractMin` ve savunma kontrolleri |
| `data.c` | 88 | **93.18%** | 6 | 33.33% | 16.67% | `getLocationName` terminal gösterim yardımcısı çağrılmadı |
| `graph.c` | 105 | **77.14%** | 92 | 82.61% | 70.65% | `printGraph` terminal gösterim yardımcısı çağrılmadı |
| `result.c` | 104 | **23.08%** | 56 | 17.86% | 12.50% | `printResult` ve `compareResults` terminal gösterim yardımcıları çağrılmadı |

## Değerlendirme

- Temel hesaplama ve veri yapısı modüllerinde (`cost.c`, `heap.c`, `dijkstra_array.c`, `dijkstra_heap.c`) **dal yürütme oranı %100.00** seviyesindedir.
- Hedef değerlere (satır ≥ %95 / dal taken ≥ %85) göre gap şeffaf biçimde raporlanmıştır: kalan satır/dalların büyük bölümü pratikte erişilmesi zor savunma kontrolleri (`SIZE_MAX`, `INT_MAX/2`, bozuk `previous[]` zinciri) ile terminal yazdırma fonksiyonları (`printGraph`, `printResult`, `compareResults`, `getLocationName`) kaynaklıdır.
- Kapsam yüzdesini yapay olarak şişirmek için anlamsız test eklenmemiştir.
