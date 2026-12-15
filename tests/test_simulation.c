#define _POSIX_C_SOURCE 200809L

#include "barber_shop.h"

#include <assert.h>
#include <stdio.h>

static void test_balanced_demo(void) {
    printf("[TEST 1] Dengeli Demo (Uyuma, Uyanma, 3 Koltuk Dolumu, Ayrılma)...\n");
    BarberShop shop;
    assert(barber_shop_init(&shop, SCENARIO_BALANCED_DEMO, 200, 60, false) == 0);
    assert(barber_shop_run_blocking(&shop) == 0);

    BarberShopSnapshot snap;
    barber_shop_get_snapshot(&shop, &snap);

    assert(snap.simulation_finished == true);
    assert(snap.simulation_running == false);
    assert(snap.barber_state == BARBER_FINISHED);
    assert(snap.current_customer_id == 0);
    assert(snap.waiting_count == 0);
    assert(snap.total_arrived == NUM_CUSTOMERS);
    assert(snap.total_served + snap.total_left_full == NUM_CUSTOMERS);
    assert(snap.max_waiting_observed == NUM_WAITING_CHAIRS);
    assert(snap.total_left_full >= 1);
    assert(snap.total_served >= 4);
    assert(snap.barber_slept_count >= 2);
    assert(snap.barber_woke_count >= 2);

    barber_shop_destroy(&shop);
    printf("  -> BAŞARILI (Tıraş: %d, Ayrılan: %d, Uyuma: %d, Uyanma: %d)\n",
           snap.total_served,
           snap.total_left_full,
           snap.barber_slept_count,
           snap.barber_woke_count);
}

static void test_rush_hour_capacity(void) {
    printf("[TEST 2] Yoğun Saat (Kapasite Sınırı <= 3 ve Dolu Koltuktan Ayrılma)...\n");
    BarberShop shop;
    assert(barber_shop_init(&shop, SCENARIO_RUSH_HOUR, 220, 40, false) == 0);
    assert(barber_shop_run_blocking(&shop) == 0);

    BarberShopSnapshot snap;
    barber_shop_get_snapshot(&shop, &snap);

    assert(snap.simulation_finished == true);
    assert(snap.waiting_count == 0);
    assert(snap.total_arrived == NUM_CUSTOMERS);
    assert(snap.total_served + snap.total_left_full == NUM_CUSTOMERS);
    assert(snap.max_waiting_observed <= NUM_WAITING_CHAIRS);
    assert(snap.max_waiting_observed == NUM_WAITING_CHAIRS);
    assert(snap.total_left_full >= 3);

    barber_shop_destroy(&shop);
    printf("  -> BAŞARILI (Tıraş: %d, Ayrılan: %d, Maks Bekleyen: %d/3)\n",
           snap.total_served,
           snap.total_left_full,
           snap.max_waiting_observed);
}

static void test_calm_day_all_served(void) {
    printf("[TEST 3] Sakin Gün (Tüm 8 Müşteri Tıraş Olur, Ayrılan = 0)...\n");
    BarberShop shop;
    assert(barber_shop_init(&shop, SCENARIO_NO_OVERFLOW, 100, 50, false) == 0);
    assert(barber_shop_run_blocking(&shop) == 0);

    BarberShopSnapshot snap;
    barber_shop_get_snapshot(&shop, &snap);

    assert(snap.simulation_finished == true);
    assert(snap.total_arrived == NUM_CUSTOMERS);
    assert(snap.total_served == NUM_CUSTOMERS);
    assert(snap.total_left_full == 0);
    assert(snap.max_waiting_observed <= 1);
    assert(snap.barber_slept_count >= 7);
    assert(snap.barber_woke_count >= 7);

    for (int i = 0; i < NUM_CUSTOMERS; ++i) {
        assert(snap.customer_states[i] == CUST_SERVED);
    }

    barber_shop_destroy(&shop);
    printf("  -> BAŞARILI (Tıraş: %d/8, Ayrılan: %d, Berber Uyuma: %d)\n",
           snap.total_served,
           snap.total_left_full,
           snap.barber_slept_count);
}

static void test_fifo_ordering(void) {
    printf("[TEST 4] FIFO Sıra Doğrulaması (Bekleyen Müşteriler Geliş Sırasıyla Tıraş Edilir)...\n");
    SimulationScenario scenarios[2] = {SCENARIO_BALANCED_DEMO, SCENARIO_RUSH_HOUR};

    for (int s = 0; s < 2; ++s) {
        BarberShop shop;
        assert(barber_shop_init(&shop, scenarios[s], 180, 50, false) == 0);
        assert(barber_shop_run_blocking(&shop) == 0);

        BarberShopSnapshot snap;
        barber_shop_get_snapshot(&shop, &snap);

        assert(snap.seated_order_count == snap.served_order_count);
        assert(snap.served_order_count == snap.total_served);
        for (int i = 0; i < snap.served_order_count; ++i) {
            assert(snap.seated_order[i] == snap.served_order[i]);
        }

        barber_shop_destroy(&shop);
    }
    printf("  -> BAŞARILI (Oturan ve Tıraş Edilen Müşteri Sırası %%100 FIFO)\n");
}

int main(void) {
    printf("=== SLEEPING BARBER OTOMATİK DOĞRULAMA TESTLERİ ===\n");
    test_balanced_demo();
    test_rush_hour_capacity();
    test_calm_day_all_served();
    test_fifo_ordering();
    printf("=== TÜM TESTLER BAŞARIYLA GEÇTİ (4/4) ===\n");
    return 0;
}
