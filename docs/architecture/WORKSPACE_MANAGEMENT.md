# Yeniden Kullanılabilir Çalışma Belleği (`route_workspace.h/.c`)

- Global değişken yoktur; bellek sahipliği tamamen çağırana aittir.
- **O(1) sıfırlama:** `seenF`, `seenB`, `settledF`, `settledB` dizileri `uint32_t currentStamp` nesil sayacı kullanır. Ardışık sorgular arasında tüm diziyi sıfırlamak yerine yalnızca sayaç artırılır; `2^32` taşmasında güvenli `memset` uygulanır.
- **Dinamik büyüme:** `ensureRouteWorkspaceCapacity()` yeni alanı tamamen ayırmadan eski alanı değiştirmez; tahsis hatasında mevcut çalışma alanı bozulmadan korunur.
- **Sıfır sızıntı / izolasyon:** `touchedF`/`touchedB` listeleri yalnızca dokunulan düğümlerin `IndexedMinHeap->position[]` değerlerini temizler.
- **Sonuç yaşam süresi:** `DijkstraResult.path` ayrı olarak tahsis edilir ve çalışma alanından tamamen bağımsızdır.
