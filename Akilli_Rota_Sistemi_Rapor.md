# Akıllı Rota Simülasyonu Proje Raporu

## Kapak Bilgileri

| Bilgi | Açıklama |
|---|---|
| Ders | BMT210 Veri Yapıları |
| Proje Adı | Akıllı Rota Simülasyonu |
| Konu | Graf Veri Yapısı ve Dijkstra Algoritması ile Rota Planlama |
| Üniversite | Gazi Üniversitesi |
| Fakülte | Teknoloji Fakültesi |
| Bölüm | Bilgisayar Mühendisliği |
| Yıl | 2026 |

**Öğrenciler**

- Ahmet Çolak - 24181616019
- Eren Umuç - 24181617009

---

## 1. Giriş

Şehir içi rota planlama problemi, günlük yaşamda sık karşılaşılan ve tek bir ölçüte indirgenmesi zor olan bir problemdir. Gerçek hayatta rota seçimi yalnızca en kısa mesafeye göre yapılmaz. Trafik yoğunluğu, yol çalışması, kaza riski, ortalama hız ve yakıt tüketimi gibi faktörler de rota kararını doğrudan etkiler. Bu nedenle rota planlama sistemlerinde yolun uzunluğu kadar, yolun koşulları ve seçilen rota amacına göre oluşan toplam maliyet de önemlidir.

Bu proje, şehir içi rota planlama problemini graf veri yapısı üzerinde modellemektedir. Projede konumlar graf düğümleri, konumlar arasındaki yollar ise graf kenarları olarak temsil edilmiştir. Kenarlar yalnızca bağlantı bilgisini değil; mesafe, ortalama hız, trafik yoğunluğu, yol çalışması durumu, kaza riski ve yakıt tüketimi gibi rota kararını etkileyen değerleri de taşımaktadır.

Projenin temel algoritmik yaklaşımı Dijkstra algoritmasına dayanmaktadır. Aynı rota problemi iki farklı uygulama biçimiyle ele alınmıştır: dizi tabanlı Dijkstra ve heap tabanlı Dijkstra. Böylece yalnızca rota bulma işlemi değil, veri yapısı seçiminin algoritma performansı üzerindeki etkisi de incelenmiştir.

## 2. Problem Tanımı

Projede çözülen problem, seçilen başlangıç konumundan seçilen hedef konuma kadar en uygun rotanın hesaplanmasıdır. Kullanıcı program menüsü üzerinden başlangıç ve hedef düğümleri seçebilmekte, sistem ise bu iki düğüm arasındaki rotayı farklı rota modlarına göre değerlendirmektedir.

Şehir ağı düğümler ve kenarlar şeklinde modellenmiştir. Her düğüm bir konumu, her kenar ise iki konum arasındaki yolu ifade eder. `graph.h` dosyasında tanımlanan `Edge` yapısına göre her kenar aşağıdaki bilgileri taşır:

| Kenar Alanı | Açıklama |
|---|---|
| `destination` | Kenarın ulaştığı hedef düğüm |
| `distance` | Yolun kilometre cinsinden uzunluğu |
| `averageSpeed` | Yol üzerindeki ortalama hız |
| `trafficDensity` | Trafik yoğunluğu |
| `roadWork` | Yol çalışması olup olmadığı |
| `accidentRisk` | Kaza riski değeri |
| `fuelConsumption` | Tahmini yakıt tüketimi değeri |
| `next` | Komşuluk listesindeki sonraki kenar |

Sistem, seçilen rota moduna göre her kenar için ağırlıklı bir maliyet hesaplar. Daha sonra Dijkstra algoritması bu maliyetleri kullanarak toplam maliyeti en düşük rotayı bulur. Rota sonucu yalnızca düğüm listesinden oluşmaz; toplam maliyet, toplam mesafe, tahmini süre, toplam yakıt tüketimi, ziyaret edilen düğüm sayısı, gevşetme sayısı ve çalışma süresi gibi bilgiler de sonuç yapısında tutulur.

## 3. Projenin Amacı ve Kapsamı

