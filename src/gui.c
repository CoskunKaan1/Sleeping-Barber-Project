#define _POSIX_C_SOURCE 200809L

#include "gui.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct {
    BarberShop *shop;
    GtkWidget *window;
    GtkWidget *drawing_area;
    GtkWidget *btn_start;
    GtkWidget *btn_reset;
    GtkWidget *combo_scenario;
    GtkWidget *spin_haircut;
    GtkWidget *spin_arrival;
    GtkWidget *log_view;
    GtkWidget *log_scrolled;
    GtkTextBuffer *log_buffer;
    GtkTextMark *end_mark;
    GtkWidget *status_bar_label;

    int last_logged_count;
    guint timer_id;
    int auto_close_ms;
    int elapsed_ui_ms;
    const char *auto_screenshot_path;
    bool auto_started;
} GuiApp;

/* ---------------------- Cairo Yardımcı Çizim Fonksiyonları ---------------------- */

static void draw_rounded_rect(cairo_t *cr, double x, double y, double w, double h, double r) {
    double deg = M_PI / 180.0;
    if (r > w / 2.0) r = w / 2.0;
    if (r > h / 2.0) r = h / 2.0;
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -90 * deg, 0 * deg);
    cairo_arc(cr, x + w - r, y + h - r, r, 0 * deg, 90 * deg);
    cairo_arc(cr, x + r, y + h - r, r, 90 * deg, 180 * deg);
    cairo_arc(cr, x + r, y + r, r, 180 * deg, 270 * deg);
    cairo_close_path(cr);
}

static void draw_text_left(cairo_t *cr,
                           const char *text,
                           double x,
                           double y,
                           double size,
                           int bold,
                           double r,
                           double g,
                           double b) {
    cairo_save(cr);
    cairo_select_font_face(cr,
                           "DejaVu Sans",
                           CAIRO_FONT_SLANT_NORMAL,
                           bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, size);
    cairo_set_source_rgb(cr, r, g, b);
    cairo_move_to(cr, x, y);
    cairo_show_text(cr, text ? text : "");
    cairo_restore(cr);
}

static void draw_text_center(cairo_t *cr,
                             const char *text,
                             double cx,
                             double cy,
                             double size,
                             int bold,
                             double r,
                             double g,
                             double b) {
    cairo_text_extents_t ext;
    cairo_save(cr);
    cairo_select_font_face(cr,
                           "DejaVu Sans",
                           CAIRO_FONT_SLANT_NORMAL,
                           bold ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, size);
    cairo_text_extents(cr, text ? text : "", &ext);
    cairo_set_source_rgb(cr, r, g, b);
    double tx = cx - (ext.width / 2.0 + ext.x_bearing);
    double ty = cy - (ext.height / 2.0 + ext.y_bearing);
    cairo_move_to(cr, tx, ty);
    cairo_show_text(cr, text ? text : "");
    cairo_restore(cr);
}

static void draw_pill(cairo_t *cr,
                      double x,
                      double y,
                      double w,
                      double h,
                      const char *text,
                      double font_size,
                      double bg_r,
                      double bg_g,
                      double bg_b,
                      double fg_r,
                      double fg_g,
                      double fg_b) {
    draw_rounded_rect(cr, x, y, w, h, h / 2.0);
    cairo_set_source_rgba(cr, bg_r, bg_g, bg_b, 0.24);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, bg_r, bg_g, bg_b, 0.85);
    cairo_set_line_width(cr, 1.3);
    cairo_stroke(cr);
    draw_text_center(cr, text, x + w / 2.0, y + h / 2.0, font_size, 1, fg_r, fg_g, fg_b);
}

static void draw_barber_pole(cairo_t *cr, double x, double y, double w, double h) {
    cairo_save(cr);
    /* Üst ve alt kapak */
    cairo_set_source_rgb(cr, 0.75, 0.80, 0.88);
    draw_rounded_rect(cr, x - 2, y, w + 4, 8, 3);
    cairo_fill(cr);
    draw_rounded_rect(cr, x - 2, y + h - 8, w + 4, 8, 3);
    cairo_fill(cr);

    /* Cam gövde */
    draw_rounded_rect(cr, x, y + 8, w, h - 16, 4);
    cairo_set_source_rgb(cr, 0.95, 0.97, 1.0);
    cairo_fill_preserve(cr);
    cairo_clip(cr);

    /* Kırmızı & mavi diyagonal şeritler */
    for (double sy = y - 20; sy < y + h + 20; sy += 24.0) {
        cairo_move_to(cr, x - 4, sy);
        cairo_line_to(cr, x + w + 4, sy + 12);
        cairo_line_to(cr, x + w + 4, sy + 20);
        cairo_line_to(cr, x - 4, sy + 8);
        cairo_close_path(cr);
        cairo_set_source_rgb(cr, 0.88, 0.22, 0.26);
        cairo_fill(cr);

        cairo_move_to(cr, x - 4, sy + 12);
        cairo_line_to(cr, x + w + 4, sy + 24);
        cairo_line_to(cr, x + w + 4, sy + 30);
        cairo_line_to(cr, x - 4, sy + 18);
        cairo_close_path(cr);
        cairo_set_source_rgb(cr, 0.16, 0.45, 0.88);
        cairo_fill(cr);
    }
    cairo_restore(cr);

    draw_rounded_rect(cr, x, y + 8, w, h - 16, 4);
    cairo_set_source_rgb(cr, 0.35, 0.45, 0.60);
    cairo_set_line_width(cr, 1.2);
    cairo_stroke(cr);
}

