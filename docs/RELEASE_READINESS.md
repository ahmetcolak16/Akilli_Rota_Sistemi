# Yayın Hazırlığı Kontrol Listesi (Son Kalite Kontrolü)

- [x] Temiz CMake Release derlemesi (0 hata, 0 uyarı) ve `ctest` (2/2 geçti, 0.71 s).
- [x] CLI uygulamasında 4 algoritma × 3 rota modu ve optimize CSR/Workspace yürütmesi doğrulandı.
- [x] Gerçek tarayıcı QA (`1440x900`): 0 konsol hatası, 0 başarısız istek, tüm 12 kombinasyon, animasyon iptal güvenliği, Bidirectional iki renkli görünüm ve `#benchmarkSection` yerleşimi doğrulandı.
- [x] README için 3 kaliteli ekran görüntüsü `docs/screenshots/` altına kaydedildi.
- [x] Orijinal `65c0831` vs nihai sürüm eşit koşullu karşılaştırması tamamlandı ve `dijkstraArrayCSR` `sparse_10000` regresyonu düzeltildi (`158.19 ms` → **`61.74 ms`**).
- [x] Bağlı liste oracle (**40.620/40.620**), CSR oracle (**40.620/40.620**), OOM (**65/65** + **42/42**), C–JS (**14.700/14.700** + **27/27**) geçti.
- [x] Güncel `gcov` kapsam ölçümleri (CSR modülleri dahil) tamamlandı.
- [x] `README.md`, `CHANGELOG.md`, `docs/KNOWN_LIMITATIONS.md` güncellendi; `LICENSE` eklenmedi.
- [x] Orijinal proje klasörü (`C:\Users\AHMET ÇOLAK\Desktop\Akilli_Rota_Sistemi`) değiştirilmedi.
- [x] GitHub'a push yapılmadı (`origin -> DISABLED_NO_PUSH`).