Bu projenin amaçları şunlardır:

- Şehir içi rota planlama problemini graf veri yapısıyla modellemek
- Dijkstra algoritmasını uygulamak
- Dizi tabanlı Dijkstra ile heap tabanlı Dijkstra algoritmasını karşılaştırmak
- Veri yapısı seçiminin performansa etkisini göstermek
- Farklı graf boyutlarında performans testi yapmak
- Çok kriterli rota maliyet modeli kullanmak

Projenin kapsamı, 35 düğümlü demo şehir grafı ve farklı boyutlarda oluşturulan yapay bağlı graflar üzerinde rota hesaplama ve performans karşılaştırması yapılmasını içerir. Demo şehir grafı `data.c` dosyasında tanımlanmıştır ve Ankara benzeri konum adları kullanılarak hazırlanmıştır. Performans karşılaştırması için `performance_test.c` dosyasında 35, 100, 500, 1000 ve 10000 düğümlü yapay bağlı graflar oluşturulmaktadır.

Projede rota hesaplama işlemi üç rota modu üzerinden yapılmaktadır:

- En hızlı rota
- En ekonomik rota
- En güvenli rota

## 4. Kullanılan Veri Yapıları

### 4.1 Graf

Graf, rota planlama problemi için doğal bir modeldir. Çünkü şehir içi ulaşım ağı, konumlar ve bu konumlar arasındaki yollar şeklinde düşünülebilir. Projede konumlar düğüm, yollar ise kenar olarak modellenmiştir. `Graph` yapısı toplam düğüm sayısını ve her düğümün komşuluk listesini tutan `adjacencyList` alanını içerir.

`graph.c` dosyasında graf oluşturma, tek yönlü kenar ekleme, çift yönlü kenar ekleme, grafı yazdırma ve graf belleğini temizleme işlemleri bulunmaktadır. Demo haritada yollar `addUndirectedEdge` fonksiyonu ile çift yönlü olarak eklenmiştir.

### 4.2 Bağlı Liste

Projede graf, adjacency list yaklaşımıyla tutulmaktadır. Her düğümün komşu yolları bağlı liste mantığıyla saklanır. `Edge` yapısındaki `next` alanı, aynı kaynak düğümden çıkan bir sonraki kenara erişmek için kullanılır.

Bu yaklaşım, özellikle seyrek graflarda tüm düğüm çiftleri için ayrı bir matris tutmaya gerek bırakmadığı için uygun bir tercihtir. Rota hesaplama sırasında algoritmalar, işlenen düğümün komşu kenarlarını bu liste üzerinden dolaşır.

### 4.3 Dizi

Dijkstra algoritmalarında çeşitli ara bilgilerin tutulması için diziler kullanılmaktadır. Dizi tabanlı Dijkstra uygulamasında `dist`, `visited` ve `previous` dizileri vardır. Bu diziler sırasıyla düğümlerin bilinen en düşük maliyetlerini, ziyaret edilip edilmediğini ve rota geri kurulumunda kullanılacak önceki düğüm bilgisini tutar.

Heap tabanlı Dijkstra uygulamasında da `dist` ve `previous` dizileri kullanılmaktadır. Ayrıca `DijkstraResult` yapısında rota düğümlerini tutmak için dinamik bir `path` dizisi yer alır.

### 4.4 Min-Heap

Heap tabanlı Dijkstra uygulamasında minimum maliyetli düğümün daha verimli seçilebilmesi için min-heap kullanılmıştır. `heap.h` dosyasında `HeapNode` ve `MinHeap` yapıları tanımlıdır. `HeapNode`, düğüm numarasını ve o düğüme ait mevcut maliyet değerini taşır. `MinHeap` ise heap düğümlerini tutan dinamik dizi, mevcut eleman sayısı ve kapasite bilgisini içerir.

`heap.c` dosyasında heap oluşturma, heap'e eleman ekleme, minimum elemanı çıkarma, heap'in boş olup olmadığını kontrol etme ve belleği temizleme fonksiyonları yer almaktadır. Heap kapasitesi dolduğunda `realloc` ile genişletilmektedir.

