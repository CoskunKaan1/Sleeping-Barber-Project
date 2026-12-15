#define _POSIX_C_SOURCE 200809L

#include "barber_shop.h"
#include "gui.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void print_usage(const char *prog) {
    printf("Kullanım: %s [SEÇENEKLER]\n\n", prog);
    printf("Sleeping Barber ile Berber Dükkânı Simülatörü (1 Berber, 8 Müşteri, 3 Bekleme Koltuğu)\n\n");
    printf("Seçenekler:\n");
    printf("  --cli                    GTK3 penceresi yerine terminal (CLI) modunda çalıştır\n");
    printf("  --scenario <tür>         Senaryo: demo (varsayılan), rush, random, calm\n");
    printf("  --haircut-ms <ms>        Tıraş süresi milisaniye (varsayılan: GUI=1000, CLI=400)\n");
    printf("  --arrival-ms <ms>        Geliş aralığı baz süresi ms (varsayılan: 300)\n");
    printf("  --export-frames <dizin>  Simülasyonu çalıştırıp 3 aşama PNG görselini kaydeder\n");
    printf("  --auto-close-ms <ms>     GTK3 penceresini otomatik başlatıp belirtilen sürede kapatır\n");
    printf("  --auto-screenshot <yol>  GTK3 otomatik kapanmadan önce tuval PNG görüntüsü alır\n");
    printf("  -h, --help               Bu yardım mesajını gösterir\n");
}

static bool parse_scenario(const char *name, SimulationScenario *out_scenario) {
    if (strcmp(name, "demo") == 0) {
        *out_scenario = SCENARIO_BALANCED_DEMO;
        return true;
    }
    if (strcmp(name, "rush") == 0) {
        *out_scenario = SCENARIO_RUSH_HOUR;
        return true;
    }
    if (strcmp(name, "random") == 0) {
        *out_scenario = SCENARIO_RANDOM;
        return true;
    }
    if (strcmp(name, "calm") == 0) {
        *out_scenario = SCENARIO_NO_OVERFLOW;
        return true;
    }
    return false;
}

static bool parse_positive_int(const char *str, int min_val, int max_val, int *out_val) {
    if (!str || str[0] == '\0') {
        return false;
    }
    errno = 0;
    char *endptr = NULL;
    long val = strtol(str, &endptr, 10);
    if (errno != 0 || endptr == str || *endptr != '\0') {
        return false;
    }
    if (val < min_val || val > max_val) {
        return false;
    }
    *out_val = (int)val;
    return true;
}

static void print_cli_summary(const BarberShopSnapshot *snap, SimulationScenario scenario) {
    printf("\n================================================================================\n");
    printf("  SLEEPING BARBER SİMÜLASYON ÖZET RAPORU\n");
    printf("================================================================================\n");
    printf("  Senaryo                            : %s\n", scenario_label_tr(scenario));
    printf("  Toplam Süre                        : %.3f saniye\n", snap->elapsed_sec);
    printf("  Toplam Müşteri Thread'i            : %d\n", NUM_CUSTOMERS);
    printf("  Dükkâna Gelen Müşteri              : %d\n", snap->total_arrived);
    printf("  Tıraş Olan Müşteri                 : %d\n", snap->total_served);
    printf("  Bekleme Koltukları Dolu Ayrılan    : %d\n", snap->total_left_full);
    printf("  Gözlemlenen Maks. Bekleme          : %d / %d koltuk\n",
           snap->max_waiting_observed,
           NUM_WAITING_CHAIRS);
    printf("  Berber Uyuma / Uyanma Sayısı       : %d / %d\n",
           snap->barber_slept_count,
           snap->barber_woke_count);
    printf("  shop_mutex Kilit Edinme Sayısı     : %d\n", snap->mutex_lock_count);
    printf("  FIFO Tıraş Sırası                  : ");
    for (int i = 0; i < snap->served_order_count; ++i) {
        printf("%sM%d", i > 0 ? " -> " : "", snap->served_order[i]);
    }
    printf("\n--------------------------------------------------------------------------------\n");
    printf("  Müşteri Durumları:\n");
    for (int i = 0; i < NUM_CUSTOMERS; ++i) {
        printf("    - Müşteri #%d : %s\n", i + 1, customer_state_label_tr(snap->customer_states[i]));
    }
    printf("================================================================================\n\n");
}

