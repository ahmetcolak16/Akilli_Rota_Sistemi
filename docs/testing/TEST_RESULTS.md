# Test Sonuçları (Aşama 3)

- **Tarih:** 2026-12-19
- **Dal:** `develop/route-system-enhancement`
- **Derleyici:** `gcc.exe (tdm64-1) 9.2.0` (`-std=c99 -Wall -Wextra -Wpedantic -O2`)
- **Üretim derlemesi:** **0 hata, 0 uyarı.**

## 1. Standart ve OOM Test Paketi Özeti

| Test Grubu | Standart (`test_suite.exe`) | OOM Taramalı (`test_suite_oom.exe`) | Başarısız |
| --- | ---: | ---: | ---: |
| 1. Graph ops | 25 | 25 | 0 |
| 2. Cost calc (elle hesaplanmış değerler dahil) | 15 | 15 | 0 |
| 3. Heap ops | 32 | 32 | 0 |
| 4. Dijkstra determ. (uç durumlar & taşma) | 60 | 60 | 0 |
| 5. Result & mem | 5 | 5 | 0 |
| 6. Ankara 35×35×3 (oracle ile 7.350 karşılaştırma) | 7.351 | 7.351 | 0 |
| 7. OOM sweep (tüm tahsis noktaları) | *(atlandı)* | 21 | 0 |
| 8. Random fuzz (oracle ile 12.960 karşılaştırma) | 12.961 | 12.961 | 0 |
| **Toplam** | **20.449** | **20.470** | **0** |

- **Toplam çalışma süresi:** `0.131 s` (standart), `0.131 s` (OOM taramalı).
- **Çıkış kodu:** `0`.

## 2. Rastgele Graf Doğrulama Özeti

- **Seed değerleri:** `42, 123, 2026`
- **Düğüm sayıları:** `5, 10, 25, 50`
- **Yoğunluklar:** `0.15, 0.45, 0.80` (yönlü/yönsüz, bağlantılı/bağlantısız, paralel kenarlar serbest)
- **Rota modları:** `FASTEST`, `ECONOMICAL`, `SAFEST`
- **Algoritma-oracle karşılaştırma sayısı:** **12.960** (hedef ≥ 10.000) + **7.350** (Ankara haritası) = **20.310** toplam oracle karşılaştırması.
- **Uyuşmazlık:** `0`.

## 3. Taşma Senaryoları Doğrulaması

- **Taşan alternatif yol + geçerli kısa yol:** Her iki algoritma da `ROUTE_OK` ve oracle ile birebir aynı optimal maliyeti döndürdü.
- **Hedefe ulaşan tüm yollar taşıyor:** Her iki algoritma da `ROUTE_OVERFLOW` (`path=NULL`, `pathLength=0`) döndürdü.
- **Fiziksel metrik taşması (`1e200` yakıt):** Her iki algoritma da bozuk `ROUTE_OK` yerine güvenli hata durumu döndürdü (`reconstructPathAndMetrics` içinde `ROUTE_ALLOC_ERROR` yerine `ROUTE_OVERFLOW` dönecek şekilde iyileştirildi).
