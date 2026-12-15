#define _POSIX_C_SOURCE 200809L

#include "barber_shop.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/* ANSI Terminal Renk Kodları */
#define ANSI_RESET   "\033[0m"
#define ANSI_BOLD    "\033[1m"
#define ANSI_DIM     "\033[2m"
#define ANSI_BLUE    "\033[36m"
#define ANSI_GREEN   "\033[32m"
#define ANSI_YELLOW  "\033[33m"
#define ANSI_RED     "\033[31m"
#define ANSI_MAGENTA "\033[35m"

static double elapsed_seconds_now(const BarberShop *shop) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    double sec = (double)(now.tv_sec - shop->start_time.tv_sec);
    double nsec = (double)(now.tv_nsec - shop->start_time.tv_nsec) / 1e9;
    double total = sec + nsec;
    return total < 0.0 ? 0.0 : total;
}

static bool is_abort_requested(const BarberShop *shop) {
    return atomic_load(&shop->abort_requested);
}

static int sem_wait_interruptible(sem_t *sem) {
    while (sem_wait(sem) == -1) {
        if (errno == EINTR) {
            continue;
        }
        perror("sem_wait");
        return -1;
    }
    return 0;
}

static void sleep_ms_interruptible(const BarberShop *shop, int ms) {
    const int step_ms = 15;
    int remaining = ms;
    while (remaining > 0) {
        if (is_abort_requested(shop)) {
            return;
        }
        int chunk = remaining > step_ms ? step_ms : remaining;
        struct timespec ts;
        ts.tv_sec = chunk / 1000;
        ts.tv_nsec = (long)(chunk % 1000) * 1000000L;
        while (nanosleep(&ts, &ts) == -1 && errno == EINTR) {
            if (is_abort_requested(shop)) {
                return;
            }
        }
        remaining -= chunk;
    }
}

static const char *event_color(EventType type) {
    switch (type) {
        case EVT_BARBER_SLEEP:
            return ANSI_BLUE;
        case EVT_BARBER_WAKE:
            return ANSI_YELLOW;
        case EVT_CUSTOMER_SIT:
            return ANSI_MAGENTA;
        case EVT_HAIRCUT_START:
            return ANSI_BOLD ANSI_GREEN;
        case EVT_HAIRCUT_DONE:
            return ANSI_GREEN;
        case EVT_CUSTOMER_LEFT_FULL:
            return ANSI_RED;
        case EVT_SHOP_CLOSED:
            return ANSI_BOLD ANSI_BLUE;
        case EVT_INFO:
        default:
            return ANSI_DIM;
    }
}

/* Not: Çağıran thread shop_mutex kilidini elinde tutuyorsa kilit sırası her zaman shop_mutex -> log_mutex olur. */
static void record_event_locked_shop(BarberShop *shop,
                                     EventType type,
                                     int customer_id,
                                     const char *fmt,
                                     ...) {
    pthread_mutex_lock(&shop->log_mutex);

    double t = elapsed_seconds_now(shop);
    if (shop->event_count < MAX_EVENTS) {
        SimEvent *ev = &shop->events[shop->event_count++];
        ev->timestamp_sec = t;
        ev->type = type;
        ev->customer_id = customer_id;

        va_list args;
        va_start(args, fmt);
        vsnprintf(ev->message, MAX_LOG_MSG, fmt, args);
        va_end(args);

        if (shop->enable_cli_output) {
            char c1[16], c2[16], c3[16], b_str[24];
            if (shop->chair_slots[0] > 0) {
                snprintf(c1, sizeof(c1), "M%d", shop->chair_slots[0]);
            } else {
                snprintf(c1, sizeof(c1), "--");
            }
            if (shop->chair_slots[1] > 0) {
                snprintf(c2, sizeof(c2), "M%d", shop->chair_slots[1]);
            } else {
                snprintf(c2, sizeof(c2), "--");
            }
            if (shop->chair_slots[2] > 0) {
                snprintf(c3, sizeof(c3), "M%d", shop->chair_slots[2]);
            } else {
                snprintf(c3, sizeof(c3), "--");
            }
            if (shop->current_customer_id > 0) {
                snprintf(b_str, sizeof(b_str), "M%d TIRAŞ", shop->current_customer_id);
            } else if (shop->barber_state == BARBER_SLEEPING) {
                snprintf(b_str, sizeof(b_str), "UYUYOR");
            } else if (shop->barber_state == BARBER_FINISHED) {
                snprintf(b_str, sizeof(b_str), "KAPALI");
            } else {
                snprintf(b_str, sizeof(b_str), "HAZIR");
            }

            printf("%s[%06.3fs] %-74s%s | [Berber: %-9s | Koltuklar: %s %s %s (%d/3)]\n",
                   event_color(type),
                   t,
                   ev->message,
                   ANSI_RESET,
                   b_str,
                   c1,
                   c2,
                   c3,
                   shop->waiting_count);
            fflush(stdout);
        }
    }

    pthread_mutex_unlock(&shop->log_mutex);
}

