#define _POSIX_C_SOURCE 200809L

#include "gui.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ---------------------- UI Etkileşim ve Yerleşim Yapıları ---------------------- */

typedef struct {
    double x, y, w, h;
} Rect;

typedef enum {
    HIT_NONE = 0,
    HIT_START,
    HIT_RESET,
    HIT_SCENARIO_0,
    HIT_SCENARIO_1,
    HIT_SCENARIO_2,
    HIT_SCENARIO_3,
    HIT_HAIRCUT_MINUS,
    HIT_HAIRCUT_PLUS,
    HIT_ARRIVAL_MINUS,
    HIT_ARRIVAL_PLUS,
    HIT_LOG_AREA
} HitTarget;

typedef struct {
    Rect top_bar;
    Rect btn_start;
    Rect btn_reset;
    Rect seg_track;
    Rect seg_items[4];
    Rect haircut_minus;
    Rect haircut_plus;
    Rect arrival_minus;
    Rect arrival_plus;

    Rect shop_panel;
    Rect barber_zone;
    Rect waiting_zone;
    Rect grid_panel;
    Rect telemetry_panel;
    Rect log_panel;
    Rect log_viewport;
} UiLayout;

typedef struct {
    SimulationScenario selected_scenario;
    int haircut_ms;
    int arrival_ms;
    HitTarget hovered;
    double log_scroll_offset; /* 0.0 = en alt (otomatik takip), >0 = yukarı kaydırılmış piksel */
    double log_max_scroll;
} UiState;

typedef struct {
    BarberShop *shop;
    GtkWidget *window;
    GtkWidget *drawing_area;
    UiState ui;

    guint timer_id;
    int auto_close_ms;
    int elapsed_ui_ms;
    const char *auto_screenshot_path;
    bool auto_started;
    int prev_event_count;
} GuiApp;

static bool rect_contains(Rect r, double px, double py) {
    return px >= r.x && px <= (r.x + r.w) && py >= r.y && py <= (r.y + r.h);
}

static void compute_layout(int width, int height, UiLayout *L) {
    double W = (double)width;
    double H = (double)height;
    const double pad = 14.0;
    const double gap = 12.0;
    const double bar_h = 60.0;

    memset(L, 0, sizeof(*L));
    L->top_bar = (Rect){0, 0, W, bar_h};

    double by = (bar_h - 34.0) / 2.0;
    /* Başlat & Sıfırla düğmeleri */
    L->btn_start = (Rect){238.0, by, 146.0, 34.0};
    L->btn_reset = (Rect){238.0 + 146.0 + 8.0, by, 72.0, 34.0};

    /* Sağ taraftaki zamanlayıcı kontrolleri (sağa dayalı, çakışma önlemli) */
    double step_btn = 24.0;
    double arr_w = 166.0;
    double cut_w = 172.0;
    double arr_x = W - 18.0 - arr_w;
    double cut_x = arr_x - 14.0 - cut_w;

    L->haircut_minus = (Rect){cut_x + 48.0, by + 4.0, step_btn, 26.0};
    L->haircut_plus = (Rect){cut_x + cut_w - step_btn, by + 4.0, step_btn, 26.0};

    L->arrival_minus = (Rect){arr_x + 44.0, by + 4.0, step_btn, 26.0};
    L->arrival_plus = (Rect){arr_x + arr_w - step_btn, by + 4.0, step_btn, 26.0};

    /* Ortadaki 4 parçalı senaryo seçici */
    double seg_x = L->btn_reset.x + L->btn_reset.w + 16.0;
    double seg_max_right = cut_x - 16.0;
    double seg_w = seg_max_right - seg_x;
    if (seg_w > 420.0) {
        seg_w = 420.0;
    }
    if (seg_w < 260.0) {
        seg_w = 260.0;
    }
    L->seg_track = (Rect){seg_x, by, seg_w, 34.0};
    double item_w = (seg_w - 6.0) / 4.0;
    for (int i = 0; i < 4; ++i) {
        L->seg_items[i] = (Rect){seg_x + 3.0 + i * item_w, by + 3.0, item_w, 28.0};
    }

    /* Ana 2 sütunlu çalışma alanı */
    double content_x = pad;
    double content_y = bar_h + pad;
    double content_w = W - 2.0 * pad;
    double content_h = H - content_y - pad;

    double log_w = content_w * 0.29;
    if (log_w < 340.0) log_w = 340.0;
    if (log_w > 480.0) log_w = 480.0;

    double left_w = content_w - log_w - gap;
    double avail_h = content_h - 2.0 * gap;
    double row1_h = avail_h * 0.45;
    double row2_h = avail_h * 0.37;
    double row3_h = avail_h - row1_h - row2_h;

    L->shop_panel = (Rect){content_x, content_y, left_w, row1_h};
    double split_x = content_x + left_w * 0.41;
    L->barber_zone = (Rect){content_x, content_y, split_x - content_x, row1_h};
    L->waiting_zone = (Rect){split_x, content_y, (content_x + left_w) - split_x, row1_h};

    L->grid_panel = (Rect){content_x, content_y + row1_h + gap, left_w, row2_h};
    L->telemetry_panel = (Rect){content_x, content_y + row1_h + gap + row2_h + gap, left_w, row3_h};

    double log_x = content_x + left_w + gap;
    L->log_panel = (Rect){log_x, content_y, log_w, content_h};
    L->log_viewport = (Rect){log_x + 12.0, content_y + 44.0, log_w - 24.0, content_h - 54.0};
}

static HitTarget hit_test(const UiLayout *L, double px, double py) {
    if (rect_contains(L->btn_start, px, py)) return HIT_START;
    if (rect_contains(L->btn_reset, px, py)) return HIT_RESET;
    if (rect_contains(L->seg_items[0], px, py)) return HIT_SCENARIO_0;
    if (rect_contains(L->seg_items[1], px, py)) return HIT_SCENARIO_1;
    if (rect_contains(L->seg_items[2], px, py)) return HIT_SCENARIO_2;
    if (rect_contains(L->seg_items[3], px, py)) return HIT_SCENARIO_3;
    if (rect_contains(L->haircut_minus, px, py)) return HIT_HAIRCUT_MINUS;
    if (rect_contains(L->haircut_plus, px, py)) return HIT_HAIRCUT_PLUS;
    if (rect_contains(L->arrival_minus, px, py)) return HIT_ARRIVAL_MINUS;
    if (rect_contains(L->arrival_plus, px, py)) return HIT_ARRIVAL_PLUS;
    if (rect_contains(L->log_viewport, px, py)) return HIT_LOG_AREA;
    return HIT_NONE;
}

/* ---------------------- Cairo Çizim Yardımcıları ---------------------- */