static void draw_barber_avatar(cairo_t *cr, double cx, double cy, BarberState state) {
    /* Vücut / önlük */
    cairo_save(cr);
    draw_rounded_rect(cr, cx - 22, cy + 16, 44, 34, 12);
    if (state == BARBER_SLEEPING) {
        cairo_set_source_rgb(cr, 0.22, 0.46, 0.72);
    } else if (state == BARBER_CUTTING) {
        cairo_set_source_rgb(cr, 0.08, 0.62, 0.45);
    } else if (state == BARBER_WAKING) {
        cairo_set_source_rgb(cr, 0.85, 0.55, 0.12);
    } else {
        cairo_set_source_rgb(cr, 0.45, 0.42, 0.68);
    }
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.88, 0.92, 0.98);
    cairo_set_line_width(cr, 1.5);
    cairo_stroke(cr);

    /* Kafa */
    cairo_arc(cr, cx, cy, 18, 0, 2 * M_PI);
    cairo_set_source_rgb(cr, 0.96, 0.82, 0.68);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.25, 0.22, 0.20);
    cairo_set_line_width(cr, 1.4);
    cairo_stroke(cr);

    /* Saç üst şeridi */
    cairo_arc(cr, cx, cy - 3, 18, M_PI, 2 * M_PI);
    cairo_set_source_rgb(cr, 0.18, 0.20, 0.26);
    cairo_fill(cr);

    /* Yüz ifadesi */
    cairo_set_source_rgb(cr, 0.12, 0.15, 0.20);
    cairo_set_line_width(cr, 1.8);
    if (state == BARBER_SLEEPING) {
        /* Kapalı uyuyan gözler */
        cairo_arc(cr, cx - 6, cy + 1, 3.5, 0, M_PI);
        cairo_stroke(cr);
        cairo_arc(cr, cx + 6, cy + 1, 3.5, 0, M_PI);
        cairo_stroke(cr);
        /* Uyku Zzz baloncukları */
        draw_text_left(cr, "Z", cx + 22, cy - 12, 13, 1, 0.45, 0.80, 1.0);
        draw_text_left(cr, "z", cx + 33, cy - 22, 10, 1, 0.55, 0.86, 1.0);
        draw_text_left(cr, "z", cx + 41, cy - 30, 8, 1, 0.65, 0.92, 1.0);
    } else {
        /* Açık gözler */
        cairo_arc(cr, cx - 6, cy, 2.3, 0, 2 * M_PI);
        cairo_fill(cr);
        cairo_arc(cr, cx + 6, cy, 2.3, 0, 2 * M_PI);
        cairo_fill(cr);
        /* Gülümseme */
        cairo_arc(cr, cx, cy + 5, 5.5, 0.15 * M_PI, 0.85 * M_PI);
        cairo_stroke(cr);

        if (state == BARBER_CUTTING) {
            /* Makas vektörü (sağ el tarafında) */
            double sx = cx + 28;
            double sy = cy + 6;
            cairo_set_source_rgb(cr, 0.85, 0.90, 0.96);
            cairo_set_line_width(cr, 2.0);
            cairo_move_to(cr, sx - 7, sy - 7);
            cairo_line_to(cr, sx + 9, sy + 7);
            cairo_move_to(cr, sx - 7, sy + 7);
            cairo_line_to(cr, sx + 9, sy - 7);
            cairo_stroke(cr);
            cairo_arc(cr, sx - 10, sy - 8, 3.2, 0, 2 * M_PI);
            cairo_stroke(cr);
            cairo_arc(cr, sx - 10, sy + 8, 3.2, 0, 2 * M_PI);
            cairo_stroke(cr);
        } else if (state == BARBER_WAKING) {
            draw_text_left(cr, "!", cx + 24, cy - 10, 16, 1, 1.0, 0.78, 0.22);
        }
    }
    cairo_restore(cr);
}

static void draw_waiting_chair(cairo_t *cr,
                               double x,
                               double y,
                               double w,
                               double h,
                               int chair_num,
                               int customer_id,
                               int fifo_pos) {
    bool occupied = (customer_id > 0);
    draw_rounded_rect(cr, x, y, w, h, 10);
    if (occupied) {
        cairo_set_source_rgba(cr, 0.96, 0.62, 0.04, 0.16);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, 0.96, 0.62, 0.04);
        cairo_set_line_width(cr, 2.0);
    } else {
        cairo_set_source_rgb(cr, 0.09, 0.14, 0.24);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, 0.26, 0.34, 0.46);
        cairo_set_line_width(cr, 1.3);
    }
    cairo_stroke(cr);

    char title[32];
    snprintf(title, sizeof(title), "Koltuk #%d", chair_num);
    draw_text_center(cr,
                     title,
                     x + w / 2.0,
                     y + 16,
                     11.5,
                     1,
                     occupied ? 0.99 : 0.62,
                     occupied ? 0.78 : 0.70,
                     occupied ? 0.30 : 0.80);

    /* Koltuk silüeti */
    double cx = x + w / 2.0;
    double cy = y + h * 0.46;
    double cw = w * 0.46;
    draw_rounded_rect(cr, cx - cw / 2.0, cy - 18, cw, 24, 5);
    cairo_set_source_rgb(cr, occupied ? 0.34 : 0.18, occupied ? 0.28 : 0.24, occupied ? 0.18 : 0.34);
    cairo_fill(cr);
    draw_rounded_rect(cr, cx - cw / 2.0 - 4, cy + 4, cw + 8, 12, 4);
    cairo_set_source_rgb(cr, occupied ? 0.44 : 0.22, occupied ? 0.35 : 0.29, occupied ? 0.20 : 0.40);
    cairo_fill(cr);

    if (occupied) {
        /* Oturan müşteri rozeti */
        cairo_arc(cr, cx, cy - 4, 15, 0, 2 * M_PI);
        cairo_set_source_rgb(cr, 0.96, 0.62, 0.04);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, 1.0, 0.95, 0.85);
        cairo_set_line_width(cr, 1.6);
        cairo_stroke(cr);

        char mbuf[16];
        snprintf(mbuf, sizeof(mbuf), "M%d", customer_id);
        draw_text_center(cr, mbuf, cx, cy - 4, 11.5, 1, 0.08, 0.09, 0.12);

        char cbuf[32];
        snprintf(cbuf, sizeof(cbuf), "Müşteri #%d", customer_id);
        draw_text_center(cr, cbuf, cx, y + h - 32, 11.0, 1, 0.98, 0.98, 0.99);

        if (fifo_pos > 0) {
            char fbuf[32];
            snprintf(fbuf, sizeof(fbuf), "FIFO Sıra: #%d", fifo_pos);
            draw_pill(cr, x + 12, y + h - 22, w - 24, 17, fbuf, 9.5, 0.96, 0.62, 0.04, 1.0, 0.90, 0.65);
        }
    } else {
        draw_text_center(cr, "BOŞ", cx, y + h - 22, 11.0, 1, 0.45, 0.54, 0.66);
    }
}

