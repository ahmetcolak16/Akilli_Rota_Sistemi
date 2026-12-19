# Çalışma Ortamı ve Donanım Bilgileri (Aşama 1 Referans)

- **Tarih:** 2026-12-19
- **İşletim Sistemi:** Microsoft Windows 11 Home Single Language (10.0.26300, 64-bit)
- **İşlemci:** 12th Gen Intel(R) Core(TM) i5-12450H (8 çekirdek, 12 mantıksal işlemci, MaxClockSpeed 2000 MHz)
- **RAM:** 8.106.040 KB (~7,73 GiB görünür bellek)
- **C Derleyici:** `gcc.exe (tdm64-1) 9.2.0` (`C:\Program Files (x86)\Embarcadero\Dev-Cpp\TDM-GCC-64\bin\gcc.exe`)
- **CMake:** `C:\Program Files\CMake\bin\cmake.exe`
- **Git:** `git version 2.54.0.windows.1`
- **Python:** `Python 3.14.3`
- **Kabuk:** Windows PowerShell 5.1

## Depo ve Dal Bilgileri

- **Orijinal klasör (dokunulmadı):** `C:\Users\AHMET ÇOLAK\Desktop\Akilli_Rota_Sistemi` (`.git` dizini yok)
- **Çalışma kopyası (Git klonu):** `C:\Users\AHMET ÇOLAK\Desktop\Akilli_Rota_Sistemi_dev`
- **Uzak depo (fetch):** `https://github.com/ahmetcolak16/Akilli_Rota_Sistemi.git`
- **Uzak depo (push):** `DISABLED_NO_PUSH` (yanlışlıkla push yapılmasını önlemek için yerel olarak devre dışı bırakıldı)
- **Başlangıç commit (HEAD):** `65c083106057c771dd92ae522eefe7b5153a811f` (`Proje guncellendi`)
- **Geliştirme dalı:** `develop/route-system-enhancement`

## Derleme Bayrakları

- **Referans (orijinal `Makefile.win`):** `-std=c99`
- **Sıkı uyarı kontrolü:** `-std=c99 -Wall -Wextra -Wpedantic`
- **Referans benchmark derlemesi:** `-std=c99 -O2 -I. ... -lpsapi -lm`

## Veri Yapısı Boyutları (64-bit TDM-GCC 9.2.0)

- `sizeof(Graph)` = 16 bayt
- `sizeof(Edge)` = 64 bayt
- `sizeof(HeapNode)` = 16 bayt

## Ölçüm Yöntemi

- **Zamanlama:** Windows `QueryPerformanceCounter` / `QueryPerformanceFrequency` (milisaniye cinsinden).
- **Seed:** Sabit `42` (taşınabilir deterministik `xorshift64*` PRNG).
- **Isınma ve sıra dengeleme:** Her senaryoda ölçüm öncesi ısınma turları yapıldı; zamanlı turlarda `Array -> Heap` ve `Heap -> Array` sırası dönüşümlü olarak uygulandı.
- **Bellek:** `GetProcessMemoryInfo` (`WorkingSetSize` / `PeakWorkingSetSize`) ile süreç belleği ve `sizeof(Graph) + V*sizeof(Edge*) + 2E*sizeof(Edge)` ile teorik graf yapısı belleği ayrı ayrı raporlandı.
