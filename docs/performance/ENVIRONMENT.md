# Benchmark Ortamı ve Yapılandırması (Aşama 6)

- **Tarih:** 2026-12-19
- **İşletim Sistemi:** Microsoft Windows 11 Home Single Language (10.0.26300, 64-bit)
- **İşlemci:** 12th Gen Intel(R) Core(TM) i5-12450H (8 çekirdek, 12 mantıksal işlemci, MaxClockSpeed 2000 MHz)
- **RAM:** 8.106.040 KB (~7,73 GiB)
- **Derleyici:** `gcc.exe (tdm64-1) 9.2.0`
- **Derleme Bayrakları:** `-std=c99 -O2 -lm` (`-ffast-math` **kullanılmadı**; `NaN`/`Inf`/taşma kontrolleri aktiftir).
- **Zamanlayıcı:** Windows `QueryPerformanceCounter` / `QueryPerformanceFrequency` (milisaniye cinsinden).
- **Grafik Aracı:** Python 3.14.3, `matplotlib 3.10.8`.
- **Dal / Referans Commit'ler:**
  - Orijinal sürüm (Aşama 1): `65c083106057c771dd92ae522eefe7b5153a811f`
  - Doğruluğu geliştirilmiş (Aşama 4): `44f1ba3`
  - Optimize edilmiş (Aşama 5): `46726bc`
