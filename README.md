# Sleeping Barber ile Berber Dükkânı Simülatörü

İşletim Sistemleri dersi kapsamında **Edsger Dijkstra'nın Klasik Sleeping Barber (Uyuyan Berber)** senkronizasyon problemini çözen; **C11**, **POSIX Threads (`pthread.h`)**, **POSIX Semaphores (`semaphore.h`)** ve **GTK3 / Cairo 2D Masaüstü Arayüzü** ile geliştirilmiş çoklu thread (multi-threaded) berber dükkânı simülatörüdür.

---

## Proje Gereksinimleri ve Tasarım Özeti

- **1 Berber Thread'i (`pthread_t barber_thread`)**:
  - Dükkânda bekleyen müşteri olmadığında `sem_wait(&sem_customers)` çağrısı ile bloke olur ve **CPU harcamadan uyur** (busy-waiting yapmaz).
  - Bir müşteri geldiğinde uyandırılır (`sem_post(&sem_customers)`), bekleme odasındaki **FIFO kuyruktan** sıradaki müşteriyi berber koltuğuna alır ve tıraş eder.
- **8 Müşteri Thread'i (`pthread_t customer_threads[8]`)**:
  - Seçilen senaryoya göre dükkâna gelir.
  - `shop_mutex` kritik bölgesine girerek bekleme koltuklarını kontrol eder.
  - Boş bekleme koltuğu varsa oturur ve berbere haber verir; **3 bekleme koltuğu da doluysa** beklemeden dükkândan ayrılır.
- **3 Bekleme Koltuğu (`NUM_WAITING_CHAIRS = 3`)**:
  - Hem fiziksel koltuk durumu (`chair_slots[3]`) hem de hizmet adaletini sağlayan dairesel **FIFO kuyruk** (`fifo_queue_indices[3]`) eşzamanlı olarak takip edilir.

---

## Senkronizasyon Mimarisi (POSIX Primitives)

| Senkronizasyon Yapısı | Türü | Görevi |
| :--- | :--- | :--- |
| `shop_mutex` | `pthread_mutex_t` | Bekleme koltuklarını (`chair_slots[3]`), FIFO kuyruğu (`fifo_queue_indices[3]`) ve `waiting_count` sayacını yarış durumlarından (*race condition*) korur. |
| `log_mutex` | `pthread_mutex_t` | Zaman damgalı olay günlüğünü (`events[]`), tıraş ilerleme yüzdesini ve GUI/CLI anlık durum okumasını (*snapshot*) korur. |
| `sem_customers` | `sem_t` (Başlangıç: `0`) | Bekleyen müşteri sayısını tutan sayma semaforu. Berber müşteri yokken bu semafor üzerinde uyur. |
| `sem_barber_ready[8]` | `sem_t` (Başlangıç: `0`) | Berberin FIFO sıradaki belirli müşteriyi berber koltuğuna çağırmasını garanti eden el sıkışma semaforu. |
| `sem_haircut_done[8]` | `sem_t` (Başlangıç: `0`) | Tıraş tamamen bitene kadar müşteri thread'inin dükkândan ayrılmamasını sağlayan semafor. |

### Akış Diyagramı

```mermaid
sequenceDiagram
    participant M as Müşteri Thread (1..8)
    participant MTX as shop_mutex
    participant Q as 3 Bekleme Koltuğu (FIFO)
    participant B as Berber Thread

    Note over B: Müşteri yok -> sem_wait(sem_customers) [UYUYOR]
    M->>MTX: pthread_mutex_lock(&shop_mutex)
    alt waiting_count == 3 (Tüm Koltuklar Dolu)
        MTX-->>M: Boş koltuk yok!
        M->>MTX: pthread_mutex_unlock(&shop_mutex)
        Note over M: Müşteri dükkândan ayrılır
    else waiting_count < 3 (Boş Koltuk Var)
        M->>Q: Boş koltuğa otur + FIFO kuyruğa ekle
        M->>MTX: pthread_mutex_unlock(&shop_mutex)
        M->>B: sem_post(&sem_customers) (Berberi uyandır)
        B->>MTX: pthread_mutex_lock(&shop_mutex)
        B->>Q: FIFO sıradaki müşteriyi berber koltuğuna al
        B->>MTX: pthread_mutex_unlock(&shop_mutex)
        B->>M: sem_post(&sem_barber_ready[id])
        Note over B,M: Tıraş Süreci (%0 -> %100)
        B->>M: sem_post(&sem_haircut_done[id])
        Note over M: Müşteri mutlu bir şekilde ayrılır
    end
```