### 4.5 Öncelikli Kuyruk Mantığı

Min-heap yapısı, projede öncelikli kuyruk mantığıyla kullanılmaktadır. Daha düşük maliyetli düğümler heap içinde daha yüksek önceliğe sahiptir ve algoritma tarafından daha önce işlenir. Heap tabanlı Dijkstra uygulamasında `decreaseKey` fonksiyonu yerine yeni maliyet değeri heap'e tekrar eklenmekte, güncel olmayan kayıtlar çıkarma aşamasında kontrol edilerek atlanmaktadır. Bu yaklaşım kodda "lazy deletion" mantığıyla uygulanmıştır.

## 5. Sistem Tasarımı ve Dosya Yapısı

Proje modüler bir yapıda geliştirilmiştir. Algoritma uygulamaları, graf işlemleri, maliyet hesabı, sonuç yazdırma ve performans testi ayrı dosyalarda tutulmuştur. Bu yapı, her modülün sorumluluğunu daha açık hale getirmekte ve kodun okunabilirliğini artırmaktadır.

| Dosya | Görevi |
|---|---|
| `main.c` | Ana menü, kullanıcı seçimi ve program akışı |
| `graph.c / graph.h` | Graf yapısı, kenar ekleme ve temel graf işlemleri |
| `data.c / data.h` | Demo şehir grafı ve konum bilgileri |
| `cost.c / cost.h` | Rota maliyet hesaplamaları |
| `dijkstra_array.c / dijkstra_array.h` | Dizi tabanlı Dijkstra algoritması |
| `dijkstra_heap.c / dijkstra_heap.h` | Heap tabanlı Dijkstra algoritması |
| `heap.c / heap.h` | Min-Heap yapısı ve heap işlemleri |
| `result.c / result.h` | Rota sonuçlarının tutulması, yazdırılması ve karşılaştırılması |
| `performance_test.c / performance_test.h` | Performans testi ve algoritma karşılaştırması |
| `route_mode.h` | Rota modlarının tanımlanması |

`main.c` dosyasında programın ana menüsü yer alır. Menü üzerinden rota hesaplama, grafı yazdırma, konumları yazdırma, örnek rota bilgisini gösterme, performans testi çalıştırma ve çıkış seçenekleri sunulur. Rota hesaplama seçeneğinde aynı başlangıç ve hedef için üç rota modu da çalıştırılır ve dizi tabanlı Dijkstra ile heap tabanlı Dijkstra sonuçları karşılaştırılır.

Projede ayrıca `Akilli_Rota_Sistemi_HTML` klasörü bulunmaktadır. Bu klasör, kaynak kodlardan ayrı bir görsel demo/arayüz niteliğindedir. `map_viewer.html`, `map_viewer.css` ve `map_viewer.js` dosyalarıyla rota görselleştirme ve simülasyon arayüzü hazırlanmıştır. Raporun ana teknik değerlendirmesi C kaynak kodları üzerinden yapılmıştır.

## 6. Rota Maliyet Modeli

Rota maliyeti yalnızca mesafeye göre hesaplanmamaktadır. `cost.c` dosyasında yer alan `calculateBaseTime` ve `calculateCost` fonksiyonları, her kenarın rota seçimine etkisini hesaplamak için kullanılmaktadır.

`calculateBaseTime` fonksiyonu yolun temel süresini dakika cinsinden hesaplar:

```text
temel süre = mesafe / ortalama hız * 60
```

Ortalama hız değeri geçersizse veya kenar bilgisi yoksa fonksiyon çok büyük bir değer döndürerek bu kenarın tercih edilmesini engeller.

`calculateCost` fonksiyonu, seçilen rota moduna göre kenarın ağırlıklı maliyetini hesaplar. Bu maliyet fiziksel süre veya doğrudan yakıt değeri değildir; Dijkstra algoritmasının rota seçimi yaparken kullandığı ağırlıklı karar puanıdır. Maliyet hesabında temel süre, trafik cezası, yol çalışması cezası, kaza riski cezası ve yakıt cezası birlikte değerlendirilir.