static void record_mutex_activity(BarberShop *shop, int owner_id) {
    shop->mutex_lock_count++;
    shop->last_mutex_owner = owner_id;
}

static void reset_runtime_state(BarberShop *shop) {
    shop->barber_state = BARBER_SLEEPING;
    shop->current_customer_id = 0;
    shop->direct_customer_idx = -1;
    shop->haircut_progress = 0;

    for (int i = 0; i < NUM_CUSTOMERS; ++i) {
        shop->customer_states[i] = CUST_NOT_ARRIVED;
        shop->customer_seat[i] = 0;
        shop->seated_order[i] = 0;
        shop->served_order[i] = 0;
    }
    for (int i = 0; i < NUM_WAITING_CHAIRS; ++i) {
        shop->chair_slots[i] = 0;
        shop->fifo_queue_indices[i] = -1;
    }

    shop->queue_head = 0;
    shop->queue_tail = 0;
    shop->waiting_count = 0;
    shop->mutex_lock_count = 0;
    shop->last_mutex_owner = 0;

    shop->total_arrived = 0;
    shop->total_served = 0;
    shop->total_left_full = 0;
    shop->max_waiting_observed = 0;
    shop->barber_slept_count = 0;
    shop->barber_woke_count = 0;
    shop->seated_order_count = 0;
    shop->served_order_count = 0;

    shop->shop_closed = false;
    shop->simulation_running = false;
    shop->simulation_finished = false;
    atomic_store(&shop->abort_requested, false);

    pthread_mutex_lock(&shop->log_mutex);
    shop->event_count = 0;
    clock_gettime(CLOCK_MONOTONIC, &shop->start_time);
    pthread_mutex_unlock(&shop->log_mutex);
}

static int init_sync_primitives(BarberShop *shop) {
    if (pthread_mutex_init(&shop->shop_mutex, NULL) != 0) {
        return -1;
    }
    if (pthread_mutex_init(&shop->log_mutex, NULL) != 0) {
        pthread_mutex_destroy(&shop->shop_mutex);
        return -1;
    }
    if (sem_init(&shop->sem_customers, 0, 0) != 0) {
        pthread_mutex_destroy(&shop->log_mutex);
        pthread_mutex_destroy(&shop->shop_mutex);
        return -1;
    }
    for (int i = 0; i < NUM_CUSTOMERS; ++i) {
        if (sem_init(&shop->sem_barber_ready[i], 0, 0) != 0) {
            for (int j = 0; j < i; ++j) {
                sem_destroy(&shop->sem_barber_ready[j]);
            }
            sem_destroy(&shop->sem_customers);
            pthread_mutex_destroy(&shop->log_mutex);
            pthread_mutex_destroy(&shop->shop_mutex);
            return -1;
        }
        if (sem_init(&shop->sem_haircut_done[i], 0, 0) != 0) {
            for (int j = 0; j < i; ++j) {
                sem_destroy(&shop->sem_haircut_done[j]);
            }
            for (int j = 0; j <= i; ++j) {
                sem_destroy(&shop->sem_barber_ready[j]);
            }
            sem_destroy(&shop->sem_customers);
            pthread_mutex_destroy(&shop->log_mutex);
            pthread_mutex_destroy(&shop->shop_mutex);
            return -1;
        }
    }
    return 0;
}