void gui_render_scene(cairo_t *cr, int width, int height, const BarberShopSnapshot *snap) {
    if (!cr || !snap || width < 320 || height < 320) {
        return;
    }

    const double pad = 14.0;
    double W = (double)width;
    double H = (double)height;

    /* 1. Arka Plan */
    cairo_set_source_rgb(cr, 0.059, 0.090, 0.165); /* #0f172a */
    cairo_rectangle(cr, 0, 0, W, H);
    cairo_fill(cr);

    /* 2. Üst Başlık Bandı */
    double hdr_h = 54.0;
    draw_rounded_rect(cr, pad, pad, W - 2 * pad, hdr_h, 10);
    cairo_set_source_rgb(cr, 0.118, 0.161, 0.231); /* #1e293b */
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.20, 0.26, 0.36);
    cairo_set_line_width(cr, 1.2);
    cairo_stroke(cr);

    draw_text_left(cr,
                   "SLEEPING BARBER — BERBER DÜKKÂNI SİMÜLATÖRÜ",
                   pad + 16,
                   pad + 24,
                   15.5,
                   1,
                   0.96,
                   0.98,
                   1.0);
    draw_text_left(cr,
                   "1 Berber Thread'i  |  8 Müşteri Thread'i  |  3 Bekleme Koltuğu (POSIX pthread & semaphore)",
                   pad + 16,
                   pad + 43,
                   11.0,
                   0,
                   0.60,
                   0.68,
                   0.80);

    char time_buf[48];
    snprintf(time_buf, sizeof(time_buf), "Süre: %.2f sn", snap->elapsed_sec);
    draw_pill(cr, W - pad - 246, pad + 13, 112, 28, time_buf, 11.0, 0.22, 0.74, 0.97, 0.85, 0.95, 1.0);

    if (snap->simulation_running) {
        draw_pill(cr, W - pad - 124, pad + 13, 110, 28, "ÇALIŞIYOR", 11.0, 0.06, 0.73, 0.51, 0.85, 1.0, 0.92);
    } else if (snap->simulation_finished) {
        draw_pill(cr, W - pad - 124, pad + 13, 110, 28, "TAMAMLANDI", 10.5, 0.55, 0.36, 0.96, 0.93, 0.88, 1.0);
    } else {
        draw_pill(cr, W - pad - 124, pad + 13, 110, 28, "HAZIR", 11.0, 0.39, 0.45, 0.55, 0.90, 0.94, 0.98);
    }

    /* 3. Orta Üst Satır: Berber İstasyonu (Sol) + 3 Bekleme Koltuğu (Sağ) */
    double row1_y = pad + hdr_h + 12.0;
    double row1_h = H * 0.31;
    if (row1_h < 190.0) row1_h = 190.0;
    if (row1_h > 235.0) row1_h = 235.0;

    double barber_w = (W - 3 * pad) * 0.41;
    double wait_x = pad + barber_w + pad;
    double wait_w = (W - 3 * pad) - barber_w;

    /* 3A. Berber İstasyonu Kartı */
    draw_rounded_rect(cr, pad, row1_y, barber_w, row1_h, 12);
    cairo_set_source_rgb(cr, 0.118, 0.161, 0.231);
    cairo_fill_preserve(cr);
    if (snap->barber_state == BARBER_CUTTING) {
        cairo_set_source_rgb(cr, 0.06, 0.73, 0.51);
    } else if (snap->barber_state == BARBER_SLEEPING) {
        cairo_set_source_rgb(cr, 0.22, 0.74, 0.97);
    } else if (snap->barber_state == BARBER_WAKING) {
        cairo_set_source_rgb(cr, 0.98, 0.75, 0.14);
    } else {
        cairo_set_source_rgb(cr, 0.55, 0.36, 0.96);
    }
    cairo_set_line_width(cr, 1.8);
    cairo_stroke(cr);

    draw_text_left(cr, "BERBER İSTASYONU (1 Thread)", pad + 14, row1_y + 24, 12.5, 1, 0.92, 0.96, 1.0);

    const char *b_pill = "UYUYOR";
    double br = 0.22, bg = 0.74, bb = 0.97;
    if (snap->barber_state == BARBER_WAKING) {
        b_pill = "UYANDI";
        br = 0.98; bg = 0.75; bb = 0.14;
    } else if (snap->barber_state == BARBER_CUTTING) {
        b_pill = "TIRAŞ EDİYOR";
        br = 0.06; bg = 0.73; bb = 0.51;
    } else if (snap->barber_state == BARBER_FINISHED) {
        b_pill = "KAPALI";
        br = 0.55; bg = 0.36; bb = 0.96;
    }
    draw_pill(cr, pad + barber_w - 118, row1_y + 9, 106, 22, b_pill, 10.0, br, bg, bb, 0.98, 0.99, 1.0);

    /* Berber Direği ve Avatar */
    draw_barber_pole(cr, pad + 18, row1_y + 42, 16, row1_h - 60);
    draw_barber_avatar(cr, pad + 82, row1_y + 78, snap->barber_state);

    /* Berber Koltuğu ve İlerleme Çubuğu */
    double bchair_x = pad + 132;
    double bchair_w = barber_w - 148;
    double bchair_y = row1_y + 46;
    double bchair_h = row1_h - 62;
    draw_rounded_rect(cr, bchair_x, bchair_y, bchair_w, bchair_h, 10);
    if (snap->current_customer_id > 0) {
        cairo_set_source_rgba(cr, 0.06, 0.73, 0.51, 0.14);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, 0.06, 0.73, 0.51);
    } else {
        cairo_set_source_rgb(cr, 0.09, 0.13, 0.22);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, 0.25, 0.33, 0.45);
    }
    cairo_set_line_width(cr, 1.4);
    cairo_stroke(cr);

    draw_text_center(cr, "BERBER KOLTUĞU", bchair_x + bchair_w / 2.0, bchair_y + 20, 10.5, 1, 0.65, 0.75, 0.88);
    if (snap->current_customer_id > 0) {
        char cur_buf[40];
        snprintf(cur_buf, sizeof(cur_buf), "Müşteri #%d", snap->current_customer_id);
        draw_text_center(cr, cur_buf, bchair_x + bchair_w / 2.0, bchair_y + 48, 15.0, 1, 0.35, 0.96, 0.75);
        draw_text_center(cr, "Tıraş Devam Ediyor", bchair_x + bchair_w / 2.0, bchair_y + 68, 10.5, 0, 0.78, 0.92, 0.86);
    } else if (snap->barber_state == BARBER_SLEEPING) {
        draw_text_center(cr, "BOŞ (Uyuyor)", bchair_x + bchair_w / 2.0, bchair_y + 52, 13.0, 1, 0.45, 0.80, 1.0);
        draw_text_center(cr, "sem_wait() bekliyor", bchair_x + bchair_w / 2.0, bchair_y + 72, 10.0, 0, 0.58, 0.70, 0.82);
    } else {
        draw_text_center(cr, "BOŞ", bchair_x + bchair_w / 2.0, bchair_y + 54, 13.0, 1, 0.62, 0.70, 0.80);
    }

    /* İlerleme Çubuğu */
    double bar_x = bchair_x + 14;
    double bar_y = bchair_y + bchair_h - 32;
    double bar_w = bchair_w - 28;
    double bar_h = 16;
    draw_rounded_rect(cr, bar_x, bar_y, bar_w, bar_h, 6);
    cairo_set_source_rgb(cr, 0.06, 0.09, 0.16);
    cairo_fill(cr);
    if (snap->current_customer_id > 0 && snap->haircut_progress > 0) {
        double fill_w = bar_w * ((double)snap->haircut_progress / 100.0);
        if (fill_w < 8.0) fill_w = 8.0;
        draw_rounded_rect(cr, bar_x, bar_y, fill_w, bar_h, 6);
        cairo_set_source_rgb(cr, 0.06, 0.73, 0.51);
        cairo_fill(cr);
    }
    char prog_buf[24];
    snprintf(prog_buf, sizeof(prog_buf), "%%%d", snap->current_customer_id > 0 ? snap->haircut_progress : 0);
    draw_text_center(cr, prog_buf, bar_x + bar_w / 2.0, bar_y + bar_h / 2.0, 10.0, 1, 0.95, 0.98, 1.0);

    /* 3B. Bekleme Odası Kartı (3 Koltuk) */
    draw_rounded_rect(cr, wait_x, row1_y, wait_w, row1_h, 12);
    cairo_set_source_rgb(cr, 0.118, 0.161, 0.231);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, snap->waiting_count == NUM_WAITING_CHAIRS ? 0.94 : 0.22,
                         snap->waiting_count == NUM_WAITING_CHAIRS ? 0.27 : 0.30,
                         snap->waiting_count == NUM_WAITING_CHAIRS ? 0.27 : 0.42);
    cairo_set_line_width(cr, snap->waiting_count == NUM_WAITING_CHAIRS ? 2.0 : 1.3);
    cairo_stroke(cr);

    draw_text_left(cr, "BEKLEME ODASI (3 KOLTUK)", wait_x + 16, row1_y + 24, 12.5, 1, 0.92, 0.96, 1.0);
    char cap_buf[48];
    if (snap->waiting_count == NUM_WAITING_CHAIRS) {
        snprintf(cap_buf, sizeof(cap_buf), "DOLU (3/3) - YENİ GELEN AYRILIR!");
        draw_pill(cr, wait_x + wait_w - 234, row1_y + 9, 220, 22, cap_buf, 9.8, 0.94, 0.27, 0.27, 1.0, 0.86, 0.86);
    } else {
        snprintf(cap_buf, sizeof(cap_buf), "Kapasite: %d / %d", snap->waiting_count, NUM_WAITING_CHAIRS);
        draw_pill(cr, wait_x + wait_w - 134, row1_y + 9, 120, 22, cap_buf, 10.0, 0.96, 0.62, 0.04, 1.0, 0.90, 0.70);
    }

    double chair_gap = 12.0;
    double chair_w = (wait_w - 2 * 16.0 - 2 * chair_gap) / 3.0;
    double chair_y = row1_y + 42;
    double chair_h = row1_h - 54;
    for (int c = 0; c < NUM_WAITING_CHAIRS; ++c) {
        int cid = snap->chair_slots[c];
        int fifo_pos = 0;
        if (cid > 0) {
            for (int f = 0; f < snap->waiting_count; ++f) {
                if (snap->fifo_queue[f] == cid) {
                    fifo_pos = f + 1;
                    break;
                }
            }
        }
        draw_waiting_chair(cr,
                           wait_x + 16.0 + c * (chair_w + chair_gap),
                           chair_y,
                           chair_w,
                           chair_h,
                           c + 1,
                           cid,
                           fifo_pos);
    }

    /* 4. Orta Alt Satır: 8 Müşteri Thread Kartı (4 x 2 Izgara) */
    double row2_y = row1_y + row1_h + 12.0;
    double row2_h = H * 0.31;
    if (row2_h < 185.0) row2_h = 185.0;
    if (row2_h > 230.0) row2_h = 230.0;

    draw_rounded_rect(cr, pad, row2_y, W - 2 * pad, row2_h, 12);
    cairo_set_source_rgb(cr, 0.118, 0.161, 0.231);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.20, 0.26, 0.36);
    cairo_set_line_width(cr, 1.2);
    cairo_stroke(cr);

    draw_text_left(cr,
                   "8 MÜŞTERİ THREAD DURUMU (pthread_t customer_threads[8])",
                   pad + 16,
                   row2_y + 23,
                   12.5,
                   1,
                   0.92,
                   0.96,
                   1.0);

    double grid_x = pad + 14.0;
    double grid_y = row2_y + 34.0;
    double grid_w = W - 2 * pad - 28.0;
    double grid_h = row2_h - 46.0;
    double card_gap_x = 10.0;
    double card_gap_y = 10.0;
    double card_w = (grid_w - 3 * card_gap_x) / 4.0;
    double card_h = (grid_h - card_gap_y) / 2.0;

    for (int i = 0; i < NUM_CUSTOMERS; ++i) {
        int col = i % 4;
        int row = i / 4;
        double cx = grid_x + col * (card_w + card_gap_x);
        double cy = grid_y + row * (card_h + card_gap_y);
        CustomerState st = snap->customer_states[i];

        double sr = 0.39, sg = 0.45, sb = 0.55;
        const char *status_line = "Dükkâna Yolda";
        const char *badge_text = "BEKLENİYOR";
        if (st == CUST_WAITING) {
            sr = 0.96; sg = 0.62; sb = 0.04;
            status_line = "Bekleme Odasında";
            badge_text = "OTURUYOR";
        } else if (st == CUST_GETTING_HAIRCUT) {
            sr = 0.06; sg = 0.73; sb = 0.51;
            status_line = "Berber Koltuğunda";
            badge_text = "TIRAŞTA";
        } else if (st == CUST_SERVED) {
            sr = 0.13; sg = 0.77; sb = 0.37;
            status_line = "Tıraşı Tamamlandı";
            badge_text = "TIRAŞ OLDU";
        } else if (st == CUST_LEFT_FULL) {
            sr = 0.94; sg = 0.27; sb = 0.27;
            status_line = "3 Koltuk Dolu!";
            badge_text = "AYRILDI";
        }

        draw_rounded_rect(cr, cx, cy, card_w, card_h, 9);
        cairo_set_source_rgba(cr, sr, sg, sb, st == CUST_NOT_ARRIVED ? 0.08 : 0.15);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, sr, sg, sb, 0.75);
        cairo_set_line_width(cr, 1.5);
        cairo_stroke(cr);

        /* Avatar daire + ID */
        cairo_arc(cr, cx + 20, cy + 21, 11, 0, 2 * M_PI);
        cairo_set_source_rgb(cr, sr, sg, sb);
        cairo_fill(cr);
        char id_buf[12];
        snprintf(id_buf, sizeof(id_buf), "%d", i + 1);
        draw_text_center(cr, id_buf, cx + 20, cy + 21, 11.0, 1, 0.06, 0.08, 0.12);

        char title_buf[32];
        snprintf(title_buf, sizeof(title_buf), "Müşteri #%d", i + 1);
        draw_text_left(cr, title_buf, cx + 38, cy + 25, 12.0, 1, 0.96, 0.98, 1.0);

        char detail_buf[48];
        if (st == CUST_WAITING && snap->customer_seat[i] > 0) {
            snprintf(detail_buf, sizeof(detail_buf), "Koltuk #%d'de Bekliyor", snap->customer_seat[i]);
        } else {
            snprintf(detail_buf, sizeof(detail_buf), "%s", status_line);
        }
        draw_text_left(cr, detail_buf, cx + 12, cy + card_h - 30, 10.5, 0, 0.84, 0.89, 0.95);

        draw_pill(cr, cx + 10, cy + card_h - 23, card_w - 20, 17, badge_text, 9.2, sr, sg, sb, 0.98, 0.99, 1.0);
    }

    /* 5. Alt Telemetri ve İstatistik Bandı */
    double row3_y = row2_y + row2_h + 12.0;
    double row3_h = H - row3_y - pad;
    if (row3_h < 90.0) row3_h = 90.0;

    double sync_w = (W - 3 * pad) * 0.56;
    double stat_x = pad + sync_w + pad;
    double stat_w = (W - 3 * pad) - sync_w;

    /* 5A. OS Senkronizasyon Primitifleri */
    draw_rounded_rect(cr, pad, row3_y, sync_w, row3_h, 12);
    cairo_set_source_rgb(cr, 0.118, 0.161, 0.231);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.20, 0.26, 0.36);
    cairo_set_line_width(cr, 1.2);
    cairo_stroke(cr);

    draw_text_left(cr, "İŞLETİM SİSTEMİ SENKRONİZASYON DURUMU", pad + 14, row3_y + 22, 11.5, 1, 0.58, 0.80, 0.98);

    char owner_str[32];
    if (snap->last_mutex_owner < 0) {
        snprintf(owner_str, sizeof(owner_str), "Berber");
    } else if (snap->last_mutex_owner > 0) {
        snprintf(owner_str, sizeof(owner_str), "Müşteri #%d", snap->last_mutex_owner);
    } else {
        snprintf(owner_str, sizeof(owner_str), "Yok");
    }

    char mtx_buf[96];
    snprintf(mtx_buf, sizeof(mtx_buf), "shop_mutex: Kilit Sayısı = %d (Son: %s)", snap->mutex_lock_count, owner_str);
    draw_text_left(cr, mtx_buf, pad + 14, row3_y + 44, 11.0, 0, 0.88, 0.92, 0.98);

    char sem_buf[96];
    snprintf(sem_buf,
             sizeof(sem_buf),
             "sem_customers = %d   |   Bekleyen = %d / %d   |   Uyuma / Uyanma = %d / %d",
             snap->sem_customers_val,
             snap->waiting_count,
             NUM_WAITING_CHAIRS,
             snap->barber_slept_count,
             snap->barber_woke_count);
    draw_text_left(cr, sem_buf, pad + 14, row3_y + 64, 11.0, 0, 0.88, 0.92, 0.98);

    char fifo_buf[96] = "FIFO Kuyruk: [ Boş ]";
    if (snap->waiting_count > 0) {
        char tmp[64] = "";
        for (int i = 0; i < snap->waiting_count; ++i) {
            char part[16];
            snprintf(part, sizeof(part), "%sM%d", i > 0 ? " -> " : "", snap->fifo_queue[i]);
            strncat(tmp, part, sizeof(tmp) - strlen(tmp) - 1);
        }
        snprintf(fifo_buf, sizeof(fifo_buf), "FIFO Kuyruk: [ %s ]", tmp);
    }
    draw_text_left(cr, fifo_buf, pad + 14, row3_y + 84, 11.0, 1, 0.98, 0.78, 0.30);

    /* 5B. İstatistik Kartları */
    draw_rounded_rect(cr, stat_x, row3_y, stat_w, row3_h, 12);
    cairo_set_source_rgb(cr, 0.118, 0.161, 0.231);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.20, 0.26, 0.36);
    cairo_set_line_width(cr, 1.2);
    cairo_stroke(cr);

    draw_text_left(cr, "CANLI İSTATİSTİKLER", stat_x + 14, row3_y + 22, 11.5, 1, 0.58, 0.90, 0.78);

    double mini_w = (stat_w - 28.0 - 16.0) / 3.0;
    double mini_y = row3_y + 32.0;
    double mini_h = row3_h - 44.0;
    if (mini_h > 56.0) mini_h = 56.0;

    char v1[16], v2[16], v3[16];
    snprintf(v1, sizeof(v1), "%d / %d", snap->total_arrived, NUM_CUSTOMERS);
    snprintf(v2, sizeof(v2), "%d", snap->total_served);
    snprintf(v3, sizeof(v3), "%d", snap->total_left_full);

    struct {
        const char *lbl;
        const char *val;
        double r, g, b;
    } stats[3] = {
        {"Gelen Müşteri", v1, 0.22, 0.74, 0.97},
        {"Tıraş Olan", v2, 0.13, 0.77, 0.37},
        {"Dolu - Ayrılan", v3, 0.94, 0.27, 0.27},
    };

    for (int s = 0; s < 3; ++s) {
        double mx = stat_x + 14.0 + s * (mini_w + 8.0);
        draw_rounded_rect(cr, mx, mini_y, mini_w, mini_h, 8);
        cairo_set_source_rgba(cr, stats[s].r, stats[s].g, stats[s].b, 0.14);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, stats[s].r, stats[s].g, stats[s].b, 0.70);
        cairo_set_line_width(cr, 1.2);
        cairo_stroke(cr);

        draw_text_center(cr, stats[s].val, mx + mini_w / 2.0, mini_y + mini_h * 0.40, 15.5, 1, stats[s].r, stats[s].g, stats[s].b);
        draw_text_center(cr, stats[s].lbl, mx + mini_w / 2.0, mini_y + mini_h * 0.78, 9.5, 0, 0.85, 0.90, 0.96);
    }
}