Kullanılan genel maliyet yapısı şu şekildedir:

```text
toplam maliyet =
    temel süre * zaman katsayısı
  + trafik cezası
  + yol çalışması cezası
  + kaza riski cezası
  + yakıt cezası
```

Kodda kullanılan rota modu katsayıları aşağıdaki gibidir:

| Rota Modu | Zaman Katsayısı | Trafik Katsayısı | Yol Çalışması Cezası | Kaza Riski Katsayısı | Yakıt Katsayısı |
|---|---:|---:|---:|---:|---:|
| `FASTEST` | 8.0 | 3.0 | 4.0 | 1.0 | 5.0 |
| `ECONOMICAL` | 1.0 | 0.5 | 1.0 | 0.3 | 100.0 |
| `SAFEST` | 1.0 | 0.5 | 25.0 | 35.0 | 1.0 |

### En Hızlı Rota

En hızlı rota modunda süre en baskın kriterdir. Trafik etkisi de önemli bir bileşen olarak değerlendirilir. Bu modda zaman katsayısı yüksek tutulduğu için ortalama hız ve mesafe üzerinden hesaplanan temel süre rota seçiminde belirleyici hale gelir.

### En Güvenli Rota

En güvenli rota modunda kaza riski ve yol çalışması daha fazla dikkate alınır. `SAFEST` modunda yol çalışması cezası ve kaza riski katsayısı diğer modlara göre daha yüksektir. Bu nedenle daha kısa veya daha hızlı görünen bir yol, güvenlik riski yüksekse daha yüksek maliyet alabilir.

### En Ekonomik Rota

En ekonomik rota modunda yakıt tüketimi daha baskın hale getirilmiştir. `ECONOMICAL` modunda yakıt katsayısı 100.0 olarak belirlenmiştir. Yakıt miktarı, kenar mesafesi ve yakıt tüketimi değeri kullanılarak hesaplanır:

```text
yakıt miktarı = mesafe * yakıt tüketimi / 100
```

Bu yaklaşım, ekonomik rota modunda yakıt tüketimi düşük yolların daha avantajlı hale gelmesini sağlar.

## 7. Algoritmik Yaklaşım

Projede aynı rota problemi iki farklı Dijkstra uygulamasıyla çözülmüştür. Her iki algoritma da graf kenarları için `calculateCost` fonksiyonundan dönen ağırlıklı maliyet değerini kullanır. Böylece seçilen rota modu değiştiğinde algoritmanın değerlendirdiği kenar ağırlıkları da değişir.

### 7.1 Dizi Tabanlı Dijkstra

Dizi tabanlı Dijkstra uygulaması `dijkstra_array.c` dosyasında yer almaktadır. Bu yaklaşımda her adımda ziyaret edilmemiş düğümler arasında en düşük maliyet değerine sahip düğüm doğrusal tarama ile seçilir. Bu işlem `findMinDistVertex` yardımcı fonksiyonu ile yapılır.

Bu yöntemin uygulanması daha basittir. Küçük graf boyutlarında yeterli performans gösterebilir. Ancak düğüm sayısı büyüdükçe, minimum maliyetli düğümü bulmak için yapılan doğrusal taramalar toplam çalışma süresini artırır. Seyrek graflarda dizi tabanlı yaklaşım için yaklaşık `O(V^2)` davranışı beklenir.

Algoritma çalışması sırasında `dist`, `visited` ve `previous` dizilerini kullanır. Hedef düğüme ulaşıldıktan sonra `previous` dizisi üzerinden rota geri kurulur ve sonuç yapısına aktarılır.

### 7.2 Heap Tabanlı Dijkstra

Heap tabanlı Dijkstra uygulaması `dijkstra_heap.c` dosyasında yer almaktadır. Bu yaklaşımda minimum maliyetli düğüm, min-heap üzerinden seçilir. Böylece minimum düğüm seçimi dizi üzerinde doğrusal tarama yapmak yerine öncelikli kuyruk mantığıyla gerçekleştirilir.