static void destroy_sync_primitives(BarberShop *shop) {
    for (int i = 0; i < NUM_CUSTOMERS; ++i) {
        sem_destroy(&shop->sem_barber_ready[i]);
        sem_destroy(&shop->sem_haircut_done[i]);
    }
    sem_destroy(&shop->sem_customers);
    pthread_mutex_destroy(&shop->log_mutex);
    pthread_mutex_destroy(&shop->shop_mutex);
}

int barber_shop_init(BarberShop *shop,
                     SimulationScenario scenario,
                     int haircut_duration_ms,
                     int arrival_base_ms,
                     bool enable_cli_output) {
    if (!shop) {
        return -1;
    }
    memset(shop, 0, sizeof(*shop));
    shop->scenario = scenario;
    shop->haircut_duration_ms = haircut_duration_ms > 20 ? haircut_duration_ms : 20;
    shop->arrival_base_ms = arrival_base_ms > 5 ? arrival_base_ms : 5;
    shop->enable_cli_output = enable_cli_output;
    shop->random_seed = (unsigned int)time(NULL) ^ 0x5A17B9U;
    atomic_init(&shop->abort_requested, false);

    if (init_sync_primitives(shop) != 0) {
        return -1;
    }
    pthread_mutex_lock(&shop->shop_mutex);
    reset_runtime_state(shop);
    pthread_mutex_unlock(&shop->shop_mutex);
    shop->initialized = true;
    return 0;
}

void barber_shop_destroy(BarberShop *shop) {
    if (!shop || !shop->initialized) {
        return;
    }
    barber_shop_request_abort(shop);
    barber_shop_wait_async(shop);
    destroy_sync_primitives(shop);
    shop->initialized = false;
}

void barber_shop_reset(BarberShop *shop,
                       SimulationScenario scenario,
                       int haircut_duration_ms,
                       int arrival_base_ms,
                       bool enable_cli_output) {
    if (!shop) {
        return;
    }
    unsigned int prev_seed = shop->random_seed;
    if (shop->initialized) {
        barber_shop_request_abort(shop);
        barber_shop_wait_async(shop);
        destroy_sync_primitives(shop);
        shop->initialized = false;
    }
    barber_shop_init(shop, scenario, haircut_duration_ms, arrival_base_ms, enable_cli_output);
    if (prev_seed != 0) {
        shop->random_seed = prev_seed;
    }
}

