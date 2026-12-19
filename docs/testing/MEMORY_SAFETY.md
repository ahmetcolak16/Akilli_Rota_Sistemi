# Bellek Güvenliği Raporu (Aşama 3)

## 1. Mevcut Ortam Araçları

- **Derleyici:** Windows TDM-GCC 9.2.0 (`gcc.exe (tdm64-1) 9.2.0`).
- **AddressSanitizer (ASan) / UndefinedBehaviorSanitizer (UBSan):** Bu Windows TDM-GCC 9.2.0 dağıtımında desteklenmiyor.
- **Valgrind:** Windows üzerinde kurulu değil.
- **WSL:** Sistemde kurulu bir Linux dağıtımı yok (`wsl --list --quiet` → kurulu dağıtım bulunamadı).

> **Şeffaflık notu:** ASan, UBSan ve Valgrind çalıştırılmadığı için **başarılı olarak raporlanmamıştır**.

## 2. Gerçekleştirilen Bellek Güvenliği Kontrolleri

1. **Kapsamlı Deterministik OOM Taraması (`tests/oom_hook.h` + `-DENABLE_OOM_HOOK`):**
   - `addUndirectedEdge`: Her iki tahsis noktası (`0` ve `1`) sırayla başarısız yapıldı; graf kenar sayısı değişmedi ve fonksiyon `0` döndürdü.
   - `dijkstraArray` ve `dijkstraHeap`: Çalıştırma sırasındaki **her bir** `malloc`/`calloc`/`realloc` tahsis noktası sırayla başarısız yapıldı; tüm durumlarda `ROUTE_ALLOC_ERROR`, `path=NULL`, `pathLength=0`, `totalCost=DBL_MAX` döndü.
   - `MinHeap` `realloc`: Başarısızlıkta `size=2`, `capacity=2` ve mevcut öğeler bozulmadan korundu.
   - **Sonuç:** **21/21 OOM kontrolü başarılı, 0 başarısız.**
2. **Çift serbest bırakma ve NULL güvenliği:** `freeGraph(NULL)`, `freeHeap(NULL)`, `freeResult(NULL)` ve art arda çift `freeResult()` doğrulandı.
3. **Sıkı derleyici denetimi:** `-std=c99 -Wall -Wextra -Wpedantic -O2` altında **0 hata, 0 uyarı**.

## 3. Linux / CI Sanitizer Betiği

Uzak depoya push yapmadan Linux veya CI ortamında ASan, UBSan ve Valgrind çalıştırmak için [`scripts/run_sanitizers.sh`](../../scripts/run_sanitizers.sh) hazırlandı.