Kodda `createMinHeap`, `insertHeap`, `extractMin`, `isHeapEmpty` ve `freeHeap` fonksiyonları kullanılmaktadır. Yeni ve daha düşük bir maliyet bulunduğunda ilgili düğüm heap'e eklenir. Güncel olmayan heap kayıtları, çıkarma aşamasında mevcut `dist` değeriyle karşılaştırılarak atlanır.

Heap tabanlı yaklaşımın büyük ve seyrek graflarda daha avantajlı olması beklenir. Kodda sonuç karşılaştırma bölümünde heap tabanlı Dijkstra için teorik karmaşıklık `O((V + E) log V)` olarak yazdırılmaktadır. Seyrek graflarda bu davranış yaklaşık `O(V log V)` olarak değerlendirilebilir. Performans testleri bu teorik beklentiyi deneysel olarak desteklemektedir; ancak bu sonuç matematiksel bir kanıt değil, belirli çalıştırma koşullarında elde edilmiş deneysel gözlemdir.

## 8. Test Senaryoları

### 8.1 Demo Grafı

Demo grafı `data.c` dosyasında `loadSampleMap` fonksiyonu içinde oluşturulmuştur. Projede 35 düğümlü şehir grafı kullanılmaktadır. Düğümler arasında Kızılay, Ulus, Sıhhiye, Söğütözü, AŞTİ, Çankaya, Dikimevi, Batıkent, Bilkent, ODTÜ, İncek ve Gölbaşı gibi konum adları yer almaktadır.

Demo grafındaki yollar `addUndirectedEdge` fonksiyonuyla çift yönlü olarak eklenmiştir. Her yol için mesafe, ortalama hız, trafik yoğunluğu, yol çalışması durumu, kaza riski ve yakıt tüketimi değerleri tanımlanmıştır.

`main.c` dosyasında örnek test rotaları kullanıcıya bilgi olarak sunulmaktadır:

- Kızılay -> Gölbaşı
- Ulus -> İncek
- Gazi -> Çankaya
- AŞTİ -> Pursaklar
- Dikimevi -> Ostim
- Etimesgut -> Mamak
- Batıkent -> Bilkent
- Eryaman -> Cebeci
- Keçiören -> ODTÜ
- Söğütözü -> Gölbaşı

### 8.2 Performans Test Grafikleri

Performans testleri `performance_test.c` dosyasında tanımlanmıştır. Yapay bağlı graflar `generateRandomConnectedGraph` fonksiyonu ile oluşturulur. Önce grafın bağlı kalması için ardışık düğümler arasında zincir bağlantılar kurulur. Daha sonra belirtilen sayıda ek rastgele çift yönlü kenar eklenir.

Rastgele kenarlar oluşturulurken kodda kullanılan aralıklar şunlardır:

| Özellik | Kullanılan Aralık veya Değer |
|---|---|
| Mesafe | 1.0 - 50.0 |
| Ortalama hız | 30.0 - 120.0 |
| Trafik yoğunluğu | 0.0 - 1.0 |
| Yol çalışması | 0 veya 1 |
| Kaza riski | 0.0 - 1.0 |
| Yakıt tüketimi | 5.0 - 10.0 |

Performans testinde kullanılan gerçek test boyutları, ek kenar sayıları ve tekrar sayıları aşağıdaki gibidir:

| Düğüm Sayısı | Ek Kenar Sayısı | Tekrar Sayısı | Başlangıç | Hedef | Rota Modu |
|---:|---:|---:|---:|---:|---|
| 35 | 105 | 20000 | 0 | 34 | `FASTEST` |
| 100 | 300 | 10000 | 0 | 99 | `FASTEST` |
| 500 | 1500 | 3000 | 0 | 499 | `FASTEST` |
| 1000 | 3000 | 1000 | 0 | 999 | `FASTEST` |
| 10000 | 30000 | 30 | 0 | 9999 | `FASTEST` |

Süreler tek çalıştırma sonucu değil, her algoritmanın belirtilen tekrar sayısı kadar çalıştırılmasıyla elde edilen ortalama çalışma süreleridir. Bu yöntem, özellikle küçük graf boyutlarında ölçüm hassasiyetini artırmak için kullanılmıştır.