static void *barber_thread_fn(void *arg) {
    BarberShop *shop = (BarberShop *)arg;

    while (true) {
        if (is_abort_requested(shop)) {
            break;
        }

        pthread_mutex_lock(&shop->shop_mutex);
        record_mutex_activity(shop, -1);

        bool all_customers_done = (shop->total_served + shop->total_left_full) >= NUM_CUSTOMERS;
        if (shop->waiting_count == 0 && shop->direct_customer_idx < 0 &&
            (shop->shop_closed || all_customers_done)) {
            shop->barber_state = BARBER_FINISHED;
            shop->current_customer_id = 0;
            shop->haircut_progress = 0;
            record_event_locked_shop(shop,
                                     EVT_SHOP_CLOSED,
                                     0,
                                     "Tüm müşteriler tamamlandı. Berber dükkânı kapattı.");
            pthread_mutex_unlock(&shop->shop_mutex);
            break;
        }

        if (shop->waiting_count == 0 && shop->direct_customer_idx < 0) {
            shop->barber_state = BARBER_SLEEPING;
            shop->current_customer_id = 0;
            shop->haircut_progress = 0;
            shop->barber_slept_count++;
            record_event_locked_shop(shop,
                                     EVT_BARBER_SLEEP,
                                     0,
                                     "Bekleyen müşteri yok. Berber koltuğunda uyuyor (sem_wait)...");
        }
        pthread_mutex_unlock(&shop->shop_mutex);

        /* Müşteri gelene kadar veya dükkân kapanana kadar CPU harcamadan bekle */
        if (sem_wait_interruptible(&shop->sem_customers) != 0) {
            break;
        }

        if (is_abort_requested(shop)) {
            break;
        }

        pthread_mutex_lock(&shop->shop_mutex);
        record_mutex_activity(shop, -1);

        all_customers_done = (shop->total_served + shop->total_left_full) >= NUM_CUSTOMERS;
        if (shop->waiting_count == 0 && shop->direct_customer_idx < 0 &&
            (shop->shop_closed || all_customers_done)) {
            shop->barber_state = BARBER_FINISHED;
            shop->current_customer_id = 0;
            shop->haircut_progress = 0;
            record_event_locked_shop(shop,
                                     EVT_SHOP_CLOSED,
                                     0,
                                     "Tüm müşteriler tamamlandı. Berber dükkânı kapattı.");
            pthread_mutex_unlock(&shop->shop_mutex);
            break;
        }

        int cust_idx = -1;
        int cust_id = 0;

        if (shop->direct_customer_idx >= 0) {
            /* Uyuyan berberi doğrudan uyandıran müşteri zaten berber koltuğunda */
            cust_idx = shop->direct_customer_idx;
            shop->direct_customer_idx = -1;
            cust_id = cust_idx + 1;
            shop->barber_state = BARBER_CUTTING;
            shop->haircut_progress = 0;

            record_event_locked_shop(
                shop,
                EVT_HAIRCUT_START,
                cust_id,
                "Berber, doğrudan berber koltuğuna oturan Müşteri #%d ile tıraşa başlıyor.",
                cust_id);
        } else if (shop->waiting_count > 0) {
            if (shop->barber_state == BARBER_SLEEPING) {
                shop->barber_state = BARBER_WAKING;
                shop->barber_woke_count++;
                record_event_locked_shop(shop,
                                         EVT_BARBER_WAKE,
                                         0,
                                         "Berber gelen müşteri sesiyle uyandı!");
            }

            /* FIFO kuyruğundan sıradaki müşteriyi çıkar */
            cust_idx = shop->fifo_queue_indices[shop->queue_head];
            shop->fifo_queue_indices[shop->queue_head] = -1;
            shop->queue_head = (shop->queue_head + 1) % NUM_WAITING_CHAIRS;
            shop->waiting_count--;

            cust_id = cust_idx + 1;
            int prev_seat = shop->customer_seat[cust_idx];
            if (prev_seat >= 1 && prev_seat <= NUM_WAITING_CHAIRS) {
                shop->chair_slots[prev_seat - 1] = 0;
            }
            shop->customer_seat[cust_idx] = 0;
            shop->customer_states[cust_idx] = CUST_GETTING_HAIRCUT;
            shop->current_customer_id = cust_id;
            shop->barber_state = BARBER_CUTTING;
            shop->haircut_progress = 0;

            if (shop->served_order_count < NUM_CUSTOMERS) {
                shop->served_order[shop->served_order_count++] = cust_id;
            }

            record_event_locked_shop(
                shop,
                EVT_HAIRCUT_START,
                cust_id,
                "Berber, #%d numaralı koltuktaki Müşteri #%d ile tıraşa başlıyor.",
                prev_seat,
                cust_id);
        } else {
            pthread_mutex_unlock(&shop->shop_mutex);
            continue;
        }

        pthread_mutex_unlock(&shop->shop_mutex);

        /* Seçilen müşteriye tıraşın başladığını / koltuğa alındığını bildir */
        sem_post(&shop->sem_barber_ready[cust_idx]);

        /* Tıraş süresini kademeli ilerleme ile gerçekleştir */
        const int steps = 10;
        int step_ms = shop->haircut_duration_ms / steps;
        if (step_ms < 2) {
            step_ms = 2;
        }
        for (int s = 1; s <= steps; ++s) {
            if (is_abort_requested(shop)) {
                break;
            }
            sleep_ms_interruptible(shop, step_ms);
            pthread_mutex_lock(&shop->shop_mutex);
            shop->haircut_progress = (s * 100) / steps;
            pthread_mutex_unlock(&shop->shop_mutex);
        }

        if (is_abort_requested(shop)) {
            sem_post(&shop->sem_haircut_done[cust_idx]);
            break;
        }

        pthread_mutex_lock(&shop->shop_mutex);
        record_mutex_activity(shop, -1);
        shop->customer_states[cust_idx] = CUST_SERVED;
        shop->total_served++;
        shop->current_customer_id = 0;
        shop->haircut_progress = 100;
        record_event_locked_shop(shop,
                                 EVT_HAIRCUT_DONE,
                                 cust_id,
                                 "Müşteri #%d tıraşını tamamladı ve dükkândan ayrılıyor.",
                                 cust_id);
        pthread_mutex_unlock(&shop->shop_mutex);

        /* Müşteriye tıraşının bittiğini bildir */
        sem_post(&shop->sem_haircut_done[cust_idx]);
    }

    return NULL;
}

