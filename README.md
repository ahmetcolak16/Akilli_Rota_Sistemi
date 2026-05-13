# Akilli Rota Simulasyonu

Bu proje, sehir ici rota planlama problemini graf veri yapisi ve Dijkstra algoritmasi kullanarak cozen bir veri yapilari donem projesidir.

Projede Ankara benzeri bir sehir agi dugumler ve yollar seklinde modellenmistir. Kullanici baslangic ve hedef noktasi secerek farkli rota modlarina gore en uygun rotayi hesaplayabilir.

## Kullanilan Veri Yapilari

- Graf
- Bagli liste
- Dizi
- Min-Heap
- Oncelikli kuyruk mantigi

## Kullanilan Algoritmalar

- Dizi tabanli Dijkstra
- Heap tabanli Dijkstra

## Rota Modlari

- En hizli rota
- En guvenli rota
- En ekonomik rota

## Performans Testi

Bu projede 35 dugumlu sehir grafi demo amaciyla kullanilmistir. Algoritmalar arasindaki performans farkini daha net gozlemlemek icin ayrica 100, 500, 1000 ve 10000 dugumlu yapay bagli graf testleri olusturulmustur.

Performans testi bolumunde 35, 100, 500, 1000 ve 10000 dugumlu bagli yapay graflar olusturulur. 35 dugumlu graf gercekci demo senaryosu icin, daha buyuk graflar ise dizi tabanli Dijkstra ile heap tabanli Dijkstra algoritmalarinin performans farkini gostermek icin kullanilir.

Performans testi menuden calistirilabilir. Testte dizi tabanli Dijkstra ve heap tabanli Dijkstra ayni baslangic ve hedef dugumleri uzerinde karsilastirilir.

Performans testi ciktisinda verilen sureler, tek calistirma suresi degil; her algoritmanin belirli tekrar sayisi kadar calistirilmasi sonucunda elde edilen ortalama suredir. Bu yontem, kucuk graf boyutlarinda olcum hassasiyetini artirmak icin tercih edilmistir.

35 dugumlu demo grafinda tek calistirma sureleri cok dusuk cikabildigi icin algoritma performans karsilastirmasi ayri performans testi modulunde coklu tekrar yontemiyle yapilmistir.

Ornek performans testi ciktisi:

```text
================================================================================================================
                                      PERFORMANS TESTI SONUCLARI
================================================================================================================
Not:
- Sureler milisaniye cinsinden ortalama calisma suresidir.
- Her algoritma belirtilen tekrar sayisi kadar calistirilmis ve ortalama deger hesaplanmistir.
- 35 dugumlu graf demo boyutunu, buyuk graflar performans karsilastirmasini temsil eder.

----------------------------------------------------------------------------------------------------------------
 Dugum Sayisi | Ek Kenar Sayisi | Tekrar | Dizi Ort. Sure (ms) | Heap Ort. Sure (ms) | Daha Hizli Yontem
----------------------------------------------------------------------------------------------------------------
           35 |             105 |  20000 |           0.00684248 |           0.00578579 | Heap
          100 |             300 |  10000 |           0.02114386 |           0.01284398 | Heap
          500 |            1500 |   3000 |           0.32988130 |           0.08303600 | Heap
         1000 |            3000 |   1000 |           0.83865190 |           0.14917050 | Heap
        10000 |           30000 |     30 |         241.33068667 |           5.20439000 | Heap
----------------------------------------------------------------------------------------------------------------

GENEL YORUM:
- Kucuk graflarda dizi ve heap tabanli Dijkstra arasindaki fark daha sinirlidir.
- Dugum sayisi arttikca heap tabanli Dijkstra belirgin sekilde daha avantajli hale gelmistir.
- Bu sonuc, dizi tabanli Dijkstra'nin O(V^2), heap tabanli Dijkstra'nin ise seyrek graflarda
  yaklasik O(V log V) davranis gostermesiyle uyumludur.

================================================================================================================
```

## Calistirma

C projesi Dev-C++ veya GCC ile derlenebilir.

Ornek:

```bash
gcc main.c graph.c data.c cost.c dijkstra_array.c dijkstra_heap.c heap.c result.c performance_test.c -o akilli_rota

./akilli_rota
```

## Teslim Notu

Final teslimde kaynak kodlarla birlikte tek ana calistirilabilir dosya olarak akilli_rota.exe kullanilmalidir. Ara derleme dosyalari (*.o) ve test amacli eski exe dosyalari teslim paketine dahil edilmeyebilir.