## 9. Performans Analizi ve Karşılaştırma

Performans değerleri, rapor hazırlanırken `akilli_rota.exe` üzerinden performans testi menüsü çalıştırılarak alınmıştır. Performans test grafikleri rastgele üretildiği için farklı çalıştırmalarda süre değerleri değişebilir. Aşağıdaki tablo, bu rapor hazırlanırken alınan gerçek terminal çıktısını göstermektedir.

| Düğüm Sayısı | Dizi Ortalama Süre (ms) | Heap Ortalama Süre (ms) | Daha Hızlı Yöntem |
|---:|---:|---:|---|
| 35 | 0.00184211 | 0.00216295 | Dizi |
| 100 | 0.01386759 | 0.01258609 | Heap |
| 500 | 0.02032917 | 0.00678377 | Heap |
| 1000 | 1.69346640 | 0.32960690 | Heap |
| 10000 | 12.38934000 | 0.56246000 | Heap |

Küçük graf boyutlarında dizi ve heap tabanlı Dijkstra arasındaki fark sınırlı olabilir. Bu çalıştırmada 35 düğümlü graf için dizi tabanlı yöntem çok küçük bir farkla daha hızlı ölçülmüştür. Bu durum, küçük graf boyutlarında heap yönetim maliyetinin doğrusal taramaya göre her zaman avantaj sağlamayabileceğini göstermektedir.

Düğüm sayısı arttıkça heap tabanlı Dijkstra daha avantajlı hale gelmiştir. 100, 500, 1000 ve 10000 düğümlü testlerde heap tabanlı yöntem daha düşük ortalama süre üretmiştir. Bu durum, minimum maliyetli düğüm seçiminin heap yapısıyla daha verimli yapılmasıyla ilişkilidir.

Sonuçlar teorik karmaşıklık beklentisiyle uyumludur. Dizi tabanlı Dijkstra'da minimum düğüm seçimi doğrusal tarama ile yapıldığı için düğüm sayısı büyüdükçe maliyet artar. Heap tabanlı Dijkstra'da ise öncelikli kuyruk mantığı minimum düğüm seçimini daha verimli hale getirir. Bununla birlikte, bu performans sonuçları matematiksel kanıt değil, belirli donanım ve belirli rastgele graf üretimi koşullarında elde edilen deneysel destek niteliğindedir.

## 10. Programın Çalıştırılması

Ana çalıştırılabilir dosya:

```text
akilli_rota.exe
```

Dev-C++ üzerinden çalıştırmak için proje dosyası açılır ve **Compile & Run** seçeneği kullanılır. Proje içinde `Proje1.dev` dosyası ve Dev-C++ tarafından oluşturulmuş `Makefile.win` dosyası bulunmaktadır. `Makefile.win` içinde çıktı dosyası `akilli_rota.exe` olarak tanımlanmıştır.

README dosyasında verilen GCC derleme örneği aşağıdaki gibidir:

```bash
gcc main.c graph.c data.c cost.c dijkstra_array.c dijkstra_heap.c heap.c result.c performance_test.c -o akilli_rota

./akilli_rota
```

Windows ortamında derleme çıktısı `akilli_rota.exe` olarak oluşturulabilir. Program çalıştırıldığında ana menü üzerinden rota hesaplama, graf ve konum bilgilerini yazdırma, örnek rota bilgisini görüntüleme ve performans testi çalıştırma seçenekleri kullanılabilir.

## 11. Görev Dağılımı

### Ahmet Çolak - 24181616019