static void *customer_thread_fn(void *arg) {
    CustomerThreadArg *carg = (CustomerThreadArg *)arg;
    BarberShop *shop = carg->shop;
    int cust_idx = carg->customer_idx;
    int cust_id = cust_idx + 1;

    if (carg->arrival_delay_ms > 0) {
        sleep_ms_interruptible(shop, carg->arrival_delay_ms);
    }

    if (is_abort_requested(shop)) {
        return NULL;
    }

    pthread_mutex_lock(&shop->shop_mutex);
    record_mutex_activity(shop, cust_id);
    shop->total_arrived++;

    if (shop->barber_state == BARBER_SLEEPING &&
        shop->current_customer_id == 0 &&
        shop->waiting_count == 0 &&
        shop->direct_customer_idx < 0) {
        /* Berber uyuyor: ilk müşteri bekleme koltuğunu işgal etmeden doğrudan berber koltuğuna geçer */
        shop->barber_state = BARBER_WAKING;
        shop->barber_woke_count++;
        shop->current_customer_id = cust_id;
        shop->direct_customer_idx = cust_idx;
        shop->haircut_progress = 0;
        shop->customer_seat[cust_idx] = 0;
        shop->customer_states[cust_idx] = CUST_GETTING_HAIRCUT;

        if (shop->seated_order_count < NUM_CUSTOMERS) {
            shop->seated_order[shop->seated_order_count++] = cust_id;
        }
        if (shop->served_order_count < NUM_CUSTOMERS) {
            shop->served_order[shop->served_order_count++] = cust_id;
        }

        record_event_locked_shop(
            shop,
            EVT_BARBER_WAKE,
            cust_id,
            "Müşteri #%d dükkâna geldi, uyuyan berberi uyandırdı ve berber koltuğuna oturdu!",
            cust_id);

        pthread_mutex_unlock(&shop->shop_mutex);

        sem_post(&shop->sem_customers);

        if (sem_wait_interruptible(&shop->sem_barber_ready[cust_idx]) != 0) {
            return NULL;
        }
        if (is_abort_requested(shop)) {
            return NULL;
        }
        sem_wait_interruptible(&shop->sem_haircut_done[cust_idx]);
    } else if (shop->waiting_count < NUM_WAITING_CHAIRS) {
        /* İlk boş bekleme koltuğunu bul */
        int seat_idx = -1;
        for (int s = 0; s < NUM_WAITING_CHAIRS; ++s) {
            if (shop->chair_slots[s] == 0) {
                seat_idx = s;
                break;
            }
        }
        if (seat_idx < 0) {
            seat_idx = 0;
        }

        shop->chair_slots[seat_idx] = cust_id;
        shop->customer_seat[cust_idx] = seat_idx + 1;
        shop->fifo_queue_indices[shop->queue_tail] = cust_idx;
        shop->queue_tail = (shop->queue_tail + 1) % NUM_WAITING_CHAIRS;
        shop->waiting_count++;

        if (shop->waiting_count > shop->max_waiting_observed) {
            shop->max_waiting_observed = shop->waiting_count;
        }
        if (shop->seated_order_count < NUM_CUSTOMERS) {
            shop->seated_order[shop->seated_order_count++] = cust_id;
        }
        shop->customer_states[cust_idx] = CUST_WAITING;

        record_event_locked_shop(
            shop,
            EVT_CUSTOMER_SIT,
            cust_id,
            "Müşteri #%d dükkâna geldi ve #%d numaralı bekleme koltuğuna oturdu (Bekleyen: %d/%d).",
            cust_id,
            seat_idx + 1,
            shop->waiting_count,
            NUM_WAITING_CHAIRS);

        pthread_mutex_unlock(&shop->shop_mutex);

        /* Berbere haber ver */
        sem_post(&shop->sem_customers);

        /* Berber koltuğuna çağrılmayı bekle */
        if (sem_wait_interruptible(&shop->sem_barber_ready[cust_idx]) != 0) {
            return NULL;
        }
        if (is_abort_requested(shop)) {
            return NULL;
        }

        /* Tıraş bitene kadar bekle */
        sem_wait_interruptible(&shop->sem_haircut_done[cust_idx]);
    } else {
        /* 3 bekleme koltuğunun tamamı dolu -> müşteri dükkândan ayrılır */
        shop->customer_states[cust_idx] = CUST_LEFT_FULL;
        shop->total_left_full++;

        record_event_locked_shop(
            shop,
            EVT_CUSTOMER_LEFT_FULL,
            cust_id,
            "Müşteri #%d dükkâna geldi ama 3/3 bekleme koltuğu DOLU! Dükkândan ayrılıyor.",
            cust_id);

        pthread_mutex_unlock(&shop->shop_mutex);
    }

    return NULL;
}