static void draw_rounded_rect(cairo_t *cr, double x, double y, double w, double h, double r) {
    double deg = M_PI / 180.0;
    if (r > w / 2.0) r = w / 2.0;
    if (r > h / 2.0) r = h / 2.0;
    if (r < 0.0) r = 0.0;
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

static void draw_text_right(cairo_t *cr,
                            const char *text,
                            double rx,
                            double y,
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
    cairo_move_to(cr, rx - (ext.x_advance), y);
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

static void draw_status_dot_label_right(cairo_t *cr,
                                        const char *text,
                                        double rx,
                                        double baseline_y,
                                        double size,
                                        double dr,
                                        double dg,
                                        double db) {
    cairo_text_extents_t ext;
    cairo_save(cr);
    cairo_select_font_face(cr, "DejaVu Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, size);
    cairo_text_extents(cr, text ? text : "", &ext);

    double text_x = rx - ext.x_advance;
    cairo_set_source_rgb(cr, dr, dg, db);
    cairo_move_to(cr, text_x, baseline_y);
    cairo_show_text(cr, text ? text : "");

    cairo_arc(cr, text_x - 8.5, baseline_y - size * 0.34, 3.8, 0, 2 * M_PI);
    cairo_fill(cr);
    cairo_restore(cr);
}

static void draw_panel_shell(cairo_t *cr, Rect r) {
    draw_rounded_rect(cr, r.x, r.y, r.w, r.h, 8.0);
    cairo_set_source_rgb(cr, 0.067, 0.082, 0.110); /* #11151c */
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.133, 0.161, 0.212); /* #222936 */
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
}

static void draw_barber_pole(cairo_t *cr, double x, double y, double w, double h) {
    cairo_save(cr);
    cairo_set_source_rgb(cr, 0.56, 0.62, 0.71);
    draw_rounded_rect(cr, x - 2, y, w + 4, 6, 2);
    cairo_fill(cr);
    draw_rounded_rect(cr, x - 2, y + h - 6, w + 4, 6, 2);
    cairo_fill(cr);

    draw_rounded_rect(cr, x, y + 6, w, h - 12, 3);
    cairo_set_source_rgb(cr, 0.90, 0.93, 0.97);
    cairo_fill_preserve(cr);
    cairo_clip(cr);

    for (double sy = y - 20; sy < y + h + 20; sy += 22.0) {
        cairo_move_to(cr, x - 4, sy);
        cairo_line_to(cr, x + w + 4, sy + 10);
        cairo_line_to(cr, x + w + 4, sy + 17);
        cairo_line_to(cr, x - 4, sy + 7);
        cairo_close_path(cr);
        cairo_set_source_rgb(cr, 0.85, 0.24, 0.28);
        cairo_fill(cr);

        cairo_move_to(cr, x - 4, sy + 11);
        cairo_line_to(cr, x + w + 4, sy + 21);
        cairo_line_to(cr, x + w + 4, sy + 26);
        cairo_line_to(cr, x - 4, sy + 16);
        cairo_close_path(cr);
        cairo_set_source_rgb(cr, 0.18, 0.45, 0.82);
        cairo_fill(cr);
    }
    cairo_restore(cr);

    draw_rounded_rect(cr, x, y + 6, w, h - 12, 3);
    cairo_set_source_rgb(cr, 0.22, 0.27, 0.35);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
}

static void draw_barber_avatar(cairo_t *cr, double cx, double cy, BarberState state) {
    cairo_save(cr);
    draw_rounded_rect(cr, cx - 20, cy + 16, 40, 30, 10);
    if (state == BARBER_SLEEPING) {
        cairo_set_source_rgb(cr, 0.16, 0.36, 0.56);
    } else if (state == BARBER_CUTTING) {
        cairo_set_source_rgb(cr, 0.06, 0.50, 0.36);
    } else if (state == BARBER_WAKING) {
        cairo_set_source_rgb(cr, 0.72, 0.46, 0.08);
    } else {
        cairo_set_source_rgb(cr, 0.24, 0.29, 0.38);
    }
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.32, 0.38, 0.48);
    cairo_set_line_width(cr, 1.2);
    cairo_stroke(cr);

    cairo_arc(cr, cx, cy, 17, 0, 2 * M_PI);
    cairo_set_source_rgb(cr, 0.94, 0.80, 0.67);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.22, 0.24, 0.29);
    cairo_set_line_width(cr, 1.2);
    cairo_stroke(cr);

    cairo_arc(cr, cx, cy - 3, 17, M_PI, 2 * M_PI);
    cairo_set_source_rgb(cr, 0.15, 0.18, 0.24);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.12, 0.14, 0.19);
    cairo_set_line_width(cr, 1.7);
    if (state == BARBER_SLEEPING) {
        cairo_arc(cr, cx - 5.5, cy + 1, 3.2, 0, M_PI);
        cairo_stroke(cr);
        cairo_arc(cr, cx + 5.5, cy + 1, 3.2, 0, M_PI);
        cairo_stroke(cr);
        draw_text_left(cr, "Z", cx + 21, cy - 11, 12, 1, 0.22, 0.74, 0.97);
        draw_text_left(cr, "z", cx + 31, cy - 20, 9.5, 1, 0.42, 0.82, 0.98);
        draw_text_left(cr, "z", cx + 39, cy - 27, 7.5, 1, 0.60, 0.88, 1.0);
    } else {
        cairo_arc(cr, cx - 5.5, cy, 2.2, 0, 2 * M_PI);
        cairo_fill(cr);
        cairo_arc(cr, cx + 5.5, cy, 2.2, 0, 2 * M_PI);
        cairo_fill(cr);
        cairo_arc(cr, cx, cy + 5, 5.0, 0.15 * M_PI, 0.85 * M_PI);
        cairo_stroke(cr);

        if (state == BARBER_CUTTING) {
            double sx = cx + 27;
            double sy = cy + 6;
            cairo_set_source_rgb(cr, 0.82, 0.88, 0.95);
            cairo_set_line_width(cr, 1.8);
            cairo_move_to(cr, sx - 6, sy - 6);
            cairo_line_to(cr, sx + 8, sy + 6);
            cairo_move_to(cr, sx - 6, sy + 6);
            cairo_line_to(cr, sx + 8, sy - 6);
            cairo_stroke(cr);
            cairo_arc(cr, sx - 9, sy - 7, 3.0, 0, 2 * M_PI);
            cairo_stroke(cr);
            cairo_arc(cr, sx - 9, sy + 7, 3.0, 0, 2 * M_PI);
            cairo_stroke(cr);
        } else if (state == BARBER_WAKING) {
            draw_text_left(cr, "!", cx + 23, cy - 9, 15, 1, 0.96, 0.62, 0.04);
        }
    }
    cairo_restore(cr);
}

