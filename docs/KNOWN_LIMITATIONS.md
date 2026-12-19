# Bilinen Sınırlamalar

## Yayını Engelleyen Kritik Sorunlar
- **Yok.** Bilinen doğruluk hatası, derleme hatası/uyarısı veya başarısız test bulunmamaktadır.

## Yayını Engellemeyen Teknik Sınırlamalar
1. **Sanitizer / Valgrind:** Windows TDM-GCC 9.2.0 ortamında ASan, UBSan ve Valgrind mevcut değildir; WSL'de Linux dağıtımı yüklü değildir. `.github/workflows/ci.yml` ve `scripts/run_sanitizers.sh` Linux/CI ortamında çalıştırılmak üzere hazırdır.
2. **Dar ekran taşması:** Gerçek tarayıcı QA kontrolünde `1440x900` görünümü kusursuz geçmiş, `1024x900` görünümünde ise yaklaşık `31px` yatay taşma gözlemlenmiştir.
3. **CMake + TDM-GCC Türkçe yol:** `mingw32-make.exe` Türkçe karakter (`Ç`) içeren yolda kural hatası vermektedir. Windows 8.3 kısa yol (`C:\Users\AHMETO~1\...`) veya ASCII dizin ile CMake Release derlemesi ve `ctest` (%100 geçti) sorunsuz çalışır.
4. **Yoğun 1.000 örneklemi:** `dense_1000_p05` senaryosu yalnızca `seed=42` üzerinde `10` çiftle ölçülmüştür.
5. **Kapsam hedefleri:** Temel algoritma/CSR/heap modüllerinde dal yürütme `%98–%100` düzeyindedir; ancak bazı savunma kontrolleri (`SIZE_MAX`, `INT_MAX/2`) ve terminal yazdırma fonksiyonları (`result.c`, `graph.c`) nedeniyle bazı modüllerde satır/dal-alınan yüzdeleri `%95`/`%85` altındadır.
6. **Performans veri ayrımı:** `docs/performance/charts/` ve `generated_data.js` Aşama 6 (`5688064`) ölçüm serisini korur; son `dijkstraArrayCSR` düzeltmesi README Tablo 1'de ayrı olarak gösterilmiştir.

## Gelecekte Değerlendirilebilecek İyileştirmeler (Bu Kapsamda Uygulanmadı)
- Linux CI ortamında ASan/UBSan/Valgrind çalıştırılması.
- `1024px` ve `768px` görünümlerdeki `31px` yatay taşmanın giderilmesi.
- CSR oluşturulduktan sonra büyük graflarda bağlı listenin isteğe bağlı serbest bırakılması için kolaylık API'si.