static void build_arrival_schedule(BarberShop *shop, int delays_ms[NUM_CUSTOMERS]) {
    int H = shop->haircut_duration_ms;
    int A = shop->arrival_base_ms;

    switch (shop->scenario) {
        case SCENARIO_BALANCED_DEMO:
            /*
             * Tüm durumları net gösteren dengeli senaryo:
             * - Başlangıçta berber uyur (0..0.25*H)
             * - Müşteri 1 gelir ve berberi uyandırıp berber koltuğuna oturur
             * - Müşteri 2, 3, 4 bekleme koltuklarını (3/3) doldurur
             * - Müşteri 5 ve 6 yer bulamayıp ayrılır
             * - Müşteri 7 açılan bekleme koltuğuna oturur
             * - Kuyruk boşalıp berber tekrar uyuduktan sonra Müşteri 8 gelip uyandırır
             */
            delays_ms[0] = (H * 25) / 100;
            delays_ms[1] = (H * 40) / 100;
            delays_ms[2] = (H * 55) / 100;
            delays_ms[3] = (H * 70) / 100;
            delays_ms[4] = (H * 85) / 100;
            delays_ms[5] = (H * 98) / 100;
            delays_ms[6] = (H * 155) / 100;
            delays_ms[7] = (H * 570) / 100;
            break;

        case SCENARIO_RUSH_HOUR: {
            int step = A / 6;
            if (step < 5) {
                step = 5;
            }
            for (int i = 0; i < NUM_CUSTOMERS; ++i) {
                delays_ms[i] = ((H * 15) / 100) + i * step;
            }
            break;
        }

        case SCENARIO_NO_OVERFLOW:
            for (int i = 0; i < NUM_CUSTOMERS; ++i) {
                delays_ms[i] = ((H * 20) / 100) + i * (H + A);
            }
            break;

        case SCENARIO_RANDOM:
        default: {
            int acc = (H * 18) / 100;
            for (int i = 0; i < NUM_CUSTOMERS; ++i) {
                int jitter = (int)(rand_r(&shop->random_seed) % (unsigned int)(A + 40));
                acc += jitter / 2;
                delays_ms[i] = acc;
            }
            break;
        }
    }
}