static void draw_top_command_bar(cairo_t *cr,
                                 const UiLayout *L,
                                 const UiState *ui,
                                 const BarberShopSnapshot *snap) {
    /* Bar yüzeyi */
    cairo_set_source_rgb(cr, 0.063, 0.078, 0.114); /* #10141d */
    cairo_rectangle(cr, L->top_bar.x, L->top_bar.y, L->top_bar.w, L->top_bar.h);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.133, 0.161, 0.212);
    cairo_move_to(cr, 0, L->top_bar.h - 0.5);
    cairo_line_to(cr, L->top_bar.w, L->top_bar.h - 0.5);
    cairo_stroke(cr);

    /* Sol Başlık */
    draw_text_left(cr, "SLEEPING BARBER", 18.0, 26.5, 14.5, 1, 0.945, 0.961, 0.976);
    draw_text_left(cr, "1 Berber  |  8 Müşteri  |  3 Koltuk", 18.0, 44.5, 10.5, 0, 0.45, 0.52, 0.62);

    /* Başlat / Çalışıyor Düğmesi */
    draw_rounded_rect(cr, L->btn_start.x, L->btn_start.y, L->btn_start.w, L->btn_start.h, 6.0);
    if (snap->simulation_running) {
        cairo_set_source_rgb(cr, 0.10, 0.14, 0.20);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, 0.18, 0.24, 0.32);
        cairo_set_line_width(cr, 1.0);
        cairo_stroke(cr);
        draw_text_center(cr,
                         "Çalışıyor...",
                         L->btn_start.x + L->btn_start.w / 2.0 + 5.0,
                         L->btn_start.y + L->btn_start.h / 2.0,
                         12.0,
                         1,
                         0.063,
                         0.725,
                         0.506);
        cairo_arc(cr, L->btn_start.x + 24.0, L->btn_start.y + L->btn_start.h / 2.0, 4.0, 0, 2 * M_PI);
        cairo_set_source_rgb(cr, 0.063, 0.725, 0.506);
        cairo_fill(cr);
    } else {
        if (ui->hovered == HIT_START) {
            cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
        } else {
            cairo_set_source_rgb(cr, 0.92, 0.95, 0.98);
        }
        cairo_fill(cr);
        draw_text_center(cr,
                         "Simülasyonu Başlat",
                         L->btn_start.x + L->btn_start.w / 2.0,
                         L->btn_start.y + L->btn_start.h / 2.0,
                         12.0,
                         1,
                         0.043,
                         0.051,
                         0.067);
    }

    /* Sıfırla Düğmesi */
    draw_rounded_rect(cr, L->btn_reset.x, L->btn_reset.y, L->btn_reset.w, L->btn_reset.h, 6.0);
    if (ui->hovered == HIT_RESET) {
        cairo_set_source_rgb(cr, 0.15, 0.19, 0.26);
    } else {
        cairo_set_source_rgb(cr, 0.105, 0.133, 0.184);
    }
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.21, 0.26, 0.34);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
    draw_text_center(cr,
                     "Sıfırla",
                     L->btn_reset.x + L->btn_reset.w / 2.0,
                     L->btn_reset.y + L->btn_reset.h / 2.0,
                     12.0,
                     1,
                     0.88,
                     0.92,
                     0.96);

    /* Parçalı Senaryo Seçici */
    draw_rounded_rect(cr, L->seg_track.x, L->seg_track.y, L->seg_track.w, L->seg_track.h, 6.0);
    cairo_set_source_rgb(cr, 0.043, 0.051, 0.067);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.14, 0.17, 0.23);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    const char *seg_labels[4] = {"Dengeli Demo", "Yoğun Saat", "Rastgele", "Sakin Gün"};
    for (int i = 0; i < 4; ++i) {
        bool active = ((int)ui->selected_scenario == i);
        bool hov = ((int)ui->hovered == (HIT_SCENARIO_0 + i));
        Rect sr = L->seg_items[i];
        if (active || hov) {
            draw_rounded_rect(cr, sr.x, sr.y, sr.w, sr.h, 4.5);
            if (active) {
                cairo_set_source_rgb(cr, 0.145, 0.184, 0.255);
            } else {
                cairo_set_source_rgb(cr, 0.09, 0.12, 0.17);
            }
            cairo_fill(cr);
        }
        draw_text_center(cr,
                         seg_labels[i],
                         sr.x + sr.w / 2.0,
                         sr.y + sr.h / 2.0,
                         11.0,
                         active ? 1 : 0,
                         active ? 0.96 : (hov ? 0.85 : 0.56),
                         active ? 0.98 : (hov ? 0.90 : 0.62),
                         active ? 1.00 : (hov ? 0.95 : 0.72));
    }

    /* Tıraş & Geliş Zamanlayıcı Kontrolleri */
    struct {
        const char *label;
        int val;
        Rect minus;
        Rect plus;
        HitTarget hm;
        HitTarget hp;
    } steppers[2] = {
        {"Tıraş:", ui->haircut_ms, L->haircut_minus, L->haircut_plus, HIT_HAIRCUT_MINUS, HIT_HAIRCUT_PLUS},
        {"Geliş:", ui->arrival_ms, L->arrival_minus, L->arrival_plus, HIT_ARRIVAL_MINUS, HIT_ARRIVAL_PLUS},
    };

    for (int s = 0; s < 2; ++s) {
        double label_x = steppers[s].minus.x - 42.0;
        double cy = steppers[s].minus.y + steppers[s].minus.h / 2.0;
        draw_text_left(cr, steppers[s].label, label_x, cy + 4.0, 11.0, 0, 0.58, 0.64, 0.72);

        /* [-] Düğmesi */
        Rect rm = steppers[s].minus;
        draw_rounded_rect(cr, rm.x, rm.y, rm.w, rm.h, 4.0);
        cairo_set_source_rgb(cr, ui->hovered == steppers[s].hm ? 0.18 : 0.11,
                             ui->hovered == steppers[s].hm ? 0.22 : 0.14,
                             ui->hovered == steppers[s].hm ? 0.30 : 0.19);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, 0.20, 0.25, 0.33);
        cairo_set_line_width(cr, 1.0);
        cairo_stroke(cr);
        draw_text_center(cr, "-", rm.x + rm.w / 2.0, cy, 13.0, 1, 0.90, 0.94, 0.98);

        /* Değer Kutusu */
        double vx = rm.x + rm.w + 2.0;
        double vw = steppers[s].plus.x - vx - 2.0;
        draw_rounded_rect(cr, vx, rm.y, vw, rm.h, 4.0);
        cairo_set_source_rgb(cr, 0.043, 0.051, 0.067);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, 0.15, 0.18, 0.24);
        cairo_stroke(cr);
        char vbuf[24];
        snprintf(vbuf, sizeof(vbuf), "%d ms", steppers[s].val);
        draw_text_center(cr, vbuf, vx + vw / 2.0, cy, 11.0, 1, 0.94, 0.96, 0.98);

        /* [+] Düğmesi */
        Rect rp = steppers[s].plus;
        draw_rounded_rect(cr, rp.x, rp.y, rp.w, rp.h, 4.0);
        cairo_set_source_rgb(cr, ui->hovered == steppers[s].hp ? 0.18 : 0.11,
                             ui->hovered == steppers[s].hp ? 0.22 : 0.14,
                             ui->hovered == steppers[s].hp ? 0.30 : 0.19);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, 0.20, 0.25, 0.33);
        cairo_stroke(cr);
        draw_text_center(cr, "+", rp.x + rp.w / 2.0, cy, 12.5, 1, 0.90, 0.94, 0.98);
    }
}

