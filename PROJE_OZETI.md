# Sleeping Barber ile Berber Dükkânı Simülatörü — Teknik Proje Özeti

- **Depo**: `CoskunKaan1/Sleeping-Barber-Project` (`sleeping-barber-sim` dalı)
- **Ders / Konu**: İşletim Sistemleri — Klasik *Sleeping Barber* (Uyuyan Berber) Çoklu Thread Senkronizasyon Problemi
- **Teknolojiler**: C11, POSIX Threads (`pthread.h`), POSIX Semaphores (`semaphore.h`), C11 Atomics (`stdatomic.h`), GTK3 / Cairo 2D Masaüstü Arayüzü, Renkli Terminal (`--cli`)

---

## 1. Proje Gereksinimleri ve Tasarım

1. **1 Berber Thread'i (`pthread_t barber_thread`)**:
   - Bekleyen müşteri olmadığında `sem_wait(&sem_customers)` çağrısı ile bloklanarak CPU harcamadan uyur (*busy-waiting* yapmaz).
   - Müşteri geldiğinde uyanır, doğrudan gelen veya FIFO kuyruğundaki sıradaki müşteriyi tıraş eder.
2. **8 Müşteri Thread'i (`pthread_t customer_threads[8]`)**:
   - Seçilen senaryoya göre dükkâna gelir ve `shop_mutex` kritik bölgesini kilitleyerek dükkân durumunu kontrol eder.
   - Berber uyuyorsa ilk gelen müşteri bekleme koltuğunu işgal etmeden doğrudan berber koltuğuna geçerek berberi uyandırır.
   - Berber meşgulse ve boş bekleme koltuğu varsa (`waiting_count < 3`) koltuğa oturur ve FIFO kuyruğuna eklenir.
   - **3 bekleme koltuğu da doluysa (`waiting_count == 3`)** beklemeden dükkândan ayrılır (`CUST_LEFT_FULL`).
3. **3 Bekleme Koltuğu (`NUM_WAITING_CHAIRS = 3`)**:
   - Fiziksel koltuk durumu (`chair_slots[3]`) ve hizmet adaletini sağlayan dairesel **FIFO kuyruk** (`fifo_queue_indices[3]`) birlikte yönetilir.

---

## 2. Senkronizasyon Mimarisi (POSIX & C11 Primitives)

| Senkronizasyon Yapısı | Türü | Görevi |
| :--- | :--- | :--- |
| `shop_mutex` | `pthread_mutex_t` | `chair_slots[3]`, `fifo_queue_indices[3]`, `waiting_count`, `haircut_progress` ve dükkân durumunu yarış durumlarından (*race condition*) korur. |
| `log_mutex` | `pthread_mutex_t` | Zaman damgalı olay günlüğünü (`events[]`) ve `barber_shop_get_snapshot()` anlık durum kopyalamasını korur. |
| `abort_requested` | `atomic_bool` | Asenkron iptal bayrağını kilitsiz ve veri yarışı olmadan yönetir. |
| `sem_customers` | `sem_t` (`0`) | Bekleyen/gelen müşteri sayma semaforu. Berber müşteri yokken bu semafor üzerinde uyur. |
| `sem_barber_ready[8]` | `sem_t` (`0`) | Berberin sıradaki belirli müşteriyi berber koltuğuna kabul etmesini sağlayan el sıkışma semaforu. |
| `sem_haircut_done[8]` | `sem_t` (`0`) | Tıraş tamamen bitene kadar müşteri thread'inin dükkândan ayrılmamasını sağlayan semafor. |

### Deadlock, Race Condition ve Starvation Önleme
- **Tek Yönlü Kilit Hiyerarşisi**: Birden fazla kilit gerektiğinde her zaman `shop_mutex -> log_mutex` sırası izlenir; kritik bölgeler içinde `nanosleep` veya `sem_wait` çağrılmaz.
- **FIFO Hizmet Adaleti**: Bekleme koltuğuna oturan müşteriler `fifo_queue_indices[3]` kuyruğu sayesinde kesin olarak geliş sırasıyla tıraş edilir (*starvation* önlenir).
- **Temiz Kapanış (*Graceful Shutdown*)**: Tüm 8 müşteri thread'i `pthread_join` ile tamamlandıktan sonra `shop_closed = true` yapılır ve `sem_post(&sem_customers)` ile berber thread'i sonlandırılır.

---

## 3. Simülasyon Senaryoları

1. **`Dengeli Demo` (`demo`)**: Başlangıçta berberin uyumasını, ilk müşterinin uyandırıp doğrudan berber koltuğuna oturmasını, 3 bekleme koltuğunun dolmasını, yer bulamayanların ayrılmasını ve açılan koltuğun yeniden kullanılmasını gösterir.
2. **`Yoğun Saat` (`rush`)**: 8 müşterinin hızlı gelişiyle yüksek eşzamanlılık ve `3/3` kapasite sınırını test eder.
3. **`Rastgele Geliş` (`random`)**: Her çalışmada güncellenen `rand_r(&shop->random_seed)` ile değişken geliş aralıkları üretir.
4. **`Sakin Gün` (`calm`)**: Müşteriler geniş aralıklarla gelir; berber her müşteri arasında uyur ve `8/8` müşterinin tamamı tıraş olur.

---

## 4. Masaüstü Arayüzü (GTK3 + Cairo 2D) ve CLI Modu

- **Varsayılan Beyaz Tema + Tema Değiştirici**: Uygulama varsayılan olarak açık/beyaz tema (`light_theme = true`) ile açılır; üst çubuktaki düğmeyle tek tıkla koyu temaya geçiş yapılabilir.
- **Yüksek Kontrastlı Tam Pencere Cairo 2D Çizim**: Üst kontrol çubuğu, Berber İstasyonu, 3 Bekleme Koltuğu kartları, sadeleştirilmiş 8 Müşteri kartı, 6 sütunlu Telemetri Şeridi ve kaydırılabilir Zaman Damgalı Olay Günlüğü hafif gölgelendirmelerle orantılı olarak çizilir.
- **Akıllı Yeniden Çizim**: Arayüz boştayken gereksiz yeniden çizim yapmaz; yalnızca simülasyon aktifken veya kullanıcı etkileşiminde güncellenir.
- **Terminal (`--cli`) Modu**: `DISPLAY` yoksa otomatik olarak veya `--cli` bayrağıyla doğrudan renkli terminal modunda çalışır.

---

## 5. Derleme, Çalıştırma ve Testler

```bash
make setup            # Gerekli paketleri kurar (gcc, make, libgtk-3-dev, valgrind)
make clean && make all
make run              # GTK3 + Cairo 2D Masaüstü Simülatörünü açar
make run-cli          # Renkli Terminal (CLI) modunda çalıştırır
make test             # 7 otomatik test senaryosunu + Xvfb GUI testini çalıştırır
make valgrind         # Valgrind ile bellek sızıntısı kontrolü yapar
```