int barber_shop_run_blocking(BarberShop *shop) {
    if (!shop || !shop->initialized) {
        return -1;
    }

    pthread_mutex_lock(&shop->shop_mutex);
    reset_runtime_state(shop);
    shop->simulation_running = true;
    record_event_locked_shop(shop,
                             EVT_INFO,
                             0,
                             "Simülasyon başlatıldı (%s | Tıraş: %dms | Geliş: %dms).",
                             scenario_label_tr(shop->scenario),
                             shop->haircut_duration_ms,
                             shop->arrival_base_ms);
    pthread_mutex_unlock(&shop->shop_mutex);

    int delays[NUM_CUSTOMERS];
    build_arrival_schedule(shop, delays);

    CustomerThreadArg cargs[NUM_CUSTOMERS];
    for (int i = 0; i < NUM_CUSTOMERS; ++i) {
        cargs[i].shop = shop;
        cargs[i].customer_idx = i;
        cargs[i].arrival_delay_ms = delays[i];
    }

    if (pthread_create(&shop->barber_thread, NULL, barber_thread_fn, shop) != 0) {
        pthread_mutex_lock(&shop->shop_mutex);
        shop->simulation_running = false;
        pthread_mutex_unlock(&shop->shop_mutex);
        return -1;
    }

    int created_customers = 0;
    bool create_failed = false;
    for (int i = 0; i < NUM_CUSTOMERS; ++i) {
        if (pthread_create(&shop->customer_threads[i], NULL, customer_thread_fn, &cargs[i]) != 0) {
            create_failed = true;
            barber_shop_request_abort(shop);
            break;
        }
        created_customers++;
    }

    for (int i = 0; i < created_customers; ++i) {
        pthread_join(shop->customer_threads[i], NULL);
    }

    /* Tüm müşteriler işini bitirdi; berbere kapanış sinyali gönder */
    pthread_mutex_lock(&shop->shop_mutex);
    shop->shop_closed = true;
    pthread_mutex_unlock(&shop->shop_mutex);
    sem_post(&shop->sem_customers);

    pthread_join(shop->barber_thread, NULL);

    bool aborted = is_abort_requested(shop);
    pthread_mutex_lock(&shop->shop_mutex);
    shop->simulation_running = false;
    shop->simulation_finished = !aborted && !create_failed;
    pthread_mutex_unlock(&shop->shop_mutex);

    return create_failed ? -1 : 0;
}

static void *coordinator_thread_fn(void *arg) {
    BarberShop *shop = (BarberShop *)arg;
    barber_shop_run_blocking(shop);
    return NULL;
}

int barber_shop_start_async(BarberShop *shop) {
    if (!shop || !shop->initialized) {
        return -1;
    }
    if (shop->coordinator_active) {
        barber_shop_wait_async(shop);
    }
    pthread_mutex_lock(&shop->shop_mutex);
    shop->simulation_running = true;
    shop->simulation_finished = false;
    pthread_mutex_unlock(&shop->shop_mutex);

    if (pthread_create(&shop->coordinator_thread, NULL, coordinator_thread_fn, shop) != 0) {
        pthread_mutex_lock(&shop->shop_mutex);
        shop->simulation_running = false;
        pthread_mutex_unlock(&shop->shop_mutex);
        return -1;
    }
    shop->coordinator_active = true;
    return 0;
}

void barber_shop_request_abort(BarberShop *shop) {
    if (!shop || !shop->initialized) {
        return;
    }
    atomic_store(&shop->abort_requested, true);

    pthread_mutex_lock(&shop->shop_mutex);
    shop->shop_closed = true;
    pthread_mutex_unlock(&shop->shop_mutex);

    sem_post(&shop->sem_customers);
    for (int i = 0; i < NUM_CUSTOMERS; ++i) {
        sem_post(&shop->sem_barber_ready[i]);
        sem_post(&shop->sem_haircut_done[i]);
    }
}

void barber_shop_wait_async(BarberShop *shop) {
    if (!shop || !shop->coordinator_active) {
        return;
    }
    pthread_join(shop->coordinator_thread, NULL);
    shop->coordinator_active = false;
}