static void draw_shop_floor(cairo_t *cr, const UiLayout *L, const BarberShopSnapshot *snap) {
    draw_panel_shell(cr, L->shop_panel);

    /* Dikey ayırıcı çizgi: Berber İstasyonu | Bekleme Odası */
    double split_x = L->barber_zone.x + L->barber_zone.w;
    cairo_set_source_rgb(cr, 0.133, 0.161, 0.212);
    cairo_set_line_width(cr, 1.0);
    cairo_move_to(cr, split_x, L->shop_panel.y + 10.0);
    cairo_line_to(cr, split_x, L->shop_panel.y + L->shop_panel.h - 10.0);
    cairo_stroke(cr);

    /* Başlık altı yatay ayırıcı */
    double hdr_y = L->shop_panel.y + 38.0;
    cairo_set_source_rgb(cr, 0.106, 0.129, 0.173);
    cairo_move_to(cr, L->shop_panel.x + 12.0, hdr_y);
    cairo_line_to(cr, L->shop_panel.x + L->shop_panel.w - 12.0, hdr_y);
    cairo_stroke(cr);

    /* --- 1. Berber İstasyonu --- */
    Rect bz = L->barber_zone;
    draw_text_left(cr, "BERBER İSTASYONU", bz.x + 16.0, bz.y + 24.0, 11.0, 1, 0.58, 0.64, 0.72);

    const char *b_status = "UYUYOR (sem_wait)";
    double sr = 0.220, sg = 0.741, sb = 0.973;
    if (snap->barber_state == BARBER_WAKING) {
        b_status = "UYANDI";
        sr = 0.961; sg = 0.620; sb = 0.043;
    } else if (snap->barber_state == BARBER_CUTTING) {
        b_status = "TIRAŞ EDİYOR";
        sr = 0.063; sg = 0.725; sb = 0.506;
    } else if (snap->barber_state == BARBER_FINISHED) {
        b_status = "TAMAMLANDI";
        sr = 0.580; sg = 0.639; sb = 0.722;
    }
    draw_status_dot_label_right(cr, b_status, bz.x + bz.w - 14.0, bz.y + 24.0, 10.5, sr, sg, sb);

    double body_y = hdr_y + 12.0;
    double body_h = bz.h - 54.0;
    double mid_y = body_y + body_h * 0.48;

    double pole_h = body_h * 0.64;
    if (pole_h > 136.0) pole_h = 136.0;
    draw_barber_pole(cr, bz.x + 18.0, mid_y - pole_h / 2.0, 14.0, pole_h);
    draw_barber_avatar(cr, bz.x + 76.0, mid_y - 12.0, snap->barber_state);

    /* Berber Koltuğu Bölmesi */
    double chair_x = bz.x + 124.0;
    double chair_w = bz.w - 140.0;
    double chair_y = body_y + 4.0;
    double chair_h = body_h - 8.0;
    draw_rounded_rect(cr, chair_x, chair_y, chair_w, chair_h, 6.0);
    cairo_set_source_rgb(cr, 0.051, 0.063, 0.086); /* #0d1016 */
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.125, 0.153, 0.200);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    double cx = chair_x + chair_w / 2.0;
    draw_text_center(cr, "BERBER KOLTUĞU", cx, chair_y + 20.0, 10.0, 1, 0.45, 0.52, 0.62);

    if (snap->current_customer_id > 0) {
        char mbuf[32];
        snprintf(mbuf, sizeof(mbuf), "Müşteri #%d", snap->current_customer_id);
        draw_text_center(cr, mbuf, cx, chair_y + chair_h * 0.44, 17.5, 1, 0.945, 0.961, 0.976);
        draw_text_center(cr, "Tıraş Devam Ediyor", cx, chair_y + chair_h * 0.59, 11.0, 0, 0.063, 0.725, 0.506);
    } else if (snap->barber_state == BARBER_SLEEPING) {
        draw_text_center(cr, "BOŞ (Uyuyor)", cx, chair_y + chair_h * 0.44, 14.5, 1, 0.220, 0.741, 0.973);
        draw_text_center(cr, "Müşteri gelmesi bekleniyor", cx, chair_y + chair_h * 0.59, 10.5, 0, 0.45, 0.52, 0.62);
    } else {
        draw_text_center(cr, "BOŞ", cx, chair_y + chair_h * 0.44, 15.0, 1, 0.58, 0.64, 0.72);
        draw_text_center(cr, "Dükkân günü tamamlandı", cx, chair_y + chair_h * 0.59, 10.5, 0, 0.45, 0.52, 0.62);
    }

    /* Entegre İlerleme Çubuğu */
    double bar_x = chair_x + 16.0;
    double bar_w = chair_w - 32.0;
    double bar_y = chair_y + chair_h - 24.0;
    int pct = snap->current_customer_id > 0 ? snap->haircut_progress : 0;
    char pbuf[16];
    snprintf(pbuf, sizeof(pbuf), "%%%d", pct);
    draw_text_right(cr, pbuf, bar_x + bar_w, bar_y - 6.0, 10.0, 1, 0.58, 0.64, 0.72);
    draw_text_left(cr, "İlerleme", bar_x, bar_y - 6.0, 10.0, 0, 0.45, 0.52, 0.62);

    draw_rounded_rect(cr, bar_x, bar_y, bar_w, 8.0, 4.0);
    cairo_set_source_rgb(cr, 0.11, 0.14, 0.19);
    cairo_fill(cr);
    if (pct > 0) {
        double fw = bar_w * ((double)pct / 100.0);
        if (fw < 8.0) fw = 8.0;
        draw_rounded_rect(cr, bar_x, bar_y, fw, 8.0, 4.0);
        cairo_set_source_rgb(cr, 0.063, 0.725, 0.506);
        cairo_fill(cr);
    }

    /* --- 2. Bekleme Odası (3 Koltuk) --- */
    Rect wz = L->waiting_zone;
    draw_text_left(cr, "BEKLEME ODASI — 3 KOLTUK", wz.x + 16.0, wz.y + 24.0, 11.0, 1, 0.58, 0.64, 0.72);

    char cap_str[64];
    if (snap->waiting_count == NUM_WAITING_CHAIRS) {
        snprintf(cap_str, sizeof(cap_str), "3 / 3 DOLU — YENİ GELEN AYRILIR");
        draw_status_dot_label_right(cr, cap_str, wz.x + wz.w - 16.0, wz.y + 24.0, 10.5, 0.957, 0.247, 0.369);
    } else {
        snprintf(cap_str, sizeof(cap_str), "DOLULUK: %d / %d", snap->waiting_count, NUM_WAITING_CHAIRS);
        draw_text_right(cr, cap_str, wz.x + wz.w - 16.0, wz.y + 24.0, 10.5, 1, 0.58, 0.64, 0.72);
    }

    double slot_w = wz.w / 3.0;
    double slot_y = hdr_y;
    double slot_h = wz.h - 38.0;
    for (int c = 0; c < NUM_WAITING_CHAIRS; ++c) {
        double sx = wz.x + c * slot_w;
        if (c > 0) {
            cairo_set_source_rgb(cr, 0.106, 0.129, 0.173);
            cairo_move_to(cr, sx, slot_y + 10.0);
            cairo_line_to(cr, sx, slot_y + slot_h - 10.0);
            cairo_stroke(cr);
        }

        int cid = snap->chair_slots[c];
        bool occupied = (cid > 0);
        int fifo_pos = 0;
        if (occupied) {
            for (int f = 0; f < snap->waiting_count; ++f) {
                if (snap->fifo_queue[f] == cid) {
                    fifo_pos = f + 1;
                    break;
                }
            }
        }

        double scx = sx + slot_w / 2.0;
        double scy = slot_y + slot_h * 0.46;

        if (occupied) {
            cairo_set_source_rgba(cr, 0.961, 0.620, 0.043, 0.05);
            cairo_rectangle(cr, sx + 1.0, slot_y + 1.0, slot_w - 2.0, slot_h - 2.0);
            cairo_fill(cr);
        }

        char clbl[24];
        snprintf(clbl, sizeof(clbl), "KOLTUK #%d", c + 1);
        draw_text_center(cr,
                         clbl,
                         scx,
                         slot_y + 24.0,
                         10.5,
                         1,
                         occupied ? 0.961 : 0.45,
                         occupied ? 0.620 : 0.52,
                         occupied ? 0.043 : 0.62);

        /* Sade koltuk vektörü */
        double cw = slot_w * 0.42;
        if (cw > 92.0) cw = 92.0;
        draw_rounded_rect(cr, scx - cw / 2.0, scy - 20.0, cw, 26.0, 5.0);
        cairo_set_source_rgb(cr, occupied ? 0.26 : 0.11, occupied ? 0.20 : 0.14, occupied ? 0.11 : 0.19);
        cairo_fill(cr);
        draw_rounded_rect(cr, scx - cw / 2.0 - 5.0, scy + 4.0, cw + 10.0, 12.0, 4.0);
        cairo_set_source_rgb(cr, occupied ? 0.34 : 0.14, occupied ? 0.26 : 0.17, occupied ? 0.13 : 0.24);
        cairo_fill(cr);

        if (occupied) {
            cairo_arc(cr, scx, scy - 5.0, 16.0, 0, 2 * M_PI);
            cairo_set_source_rgb(cr, 0.961, 0.620, 0.043);
            cairo_fill(cr);
            char mb[12];
            snprintf(mb, sizeof(mb), "M%d", cid);
            draw_text_center(cr, mb, scx, scy - 5.0, 11.5, 1, 0.043, 0.051, 0.067);

            char cn[28];
            snprintf(cn, sizeof(cn), "Müşteri #%d", cid);
            draw_text_center(cr, cn, scx, slot_y + slot_h - 40.0, 12.5, 1, 0.945, 0.961, 0.976);

            if (fifo_pos > 0) {
                char fb[24];
                snprintf(fb, sizeof(fb), "FIFO Sıra: %d", fifo_pos);
                draw_text_center(cr, fb, scx, slot_y + slot_h - 20.0, 10.5, 1, 0.961, 0.620, 0.043);
            }

            /* Alt ince vurgu şeridi */
            cairo_set_source_rgb(cr, 0.961, 0.620, 0.043);
            cairo_rectangle(cr, sx + 18.0, slot_y + slot_h - 3.0, slot_w - 36.0, 2.5);
            cairo_fill(cr);
        } else {
            draw_text_center(cr, "Boş Koltuk", scx, slot_y + slot_h - 26.0, 11.0, 0, 0.35, 0.42, 0.52);
        }
    }
}

