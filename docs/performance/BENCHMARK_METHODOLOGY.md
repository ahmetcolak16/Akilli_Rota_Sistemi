# Bilimsel Benchmark Metodolojisi (Aşama 6)

## 1. Tekrarlanabilirlik ve Adillik

- **Seed'ler:** `42`, `123`, `2026` (taşınabilir deterministik `xorshift64*` PRNG).
- **Senaryolar (10 adet):**
  - Gerçek harita: `ankara_35` (`V=35`, `dirE=160`)
  - Seyrek: `sparse_100` (`598`), `sparse_1000` (`5998`), `sparse_10000` (`59998`)
  - Yoğun (`p=0.5`): `dense_100_p05` (`~5058`), `dense_500_p05` (`~125628`), `dense_1000_p05` (`~500140`)
  - Özel: `chain_1000` (`1998`), `dir_sparse_1000` (`2999`, yönlü), `disconnected_1000` (`3996`, 2 bileşen)
- **Rota modları:** `FASTEST`, `ECONOMICAL`, `SAFEST` (tümü ölçüldü).
- **Örnek sayısı:** Küçük/orta senaryolarda `30` (özel senaryolarda `20`), büyük senaryolarda (`sparse_10000`, `dense_500_p05`) seed 42'de `15`, seed 123/2026'da `10`, `dense_1000_p05` için seed 42'de `10` çift.
- **Sıra dengeleme ve ısınma:** Her algoritma `(p + k) % 4` dönüşümüyle dengeli sırada çalıştırıldı; ısınma çalıştırmaları ölçümden çıkarıldı. Küçük graflarda zamanlayıcı gürültüsünü azaltmak için `batchInner` (2–20) kullanıldı.
- **Dosya biçimi:** Tüm CSV dosyalarında ondalık ayırıcı olarak `.` (nokta) kullanılmış ve birimler sütun adlarında (`_ms`, `_bytes`) açıkça belirtilmiştir.

## 2. Ayrı Geçişler (Enstrümantasyonsuz Zamanlama)

1. **Zaman ölçümü (`scripts/phase6_benchmark.c`):** `csr_build_ms`, `ws_init_ms`, `p4_*_ms`, `p5_*_ms`, `cost_match`.
2. **Gerçek tahsis izleme (`scripts/phase6_memory.c`):** `tests/alloc_tracker.h` ile `alloc_count`, `total_alloc_bytes`, `peak_live_bytes`, `live_after_bytes`.
3. **İşlem sayaçları (`operation_counts.csv`):** `avg_settled_nodes`, `avg_inspected_edges`, `avg_successful_relaxations`, `avg_heap_pushes`, `avg_heap_pops`, `avg_stale_pops`, `avg_decrease_keys`, `max_heap_size`.

## 3. Başabaş Formülü

$$N_{\text{break-even}} = \left\lceil \frac{T_{\text{prep,opt}} - T_{\text{prep,ref}}}{T_{\text{query,ref}} - T_{\text{query,opt}}} \right\rceil$$

Yalnızca paydanın pozitif olduğu ve ek hazırlama maliyetinin bulunduğu durumlarda hesaplanmıştır.