int gui_export_snapshot_png(const BarberShopSnapshot *snap, const char *filepath) {
    if (!snap || !filepath) {
        return -1;
    }
    const int w = 1080;
    const int h = 720;
    cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    if (!surface) {
        return -1;
    }
    cairo_t *cr = cairo_create(surface);
    if (!cr) {
        cairo_surface_destroy(surface);
        return -1;
    }
    gui_render_scene(cr, w, h, snap);
    cairo_status_t st = cairo_surface_write_to_png(surface, filepath);
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
    return (st == CAIRO_STATUS_SUCCESS) ? 0 : -1;
}

/* ---------------------- GTK3 Geri Çağrılar (Callbacks) ---------------------- */

static gboolean on_draw_canvas(GtkWidget *widget, cairo_t *cr, gpointer user_data) {
    GuiApp *app = (GuiApp *)user_data;
    int width = gtk_widget_get_allocated_width(widget);
    int height = gtk_widget_get_allocated_height(widget);

    BarberShopSnapshot snap;
    barber_shop_get_snapshot(app->shop, &snap);
    gui_render_scene(cr, width, height, &snap);
    return FALSE;
}

static void append_new_logs(GuiApp *app, const BarberShopSnapshot *snap) {
    if (snap->event_count < app->last_logged_count) {
        gtk_text_buffer_set_text(app->log_buffer, "", -1);
        app->last_logged_count = 0;
    }
    if (snap->event_count == app->last_logged_count) {
        return;
    }

    GtkTextIter end_iter;
    for (int i = app->last_logged_count; i < snap->event_count; ++i) {
        const SimEvent *ev = &snap->events[i];
        char line[MAX_LOG_MSG + 32];
        snprintf(line, sizeof(line), "[%05.2fs] %s\n", ev->timestamp_sec, ev->message);
        gtk_text_buffer_get_end_iter(app->log_buffer, &end_iter);
        gtk_text_buffer_insert(app->log_buffer, &end_iter, line, -1);
    }
    app->last_logged_count = snap->event_count;

    gtk_text_buffer_get_end_iter(app->log_buffer, &end_iter);
    gtk_text_buffer_move_mark(app->log_buffer, app->end_mark, &end_iter);
    gtk_text_view_scroll_mark_onscreen(GTK_TEXT_VIEW(app->log_view), app->end_mark);
}