void barber_shop_get_snapshot(BarberShop *shop, BarberShopSnapshot *out_snapshot) {
    if (!shop || !out_snapshot || !shop->initialized) {
        return;
    }
    memset(out_snapshot, 0, sizeof(*out_snapshot));

    pthread_mutex_lock(&shop->shop_mutex);
    pthread_mutex_lock(&shop->log_mutex);

    out_snapshot->barber_state = shop->barber_state;
    out_snapshot->current_customer_id = shop->current_customer_id;
    out_snapshot->haircut_progress = shop->haircut_progress;

    for (int i = 0; i < NUM_CUSTOMERS; ++i) {
        out_snapshot->customer_states[i] = shop->customer_states[i];
        out_snapshot->customer_seat[i] = shop->customer_seat[i];
        out_snapshot->seated_order[i] = shop->seated_order[i];
        out_snapshot->served_order[i] = shop->served_order[i];
    }
    for (int i = 0; i < NUM_WAITING_CHAIRS; ++i) {
        out_snapshot->chair_slots[i] = shop->chair_slots[i];
        int qidx = (shop->queue_head + i) % NUM_WAITING_CHAIRS;
        if (i < shop->waiting_count && shop->fifo_queue_indices[qidx] >= 0) {
            out_snapshot->fifo_queue[i] = shop->fifo_queue_indices[qidx] + 1;
        } else {
            out_snapshot->fifo_queue[i] = 0;
        }
    }

    out_snapshot->waiting_count = shop->waiting_count;
    int sval = 0;
    if (sem_getvalue(&shop->sem_customers, &sval) == 0) {
        out_snapshot->sem_customers_val = sval;
    }
    out_snapshot->mutex_lock_count = shop->mutex_lock_count;
    out_snapshot->last_mutex_owner = shop->last_mutex_owner;

    out_snapshot->total_arrived = shop->total_arrived;
    out_snapshot->total_served = shop->total_served;
    out_snapshot->total_left_full = shop->total_left_full;
    out_snapshot->max_waiting_observed = shop->max_waiting_observed;
    out_snapshot->barber_slept_count = shop->barber_slept_count;
    out_snapshot->barber_woke_count = shop->barber_woke_count;
    out_snapshot->seated_order_count = shop->seated_order_count;
    out_snapshot->served_order_count = shop->served_order_count;

    out_snapshot->scenario = shop->scenario;
    out_snapshot->haircut_duration_ms = shop->haircut_duration_ms;
    out_snapshot->arrival_base_ms = shop->arrival_base_ms;
    out_snapshot->simulation_running = shop->simulation_running;
    out_snapshot->simulation_finished = shop->simulation_finished;
    if (shop->simulation_running) {
        out_snapshot->elapsed_sec = elapsed_seconds_now(shop);
    } else if (shop->simulation_finished && shop->event_count > 0) {
        out_snapshot->elapsed_sec = shop->events[shop->event_count - 1].timestamp_sec;
    } else {
        out_snapshot->elapsed_sec = 0.0;
    }

    out_snapshot->event_count = shop->event_count;
    for (int i = 0; i < shop->event_count; ++i) {
        out_snapshot->events[i] = shop->events[i];
    }

    pthread_mutex_unlock(&shop->log_mutex);
    pthread_mutex_unlock(&shop->shop_mutex);
}

const char *barber_state_label_tr(BarberState state) {
    switch (state) {
        case BARBER_SLEEPING:
            return "UYUYOR (Müşteri Bekliyor)";
        case BARBER_WAKING:
            return "UYANDI";
        case BARBER_CUTTING:
            return "TIRAŞ EDİYOR";
        case BARBER_FINISHED:
            return "TAMAMLANDI (Dükkân Kapalı)";
        default:
            return "BİLİNMİYOR";
    }
}

const char *customer_state_label_tr(CustomerState state) {
    switch (state) {
        case CUST_NOT_ARRIVED:
            return "Yolda / Gelmedi";
        case CUST_WAITING:
            return "Bekleme Koltuğunda";
        case CUST_GETTING_HAIRCUT:
            return "Tıraş Oluyor";
        case CUST_SERVED:
            return "Tıraş Oldu (Ayrıldı)";
        case CUST_LEFT_FULL:
            return "Yer Yok (Ayrıldı)";
        default:
            return "Bilinmiyor";
    }
}

const char *scenario_label_tr(SimulationScenario scenario) {
    switch (scenario) {
        case SCENARIO_BALANCED_DEMO:
            return "Dengeli Demo (Tüm Durumlar)";
        case SCENARIO_RUSH_HOUR:
            return "Yoğun Saat (Kapasite Testi)";
        case SCENARIO_RANDOM:
            return "Rastgele Geliş";
        case SCENARIO_NO_OVERFLOW:
            return "Sakin Gün (Tamamı Tıraş Olur)";
        default:
            return "Bilinmeyen Senaryo";
    }
}
