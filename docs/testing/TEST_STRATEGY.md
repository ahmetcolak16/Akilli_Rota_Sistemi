# Test Stratejisi (Aşama 3)

Bu belge, Akıllı Rota Sistemi'nin doğruluk, dayanıklılık ve bellek güvenliğini sürekli olarak doğrulayan test mimarisini tanımlar.

## 1. Test Grupları (`tests/test_suite.c`)

Test altyapısı hafif, harici bağımlılıksız C99 modülleriyle kurulmuştur ve 8 ayrı test grubuna ayrılır:

1. **Graf İşlemleri (`1. Graph ops`):** `createGraph` sınırları, `addEdge`/`addUndirectedEdge` parametre ve uç doğrulamaları, `NaN`/`Inf`/negatif reddi.
2. **Maliyet Hesaplama (`2. Cost calc`):** Üç rota modu için **elle hesaplanmış** beklenen değerler (`FASTEST=103.20`, `ECONOMICAL=93.56`, `SAFEST=45.30`), `oracleEdgeCost` tutarlılığı, geçersiz mod/kenar reddi.
3. **Heap İşlemleri (`3. Heap ops`):** Geçersiz kapasite/öncelik reddi, dinamik genişletme, sıralı `extractMin`, boş heap sentinel değeri.
4. **Deterministik Dijkstra Doğruluğu (`4. Dijkstra determ.`):** Tek düğüm, iki düğüm, paralel kenarlar (tüm modlarda maliyet + fiziksel metrik), sıfır maliyetli kenarlar ve döngüler, yönlü/yönsüz/bağlantısız graflar, self-loop, eşit maliyetli alternatif yollar ve taşma senaryoları.
5. **Sonuç Nesnesi ve Bellek Yönetimi (`5. Result & mem`):** `createEmptyResult`, `getRouteStatusName`, `freeResult(NULL)` ve çift `freeResult` güvenliği.
6. **Ankara 35×35×3 Entegrasyon (`6. Ankara 35x35x3`):** 35 düğüm, 80 yönsüz kenar, tüm kaynak-hedef çiftleri × 3 rota modu × her algoritma = **7.350** bağımsız oracle karşılaştırması.
7. **Kapsamlı OOM Taraması (`7. OOM sweep`):** `tests/oom_hook.h` ile `addUndirectedEdge`, `MinHeap` `realloc` ve her algoritmanın çalışma sırasındaki **her bir** `malloc`/`calloc`/`realloc` noktası sırayla başarısız yapılır.
8. **Rastgele Graf Doğrulama (`8. Random fuzz`):** Sabit seed (`42, 123, 2026`), düğüm sayıları (`5, 10, 25, 50`), yoğunluklar (`0.15, 0.45, 0.80`), yönlü/yönsüz, bağlantılı/bağlantısız, paralel kenar içeren graflar ve 3 rota modu (**12.960** algoritma-oracle karşılaştırması).

## 2. Bağımsız Doğruluk Referansı (`tests/reference_oracle.c`)

- **Yalnızca test amaçlıdır;** üretim ikilisine bağlanmaz, kullanıcıya algoritma olarak sunulmaz ve performans karşılaştırmasına dahil edilmez.
- `cost.c` çağırmadan kendi bağımsız maliyet fonksiyonunu (`oracleEdgeCost`) uygular ve tüm-çiftler en kısa yolunu **Floyd-Warshall** ile hesaplar.
- `dijkstraArray` ve `dijkstraHeap` çıktıları hem maliyet hem yol geçerliliği hem de fiziksel metrikler açısından bu referansla doğrulanır.

## 3. Taşma (`ROUTE_OVERFLOW`) ve Ulaşılamaz (`ROUTE_UNREACHABLE`) Sözleşmesi

- `ROUTE_OK`: `start` → `target` arasında toplam maliyeti `< DBL_MAX` ve fiziksel metrikleri sonlu olan geçerli rota bulundu.
- `ROUTE_UNREACHABLE`: `start` → `target` arasında yol yok.
- `ROUTE_OVERFLOW`: Hedefe ulaşan tüm yollar temsil edilebilir maliyet sınırını aşıyor **veya** seçilen rotanın fiziksel metrikleri (`totalDistance`, `estimatedTime`, `totalFuel`) sonlu değil.
- İlgisiz/alternatif bir kenarda taşma oluşsa bile daha düşük maliyetli geçerli bir yol varsa algoritma **`ROUTE_OK`** döndürmelidir.

## 4. Aşama 4 Genişletilebilirliği

`tests/test_suite.c` içindeki `g_algorithms[]` tablosu `AlgorithmEntry` (`name`, `fn`) arayüzünü kullanır. Indexed Min-Heap Dijkstra ve Bidirectional Dijkstra eklendiğinde yalnızca bu tabloya iki satır eklenerek aynı 20.470+ teste otomatik olarak tabi tutulacaktır.

## 5. Tek Komutla Çalıştırma

```powershell
powershell -ExecutionPolicy Bypass -File scripts\run_tests.ps1
```

Linux/CI ortamında sanitizer çalıştırmak için:

```bash
bash scripts/run_sanitizers.sh
```