static void start_simulation_from_ui(GuiApp *app) {
    int idx = gtk_combo_box_get_active(GTK_COMBO_BOX(app->combo_scenario));
    if (idx < 0 || idx > 3) {
        idx = 0;
    }
    int haircut_ms = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->spin_haircut));
    int arrival_ms = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->spin_arrival));

    barber_shop_reset(app->shop, (SimulationScenario)idx, haircut_ms, arrival_ms, false);
    gtk_text_buffer_set_text(app->log_buffer, "", -1);
    app->last_logged_count = 0;

    gtk_widget_set_sensitive(app->btn_start, FALSE);
    gtk_widget_set_sensitive(app->combo_scenario, FALSE);
    gtk_widget_set_sensitive(app->spin_haircut, FALSE);
    gtk_widget_set_sensitive(app->spin_arrival, FALSE);

    barber_shop_start_async(app->shop);
}

static void on_start_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    GuiApp *app = (GuiApp *)user_data;
    start_simulation_from_ui(app);
}

static void on_reset_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    GuiApp *app = (GuiApp *)user_data;

    int idx = gtk_combo_box_get_active(GTK_COMBO_BOX(app->combo_scenario));
    if (idx < 0 || idx > 3) {
        idx = 0;
    }
    int haircut_ms = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->spin_haircut));
    int arrival_ms = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->spin_arrival));

    barber_shop_reset(app->shop, (SimulationScenario)idx, haircut_ms, arrival_ms, false);
    gtk_text_buffer_set_text(app->log_buffer, "Simülasyon sıfırlandı. Başlatmak için 'Simülasyonu Başlat' düğmesine tıklayın.\n", -1);
    app->last_logged_count = 0;

    gtk_widget_set_sensitive(app->btn_start, TRUE);
    gtk_widget_set_sensitive(app->combo_scenario, TRUE);
    gtk_widget_set_sensitive(app->spin_haircut, TRUE);
    gtk_widget_set_sensitive(app->spin_arrival, TRUE);

    gtk_widget_queue_draw(app->drawing_area);
}