static void draw_customer_grid(cairo_t *cr, const UiLayout *L, const BarberShopSnapshot *snap) {
    Rect gp = L->grid_panel;
    draw_panel_shell(cr, gp);

    double hdr_h = 36.0;
    draw_text_left(cr,
                   "MÜŞTERİ THREAD DURUMLARI (pthread_t customer_threads[8])",
                   gp.x + 16.0,
                   gp.y + 23.0,
                   11.0,
                   1,
                   0.58,
                   0.64,
                   0.72);

    /* Sağ üstte sade özet sayaç */
    char sub_hdr[64];
    snprintf(sub_hdr,
             sizeof(sub_hdr),
             "Süre: %.2f sn   |   %s",
             snap->elapsed_sec,
             snap->simulation_running ? "Çalışıyor" : (snap->simulation_finished ? "Tamamlandı" : "Hazır"));
    draw_text_right(cr, sub_hdr, gp.x + gp.w - 16.0, gp.y + 23.0, 10.5, 1, 0.65, 0.72, 0.82);

    /* Başlık çizgisi */
    cairo_set_source_rgb(cr, 0.106, 0.129, 0.173);
    cairo_set_line_width(cr, 1.0);
    cairo_move_to(cr, gp.x + 1.0, gp.y + hdr_h);
    cairo_line_to(cr, gp.x + gp.w - 1.0, gp.y + hdr_h);
    cairo_stroke(cr);

    double gy = gp.y + hdr_h;
    double gh = gp.h - hdr_h;
    double cw = gp.w / 4.0;
    double ch = gh / 2.0;

    /* Dikey ve yatay 1px ızgara çizgileri (iç içe kart kutusu olmadan) */
    for (int col = 1; col < 4; ++col) {
        double lx = gp.x + col * cw;
        cairo_move_to(cr, lx, gy);
        cairo_line_to(cr, lx, gp.y + gp.h - 1.0);
        cairo_stroke(cr);
    }
    cairo_move_to(cr, gp.x + 1.0, gy + ch);
    cairo_line_to(cr, gp.x + gp.w - 1.0, gy + ch);
    cairo_stroke(cr);

    for (int i = 0; i < NUM_CUSTOMERS; ++i) {
        int col = i % 4;
        int row = i / 4;
        double cx = gp.x + col * cw;
        double cy = gy + row * ch;
        CustomerState st = snap->customer_states[i];

        double sr = 0.392, sg = 0.455, sb = 0.545;
        const char *st_label = "BEKLENİYOR";
        char detail[64];
        snprintf(detail, sizeof(detail), "Dükkâna gelmek üzere yolda");
        double progress_frac = 0.0;

        if (st == CUST_WAITING) {
            sr = 0.961; sg = 0.620; sb = 0.043;
            st_label = "OTURUYOR";
            snprintf(detail, sizeof(detail), "#%d numaralı koltukta bekliyor", snap->customer_seat[i]);
            progress_frac = 0.55;
        } else if (st == CUST_GETTING_HAIRCUT) {
            sr = 0.063; sg = 0.725; sb = 0.506;
            st_label = "TIRAŞTA";
            snprintf(detail, sizeof(detail), "Berber koltuğunda (%%%d)", snap->haircut_progress);
            progress_frac = 0.30 + 0.70 * ((double)snap->haircut_progress / 100.0);
        } else if (st == CUST_SERVED) {
            sr = 0.063; sg = 0.725; sb = 0.506;
            st_label = "TIRAŞ OLDU";
            snprintf(detail, sizeof(detail), "Tıraş tamamlandı, ayrıldı");
            progress_frac = 1.0;
        } else if (st == CUST_LEFT_FULL) {
            sr = 0.957; sg = 0.247; sb = 0.369;
            st_label = "AYRILDI";
            snprintf(detail, sizeof(detail), "3/3 koltuk dolu olduğu için ayrıldı");
            progress_frac = 1.0;
        }

        if (st == CUST_GETTING_HAIRCUT || st == CUST_LEFT_FULL) {
            cairo_set_source_rgba(cr, sr, sg, sb, 0.05);
            cairo_rectangle(cr, cx + 1.0, cy + 1.0, cw - 2.0, ch - 2.0);
            cairo_fill(cr);
        }

        double mid_y = cy + ch * 0.5;
        double top_y = mid_y - 11.0;
        double bot_y = mid_y + 13.0;

        /* Müşteri numara rozeti + adı */
        cairo_arc(cr, cx + 22.0, top_y - 4.0, 10.0, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, sr, sg, sb, 0.22);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, sr, sg, sb);
        cairo_set_line_width(cr, 1.2);
        cairo_stroke(cr);

        char nbuf[8];
        snprintf(nbuf, sizeof(nbuf), "%d", i + 1);
        draw_text_center(cr, nbuf, cx + 22.0, top_y - 4.0, 10.0, 1, 0.95, 0.97, 0.99);

        char tbuf[24];
        snprintf(tbuf, sizeof(tbuf), "Müşteri #%d", i + 1);
        draw_text_left(cr, tbuf, cx + 38.0, top_y, 12.5, 1, 0.945, 0.961, 0.976);

        /* Sağda nokta + durum yazısı */
        draw_status_dot_label_right(cr, st_label, cx + cw - 14.0, top_y, 9.8, sr, sg, sb);

        /* Alt detay satırı */
        draw_text_left(cr, detail, cx + 14.0, bot_y, 10.5, 0, 0.58, 0.64, 0.72);

        /* İnce alt durum şeridi */
        double track_x = cx + 14.0;
        double track_w = cw - 28.0;
        double track_y = cy + ch - 11.0;
        cairo_set_source_rgb(cr, 0.11, 0.14, 0.19);
        cairo_rectangle(cr, track_x, track_y, track_w, 2.5);
        cairo_fill(cr);
        if (progress_frac > 0.0) {
            cairo_set_source_rgb(cr, sr, sg, sb);
            cairo_rectangle(cr, track_x, track_y, track_w * progress_frac, 2.5);
            cairo_fill(cr);
        }
    }
}

