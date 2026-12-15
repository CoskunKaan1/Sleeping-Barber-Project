#ifndef BARBER_SHOP_H
#define BARBER_SHOP_H

#include <pthread.h>
#include <semaphore.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <time.h>

#define NUM_CUSTOMERS 8
#define NUM_WAITING_CHAIRS 3
#define MAX_EVENTS 256
#define MAX_LOG_MSG 192

typedef enum {
    BARBER_SLEEPING = 0,
    BARBER_WAKING = 1,
    BARBER_CUTTING = 2,
    BARBER_FINISHED = 3
} BarberState;

typedef enum {
    CUST_NOT_ARRIVED = 0,
    CUST_WAITING = 1,
    CUST_GETTING_HAIRCUT = 2,
    CUST_SERVED = 3,
    CUST_LEFT_FULL = 4
} CustomerState;

typedef enum {
    SCENARIO_BALANCED_DEMO = 0,
    SCENARIO_RUSH_HOUR = 1,
    SCENARIO_RANDOM = 2,
    SCENARIO_NO_OVERFLOW = 3
} SimulationScenario;

typedef enum {
    EVT_INFO = 0,
    EVT_BARBER_SLEEP = 1,
    EVT_BARBER_WAKE = 2,
    EVT_CUSTOMER_SIT = 3,
    EVT_HAIRCUT_START = 4,
    EVT_HAIRCUT_DONE = 5,
    EVT_CUSTOMER_LEFT_FULL = 6,
    EVT_SHOP_CLOSED = 7
} EventType;

typedef struct {
    double timestamp_sec;
    EventType type;
    int customer_id; /* 0 = Berber / Sistem, 1..8 = Müşteri ID */
    char message[MAX_LOG_MSG];
} SimEvent;

typedef struct {
    /* Senkronizasyon ve Kritik Bölge */
    BarberState barber_state;
    int current_customer_id; /* 0 = Boş, 1..8 = Berber koltuğundaki müşteri */
    int haircut_progress;    /* 0..100 */

    CustomerState customer_states[NUM_CUSTOMERS];
    int customer_seat[NUM_CUSTOMERS];       /* 0 = Yok, 1..3 = Fiziksel bekleme koltuğu */
    int chair_slots[NUM_WAITING_CHAIRS];    /* 0 = Boş, 1..8 = O koltuktaki müşteri ID */
    int fifo_queue[NUM_WAITING_CHAIRS];     /* 1..8 müşteri ID'leri (FIFO sırasıyla) */
    int waiting_count;                      /* 0..3 */

    /* Senkronizasyon Primitifleri Telemetrisi */
    int sem_customers_val;
    int mutex_lock_count;
    int last_mutex_owner; /* 0 = Sistem/Yok, -1 = Berber, 1..8 = Müşteri */

    /* İstatistikler */
    int total_arrived;
    int total_served;
    int total_left_full;
    int max_waiting_observed;
    int barber_slept_count;
    int barber_woke_count;

    /* FIFO Doğrulama İzleri */
    int seated_order[NUM_CUSTOMERS];
    int seated_order_count;
    int served_order[NUM_CUSTOMERS];
    int served_order_count;

    /* Durum Bayrakları ve Konfigürasyon */
    SimulationScenario scenario;
    int haircut_duration_ms;
    int arrival_base_ms;
    bool simulation_running;
    bool simulation_finished;
    double elapsed_sec;

    /* Olay Günlüğü */
    SimEvent events[MAX_EVENTS];
    int event_count;
} BarberShopSnapshot;

typedef struct {
    /* Konfigürasyon */
    SimulationScenario scenario;
    int haircut_duration_ms;
    int arrival_base_ms;
    bool enable_cli_output;
    unsigned int random_seed;

    /* POSIX Senkronizasyon İlkel Yapıları */
    pthread_mutex_t shop_mutex;
    pthread_mutex_t log_mutex;
    sem_t sem_customers;
    sem_t sem_barber_ready[NUM_CUSTOMERS];
    sem_t sem_haircut_done[NUM_CUSTOMERS];

    /* Paylaşılan Durum (shop_mutex ile korunur) */
    BarberState barber_state;
    int current_customer_id;
    int direct_customer_idx; /* -1 = Yok, 0..7 = Uyuyan berberi uyandırıp doğrudan oturan müşteri */
    int haircut_progress;

    CustomerState customer_states[NUM_CUSTOMERS];
    int customer_seat[NUM_CUSTOMERS];
    int chair_slots[NUM_WAITING_CHAIRS];
    int fifo_queue_indices[NUM_WAITING_CHAIRS];
    int queue_head;
    int queue_tail;
    int waiting_count;

    int mutex_lock_count;
    int last_mutex_owner;

    int total_arrived;
    int total_served;
    int total_left_full;
    int max_waiting_observed;
    int barber_slept_count;
    int barber_woke_count;

    int seated_order[NUM_CUSTOMERS];
    int seated_order_count;
    int served_order[NUM_CUSTOMERS];
    int served_order_count;

    bool shop_closed;
    bool simulation_running;
    bool simulation_finished;
    bool initialized;

    /* Atomik İptal Bayrağı */
    atomic_bool abort_requested;

    /* Zaman ve Olay Günlüğü (log_mutex ile korunur) */
    struct timespec start_time;
    SimEvent events[MAX_EVENTS];
    int event_count;

    /* Thread Tanıtıcıları */
    pthread_t barber_thread;
    pthread_t customer_threads[NUM_CUSTOMERS];
    pthread_t coordinator_thread;
    bool coordinator_active;
} BarberShop;

typedef struct {
    BarberShop *shop;
    int customer_idx; /* 0..7 */
    int arrival_delay_ms;
} CustomerThreadArg;

/* Yaşam Döngüsü ve Kontrol */
int barber_shop_init(BarberShop *shop,
                     SimulationScenario scenario,
                     int haircut_duration_ms,
                     int arrival_base_ms,
                     bool enable_cli_output);
void barber_shop_destroy(BarberShop *shop);
void barber_shop_reset(BarberShop *shop,
                       SimulationScenario scenario,
                       int haircut_duration_ms,
                       int arrival_base_ms,
                       bool enable_cli_output);

/* Simülasyonu Başlatma (Bloklayan / Asenkron) */
int barber_shop_run_blocking(BarberShop *shop);
int barber_shop_start_async(BarberShop *shop);
void barber_shop_request_abort(BarberShop *shop);
void barber_shop_wait_async(BarberShop *shop);

/* Thread-Safe Anlık Durum Okuma */
void barber_shop_get_snapshot(BarberShop *shop, BarberShopSnapshot *out_snapshot);

/* Yardımcı İsimlendirme Fonksiyonları */
const char *barber_state_label_tr(BarberState state);
const char *customer_state_label_tr(CustomerState state);
const char *scenario_label_tr(SimulationScenario scenario);

#endif /* BARBER_SHOP_H */