static void sleep_ms_plain(int ms) {
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

static int run_export_frames(BarberShop *shop, const char *dir) {
    char path1[512], path2[512], path3[512];
    snprintf(path1, sizeof(path1), "%s/1_barber_sleeping.png", dir);
    snprintf(path2, sizeof(path2), "%s/2_waiting_room_full.png", dir);
    snprintf(path3, sizeof(path3), "%s/3_simulation_completed.png", dir);

    if (barber_shop_start_async(shop) != 0) {
        fprintf(stderr, "Hata: Simülasyon başlatılamadı.\n");
        return 1;
    }

    bool saved1 = false;
    bool saved2 = false;
    bool saved3 = false;

    for (int tick = 0; tick < 1500; ++tick) {
        BarberShopSnapshot snap;
        barber_shop_get_snapshot(shop, &snap);

        if (!saved1 && snap.barber_state == BARBER_SLEEPING && snap.total_arrived == 0 &&
            snap.simulation_running && snap.event_count >= 2) {
            if (gui_export_snapshot_png(&snap, path1) == 0) {
                printf("Kare kaydedildi: %s\n", path1);
                saved1 = true;
            }
        }

        if (!saved2 && snap.barber_state == BARBER_CUTTING &&
            snap.waiting_count == NUM_WAITING_CHAIRS && snap.total_left_full >= 1) {
            if (gui_export_snapshot_png(&snap, path2) == 0) {
                printf("Kare kaydedildi: %s\n", path2);
                saved2 = true;
            }
        }

        if (snap.simulation_finished) {
            if (!saved3) {
                if (gui_export_snapshot_png(&snap, path3) == 0) {
                    printf("Kare kaydedildi: %s\n", path3);
                    saved3 = true;
                }
            }
            break;
        }
        sleep_ms_plain(10);
    }

    barber_shop_wait_async(shop);
    return (saved1 && saved2 && saved3) ? 0 : 1;
}

int main(int argc, char **argv) {
    bool cli_mode = false;
    bool haircut_explicit = false;
    SimulationScenario scenario = SCENARIO_BALANCED_DEMO;
    int haircut_ms = 1000;
    int arrival_ms = 300;
    const char *export_dir = NULL;
    GuiOptions gui_opts = {0, NULL};

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--cli") == 0) {
            cli_mode = true;
        } else if (strcmp(argv[i], "--scenario") == 0 && i + 1 < argc) {
            const char *s_arg = argv[++i];
            if (!parse_scenario(s_arg, &scenario)) {
                fprintf(stderr, "Hata: Geçersiz senaryo '%s' (geçerli: demo, rush, random, calm).\n", s_arg);
                return 1;
            }
        } else if (strcmp(argv[i], "--haircut-ms") == 0 && i + 1 < argc) {
            const char *h_arg = argv[++i];
            if (!parse_positive_int(h_arg, 20, 60000, &haircut_ms)) {
                fprintf(stderr, "Hata: Geçersiz --haircut-ms değeri '%s' (20..60000 arası olmalı).\n", h_arg);
                return 1;
            }
            haircut_explicit = true;
        } else if (strcmp(argv[i], "--arrival-ms") == 0 && i + 1 < argc) {
            const char *a_arg = argv[++i];
            if (!parse_positive_int(a_arg, 5, 60000, &arrival_ms)) {
                fprintf(stderr, "Hata: Geçersiz --arrival-ms değeri '%s' (5..60000 arası olmalı).\n", a_arg);
                return 1;
            }
        } else if (strcmp(argv[i], "--export-frames") == 0 && i + 1 < argc) {
            export_dir = argv[++i];
        } else if (strcmp(argv[i], "--auto-close-ms") == 0 && i + 1 < argc) {
            const char *c_arg = argv[++i];
            if (!parse_positive_int(c_arg, 50, 600000, &gui_opts.auto_close_ms)) {
                fprintf(stderr, "Hata: Geçersiz --auto-close-ms değeri '%s' (50..600000 arası olmalı).\n", c_arg);
                return 1;
            }
        } else if (strcmp(argv[i], "--auto-screenshot") == 0 && i + 1 < argc) {
            gui_opts.auto_screenshot_path = argv[++i];
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            fprintf(stderr, "Bilinmeyen veya eksik parametreli argüman: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    if (cli_mode && !haircut_explicit) {
        haircut_ms = 400;
    }

    BarberShop shop;
    if (barber_shop_init(&shop, scenario, haircut_ms, arrival_ms, cli_mode) != 0) {
        fprintf(stderr, "Hata: Berber dükkânı senkronizasyon yapıları başlatılamadı.\n");
        return 1;
    }

    int exit_code = 0;

    if (export_dir != NULL) {
        exit_code = run_export_frames(&shop, export_dir);
    } else if (cli_mode) {
        printf("\n=== SLEEPING BARBER SİMÜLASYONU (TERMİNAL MODU) ===\n");
        printf("Senaryo: %s | 1 Berber Thread | 8 Müşteri Thread | 3 Bekleme Koltuğu\n\n",
               scenario_label_tr(scenario));
        if (barber_shop_run_blocking(&shop) != 0) {
            exit_code = 1;
        } else {
            BarberShopSnapshot snap;
            barber_shop_get_snapshot(&shop, &snap);
            print_cli_summary(&snap, scenario);
        }
    } else {
        if (gui_run(&argc, &argv, &shop, &gui_opts) != 0) {
            fprintf(stderr,
                    "Uyarı: Grafik sunucusu (DISPLAY) başlatılamadı; terminal (--cli) moduna geçiliyor...\n");
            barber_shop_reset(&shop, scenario, haircut_explicit ? haircut_ms : 400, arrival_ms, true);
            if (barber_shop_run_blocking(&shop) != 0) {
                exit_code = 1;
            } else {
                BarberShopSnapshot snap;
                barber_shop_get_snapshot(&shop, &snap);
                print_cli_summary(&snap, scenario);
            }
        }
    }

    barber_shop_destroy(&shop);
    return exit_code;
}