static void draw_telemetry_strip(cairo_t *cr, const UiLayout *L, const BarberShopSnapshot *snap) {
    Rect tp = L->telemetry_panel;
    draw_panel_shell(cr, tp);

    double col_w = tp.w / 6.0;
    double cy = tp.y + tp.h * 0.5;

    char owner_str[28];
    if (snap->last_mutex_owner < 0) {
        snprintf(owner_str, sizeof(owner_str), "Son: Berber");
    } else if (snap->last_mutex_owner > 0) {
        snprintf(owner_str, sizeof(owner_str), "Son: Müşteri #%d", snap->last_mutex_owner);
    } else {
        snprintf(owner_str, sizeof(owner_str), "Henüz kilitlenmedi");
    }

    char mtx_val[24];
    snprintf(mtx_val, sizeof(mtx_val), "%d kilit", snap->mutex_lock_count);

    char sem_val[16], sem_sub[36];
    snprintf(sem_val, sizeof(sem_val), "%d", snap->sem_customers_val);
    snprintf(sem_sub, sizeof(sem_sub), "Uyuma %d / Uyanma %d", snap->barber_slept_count, snap->barber_woke_count);

    char fifo_val[48] = "Boş";
    if (snap->waiting_count > 0) {
        fifo_val[0] = '\0';
        for (int i = 0; i < snap->waiting_count; ++i) {
            char p[12];
            snprintf(p, sizeof(p), "%sM%d", i > 0 ? " -> " : "", snap->fifo_queue[i]);
            strncat(fifo_val, p, sizeof(fifo_val) - strlen(fifo_val) - 1);
        }
    }
    char fifo_sub[28];
    snprintf(fifo_sub, sizeof(fifo_sub), "Bekleyen: %d / %d", snap->waiting_count, NUM_WAITING_CHAIRS);

    char arr_val[16], srv_val[16], left_val[16];
    snprintf(arr_val, sizeof(arr_val), "%d / %d", snap->total_arrived, NUM_CUSTOMERS);
    snprintf(srv_val, sizeof(srv_val), "%d", snap->total_served);
    snprintf(left_val, sizeof(left_val), "%d", snap->total_left_full);

    struct {
        const char *hdr;
        const char *val;
        const char *sub;
        double vr, vg, vb;
        double val_size;
    } cols[6] = {
        {"SHOP_MUTEX", mtx_val, owner_str, 0.945, 0.961, 0.976, 17.0},
        {"SEM_CUSTOMERS", sem_val, sem_sub, 0.220, 0.741, 0.973, 19.0},
        {"FIFO KUYRUK", fifo_val, fifo_sub, 0.961, 0.620, 0.043, 15.0},
        {"GELEN MÜŞTERİ", arr_val, "8 Thread Toplamı", 0.220, 0.741, 0.973, 21.0},
        {"TIRAŞ OLAN", srv_val, "Tamamlanan Hizmet", 0.063, 0.725, 0.506, 21.0},
        {"DOLU - AYRILAN", left_val, "Kapasite Aşımı (3/3)", 0.957, 0.247, 0.369, 21.0},
    };

    for (int i = 0; i < 6; ++i) {
        double x = tp.x + i * col_w;
        if (i > 0) {
            cairo_set_source_rgb(cr, 0.106, 0.129, 0.173);
            cairo_set_line_width(cr, 1.0);
            cairo_move_to(cr, x, tp.y + 12.0);
            cairo_line_to(cr, x, tp.y + tp.h - 12.0);
            cairo_stroke(cr);
        }
        double cx = x + col_w / 2.0;
        draw_text_center(cr, cols[i].hdr, cx, cy - 24.0, 9.8, 1, 0.45, 0.52, 0.62);
        draw_text_center(cr, cols[i].val, cx, cy + 2.0, cols[i].val_size, 1, cols[i].vr, cols[i].vg, cols[i].vb);
        draw_text_center(cr, cols[i].sub, cx, cy + 26.0, 10.0, 0, 0.58, 0.64, 0.72);
    }
}