static gboolean on_ui_tick(gpointer user_data) {
    GuiApp *app = (GuiApp *)user_data;
    BarberShopSnapshot snap;
    barber_shop_get_snapshot(app->shop, &snap);

    if (app->auto_close_ms > 0 && !app->auto_started) {
        app->auto_started = true;
        start_simulation_from_ui(app);
        return TRUE;
    }

    append_new_logs(app, &snap);

    char status_line[160];
    snprintf(status_line,
             sizeof(status_line),
             "Berber: %s  |  Bekleyen: %d/%d  |  Tıraş Olan: %d  |  Ayrılan: %d",
             barber_state_label_tr(snap.barber_state),
             snap.waiting_count,
             NUM_WAITING_CHAIRS,
             snap.total_served,
             snap.total_left_full);
    gtk_label_set_text(GTK_LABEL(app->status_bar_label), status_line);

    if (!snap.simulation_running) {
        gtk_widget_set_sensitive(app->btn_start, TRUE);
        gtk_widget_set_sensitive(app->combo_scenario, TRUE);
        gtk_widget_set_sensitive(app->spin_haircut, TRUE);
        gtk_widget_set_sensitive(app->spin_arrival, TRUE);
    }

    gtk_widget_queue_draw(app->drawing_area);

    if (app->auto_close_ms > 0) {
        app->elapsed_ui_ms += 40;
        if (app->elapsed_ui_ms >= app->auto_close_ms) {
            if (app->auto_screenshot_path) {
                gui_export_snapshot_png(&snap, app->auto_screenshot_path);
            }
            barber_shop_request_abort(app->shop);
            barber_shop_wait_async(app->shop);
            gtk_main_quit();
            return FALSE;
        }
    }

    return TRUE;
}

