# Bilinen Sınırlamalar

## Yayını Engelleyen Kritik Sorunlar
- **Yok.** Bilinen doğruluk hatası, derleme hatası/uyarısı veya başarısız test bulunmamaktadır.

## Yayını Engellemeyen Teknik Sınırlamalar
1. **Sanitizer / Valgrind:** Windows TDM-GCC 9.2.0 ortamında ASan, UBSan ve Valgrind mevcut değildir; WSL'de Linux dağıtımı yüklü değildir. `.github/workflows/ci.yml` ve `scripts/run_sanitizers.sh` Linux/CI ortamında çalıştırılmak üzere hazırdır.
2. **Görsel tarayıcı otomasyonu:** `Akilli_Rota_Sistemi_HTML/map_viewer.html` Node.js üzerinde **14.727** çapraz doğrulama ve sözdizimi testiyle doğrulanmış ancak başsız/gerçek tarayıcı tıklama ve ekran görüntüsü testi bu oturumda yürütülmemiştir.
3. **CMake + TDM-GCC Türkçe yol:** `mingw32-make.exe` Türkçe karakter (`Ç`) içeren yolda kural hatası vermiştir (`CMake` yapılandırması başarılı). Doğrudan `gcc` veya ASCII bir çalışma yolu sorunsuz çalışır.
4. **Yoğun 1.000 örneklemi:** `dense_1000_p05` senaryosu yalnızca `seed=42` üzerinde `10` çiftle ölçülmüştür.
5. **Kapsam hedefleri:** Temel algoritma ve heap modüllerinde dal yürütme %99–100 düzeyinde olsa da bazı savunma kontrolleri (`SIZE_MAX`, `INT_MAX/2`) ve terminal yazdırma fonksiyonları (`result.c`, `graph.c`) nedeniyle mutlak satır/dal-alınan yüzdeleri bazı modüllerde %95/%85 altındadır.
6. **Lisans dosyası:** Depoda mevcut bir `LICENSE` dosyası bulunmamaktadır; kullanıcı adına yeni lisans eklenmemiştir.

## Gelecekte Değerlendirilebilecek İyileştirmeler (Bu Kapsamda Uygulanmadı)
- Linux CI ortamında ASan/UBSan/Valgrind ve gerçek tarayıcı E2E (Playwright/Puppeteer) testlerinin çalıştırılması.
- CSR oluşturulduktan sonra büyük graflarda bağlı listenin isteğe bağlı serbest bırakılması için kolaylık API'si.