/* Metni piksel genişliğine göre kelime kelime sarar */
static int wrap_text_lines(cairo_t *cr,
                           const char *msg,
                           double max_w,
                           char lines[4][MAX_LOG_MSG]) {
    cairo_select_font_face(cr, "DejaVu Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 11.2);

    char buf[MAX_LOG_MSG];
    snprintf(buf, sizeof(buf), "%s", msg ? msg : "");

    int line_cnt = 0;
    char current[MAX_LOG_MSG] = "";
    char *saveptr = NULL;
    char *word = strtok_r(buf, " ", &saveptr);

    while (word && line_cnt < 4) {
        char candidate[MAX_LOG_MSG];
        if (current[0] == '\0') {
            snprintf(candidate, sizeof(candidate), "%s", word);
        } else {
            snprintf(candidate, sizeof(candidate), "%s %s", current, word);
        }

        cairo_text_extents_t ext;
        cairo_text_extents(cr, candidate, &ext);
        if (ext.x_advance > max_w && current[0] != '\0') {
            snprintf(lines[line_cnt++], MAX_LOG_MSG, "%s", current);
            snprintf(current, sizeof(current), "%s", word);
        } else {
            snprintf(current, sizeof(current), "%s", candidate);
        }
        word = strtok_r(NULL, " ", &saveptr);
    }
    if (current[0] != '\0' && line_cnt < 4) {
        snprintf(lines[line_cnt++], MAX_LOG_MSG, "%s", current);
    }
    if (line_cnt == 0) {
        lines[0][0] = '\0';
        line_cnt = 1;
    }
    return line_cnt;
}

static void event_accent_rgb(EventType type, double *r, double *g, double *b) {
    switch (type) {
        case EVT_BARBER_SLEEP:
            *r = 0.220; *g = 0.741; *b = 0.973;
            break;
        case EVT_BARBER_WAKE:
        case EVT_CUSTOMER_SIT:
            *r = 0.961; *g = 0.620; *b = 0.043;
            break;
        case EVT_HAIRCUT_START:
        case EVT_HAIRCUT_DONE:
            *r = 0.063; *g = 0.725; *b = 0.506;
            break;
        case EVT_CUSTOMER_LEFT_FULL:
            *r = 0.957; *g = 0.247; *b = 0.369;
            break;
        case EVT_SHOP_CLOSED:
        case EVT_INFO:
        default:
            *r = 0.450; *g = 0.520; *b = 0.620;
            break;
    }
}

static void draw_event_log_panel(cairo_t *cr,
                                 const UiLayout *L,
                                 UiState *ui,
                                 const BarberShopSnapshot *snap) {
    Rect lp = L->log_panel;
    draw_panel_shell(cr, lp);

    draw_text_left(cr, "ZAMAN DAMGALI OLAY GÜNLÜĞÜ", lp.x + 16.0, lp.y + 24.0, 11.0, 1, 0.58, 0.64, 0.72);
    char cnt_buf[32];
    snprintf(cnt_buf, sizeof(cnt_buf), "%d olay", snap->event_count);
    draw_text_right(cr, cnt_buf, lp.x + lp.w - 16.0, lp.y + 24.0, 10.5, 1, 0.45, 0.52, 0.62);

    cairo_set_source_rgb(cr, 0.106, 0.129, 0.173);
    cairo_set_line_width(cr, 1.0);
    cairo_move_to(cr, lp.x + 1.0, lp.y + 38.0);
    cairo_line_to(cr, lp.x + lp.w - 1.0, lp.y + 38.0);
    cairo_stroke(cr);

    Rect vp = L->log_viewport;
    if (snap->event_count == 0) {
        draw_text_left(cr, "Simülasyonu başlatmak için üstteki", vp.x + 4.0, vp.y + 24.0, 11.5, 0, 0.58, 0.64, 0.72);
        draw_text_left(cr, "'Simülasyonu Başlat' düğmesine tıklayın.", vp.x + 4.0, vp.y + 42.0, 11.5, 0, 0.58, 0.64, 0.72);
        if (ui) ui->log_max_scroll = 0.0;
        return;
    }

    double msg_w = vp.w - 66.0;
    double total_h = 0.0;
    double *row_heights = (double *)calloc((size_t)snap->event_count, sizeof(double));
    int *row_line_counts = (int *)calloc((size_t)snap->event_count, sizeof(int));
    char (*row_lines)[4][MAX_LOG_MSG] = calloc((size_t)snap->event_count, sizeof(*row_lines));
    if (!row_heights || !row_line_counts || !row_lines) {
        free(row_heights);
        free(row_line_counts);
        free(row_lines);
        return;
    }

    for (int i = 0; i < snap->event_count; ++i) {
        int lc = wrap_text_lines(cr, snap->events[i].message, msg_w, row_lines[i]);
        row_line_counts[i] = lc;
        row_heights[i] = 10.0 + lc * 15.5 + 8.0;
        total_h += row_heights[i];
    }

    double max_scroll = total_h > vp.h ? (total_h - vp.h) : 0.0;
    double scroll_off = 0.0;
    if (ui) {
        ui->log_max_scroll = max_scroll;
        if (ui->log_scroll_offset > max_scroll) {
            ui->log_scroll_offset = max_scroll;
        }
        if (ui->log_scroll_offset < 0.0) {
            ui->log_scroll_offset = 0.0;
        }
        scroll_off = ui->log_scroll_offset;
    }

    double y_start = vp.y;
    if (total_h > vp.h) {
        y_start = vp.y - max_scroll + scroll_off;
    }

    cairo_save(cr);
    cairo_rectangle(cr, vp.x, vp.y, vp.w, vp.h);
    cairo_clip(cr);

    double cur_y = y_start;
    for (int i = 0; i < snap->event_count; ++i) {
        double rh = row_heights[i];
        if (cur_y + rh >= vp.y - 4.0 && cur_y <= vp.y + vp.h + 4.0) {
            double ar, ag, ab;
            event_accent_rgb(snap->events[i].type, &ar, &ag, &ab);

            /* Sol semantik çizgi */
            cairo_set_source_rgb(cr, ar, ag, ab);
            cairo_rectangle(cr, vp.x + 2.0, cur_y + 5.0, 2.5, rh - 12.0);
            cairo_fill(cr);

            /* Zaman damgası */
            char tbuf[16];
            snprintf(tbuf, sizeof(tbuf), "%05.2fs", snap->events[i].timestamp_sec);
            draw_text_left(cr, tbuf, vp.x + 12.0, cur_y + 18.0, 10.5, 1, 0.45, 0.52, 0.62);

            /* Mesaj satırları */
            for (int l = 0; l < row_line_counts[i]; ++l) {
                draw_text_left(cr,
                               row_lines[i][l],
                               vp.x + 62.0,
                               cur_y + 18.0 + l * 15.5,
                               11.2,
                               0,
                               0.86,
                               0.90,
                               0.95);
            }

            /* Alt ince ayırıcı */
            cairo_set_source_rgb(cr, 0.094, 0.114, 0.153);
            cairo_set_line_width(cr, 1.0);
            cairo_move_to(cr, vp.x + 2.0, cur_y + rh - 1.0);
            cairo_line_to(cr, vp.x + vp.w - 4.0, cur_y + rh - 1.0);
            cairo_stroke(cr);
        }
        cur_y += rh;
    }

    cairo_restore(cr);
    free(row_heights);
    free(row_line_counts);
    free(row_lines);
}

static void render_with_state(cairo_t *cr,
                              int width,
                              int height,
                              UiState *ui,
                              const BarberShopSnapshot *snap) {
    if (!cr || !snap || width < 640 || height < 480) {
        return;
    }

    UiLayout L;
    compute_layout(width, height, &L);

    /* Tuval Arka Planı */
    cairo_set_source_rgb(cr, 0.043, 0.051, 0.067); /* #0b0d11 */
    cairo_rectangle(cr, 0, 0, (double)width, (double)height);
    cairo_fill(cr);

    draw_top_command_bar(cr, &L, ui, snap);
    draw_shop_floor(cr, &L, snap);
    draw_customer_grid(cr, &L, snap);
    draw_telemetry_strip(cr, &L, snap);
    draw_event_log_panel(cr, &L, ui, snap);
}

void gui_render_scene(cairo_t *cr, int width, int height, const BarberShopSnapshot *snap) {
    UiState default_ui = {
        snap ? snap->scenario : SCENARIO_BALANCED_DEMO,
        (snap && snap->haircut_duration_ms > 0) ? snap->haircut_duration_ms : 1000,
        (snap && snap->arrival_base_ms > 0) ? snap->arrival_base_ms : 300,
        HIT_NONE,
        0.0,
        0.0};
    render_with_state(cr, width, height, &default_ui, snap);
}

int gui_export_snapshot_png(const BarberShopSnapshot *snap, const char *filepath) {
    if (!snap || !filepath) {
        return -1;
    }
    const int w = 1600;
    const int h = 900;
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

/* ---------------------- GTK3 Pencere & Giriş Olayları ---------------------- */

static void start_sim(GuiApp *app) {
    barber_shop_reset(app->shop, app->ui.selected_scenario, app->ui.haircut_ms, app->ui.arrival_ms, false);
    app->ui.log_scroll_offset = 0.0;
    app->prev_event_count = 0;
    barber_shop_start_async(app->shop);
    gtk_widget_queue_draw(app->drawing_area);
}

static void reset_sim(GuiApp *app) {
    barber_shop_reset(app->shop, app->ui.selected_scenario, app->ui.haircut_ms, app->ui.arrival_ms, false);
    app->ui.log_scroll_offset = 0.0;
    app->prev_event_count = 0;
    gtk_widget_queue_draw(app->drawing_area);
}

static gboolean on_draw_canvas(GtkWidget *widget, cairo_t *cr, gpointer user_data) {
    GuiApp *app = (GuiApp *)user_data;
    int width = gtk_widget_get_allocated_width(widget);
    int height = gtk_widget_get_allocated_height(widget);

    BarberShopSnapshot snap;
    barber_shop_get_snapshot(app->shop, &snap);
    render_with_state(cr, width, height, &app->ui, &snap);
    return FALSE;
}

static gboolean on_button_press(GtkWidget *widget, GdkEvent *event, gpointer user_data) {
    GuiApp *app = (GuiApp *)user_data;
    guint btn = 0;
    if (gdk_event_get_button(event, &btn) && btn != 1) {
        return FALSE;
    }

    gdouble px = 0.0, py = 0.0;
    if (!gdk_event_get_coords(event, &px, &py)) {
        return FALSE;
    }

    int w = gtk_widget_get_allocated_width(widget);
    int h = gtk_widget_get_allocated_height(widget);
    UiLayout L;
    compute_layout(w, h, &L);

    BarberShopSnapshot snap;
    barber_shop_get_snapshot(app->shop, &snap);
    bool running = snap.simulation_running;

    HitTarget hit = hit_test(&L, px, py);
    switch (hit) {
        case HIT_START:
            if (!running) {
                start_sim(app);
            }
            break;
        case HIT_RESET:
            reset_sim(app);
            break;
        case HIT_SCENARIO_0:
        case HIT_SCENARIO_1:
        case HIT_SCENARIO_2:
        case HIT_SCENARIO_3:
            if (!running) {
                app->ui.selected_scenario = (SimulationScenario)(hit - HIT_SCENARIO_0);
                gtk_widget_queue_draw(widget);
            }
            break;
        case HIT_HAIRCUT_MINUS:
            if (!running && app->ui.haircut_ms > 100) {
                app->ui.haircut_ms -= 100;
                gtk_widget_queue_draw(widget);
            }
            break;
        case HIT_HAIRCUT_PLUS:
            if (!running && app->ui.haircut_ms < 4000) {
                app->ui.haircut_ms += 100;
                gtk_widget_queue_draw(widget);
            }
            break;
        case HIT_ARRIVAL_MINUS:
            if (!running && app->ui.arrival_ms > 50) {
                app->ui.arrival_ms -= 50;
                gtk_widget_queue_draw(widget);
            }
            break;
        case HIT_ARRIVAL_PLUS:
            if (!running && app->ui.arrival_ms < 2000) {
                app->ui.arrival_ms += 50;
                gtk_widget_queue_draw(widget);
            }
            break;
        default:
            break;
    }
    return TRUE;
}

static gboolean on_motion_notify(GtkWidget *widget, GdkEvent *event, gpointer user_data) {
    GuiApp *app = (GuiApp *)user_data;
    gdouble px = 0.0, py = 0.0;
    if (!gdk_event_get_coords(event, &px, &py)) {
        return FALSE;
    }

    int w = gtk_widget_get_allocated_width(widget);
    int h = gtk_widget_get_allocated_height(widget);
    UiLayout L;
    compute_layout(w, h, &L);

    HitTarget hit = hit_test(&L, px, py);
    if (hit != app->ui.hovered) {
        app->ui.hovered = hit;
        GdkWindow *win = gtk_widget_get_window(widget);
        if (win) {
            bool clickable = (hit >= HIT_START && hit <= HIT_ARRIVAL_PLUS);
            GdkCursor *cur = gdk_cursor_new_from_name(
                gdk_window_get_display(win), clickable ? "pointer" : "default");
            if (cur) {
                gdk_window_set_cursor(win, cur);
                g_object_unref(cur);
            }
        }
        gtk_widget_queue_draw(widget);
    }
    return FALSE;
}

static gboolean on_scroll_event(GtkWidget *widget, GdkEvent *event, gpointer user_data) {
    GuiApp *app = (GuiApp *)user_data;
    gdouble px = 0.0, py = 0.0;
    if (!gdk_event_get_coords(event, &px, &py)) {
        return FALSE;
    }

    int w = gtk_widget_get_allocated_width(widget);
    int h = gtk_widget_get_allocated_height(widget);
    UiLayout L;
    compute_layout(w, h, &L);

    if (!rect_contains(L.log_panel, px, py)) {
        return FALSE;
    }

    GdkScrollDirection dir = GDK_SCROLL_UP;
    gdouble dx = 0.0, dy = 0.0;
    if (gdk_event_get_scroll_deltas(event, &dx, &dy)) {
        app->ui.log_scroll_offset -= dy * 28.0;
    } else if (gdk_event_get_scroll_direction(event, &dir)) {
        if (dir == GDK_SCROLL_UP) {
            app->ui.log_scroll_offset += 28.0;
        } else if (dir == GDK_SCROLL_DOWN) {
            app->ui.log_scroll_offset -= 28.0;
        }
    }

    if (app->ui.log_scroll_offset < 0.0) app->ui.log_scroll_offset = 0.0;
    if (app->ui.log_scroll_offset > app->ui.log_max_scroll) {
        app->ui.log_scroll_offset = app->ui.log_max_scroll;
    }
    gtk_widget_queue_draw(widget);
    return TRUE;
}

static gboolean on_ui_tick(gpointer user_data) {
    GuiApp *app = (GuiApp *)user_data;
    BarberShopSnapshot snap;
    barber_shop_get_snapshot(app->shop, &snap);

    if (app->auto_close_ms > 0 && !app->auto_started) {
        app->auto_started = true;
        start_sim(app);
        return TRUE;
    }

    if (snap.event_count > app->prev_event_count) {
        app->prev_event_count = snap.event_count;
        /* Yeni olay geldiğinde otomatik olarak en alta takip et */
        app->ui.log_scroll_offset = 0.0;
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

static void apply_window_bg_css(void) {
    const char *css = "window { background-color: #0b0d11; }\n";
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

    apply_window_bg_css();

    GuiApp app;
    memset(&app, 0, sizeof(app));
    app.shop = shop;
    app.ui.selected_scenario = shop->scenario;
    app.ui.haircut_ms = shop->haircut_duration_ms;
    app.ui.arrival_ms = shop->arrival_base_ms;
    app.ui.hovered = HIT_NONE;

    if (opts) {
        app.auto_close_ms = opts->auto_close_ms;
        app.auto_screenshot_path = opts->auto_screenshot_path;
    }

    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(
        GTK_WINDOW(app.window),
        "Sleeping Barber Simülatörü — 1 Berber, 8 Müşteri, 3 Bekleme Koltuğu");
    gtk_window_set_default_size(GTK_WINDOW(app.window), 1360, 820);
    gtk_window_set_position(GTK_WINDOW(app.window), GTK_WIN_POS_CENTER);
    gtk_container_set_border_width(GTK_CONTAINER(app.window), 0);

    app.drawing_area = gtk_drawing_area_new();
    gtk_widget_set_size_request(app.drawing_area, 1280, 740);
    gtk_widget_add_events(app.drawing_area,
                          GDK_BUTTON_PRESS_MASK | GDK_POINTER_MOTION_MASK | GDK_SCROLL_MASK |
                              GDK_SMOOTH_SCROLL_MASK);
    gtk_container_add(GTK_CONTAINER(app.window), app.drawing_area);

    g_signal_connect(app.drawing_area, "draw", G_CALLBACK(on_draw_canvas), &app);
    g_signal_connect(app.drawing_area, "button-press-event", G_CALLBACK(on_button_press), &app);
    g_signal_connect(app.drawing_area, "motion-notify-event", G_CALLBACK(on_motion_notify), &app);
    g_signal_connect(app.drawing_area, "scroll-event", G_CALLBACK(on_scroll_event), &app);
    g_signal_connect(app.window, "destroy", G_CALLBACK(on_window_destroy), &app);

    app.timer_id = g_timeout_add(40, on_ui_tick, &app);

    gtk_widget_show_all(app.window);
    gtk_main();

    return 0;
}
