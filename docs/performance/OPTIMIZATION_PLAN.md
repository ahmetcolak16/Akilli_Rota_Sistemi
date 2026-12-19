# Performans Optimizasyon Planı (Aşama 5)

- **Optimizasyon öncesi referans:** `44f1ba3` (Aşama 4 — 4 algoritma, komşuluk listesi)
- **Orijinal proje referansı:** `65c0831` (Aşama 1)
- **Değerlendirme ilkesi:** Dört algoritmanın temel çalışma mantığı, Ankara haritası (35 düğüm, 80 yönsüz kenar), üç rota modu ve `RouteStatus` sözleşmesi korunur. `-ffast-math` gibi `NaN`/`Inf` güvenliğini bozan bayraklar kullanılmaz.

| Deney | Alan | Hipotez | Öncelik |
| --- | --- | --- | --- |
| E01 | Önceden oluşturulmuş ters graf | Bidirectional'ın her sorgudaki `buildReverseGraph` maliyetini ortadan kaldırır | Çok yüksek |
| E02 | Kenar maliyetlerinin ön hesaplanması | Her kenar incelemesindeki `calculateCost` tekrarını `O(1)` dizi okumasına indirir | Çok yüksek |
| E03 | CSR graf temsili | Daha az küçük tahsis, ardışık bellek, yüksek önbellek yerelliği ve daha düşük bellek | Çok yüksek |
| E04 | Yeniden kullanılabilir çalışma belleği | `malloc`/`calloc`/`free` çağrılarını ve `O(V)` sıfırlamaları (generation counter ile) kaldırır | Yüksek |
| E05 | Yol yeniden oluşturma | `ws->pathBuf` ile geçici `malloc` sayısını azaltır | Orta |
| E06 | Heap işlemleri | Hole-shifting `siftUp`/`siftDown` ile 3-atamalı swap yükünü azaltır | Orta |
| E07 | Gereksiz doğrulama ve `clock()` yükü | Doğrulamayı graf hazırlama aşamasına taşır; sıcak döngüden `clock()` çıkarılır | Orta |
| E08 | Birleşik kabul edilen optimizasyonlar | E01–E07 birleşimiyle 4 algoritmanın uçtan uca iyileştirilmesi | Zorunlu |