static void on_window_destroy(GtkWidget *widget, gpointer user_data) {
    (void)widget;
    GuiApp *app = (GuiApp *)user_data;
    if (app->timer_id > 0) {
        g_source_remove(app->timer_id);
        app->timer_id = 0;
    }
    barber_shop_request_abort(app->shop);
    barber_shop_wait_async(app->shop);
    gtk_main_quit();
}

static void apply_dark_css(void) {
    const char *css =
        "window { background-color: #0b1120; color: #e2e8f0; }\n"
        "frame > border { border-color: #334155; border-radius: 8px; }\n"
        "frame > label { color: #93c5fd; font-weight: bold; }\n"
        "button { background-color: #1e293b; color: #f8fafc; border: 1px solid #475569; border-radius: 6px; padding: 6px 12px; font-weight: bold; }\n"
        "button:hover { background-color: #334155; }\n"
        "textview text { background-color: #0f172a; color: #cbd5e1; font-family: monospace; font-size: 11px; }\n"
        "label { color: #cbd5e1; }\n";

    GtkCssProvider *provider = gtk_css_provider_new();
    gtk_css_provider_load_from_data(provider, css, -1, NULL);
    GdkScreen *screen = gdk_screen_get_default();
    if (screen) {
        gtk_style_context_add_provider_for_screen(
            screen, GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    }
    g_object_unref(provider);
}

int gui_run(int *argc, char ***argv, BarberShop *shop, const GuiOptions *opts) {
    if (!gtk_init_check(argc, argv)) {
        return -1;
    }

    apply_dark_css();

    GuiApp app;
    memset(&app, 0, sizeof(app));
    app.shop = shop;
    if (opts) {
        app.auto_close_ms = opts->auto_close_ms;
        app.auto_screenshot_path = opts->auto_screenshot_path;
    }

    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(
        GTK_WINDOW(app.window),
        "Sleeping Barber Simülatörü — İşletim Sistemleri Projesi (1 Berber, 8 Müşteri, 3 Koltuk)");
    gtk_window_set_default_size(GTK_WINDOW(app.window), 1260, 780);
    gtk_window_set_position(GTK_WINDOW(app.window), GTK_WIN_POS_CENTER);
    gtk_container_set_border_width(GTK_CONTAINER(app.window), 10);

    GtkWidget *root_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_add(GTK_CONTAINER(app.window), root_vbox);

    /* Üst Kontrol Çubuğu */
    GtkWidget *ctrl_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(root_vbox), ctrl_box, FALSE, FALSE, 0);

    app.btn_start = gtk_button_new_with_label("Simülasyonu Başlat");
    app.btn_reset = gtk_button_new_with_label("Sıfırla");
    gtk_box_pack_start(GTK_BOX(ctrl_box), app.btn_start, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ctrl_box), app.btn_reset, FALSE, FALSE, 0);

    GtkWidget *lbl_scen = gtk_label_new("Senaryo:");
    app.combo_scenario = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.combo_scenario), "Dengeli Demo (Tüm Durumlar)");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.combo_scenario), "Yoğun Saat (Kapasite Testi)");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.combo_scenario), "Rastgele Geliş");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.combo_scenario), "Sakin Gün (Tamamı Tıraş Olur)");
    gtk_combo_box_set_active(GTK_COMBO_BOX(app.combo_scenario), (gint)shop->scenario);
    gtk_box_pack_start(GTK_BOX(ctrl_box), lbl_scen, FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(ctrl_box), app.combo_scenario, FALSE, FALSE, 0);

    GtkWidget *lbl_cut = gtk_label_new("Tıraş Süresi (ms):");
    app.spin_haircut = gtk_spin_button_new_with_range(100, 4000, 100);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app.spin_haircut), (gdouble)shop->haircut_duration_ms);
    gtk_box_pack_start(GTK_BOX(ctrl_box), lbl_cut, FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(ctrl_box), app.spin_haircut, FALSE, FALSE, 0);

    GtkWidget *lbl_arr = gtk_label_new("Geliş Aralığı (ms):");
    app.spin_arrival = gtk_spin_button_new_with_range(50, 2000, 50);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app.spin_arrival), (gdouble)shop->arrival_base_ms);
    gtk_box_pack_start(GTK_BOX(ctrl_box), lbl_arr, FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(ctrl_box), app.spin_arrival, FALSE, FALSE, 0);

    /* Orta Alan: Sol Cairo Tuvali + Sağ Olay Günlüğü */
    GtkWidget *main_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(root_vbox), main_hbox, TRUE, TRUE, 0);

    app.drawing_area = gtk_drawing_area_new();
    gtk_widget_set_size_request(app.drawing_area, 860, 640);
    gtk_box_pack_start(GTK_BOX(main_hbox), app.drawing_area, TRUE, TRUE, 0);

    GtkWidget *log_frame = gtk_frame_new("Zaman Damgalı Olay Günlüğü");
    gtk_widget_set_size_request(log_frame, 360, 640);
    gtk_box_pack_start(GTK_BOX(main_hbox), log_frame, FALSE, TRUE, 0);

    app.log_scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(
        GTK_SCROLLED_WINDOW(app.log_scrolled), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_set_border_width(GTK_CONTAINER(app.log_scrolled), 6);
    gtk_container_add(GTK_CONTAINER(log_frame), app.log_scrolled);

    app.log_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(app.log_view), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(app.log_view), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(app.log_view), GTK_WRAP_WORD_CHAR);
    app.log_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app.log_view));
    gtk_text_buffer_set_text(
        app.log_buffer,
        "Sleeping Barber Simülatörü hazır.\n"
        "Senaryo ve süreleri seçip 'Simülasyonu Başlat' düğmesine tıklayın.\n\n",
        -1);

    GtkTextIter end_iter;
    gtk_text_buffer_get_end_iter(app.log_buffer, &end_iter);
    app.end_mark = gtk_text_buffer_create_mark(app.log_buffer, "end", &end_iter, FALSE);
    gtk_container_add(GTK_CONTAINER(app.log_scrolled), app.log_view);

    /* Alt Durum Çubuğu */
    app.status_bar_label = gtk_label_new("Hazır — 1 Berber, 8 Müşteri, 3 Bekleme Koltuğu");
    gtk_label_set_xalign(GTK_LABEL(app.status_bar_label), 0.0f);
    gtk_box_pack_start(GTK_BOX(root_vbox), app.status_bar_label, FALSE, FALSE, 0);

    g_signal_connect(app.drawing_area, "draw", G_CALLBACK(on_draw_canvas), &app);
    g_signal_connect(app.btn_start, "clicked", G_CALLBACK(on_start_clicked), &app);
    g_signal_connect(app.btn_reset, "clicked", G_CALLBACK(on_reset_clicked), &app);
    g_signal_connect(app.window, "destroy", G_CALLBACK(on_window_destroy), &app);

    app.timer_id = g_timeout_add(40, on_ui_tick, &app);

    gtk_widget_show_all(app.window);
    gtk_main();

    return 0;
}