- Proje fikrinin şekillendirilmesi ve rota simülasyonu senaryosunun oluşturulması
- Graf tabanlı şehir modeli mantığının planlanması
- Dizi tabanlı Dijkstra algoritmasının incelenmesi ve test edilmesi
- Performans karşılaştırma modülünün hazırlanması ve kontrol edilmesi
- `performance_test.c` ve `performance_test.h` dosyaları üzerinden farklı graf boyutlarında test sisteminin oluşturulması
- 35, 100, 500, 1000 ve 10000 düğümlü graf testlerinin değerlendirilmesi
- Dizi tabanlı Dijkstra ve heap tabanlı Dijkstra sonuçlarının karşılaştırılması
- Performans tablosunun ve terminal çıktılarının düzenlenmesi
- Sunumda kullanılacak performans yorumlarının hazırlanması
- README ve final teslim paketi düzenlemelerine katkı sağlanması

### Eren Umuç - 24181617009

- Heap tabanlı Dijkstra algoritmasının geliştirilmesi ve test edilmesi
- Min-Heap veri yapısının düzenlenmesi
- Rota maliyet fonksiyonlarının uygulanması ve kontrol edilmesi
- Heap tabanlı algoritma çıktılarının dizi tabanlı algoritma ile tutarlılığının kontrol edilmesi
- Rota hesaplama sonuçlarında mesafe, süre, maliyet ve yakıt değerlerinin doğrulanması
- Demo şehir grafı üzerindeki rota senaryolarının test edilmesi
- HTML görsel arayüz ve demo sayfası düzenlemelerine katkı sağlanması
- Kod temizliği ve final proje dosyalarının düzenlenmesine katkı sağlanması

### Ortak Çalışmalar

- Proje kapsamının belirlenmesi
- Kullanılacak veri yapılarının seçilmesi
- Rota modlarının belirlenmesi
- Test senaryolarının oluşturulması
- Algoritma çıktılarının karşılaştırılması
- Performans sonuçlarının yorumlanması
- Sunum ve rapor içeriğinin hazırlanması
- Final teslim öncesi kod ve dosya temizliği

## 12. Sonuç ve Değerlendirme

Bu projede şehir içi rota planlama problemi graf veri yapısı ile modellenmiştir. Konumlar düğüm, yollar ise kenar olarak temsil edilmiştir. Her kenarın mesafe, hız, trafik yoğunluğu, yol çalışması, kaza riski ve yakıt tüketimi gibi özellikler taşıması, rota seçiminin yalnızca en kısa mesafe yaklaşımına bağlı kalmadan daha gerçekçi bir maliyet modeli üzerinden yapılmasını sağlamıştır.

Dijkstra algoritması dizi ve heap tabanlı iki farklı yaklaşımla uygulanmıştır. Dizi tabanlı yaklaşım daha basit bir uygulama sunarken, heap tabanlı yaklaşım minimum maliyetli düğüm seçimini min-heap üzerinden daha verimli hale getirmiştir. Performans testleri, küçük graf boyutlarında farkın sınırlı olabileceğini; büyük graf boyutlarında ise heap tabanlı yaklaşımın daha avantajlı hale geldiğini göstermiştir.

Proje, veri yapısı seçiminin algoritma performansı üzerinde doğrudan etkili olduğunu göstermektedir. Aynı algoritmik problem, kullanılan yardımcı veri yapısına bağlı olarak farklı performans özellikleri gösterebilmektedir. Bu yönüyle proje, graf modelleme, Dijkstra algoritması, min-heap kullanımı ve deneysel performans karşılaştırması açısından Veri Yapıları dersi kapsamına uygun bir uygulama sunmaktadır.

## 13. Kaynakça / Kullanılan Kaynaklar

- Proje kaynak kodları: `main.c`, `graph.c`, `graph.h`, `data.c`, `data.h`, `cost.c`, `cost.h`, `dijkstra_array.c`, `dijkstra_array.h`, `dijkstra_heap.c`, `dijkstra_heap.h`, `heap.c`, `heap.h`, `result.c`, `result.h`, `performance_test.c`, `performance_test.h`, `route_mode.h`
- Proje açıklama dosyaları: `README.md`, `00_PROJE_BILGILERI.md`
- BMT210 Veri Yapıları dersi kapsamında işlenen graf veri yapısı, bağlı liste, dizi, öncelikli kuyruk ve Dijkstra algoritması konuları
- C programlama dili ve Dev-C++ geliştirme ortamı

