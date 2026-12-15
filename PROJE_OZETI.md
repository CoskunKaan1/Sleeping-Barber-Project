# Sleeping Barber ile Berber Dükkânı Simülatörü — Tam Proje ve Sohbet Özeti

- **Depo**: [CoskunKaan1/Sleeping-Barber-Project](https://github.com/CoskunKaan1/Sleeping-Barber-Project/tree/sleeping-barber-sim)
- **Dal (Branch)**: `sleeping-barber-sim` (Son commit: `dc85263` üzerine eklendi)
- **Ders / Konu**: İşletim Sistemleri — Klasik *Sleeping Barber* (Uyuyan Berber) Çoklu Thread Senkronizasyon Problemi
- **Teknolojiler**: C11, POSIX Threads (`pthread.h`), POSIX Semaphores (`semaphore.h`), GTK3 / Cairo 2D Masaüstü Arayüzü, Renkli Terminal (`--cli`), Valgrind, Xvfb

---

## 1. İstenen Proje Özellikleri ve Tasarım Kararları

Kullanıcı yönergesi doğrultusunda aşağıdaki gereksinimler eksiksiz biçimde tasarlandı ve uygulandı:

1. **1 Berber Thread'i (`pthread_t barber_thread`)**:
   - Bekleyen müşteri olmadığında `sem_wait(&sem_customers)` çağrısı ile bloklanarak CPU harcamadan uyur (*busy-waiting* yapmaz).
   - Müşteri geldiğinde `sem_post(&sem_customers)` sinyali ile uyanır, FIFO kuyruktaki sıradaki müşteriyi berber koltuğuna alır ve tıraş eder.
2. **8 Müşteri Thread'i (`pthread_t customer_threads[8]`)**:
   - Seçilen senaryoya göre dükkâna gelir ve `shop_mutex` kritik bölgesini kilitleyerek 3 bekleme koltuğunu kontrol eder.
   - Boş koltuk varsa (`waiting_count < 3`) koltuğa oturur, FIFO kuyruğa eklenir ve berbere haber verir.
   - **3 bekleme koltuğu da doluysa (`waiting_count == 3`)** beklemeden dükkândan ayrılır (`CUST_LEFT_FULL`).
3. **3 Bekleme Koltuğu (`NUM_WAITING_CHAIRS = 3`)**:
   - Hem fiziksel koltuk durumu (`chair_slots[3]`) hem de hizmet adaletini sağlayan dairesel **FIFO kuyruk** (`fifo_queue_indices[3]`) birlikte takip edilir.
4. **Masaüstü Görsel Arayüz + Terminal Modu**:
   - **GTK3 + Cairo 2D Masaüstü Penceresi**: Gerçek POSIX `pthread` çekirdeğinin üzerinde çalışan etkileşimli 2D görsel arayüz.
   - **Terminal (`--cli`) Modu**: Renkli ANSI olay akışı, canlı koltuk şeridi ve simülasyon sonu özet raporu.

---

## 2. Ortam Kurulumu ve Uyumluluk Çözümleri

- **Bulut Geliştirme Ortamı (`/home/antigravity/env-setup.sh`)**:
  - `gcc (13.3.0)`, `g++`, `make (4.3)`, `cmake (3.28.3)`, `gdb`, `valgrind`, `clang-format`, `pkg-config`, `xvfb-run` ve `libgtk-3.so.0` / `libcairo.so.2` doğrulandı.
  - Bulut ortamında `apt-get` dış ağ kısıtlaması nedeniyle `libgtk-3-dev` indirilemediği için `include/gtk_compat.h` uyumluluk katmanı yazıldı: sistemde `<gtk/gtk.h>` varsa (`__has_include`) doğrudan sistem başlıklarını kullanır; yoksa sistemdeki `libgtk-3.so.0`, `libgdk-3.so.0`, `libcairo.so.2`, `libgobject-2.0.so.0` ve `libglib-2.0.so.0` paylaşımlı kütüphanelerine ABI-uyumlu olarak doğrudan bağlanır.
  - `Makefile` da aynı şekilde `pkg-config --exists gtk+-3.0` kontrolünü otomatik yapar; böylece hem Windows WSL2 + VS Code üzerinde hem de bulut ortamında sorunsuz derlenir.

---

## 3. Senkronizasyon Mimarisi (POSIX Primitives)

| Senkronizasyon Yapısı | Türü | Görevi |
| :--- | :--- | :--- |
| `shop_mutex` | `pthread_mutex_t` | `chair_slots[3]`, `fifo_queue_indices[3]`, `waiting_count` ve dükkân kapanış bayrağını yarış durumlarından (*race condition*) korur. |
| `log_mutex` | `pthread_mutex_t` | Zaman damgalı olay günlüğünü (`events[]`), tıraş ilerlemesini (`haircut_progress`) ve GUI/CLI anlık durum kopyalamasını (`barber_shop_get_snapshot`) korur. |
| `sem_customers` | `sem_t` (`0`) | Bekleyen müşteri sayma semaforu. Berber müşteri yokken bu semafor üzerinde uyur. |
| `sem_barber_ready[8]` | `sem_t` (`0`) | Berberin FIFO sıradaki belirli müşteriyi berber koltuğuna kabul etmesini sağlayan el sıkışma (*handshake*) semaforu. |
| `sem_haircut_done[8]` | `sem_t` (`0`) | Tıraş tamamen bitene kadar müşteri thread'inin dükkândan ayrılmamasını sağlayan semafor. |

### Senkronizasyon Akış Diyagramı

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
        Note over M: Müşteri dükkândan ayrılır (CUST_LEFT_FULL)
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
        Note over M: Tıraşı biter, mutlu ayrılır (CUST_SERVED)
    end
```

### Deadlock, Race Condition ve Starvation Önleme
- **Tek Yönlü Kilit Hiyerarşisi**: Birden fazla kilit gerektiğinde her zaman `shop_mutex -> log_mutex` sırası izlenir; kritik bölgeler içinde kesinlikle `nanosleep` veya `sem_wait` çağrılmaz.
- **FIFO Hizmet Adaleti**: Bekleme koltuğuna oturan müşteriler `fifo_queue_indices[3]` kuyruğu sayesinde kesin olarak geliş sırasıyla tıraş edilir (*starvation* önlenir).
- **Temiz Kapanış (*Graceful Shutdown*)**: Tüm 8 müşteri thread'i `pthread_join` ile tamamlandıktan sonra `shop_closed = true` yapılır ve `sem_post(&sem_customers)` ile berber thread'i deadlock olmadan sonlandırılır.

---

## 4. Simülasyon Senaryoları

1. **`Dengeli Demo` (`SCENARIO_BALANCED_DEMO` — Varsayılan)**:
   - Başlangıçta müşteri yokken berberin uyumasını, Müşteri #1 ile uyanmasını, Müşteri #2/#3/#4'ün 3 bekleme koltuğunu doldurmasını, Müşteri #5/#6'nın yer bulamayıp ayrılmasını, Müşteri #7'nin açılan koltuğa oturmasını ve kuyruk boşaldıktan sonra berberin tekrar uyuyup Müşteri #8 ile uyanmasını net biçimde gösterir.
2. **`Yoğun Saat` (`SCENARIO_RUSH_HOUR`)**:
   - 8 müşterinin peş peşe hızlı gelişiyle yüksek eşzamanlılık ve kapasite sınırı (`3/3`) korumasını test eder.
3. **`Rastgele Geliş` (`SCENARIO_RANDOM`)**:
   - Thread-safe `rand_r` kullanarak değişken geliş aralıklarıyla simülasyon çalıştırır.
4. **`Sakin Gün` (`SCENARIO_NO_OVERFLOW`)**:
   - Müşteriler tıraş süresinden geniş aralıklarla gelir; berber her müşteri arasında uyur ve `8/8` müşterinin tamamı tıraş olur (`ayrılan = 0`).

---

## 5. Arayüz Sorun Tespiti ve *Unslop* Yeniden Tasarımı

İlk sürümün WSLg üzerinde alınan ekran görüntüsünde tespit edilen sorunlar ve yapılan düzeltmeler:

1. **Üst Araç Çubuğunda Beyaz Üstüne Beyaz Okunabilirlik Hatası**:
   - **Sorun**: WSLg altındaki varsayılan GTK3 Adwaita teması `GtkButton`, `GtkComboBoxText` ve `GtkSpinButton` üzerinde açık renkli CSS `background-image` gradyanı uyguladığı için açık renk yazı okunamıyordu.
   - **Çözüm**: Standart GTK araç çubuğu widget'ları ve `GtkFrame` tamamen kaldırıldı; tüm pencere fare etkileşimli (`button-press-event`, `motion-notify-event`, `scroll-event`) tek bir koyu temalı (`#0b0d11` / `#11151c`) Cairo 2D tuvali olarak yeniden yazıldı.
2. **1920x1080 Tam Ekranda Alt Panel Boşluğu**:
   - **Sorun**: Sabit piksel yükseklik sınırları nedeniyle büyük ekranlarda alt kısımda büyük boşluk oluşuyordu.
   - **Çözüm**: Sol çalışma alanı pencere yüksekliğine orantılı üç bölgeye ayrıldı (`%45` Berber Dükkânı, `%37` 8 Müşteri Thread Izgarası, `%18` 6 Sütunlu Telemetri Şeridi) ve sağ Olay Günlüğü (`%29` genişlik, fare tekerleği ile kaydırmalı) tam yüksekliğe yayıldı.
3. **Görsel Sadeleştirme (*Unslop* İlkeleri)**:
   - Renkli dış kenarlıklar, koyu tema üzerindeki mor rozetler ve iç içe hap/kart kalabalığı temizlenerek `1px` nötr çizgilerle ayrılmış mimari bir ızgara, sade durum noktaları (`●`) ve 6 sütunlu dikey ortalanmış telemetri şeridi uygulandı.

---

## 6. Proje Dosya Yapısı

```text
Sleeping-Barber-Project/
├── include/
│   ├── barber_shop.h      # Sabitler (8 müşteri, 3 koltuk), veri yapıları ve API
│   ├── gtk_compat.h       # Sistem GTK3 başlıkları / ABI uyumluluk katmanı + GDK olayları
│   └── gui.h              # Tam pencere Cairo 2D arayüz ve PNG aktarma prototipleri
├── src/
│   ├── barber_shop.c      # Berber & müşteri thread fonksiyonları, FIFO kuyruk, senaryolar
│   ├── gui.c              # Etkileşimli tam pencere GTK3/Cairo 2D arayüzü
│   └── main.c             # Giriş noktası (GUI, --cli, --export-frames, --auto-close-ms)
├── tests/
│   └── test_simulation.c  # 4 otomatik senkronizasyon, kapasite ve FIFO doğrulama testi
├── Makefile               # all, run, run-cli, test, valgrind, setup, clean hedefleri
├── README.md              # Türkçe akademik dokümantasyon
├── PROJE_OZETI.md         # Bu kapsamlı özet dosyası
└── .gitignore             # Derleme çıktıları için hariç tutma kuralları
```

---

## 7. Doğrulama ve Test Sonuçları

| Kontrol | Komut | Sonuç |
| :--- | :--- | :--- |
| **Derleme (`-Wall -Wextra -Werror`)** | `make clean && make all` | Sıfır hata, sıfır uyarı (`exit 0`). |
| **Otomatik Birim Testleri (4/4)** | `make test` (`./build/test_simulation`) | `Dengeli Demo` (`6` tıraş, `2` ayrılan), `Yoğun Saat` (`maks <= 3`), `Sakin Gün` (`8/8` tıraş, `0` ayrılan) ve `%100 FIFO Sıra` testleri geçti. |
| **GTK3 GUI Duman Testi (1360x820 & 1920x1080)** | `xvfb-run -a -s "-screen 0 1920x1080x24" ./sleeping_barber --haircut-ms 150 --auto-close-ms 700 --auto-screenshot ...` | Xvfb üzerinde pencere açıldı, simülasyon çalıştı ve PNG üretildi (`exit 0`). |
| **Valgrind Bellek Kontrolü (Test Paketi)** | `valgrind --leak-check=full --error-exitcode=1 ./build/test_simulation` | `in use at exit: 0 bytes in 0 blocks`, `0 errors`. |
| **Valgrind Bellek Kontrolü (CLI)** | `make valgrind` | `definitely/indirectly/possibly lost: 0 bytes`, `0 errors`. |
| **Terminal (CLI) Modu** | `./sleeping_barber --cli --scenario demo --haircut-ms 120 --arrival-ms 40` | Tüm olaylar zaman damgası, koltuk durumu ve özet rapor ile doğrulandı. |

---

## 8. Kendi Bilgisayarınızda (Windows WSL2 + VS Code) Kurulum ve Çalıştırma

### Depoyu İndirme / Güncelleme
```bash
git clone -b sleeping-barber-sim https://github.com/CoskunKaan1/Sleeping-Barber-Project.git
cd Sleeping-Barber-Project
# Zaten klonladıysanız son güncellemeleri çekmek için:
git pull origin sleeping-barber-sim
```

### Kurulum, Derleme ve Çalıştırma
```bash
make setup            # İlk seferde gcc, make, libgtk-3-dev, valgrind kurar
make clean && make all
make run              # Tam pencere GTK3 + Cairo 2D Masaüstü Simülatörünü açar
make run-cli          # Renkli Terminal (CLI) modunda çalıştırır
make test             # Otomatik 4 senkronizasyon testini ve GUI testini çalıştırır
make valgrind         # Bellek sızıntısı kontrolü yapar
```

### WSL Üzerinden Bu `.md` Dosyasını Windows Masaüstünüze Kopyalama
```bash
cp PROJE_OZETI.md "/mnt/c/Users/$(cmd.exe /c "echo %USERNAME%" 2>/dev/null | tr -d '\r')/Desktop/"
```