### Deadlock, Race Condition ve Starvation Önleme
1. **Race Condition Önleme**: `waiting_count`, `chair_slots[3]` ve FIFO kuyruk indekslerine yalnızca `shop_mutex` kilitliyken erişilir.
2. **Deadlock Önleme**: Birden fazla kilit gerektiğinde daima tek yönlü kilit hiyerarşisi (`shop_mutex` -> `log_mutex`) izlenir ve kritik bölgeler içinde hiçbir zaman uyku (`nanosleep`) veya `sem_wait` çağrılmaz.
3. **Starvation Önleme**: Bekleme odası 3 elemanlı dairesel FIFO kuyruk olarak yönetildiği için koltuğa oturan müşteriler kesinlikle geliş sırasıyla tıraş edilir.
4. **Temiz Kapanış (*Graceful Shutdown*)**: Tüm 8 müşteri thread'i `pthread_join` ile tamamlandıktan sonra `shop_closed = true` yapılır ve `sem_post(&sem_customers)` çağrılarak uyuyan berber thread'i temiz biçimde sonlandırılır.

---

## Proje Klasör Yapısı

```text
Sleeping-Barber-Project/
├── include/
│   ├── barber_shop.h      # Sabitler, veri yapıları ve senkronizasyon arayüzü
│   ├── gtk_compat.h       # Sistem GTK3 başlıkları / ABI uyumluluk katmanı
│   └── gui.h              # GTK3 + Cairo 2D arayüz fonksiyonları
├── src/
│   ├── barber_shop.c      # Berber ve müşteri thread'leri, FIFO kuyruk ve senaryolar
│   ├── gui.c              # GTK3 masaüstü penceresi ve Cairo 2D görsel sahne
│   └── main.c             # Uygulama giriş noktası (GUI, --cli ve PNG aktarma)
├── tests/
│   └── test_simulation.c  # 4 otomatik senkronizasyon ve FIFO doğrulama testi
├── Makefile               # Derleme, çalıştırma, test ve Valgrind hedefleri
└── README.md              # Proje dokümantasyonu
```

---

## Kurulum ve Çalıştırma (Windows WSL2 + VS Code veya Ubuntu Linux)

### 1. Gerekli Paketlerin Kurulumu
Ubuntu / WSL2 terminalinizde bir kez çalıştırın:
```bash
make setup
```
*(Eğer GTK3 masaüstü penceresini WSL üzerinde açacaksanız Windows 11 WSLg yerleşiktir; Windows 10'da bir X sunucusu veya `--cli` terminal modu kullanılabilir.)*

### 2. Derleme
```bash
make clean && make all
```

### 3. Çalıştırma Seçenekleri
- **GTK3 Masaüstü Görsel Simülatör (Önerilen)**:
  ```bash
  make run
  ```
- **Renkli Terminal (CLI) Modu**:
  ```bash
  make run-cli
  # veya senaryo ve süre belirterek:
  ./sleeping_barber --cli --scenario demo --haircut-ms 400 --arrival-ms 250
  ```

### 4. Mevcut Senaryolar
- `demo` (**Dengeli Demo**): Başlangıçta uyuyan berberi, uyanmayı, 3 bekleme koltuğunun dolmasını, yer bulamayan müşterilerin ayrılmasını ve açılan koltuğun yeniden kullanılmasını net biçimde gösterir.
- `rush` (**Yoğun Saat**): Tüm müşteriler hızla gelir; kapasite sınırının (`3/3`) korunmasını ve fazla müşterilerin ayrılmasını test eder.
- `random` (**Rastgele Geliş**): Değişken geliş aralıklarıyla gerçekçi simülasyon üretir.
- `calm` (**Sakin Gün**): Müşteriler aralıklı gelir; tamamının (`8/8`) tıraş olmasını ve berberin aralıklarla uyumasını gösterir.

---

## Doğrulama ve Testler

Otomatik senkronizasyon testlerini ve GTK3 arayüz duman testini çalıştırmak için:
```bash
make test
```

Bellek sızıntısı ve thread kaynak temizliğini Valgrind ile doğrulamak için:
```bash
make valgrind
```
