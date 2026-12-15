#define _POSIX_C_SOURCE 200809L

#include "gui.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ---------------------- Tema Paleti ve Yapılar ---------------------- */

typedef struct {
    bool is_light;
    double bg_r, bg_g, bg_b;
    double bar_r, bar_g, bar_b;
    double card_r, card_g, card_b;
    double inner_r, inner_g, inner_b;
    double border_r, border_g, border_b;
    double divider_r, divider_g, divider_b;
    double text_r, text_g, text_b;
    double subtext_r, subtext_g, subtext_b;
    double muted_r, muted_g, muted_b;
    double shadow_r, shadow_g, shadow_b;
    double shadow_a1, shadow_a2, shadow_a3;

    double em_r, em_g, em_b;
    double am_r, am_g, am_b;
    double sk_r, sk_g, sk_b;
    double rs_r, rs_g, rs_b;

    double pri_bg_r, pri_bg_g, pri_bg_b;
    double pri_fg_r, pri_fg_g, pri_fg_b;
    double sec_bg_r, sec_bg_g, sec_bg_b;
    double seg_bg_r, seg_bg_g, seg_bg_b;
    double seg_act_r, seg_act_g, seg_act_b;
} ThemePalette;

static ThemePalette get_palette(bool light_theme) {
    if (light_theme) {
        ThemePalette p = {
            .is_light = true,
            .bg_r = 0.933, .bg_g = 0.949, .bg_b = 0.969,         /* #eef2f7 */
            .bar_r = 1.000, .bar_g = 1.000, .bar_b = 1.000,      /* #ffffff */
            .card_r = 1.000, .card_g = 1.000, .card_b = 1.000,   /* #ffffff */
            .inner_r = 0.973, .inner_g = 0.980, .inner_b = 0.988,/* #f8fafc */
            .border_r = 0.855, .border_g = 0.886, .border_b = 0.925, /* #dae2ec */
            .divider_r = 0.902, .divider_g = 0.925, .divider_b = 0.953, /* #e6ecf3 */
            .text_r = 0.059, .text_g = 0.090, .text_b = 0.165,   /* #0f172a */
            .subtext_r = 0.278, .subtext_g = 0.333, .subtext_b = 0.412, /* #475569 */
            .muted_r = 0.420, .muted_g = 0.482, .muted_b = 0.569,/* #6b7b91 */
            .shadow_r = 0.059, .shadow_g = 0.090, .shadow_b = 0.165,
            .shadow_a1 = 0.055, .shadow_a2 = 0.032, .shadow_a3 = 0.014,

            .em_r = 0.020, .em_g = 0.588, .em_b = 0.412,         /* #059669 */
            .am_r = 0.851, .am_g = 0.467, .am_b = 0.024,         /* #d97706 */
            .sk_r = 0.008, .sk_g = 0.518, .sk_b = 0.780,         /* #0284c7 */
            .rs_r = 0.882, .rs_g = 0.114, .rs_b = 0.282,         /* #e11d48 */

            .pri_bg_r = 0.059, .pri_bg_g = 0.090, .pri_bg_b = 0.165, /* #0f172a */
            .pri_fg_r = 1.000, .pri_fg_g = 1.000, .pri_fg_b = 1.000, /* #ffffff */
            .sec_bg_r = 0.945, .sec_bg_g = 0.961, .sec_bg_b = 0.976, /* #f1f5f9 */
            .seg_bg_r = 0.933, .seg_bg_g = 0.949, .seg_bg_b = 0.969, /* #eef2f7 */
            .seg_act_r = 1.000, .seg_act_g = 1.000, .seg_act_b = 1.000
        };
        return p;
    }

    ThemePalette p = {
        .is_light = false,
        .bg_r = 0.043, .bg_g = 0.055, .bg_b = 0.078,             /* #0b0e14 */
        .bar_r = 0.067, .bar_g = 0.086, .bar_b = 0.125,          /* #111620 */
        .card_r = 0.082, .card_g = 0.106, .card_b = 0.149,       /* #151b26 */
        .inner_r = 0.063, .inner_g = 0.082, .inner_b = 0.118,    /* #10151e */
        .border_r = 0.145, .border_g = 0.180, .border_b = 0.247, /* #252e3f */
        .divider_r = 0.118, .divider_g = 0.145, .divider_b = 0.200,
        .text_r = 0.945, .text_g = 0.961, .text_b = 0.976,
        .subtext_r = 0.580, .subtext_g = 0.639, .subtext_b = 0.722,
        .muted_r = 0.420, .muted_g = 0.486, .muted_b = 0.580,
        .shadow_r = 0.0, .shadow_g = 0.0, .shadow_b = 0.0,
        .shadow_a1 = 0.28, .shadow_a2 = 0.16, .shadow_a3 = 0.08,

        .em_r = 0.063, .em_g = 0.725, .em_b = 0.506,
        .am_r = 0.961, .am_g = 0.620, .am_b = 0.043,
        .sk_r = 0.220, .sk_g = 0.741, .sk_b = 0.973,
        .rs_r = 0.957, .rs_g = 0.247, .rs_b = 0.369,

        .pri_bg_r = 0.945, .pri_bg_g = 0.961, .pri_bg_b = 0.976,
        .pri_fg_r = 0.043, .pri_fg_g = 0.055, .pri_fg_b = 0.078,
        .sec_bg_r = 0.105, .sec_bg_g = 0.133, .sec_bg_b = 0.184,
        .seg_bg_r = 0.043, .seg_bg_g = 0.055, .seg_bg_b = 0.078,
        .seg_act_r = 0.145, .seg_act_g = 0.184, .seg_act_b = 0.255
    };
    return p;
}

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
    HIT_THEME_TOGGLE,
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
    Rect btn_theme;

    Rect shop_panel;
    Rect barber_zone;
    Rect waiting_zone;
    Rect grid_panel;
    Rect telemetry_panel;
    Rect log_panel;
    Rect log_viewport;
} UiLayout;

typedef struct {
    double row_heights[MAX_EVENTS];
    int row_line_counts[MAX_EVENTS];
    char row_lines[MAX_EVENTS][4][MAX_LOG_MSG];
} LogScratch;

typedef struct {
    bool light_theme;
    SimulationScenario selected_scenario;
    int haircut_ms;
    int arrival_ms;
    HitTarget hovered;
    double log_scroll_offset;
    double log_max_scroll;
    LogScratch *log_scratch;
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
    bool prev_running;
    int prev_event_count;
} GuiApp;

static bool rect_contains(Rect r, double px, double py) {
    return px >= r.x && px <= (r.x + r.w) && py >= r.y && py <= (r.y + r.h);
}

static void compute_layout(int width, int height, UiLayout *L) {
    double W = (double)width;
    double H = (double)height;
    const double pad = 16.0;
    const double gap = 14.0;
    const double bar_h = 62.0;

    memset(L, 0, sizeof(*L));
    L->top_bar = (Rect){0, 0, W, bar_h};

    double by = (bar_h - 34.0) / 2.0;
    L->btn_start = (Rect){236.0, by, 144.0, 34.0};
    L->btn_reset = (Rect){236.0 + 144.0 + 8.0, by, 68.0, 34.0};

    /* Sağ taraftaki tema ve zamanlayıcı kontrolleri */
    double theme_w = 98.0;
    L->btn_theme = (Rect){W - 16.0 - theme_w, by + 1.0, theme_w, 32.0};

    double step_btn = 24.0;
    double arr_w = 158.0;
    double cut_w = 166.0;
    double arr_x = L->btn_theme.x - 12.0 - arr_w;
    double cut_x = arr_x - 12.0 - cut_w;

    L->haircut_minus = (Rect){cut_x + 40.0, by + 4.0, step_btn, 26.0};
    L->haircut_plus = (Rect){cut_x + cut_w - step_btn, by + 4.0, step_btn, 26.0};

    L->arrival_minus = (Rect){arr_x + 38.0, by + 4.0, step_btn, 26.0};
    L->arrival_plus = (Rect){arr_x + arr_w - step_btn, by + 4.0, step_btn, 26.0};

    /* Ortadaki 4 parçalı senaryo seçici */
    double seg_x = L->btn_reset.x + L->btn_reset.w + 14.0;
    double seg_max_right = cut_x - 14.0;
    double seg_w = seg_max_right - seg_x;
    if (seg_w > 410.0) seg_w = 410.0;
    if (seg_w < 260.0) seg_w = 260.0;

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
    double row1_h = avail_h * 0.47;
    double row2_h = avail_h * 0.34;
    double row3_h = avail_h - row1_h - row2_h;

    L->shop_panel = (Rect){content_x, content_y, left_w, row1_h};
    double split_x = content_x + left_w * 0.41;
    L->barber_zone = (Rect){content_x, content_y, split_x - content_x, row1_h};
    L->waiting_zone = (Rect){split_x, content_y, (content_x + left_w) - split_x, row1_h};

    L->grid_panel = (Rect){content_x, content_y + row1_h + gap, left_w, row2_h};
    L->telemetry_panel = (Rect){content_x, content_y + row1_h + gap + row2_h + gap, left_w, row3_h};

    double log_x = content_x + left_w + gap;
    L->log_panel = (Rect){log_x, content_y, log_w, content_h};
    L->log_viewport = (Rect){log_x + 12.0, content_y + 46.0, log_w - 24.0, content_h - 58.0};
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
    if (rect_contains(L->btn_theme, px, py)) return HIT_THEME_TOGGLE;
    if (rect_contains(L->log_viewport, px, py)) return HIT_LOG_AREA;
    return HIT_NONE;
}

/* ---------------------- Cairo Çizim ve Gölgelendirme Yardımcıları ---------------------- */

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

static void draw_soft_shadow(cairo_t *cr, Rect r, double radius, const ThemePalette *P) {
    struct {
        double dy;
        double spread;
        double alpha;
    } passes[3] = {
        {6.0, 4.5, P->shadow_a3},
        {3.2, 2.2, P->shadow_a2},
        {1.2, 0.8, P->shadow_a1},
    };
    for (int i = 0; i < 3; ++i) {
        draw_rounded_rect(cr,
                          r.x - passes[i].spread * 0.5,
                          r.y + passes[i].dy,
                          r.w + passes[i].spread,
                          r.h + passes[i].spread * 0.5,
                          radius + passes[i].spread * 0.4);
        cairo_set_source_rgba(cr, P->shadow_r, P->shadow_g, P->shadow_b, passes[i].alpha);
        cairo_fill(cr);
    }
}

static void draw_elevated_card_tinted(cairo_t *cr,
                                      Rect r,
                                      double radius,
                                      const ThemePalette *P,
                                      double fill_r,
                                      double fill_g,
                                      double fill_b,
                                      double border_r,
                                      double border_g,
                                      double border_b) {
    draw_soft_shadow(cr, r, radius, P);
    draw_rounded_rect(cr, r.x, r.y, r.w, r.h, radius);
    cairo_set_source_rgb(cr, fill_r, fill_g, fill_b);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, border_r, border_g, border_b);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
}

static void draw_elevated_card(cairo_t *cr, Rect r, double radius, const ThemePalette *P) {
    draw_elevated_card_tinted(cr, r, radius, P, P->card_r, P->card_g, P->card_b, P->border_r, P->border_g, P->border_b);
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
    cairo_move_to(cr, rx - ext.x_advance, y);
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

static void draw_barber_pole(cairo_t *cr, double x, double y, double w, double h, const ThemePalette *P) {
    cairo_save(cr);
    cairo_set_source_rgb(cr, P->is_light ? 0.38 : 0.56, P->is_light ? 0.44 : 0.62, P->is_light ? 0.52 : 0.71);
    draw_rounded_rect(cr, x - 2, y, w + 4, 6, 2);
    cairo_fill(cr);
    draw_rounded_rect(cr, x - 2, y + h - 6, w + 4, 6, 2);
    cairo_fill(cr);

    draw_rounded_rect(cr, x, y + 6, w, h - 12, 3);
    cairo_set_source_rgb(cr, 0.96, 0.97, 0.99);
    cairo_fill_preserve(cr);
    cairo_clip(cr);

    for (double sy = y - 20; sy < y + h + 20; sy += 22.0) {
        cairo_move_to(cr, x - 4, sy);
        cairo_line_to(cr, x + w + 4, sy + 10);
        cairo_line_to(cr, x + w + 4, sy + 17);
        cairo_line_to(cr, x - 4, sy + 7);
        cairo_close_path(cr);
        cairo_set_source_rgb(cr, 0.86, 0.20, 0.25);
        cairo_fill(cr);

        cairo_move_to(cr, x - 4, sy + 11);
        cairo_line_to(cr, x + w + 4, sy + 21);
        cairo_line_to(cr, x + w + 4, sy + 26);
        cairo_line_to(cr, x - 4, sy + 16);
        cairo_close_path(cr);
        cairo_set_source_rgb(cr, 0.14, 0.44, 0.84);
        cairo_fill(cr);
    }
    cairo_restore(cr);

    draw_rounded_rect(cr, x, y + 6, w, h - 12, 3);
    cairo_set_source_rgb(cr, P->border_r, P->border_g, P->border_b);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
}

static void draw_barber_avatar(cairo_t *cr, double cx, double cy, BarberState state, const ThemePalette *P) {
    cairo_save(cr);
    draw_rounded_rect(cr, cx - 20, cy + 16, 40, 30, 10);
    if (state == BARBER_SLEEPING) {
        cairo_set_source_rgb(cr, P->sk_r, P->sk_g, P->sk_b);
    } else if (state == BARBER_CUTTING) {
        cairo_set_source_rgb(cr, P->em_r, P->em_g, P->em_b);
    } else if (state == BARBER_WAKING) {
        cairo_set_source_rgb(cr, P->am_r, P->am_g, P->am_b);
    } else {
        cairo_set_source_rgb(cr, 0.38, 0.45, 0.54);
    }
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, P->border_r, P->border_g, P->border_b);
    cairo_set_line_width(cr, 1.2);
    cairo_stroke(cr);

    cairo_arc(cr, cx, cy, 17, 0, 2 * M_PI);
    cairo_set_source_rgb(cr, 0.95, 0.81, 0.68);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.25, 0.27, 0.33);
    cairo_set_line_width(cr, 1.2);
    cairo_stroke(cr);

    cairo_arc(cr, cx, cy - 3, 17, M_PI, 2 * M_PI);
    cairo_set_source_rgb(cr, 0.16, 0.20, 0.27);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.12, 0.14, 0.19);
    cairo_set_line_width(cr, 1.7);
    if (state == BARBER_SLEEPING) {
        cairo_arc(cr, cx - 5.5, cy + 1, 3.2, 0, M_PI);
        cairo_stroke(cr);
        cairo_arc(cr, cx + 5.5, cy + 1, 3.2, 0, M_PI);
        cairo_stroke(cr);
        draw_text_left(cr, "Z", cx + 21, cy - 11, 12, 1, P->sk_r, P->sk_g, P->sk_b);
        draw_text_left(cr, "z", cx + 31, cy - 20, 9.5, 1, P->sk_r, P->sk_g, P->sk_b);
        draw_text_left(cr, "z", cx + 39, cy - 27, 7.5, 1, P->sk_r, P->sk_g, P->sk_b);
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
            cairo_set_source_rgb(cr, P->is_light ? 0.22 : 0.84, P->is_light ? 0.28 : 0.90, P->is_light ? 0.36 : 0.96);
            cairo_set_line_width(cr, 1.9);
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
            draw_text_left(cr, "!", cx + 23, cy - 9, 15, 1, P->am_r, P->am_g, P->am_b);
        }
    }
    cairo_restore(cr);
}

static void draw_top_command_bar(cairo_t *cr,
                                 const UiLayout *L,
                                 const UiState *ui,
                                 const BarberShopSnapshot *snap,
                                 const ThemePalette *P) {
    /* Üst komut çubuğu arka planı ve hafif alt gölgesi */
    cairo_set_source_rgba(cr, P->shadow_r, P->shadow_g, P->shadow_b, P->shadow_a2);
    cairo_rectangle(cr, 0, L->top_bar.h, L->top_bar.w, 4.0);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, P->bar_r, P->bar_g, P->bar_b);
    cairo_rectangle(cr, L->top_bar.x, L->top_bar.y, L->top_bar.w, L->top_bar.h);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, P->border_r, P->border_g, P->border_b);
    cairo_set_line_width(cr, 1.0);
    cairo_move_to(cr, 0, L->top_bar.h - 0.5);
    cairo_line_to(cr, L->top_bar.w, L->top_bar.h - 0.5);
    cairo_stroke(cr);

    /* Sol Başlık */
    draw_text_left(cr, "SLEEPING BARBER", 18.0, 27.0, 14.5, 1, P->text_r, P->text_g, P->text_b);
    draw_text_left(cr, "1 Berber  |  8 Müşteri  |  3 Koltuk", 18.0, 45.0, 10.5, 0, P->muted_r, P->muted_g, P->muted_b);

    /* Başlat / Çalışıyor Düğmesi */
    draw_rounded_rect(cr, L->btn_start.x, L->btn_start.y, L->btn_start.w, L->btn_start.h, 7.0);
    if (snap->simulation_running) {
        cairo_set_source_rgb(cr, P->sec_bg_r, P->sec_bg_g, P->sec_bg_b);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, P->border_r, P->border_g, P->border_b);
        cairo_set_line_width(cr, 1.0);
        cairo_stroke(cr);
        draw_text_center(cr,
                         "Çalışıyor...",
                         L->btn_start.x + L->btn_start.w / 2.0 + 5.0,
                         L->btn_start.y + L->btn_start.h / 2.0,
                         12.0,
                         1,
                         P->em_r,
                         P->em_g,
                         P->em_b);
        cairo_arc(cr, L->btn_start.x + 24.0, L->btn_start.y + L->btn_start.h / 2.0, 4.0, 0, 2 * M_PI);
        cairo_set_source_rgb(cr, P->em_r, P->em_g, P->em_b);
        cairo_fill(cr);
    } else {
        double lift = (ui->hovered == HIT_START) ? (P->is_light ? 0.06 : -0.05) : 0.0;
        cairo_set_source_rgb(cr, P->pri_bg_r + lift, P->pri_bg_g + lift, P->pri_bg_b + lift);
        cairo_fill(cr);
        draw_text_center(cr,
                         "Simülasyonu Başlat",
                         L->btn_start.x + L->btn_start.w / 2.0,
                         L->btn_start.y + L->btn_start.h / 2.0,
                         11.8,
                         1,
                         P->pri_fg_r,
                         P->pri_fg_g,
                         P->pri_fg_b);
    }

    /* Sıfırla Düğmesi */
    draw_rounded_rect(cr, L->btn_reset.x, L->btn_reset.y, L->btn_reset.w, L->btn_reset.h, 7.0);
    double r_hov = (ui->hovered == HIT_RESET) ? (P->is_light ? -0.04 : 0.05) : 0.0;
    cairo_set_source_rgb(cr, P->sec_bg_r + r_hov, P->sec_bg_g + r_hov, P->sec_bg_b + r_hov);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, P->border_r, P->border_g, P->border_b);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
    draw_text_center(cr,
                     "Sıfırla",
                     L->btn_reset.x + L->btn_reset.w / 2.0,
                     L->btn_reset.y + L->btn_reset.h / 2.0,
                     11.8,
                     1,
                     P->text_r,
                     P->text_g,
                     P->text_b);

    /* Parçalı Senaryo Seçici */
    draw_rounded_rect(cr, L->seg_track.x, L->seg_track.y, L->seg_track.w, L->seg_track.h, 7.0);
    cairo_set_source_rgb(cr, P->seg_bg_r, P->seg_bg_g, P->seg_bg_b);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, P->border_r, P->border_g, P->border_b);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    const char *seg_labels[4] = {"Dengeli Demo", "Yoğun Saat", "Rastgele", "Sakin Gün"};
    for (int i = 0; i < 4; ++i) {
        bool active = ((int)ui->selected_scenario == i);
        bool hov = ((int)ui->hovered == (HIT_SCENARIO_0 + i));
        Rect sr = L->seg_items[i];
        if (active) {
            draw_elevated_card_tinted(cr, sr, 5.0, P, P->seg_act_r, P->seg_act_g, P->seg_act_b,
                                      P->border_r, P->border_g, P->border_b);
        } else if (hov) {
            draw_rounded_rect(cr, sr.x, sr.y, sr.w, sr.h, 5.0);
            cairo_set_source_rgba(cr, P->text_r, P->text_g, P->text_b, 0.05);
            cairo_fill(cr);
        }
        draw_text_center(cr,
                         seg_labels[i],
                         sr.x + sr.w / 2.0,
                         sr.y + sr.h / 2.0,
                         10.6,
                         active ? 1 : 0,
                         active ? P->text_r : (hov ? P->text_r : P->subtext_r),
                         active ? P->text_g : (hov ? P->text_g : P->subtext_g),
                         active ? P->text_b : (hov ? P->text_b : P->subtext_b));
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
        double label_x = steppers[s].minus.x - 38.0;
        double cy = steppers[s].minus.y + steppers[s].minus.h / 2.0;
        draw_text_left(cr, steppers[s].label, label_x, cy + 4.0, 10.8, 0, P->subtext_r, P->subtext_g, P->subtext_b);

        Rect rm = steppers[s].minus;
        draw_rounded_rect(cr, rm.x, rm.y, rm.w, rm.h, 5.0);
        double mh = (ui->hovered == steppers[s].hm) ? (P->is_light ? -0.05 : 0.05) : 0.0;
        cairo_set_source_rgb(cr, P->sec_bg_r + mh, P->sec_bg_g + mh, P->sec_bg_b + mh);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, P->border_r, P->border_g, P->border_b);
        cairo_set_line_width(cr, 1.0);
        cairo_stroke(cr);
        draw_text_center(cr, "-", rm.x + rm.w / 2.0, cy, 13.0, 1, P->text_r, P->text_g, P->text_b);

        double vx = rm.x + rm.w + 2.0;
        double vw = steppers[s].plus.x - vx - 2.0;
        draw_rounded_rect(cr, vx, rm.y, vw, rm.h, 5.0);
        cairo_set_source_rgb(cr, P->inner_r, P->inner_g, P->inner_b);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, P->border_r, P->border_g, P->border_b);
        cairo_stroke(cr);
        char vbuf[24];
        snprintf(vbuf, sizeof(vbuf), "%d ms", steppers[s].val);
        draw_text_center(cr, vbuf, vx + vw / 2.0, cy, 10.8, 1, P->text_r, P->text_g, P->text_b);

        Rect rp = steppers[s].plus;
        draw_rounded_rect(cr, rp.x, rp.y, rp.w, rp.h, 5.0);
        double ph = (ui->hovered == steppers[s].hp) ? (P->is_light ? -0.05 : 0.05) : 0.0;
        cairo_set_source_rgb(cr, P->sec_bg_r + ph, P->sec_bg_g + ph, P->sec_bg_b + ph);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, P->border_r, P->border_g, P->border_b);
        cairo_stroke(cr);
        draw_text_center(cr, "+", rp.x + rp.w / 2.0, cy, 12.5, 1, P->text_r, P->text_g, P->text_b);
    }

    /* Tema Değiştirme Düğmesi (Beyaz <-> Koyu) */
    Rect bt = L->btn_theme;
    draw_rounded_rect(cr, bt.x, bt.y, bt.w, bt.h, 7.0);
    double th = (ui->hovered == HIT_THEME_TOGGLE) ? (P->is_light ? -0.05 : 0.05) : 0.0;
    cairo_set_source_rgb(cr, P->sec_bg_r + th, P->sec_bg_g + th, P->sec_bg_b + th);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, P->border_r, P->border_g, P->border_b);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    /* Vektör güneş/hilal simgesi */
    double icx = bt.x + 17.0;
    double icy = bt.y + bt.h / 2.0;
    if (P->is_light) {
        /* Koyu moda geçiş için hilal ikonu */
        cairo_arc(cr, icx, icy, 5.5, 0, 2 * M_PI);
        cairo_set_source_rgb(cr, P->text_r, P->text_g, P->text_b);
        cairo_fill(cr);
        cairo_arc(cr, icx + 3.0, icy - 2.0, 4.5, 0, 2 * M_PI);
        cairo_set_source_rgb(cr, P->sec_bg_r + th, P->sec_bg_g + th, P->sec_bg_b + th);
        cairo_fill(cr);
        draw_text_left(cr, "Koyu Tema", bt.x + 28.0, icy + 4.0, 10.6, 1, P->text_r, P->text_g, P->text_b);
    } else {
        /* Beyaz moda geçiş için güneş ikonu */
        cairo_arc(cr, icx, icy, 4.5, 0, 2 * M_PI);
        cairo_set_source_rgb(cr, P->am_r, P->am_g, P->am_b);
        cairo_fill(cr);
        draw_text_left(cr, "Beyaz Tema", bt.x + 26.0, icy + 4.0, 10.6, 1, P->text_r, P->text_g, P->text_b);
    }
}

static void draw_shop_floor(cairo_t *cr,
                            const UiLayout *L,
                            const BarberShopSnapshot *snap,
                            const ThemePalette *P) {
    draw_elevated_card(cr, L->shop_panel, 10.0, P);

    double split_x = L->barber_zone.x + L->barber_zone.w;
    cairo_set_source_rgb(cr, P->divider_r, P->divider_g, P->divider_b);
    cairo_set_line_width(cr, 1.0);
    cairo_move_to(cr, split_x, L->shop_panel.y + 12.0);
    cairo_line_to(cr, split_x, L->shop_panel.y + L->shop_panel.h - 12.0);
    cairo_stroke(cr);

    double hdr_y = L->shop_panel.y + 38.0;
    cairo_move_to(cr, L->shop_panel.x + 14.0, hdr_y);
    cairo_line_to(cr, L->shop_panel.x + L->shop_panel.w - 14.0, hdr_y);
    cairo_stroke(cr);

    /* --- 1. Berber İstasyonu --- */
    Rect bz = L->barber_zone;
    draw_text_left(cr, "BERBER İSTASYONU", bz.x + 18.0, bz.y + 24.0, 11.0, 1, P->subtext_r, P->subtext_g, P->subtext_b);

    const char *b_status = "UYUYOR (sem_wait)";
    double sr = P->sk_r, sg = P->sk_g, sb = P->sk_b;
    if (snap->barber_state == BARBER_WAKING) {
        b_status = "UYANDI";
        sr = P->am_r; sg = P->am_g; sb = P->am_b;
    } else if (snap->barber_state == BARBER_CUTTING) {
        b_status = "TIRAŞ EDİYOR";
        sr = P->em_r; sg = P->em_g; sb = P->em_b;
    } else if (snap->barber_state == BARBER_FINISHED) {
        b_status = "TAMAMLANDI";
        sr = P->subtext_r; sg = P->subtext_g; sb = P->subtext_b;
    }
    draw_status_dot_label_right(cr, b_status, bz.x + bz.w - 16.0, bz.y + 24.0, 10.5, sr, sg, sb);

    double body_y = hdr_y + 14.0;
    double body_h = bz.h - 60.0;
    double mid_y = body_y + body_h * 0.48;

    double pole_h = body_h * 0.64;
    if (pole_h > 136.0) pole_h = 136.0;
    draw_barber_pole(cr, bz.x + 20.0, mid_y - pole_h / 2.0, 14.0, pole_h, P);
    draw_barber_avatar(cr, bz.x + 78.0, mid_y - 12.0, snap->barber_state, P);

    /* Yükseltilmiş Berber Koltuğu Kartı */
    Rect chair_card = {bz.x + 126.0, body_y + 2.0, bz.w - 144.0, body_h - 6.0};
    double c_fill_r = P->inner_r, c_fill_g = P->inner_g, c_fill_b = P->inner_b;
    if (snap->current_customer_id > 0 && P->is_light) {
        c_fill_r = 0.937; c_fill_g = 0.992; c_fill_b = 0.969; /* soft emerald tint */
    }
    draw_elevated_card_tinted(cr, chair_card, 8.0, P, c_fill_r, c_fill_g, c_fill_b,
                              P->border_r, P->border_g, P->border_b);

    double cx = chair_card.x + chair_card.w / 2.0;
    draw_text_center(cr, "BERBER KOLTUĞU", cx, chair_card.y + 20.0, 10.0, 1, P->muted_r, P->muted_g, P->muted_b);

    if (snap->current_customer_id > 0) {
        char mbuf[32];
        snprintf(mbuf, sizeof(mbuf), "Müşteri #%d", snap->current_customer_id);
        draw_text_center(cr, mbuf, cx, chair_card.y + chair_card.h * 0.44, 18.0, 1, P->text_r, P->text_g, P->text_b);
        draw_text_center(cr, "Tıraş Devam Ediyor", cx, chair_card.y + chair_card.h * 0.60, 11.0, 1, P->em_r, P->em_g, P->em_b);
    } else if (snap->barber_state == BARBER_SLEEPING) {
        draw_text_center(cr, "BOŞ (Uyuyor)", cx, chair_card.y + chair_card.h * 0.44, 15.0, 1, P->sk_r, P->sk_g, P->sk_b);
        draw_text_center(cr, "Müşteri bekleniyor", cx, chair_card.y + chair_card.h * 0.60, 10.5, 0, P->muted_r, P->muted_g, P->muted_b);
    } else {
        draw_text_center(cr, "BOŞ", cx, chair_card.y + chair_card.h * 0.44, 15.5, 1, P->subtext_r, P->subtext_g, P->subtext_b);
        draw_text_center(cr, "Dükkân günü tamamlandı", cx, chair_card.y + chair_card.h * 0.60, 10.5, 0, P->muted_r, P->muted_g, P->muted_b);
    }

    double bar_x = chair_card.x + 16.0;
    double bar_w = chair_card.w - 32.0;
    double bar_y = chair_card.y + chair_card.h - 22.0;
    int pct = snap->current_customer_id > 0 ? snap->haircut_progress : 0;
    char pbuf[16];
    snprintf(pbuf, sizeof(pbuf), "%%%d", pct);
    draw_text_right(cr, pbuf, bar_x + bar_w, bar_y - 6.0, 10.0, 1, P->subtext_r, P->subtext_g, P->subtext_b);
    draw_text_left(cr, "İlerleme", bar_x, bar_y - 6.0, 10.0, 0, P->muted_r, P->muted_g, P->muted_b);

    draw_rounded_rect(cr, bar_x, bar_y, bar_w, 8.0, 4.0);
    cairo_set_source_rgb(cr, P->divider_r, P->divider_g, P->divider_b);
    cairo_fill(cr);
    if (pct > 0) {
        double fw = bar_w * ((double)pct / 100.0);
        if (fw < 8.0) fw = 8.0;
        draw_rounded_rect(cr, bar_x, bar_y, fw, 8.0, 4.0);
        cairo_set_source_rgb(cr, P->em_r, P->em_g, P->em_b);
        cairo_fill(cr);
    }

    /* --- 2. Bekleme Odası (3 Koltuk — Gölgelendirilmiş Ayrı Kartlar) --- */
    Rect wz = L->waiting_zone;
    draw_text_left(cr, "BEKLEME ODASI — 3 KOLTUK", wz.x + 16.0, wz.y + 24.0, 11.0, 1, P->subtext_r, P->subtext_g, P->subtext_b);

    char cap_str[64];
    if (snap->waiting_count == NUM_WAITING_CHAIRS) {
        snprintf(cap_str, sizeof(cap_str), "3 / 3 DOLU — YENİ GELEN AYRILIR");
        draw_status_dot_label_right(cr, cap_str, wz.x + wz.w - 16.0, wz.y + 24.0, 10.5, P->rs_r, P->rs_g, P->rs_b);
    } else {
        snprintf(cap_str, sizeof(cap_str), "DOLULUK: %d / %d", snap->waiting_count, NUM_WAITING_CHAIRS);
        draw_text_right(cr, cap_str, wz.x + wz.w - 16.0, wz.y + 24.0, 10.5, 1, P->subtext_r, P->subtext_g, P->subtext_b);
    }

    double cgap = 12.0;
    double area_x = wz.x + 16.0;
    double area_w = wz.w - 32.0;
    double chair_w = (area_w - 2.0 * cgap) / 3.0;
    double chair_y = hdr_y + 14.0;
    double chair_h = wz.h - 60.0;

    for (int c = 0; c < NUM_WAITING_CHAIRS; ++c) {
        Rect cr_box = {area_x + c * (chair_w + cgap), chair_y + 2.0, chair_w, chair_h - 6.0};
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

        double fill_r = P->inner_r, fill_g = P->inner_g, fill_b = P->inner_b;
        double br_r = P->border_r, br_g = P->border_g, br_b = P->border_b;
        if (occupied) {
            if (P->is_light) {
                fill_r = 1.000; fill_g = 0.984; fill_b = 0.922; /* #fffbeb */
                br_r = 0.960; br_g = 0.780; br_b = 0.420;
            } else {
                fill_r = 0.115; fill_g = 0.110; fill_b = 0.085;
                br_r = 0.420; br_g = 0.310; br_b = 0.120;
            }
        }
        draw_elevated_card_tinted(cr, cr_box, 8.0, P, fill_r, fill_g, fill_b, br_r, br_g, br_b);

        double scx = cr_box.x + cr_box.w / 2.0;
        double scy = cr_box.y + cr_box.h * 0.46;

        char clbl[24];
        snprintf(clbl, sizeof(clbl), "KOLTUK #%d", c + 1);
        draw_text_center(cr,
                         clbl,
                         scx,
                         cr_box.y + 20.0,
                         10.5,
                         1,
                         occupied ? P->am_r : P->muted_r,
                         occupied ? P->am_g : P->muted_g,
                         occupied ? P->am_b : P->muted_b);

        /* Koltuk illüstrasyonu */
        double cw = cr_box.w * 0.46;
        if (cw > 90.0) cw = 90.0;
        draw_rounded_rect(cr, scx - cw / 2.0, scy - 18.0, cw, 24.0, 5.0);
        cairo_set_source_rgb(cr,
                             occupied ? (P->is_light ? 0.88 : 0.30) : (P->is_light ? 0.85 : 0.13),
                             occupied ? (P->is_light ? 0.74 : 0.23) : (P->is_light ? 0.89 : 0.16),
                             occupied ? (P->is_light ? 0.48 : 0.12) : (P->is_light ? 0.93 : 0.22));
        cairo_fill(cr);
        draw_rounded_rect(cr, scx - cw / 2.0 - 5.0, scy + 4.0, cw + 10.0, 11.0, 4.0);
        cairo_set_source_rgb(cr,
                             occupied ? (P->is_light ? 0.82 : 0.38) : (P->is_light ? 0.78 : 0.16),
                             occupied ? (P->is_light ? 0.66 : 0.28) : (P->is_light ? 0.83 : 0.20),
                             occupied ? (P->is_light ? 0.36 : 0.15) : (P->is_light ? 0.89 : 0.27));
        cairo_fill(cr);

        if (occupied) {
            cairo_arc(cr, scx, scy - 4.0, 16.0, 0, 2 * M_PI);
            cairo_set_source_rgb(cr, P->am_r, P->am_g, P->am_b);
            cairo_fill(cr);
            char mb[12];
            snprintf(mb, sizeof(mb), "M%d", cid);
            draw_text_center(cr, mb, scx, scy - 4.0, 11.5, 1, 1.0, 1.0, 1.0);

            char cn[28];
            snprintf(cn, sizeof(cn), "Müşteri #%d", cid);
            draw_text_center(cr, cn, scx, cr_box.y + cr_box.h - 36.0, 12.5, 1, P->text_r, P->text_g, P->text_b);

            if (fifo_pos > 0) {
                char fb[24];
                snprintf(fb, sizeof(fb), "FIFO Sıra: %d", fifo_pos);
                draw_text_center(cr, fb, scx, cr_box.y + cr_box.h - 17.0, 10.5, 1, P->am_r, P->am_g, P->am_b);
            }
        } else {
            draw_text_center(cr, "Boş Koltuk", scx, cr_box.y + cr_box.h - 22.0, 11.0, 0, P->muted_r, P->muted_g, P->muted_b);
        }
    }
}

static void draw_customer_grid(cairo_t *cr,
                               const UiLayout *L,
                               const BarberShopSnapshot *snap,
                               const ThemePalette *P) {
    Rect gp = L->grid_panel;
    draw_elevated_card(cr, gp, 10.0, P);

    double hdr_h = 36.0;
    draw_text_left(cr,
                   "MÜŞTERİ THREAD DURUMLARI (8 THREAD)",
                   gp.x + 18.0,
                   gp.y + 23.0,
                   11.0,
                   1,
                   P->subtext_r,
                   P->subtext_g,
                   P->subtext_b);

    char sub_hdr[64];
    snprintf(sub_hdr,
             sizeof(sub_hdr),
             "Süre: %.2f sn   |   %s",
             snap->elapsed_sec,
             snap->simulation_running ? "Çalışıyor" : (snap->simulation_finished ? "Tamamlandı" : "Hazır"));
    draw_text_right(cr, sub_hdr, gp.x + gp.w - 18.0, gp.y + 23.0, 10.5, 1, P->subtext_r, P->subtext_g, P->subtext_b);

    cairo_set_source_rgb(cr, P->divider_r, P->divider_g, P->divider_b);
    cairo_set_line_width(cr, 1.0);
    cairo_move_to(cr, gp.x + 14.0, gp.y + hdr_h);
    cairo_line_to(cr, gp.x + gp.w - 14.0, gp.y + hdr_h);
    cairo_stroke(cr);

    double pad_in = 14.0;
    double cgap = 12.0;
    double rgap = 12.0;
    double gx = gp.x + pad_in;
    double gy = gp.y + hdr_h + 12.0;
    double gw = gp.w - 2.0 * pad_in;
    double gh = gp.h - hdr_h - 24.0;
    double cw = (gw - 3.0 * cgap) / 4.0;
    double ch = (gh - rgap) / 2.0;

    for (int i = 0; i < NUM_CUSTOMERS; ++i) {
        int col = i % 4;
        int row = i / 4;
        Rect card = {gx + col * (cw + cgap), gy + row * (ch + rgap), cw, ch};
        CustomerState st = snap->customer_states[i];

        double sr = P->muted_r, sg = P->muted_g, sb = P->muted_b;
        double fill_r = P->inner_r, fill_g = P->inner_g, fill_b = P->inner_b;
        double br_r = P->border_r, br_g = P->border_g, br_b = P->border_b;
        char st_label[28];
        snprintf(st_label, sizeof(st_label), "BEKLENİYOR");
        double progress_frac = 0.0;

        if (st == CUST_WAITING) {
            sr = P->am_r; sg = P->am_g; sb = P->am_b;
            snprintf(st_label, sizeof(st_label), "KOLTUK #%d", snap->customer_seat[i]);
            progress_frac = 0.55;
            if (P->is_light) {
                fill_r = 1.000; fill_g = 0.984; fill_b = 0.922;
                br_r = 0.950; br_g = 0.800; br_b = 0.480;
            } else {
                fill_r = 0.115; fill_g = 0.108; fill_b = 0.082;
            }
        } else if (st == CUST_GETTING_HAIRCUT) {
            sr = P->em_r; sg = P->em_g; sb = P->em_b;
            snprintf(st_label, sizeof(st_label), "TIRAŞTA %%%d", snap->haircut_progress);
            progress_frac = 0.25 + 0.75 * ((double)snap->haircut_progress / 100.0);
            if (P->is_light) {
                fill_r = 0.925; fill_g = 0.992; fill_b = 0.961;
                br_r = 0.420; br_g = 0.840; br_b = 0.670;
            } else {
                fill_r = 0.068; fill_g = 0.125; fill_b = 0.105;
            }
        } else if (st == CUST_SERVED) {
            sr = P->em_r; sg = P->em_g; sb = P->em_b;
            snprintf(st_label, sizeof(st_label), "TIRAŞ OLDU");
            progress_frac = 1.0;
            if (P->is_light) {
                fill_r = 0.961; fill_g = 0.996; fill_b = 0.980;
                br_r = 0.680; br_g = 0.900; br_b = 0.800;
            } else {
                fill_r = 0.066; fill_g = 0.108; fill_b = 0.098;
            }
        } else if (st == CUST_LEFT_FULL) {
            sr = P->rs_r; sg = P->rs_g; sb = P->rs_b;
            snprintf(st_label, sizeof(st_label), "AYRILDI");
            progress_frac = 1.0;
            if (P->is_light) {
                fill_r = 1.000; fill_g = 0.945; fill_b = 0.953;
                br_r = 0.950; br_g = 0.670; br_b = 0.720;
            } else {
                fill_r = 0.130; fill_g = 0.078; fill_b = 0.092;
            }
        }

        draw_elevated_card_tinted(cr, card, 8.0, P, fill_r, fill_g, fill_b, br_r, br_g, br_b);

        /* Kart içi: sadece numara rozeti + Müşteri #X + durum göstergesi + alt ilerleme çubuğu */
        double cy = card.y + (card.h - 10.0) * 0.5;

        cairo_arc(cr, card.x + 22.0, cy, 11.5, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, sr, sg, sb, P->is_light ? 0.14 : 0.22);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, sr, sg, sb);
        cairo_set_line_width(cr, 1.3);
        cairo_stroke(cr);

        char nbuf[8];
        snprintf(nbuf, sizeof(nbuf), "%d", i + 1);
        draw_text_center(cr, nbuf, card.x + 22.0, cy, 10.5, 1, P->text_r, P->text_g, P->text_b);

        char tbuf[24];
        snprintf(tbuf, sizeof(tbuf), "Müşteri #%d", i + 1);
        draw_text_left(cr, tbuf, card.x + 40.0, cy + 4.5, 13.0, 1, P->text_r, P->text_g, P->text_b);

        draw_status_dot_label_right(cr, st_label, card.x + card.w - 14.0, cy + 4.0, 10.0, sr, sg, sb);

        /* Alt ince durum şeridi */
        double track_x = card.x + 12.0;
        double track_w = card.w - 24.0;
        double track_y = card.y + card.h - 9.0;
        draw_rounded_rect(cr, track_x, track_y, track_w, 3.0, 1.5);
        cairo_set_source_rgb(cr, P->divider_r, P->divider_g, P->divider_b);
        cairo_fill(cr);
        if (progress_frac > 0.0) {
            draw_rounded_rect(cr, track_x, track_y, track_w * progress_frac, 3.0, 1.5);
            cairo_set_source_rgb(cr, sr, sg, sb);
            cairo_fill(cr);
        }
    }
}

static void draw_telemetry_strip(cairo_t *cr,
                                 const UiLayout *L,
                                 const BarberShopSnapshot *snap,
                                 const ThemePalette *P) {
    Rect tp = L->telemetry_panel;
    draw_elevated_card(cr, tp, 10.0, P);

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
        {"SHOP_MUTEX", mtx_val, owner_str, P->text_r, P->text_g, P->text_b, 17.0},
        {"SEM_CUSTOMERS", sem_val, sem_sub, P->sk_r, P->sk_g, P->sk_b, 19.0},
        {"FIFO KUYRUK", fifo_val, fifo_sub, P->am_r, P->am_g, P->am_b, 15.0},
        {"GELEN MÜŞTERİ", arr_val, "8 Thread Toplamı", P->sk_r, P->sk_g, P->sk_b, 21.0},
        {"TIRAŞ OLAN", srv_val, "Tamamlanan Hizmet", P->em_r, P->em_g, P->em_b, 21.0},
        {"DOLU - AYRILAN", left_val, "Kapasite Aşımı (3/3)", P->rs_r, P->rs_g, P->rs_b, 21.0},
    };

    for (int i = 0; i < 6; ++i) {
        double x = tp.x + i * col_w;
        if (i > 0) {
            cairo_set_source_rgb(cr, P->divider_r, P->divider_g, P->divider_b);
            cairo_set_line_width(cr, 1.0);
            cairo_move_to(cr, x, tp.y + 14.0);
            cairo_line_to(cr, x, tp.y + tp.h - 14.0);
            cairo_stroke(cr);
        }
        double cx = x + col_w / 2.0;
        draw_text_center(cr, cols[i].hdr, cx, cy - 23.0, 9.8, 1, P->muted_r, P->muted_g, P->muted_b);
        draw_text_center(cr, cols[i].val, cx, cy + 2.0, cols[i].val_size, 1, cols[i].vr, cols[i].vg, cols[i].vb);
        draw_text_center(cr, cols[i].sub, cx, cy + 25.0, 10.0, 0, P->subtext_r, P->subtext_g, P->subtext_b);
    }
}

/* Metni piksel genişliğine göre kelime kelime sarar */
static int wrap_text_lines(cairo_t *cr,
                           const char *msg,
                           double max_w,
                           char lines[4][MAX_LOG_MSG]) {
    cairo_select_font_face(cr, "DejaVu Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 11.0);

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

static void event_accent_rgb(EventType type, const ThemePalette *P, double *r, double *g, double *b) {
    switch (type) {
        case EVT_BARBER_SLEEP:
            *r = P->sk_r; *g = P->sk_g; *b = P->sk_b;
            break;
        case EVT_BARBER_WAKE:
        case EVT_CUSTOMER_SIT:
            *r = P->am_r; *g = P->am_g; *b = P->am_b;
            break;
        case EVT_HAIRCUT_START:
        case EVT_HAIRCUT_DONE:
            *r = P->em_r; *g = P->em_g; *b = P->em_b;
            break;
        case EVT_CUSTOMER_LEFT_FULL:
            *r = P->rs_r; *g = P->rs_g; *b = P->rs_b;
            break;
        case EVT_SHOP_CLOSED:
        case EVT_INFO:
        default:
            *r = P->muted_r; *g = P->muted_g; *b = P->muted_b;
            break;
    }
}

static void draw_event_log_panel(cairo_t *cr,
                                 const UiLayout *L,
                                 UiState *ui,
                                 const BarberShopSnapshot *snap,
                                 const ThemePalette *P) {
    Rect lp = L->log_panel;
    draw_elevated_card(cr, lp, 10.0, P);

    draw_text_left(cr, "ZAMAN DAMGALI OLAY GÜNLÜĞÜ", lp.x + 16.0, lp.y + 24.0, 11.0, 1, P->subtext_r, P->subtext_g, P->subtext_b);
    char cnt_buf[32];
    snprintf(cnt_buf, sizeof(cnt_buf), "%d olay", snap->event_count);
    draw_text_right(cr, cnt_buf, lp.x + lp.w - 16.0, lp.y + 24.0, 10.5, 1, P->muted_r, P->muted_g, P->muted_b);

    cairo_set_source_rgb(cr, P->divider_r, P->divider_g, P->divider_b);
    cairo_set_line_width(cr, 1.0);
    cairo_move_to(cr, lp.x + 12.0, lp.y + 38.0);
    cairo_line_to(cr, lp.x + lp.w - 12.0, lp.y + 38.0);
    cairo_stroke(cr);

    Rect vp = L->log_viewport;
    if (snap->event_count == 0) {
        draw_text_left(cr, "Simülasyonu başlatmak için üstteki", vp.x + 4.0, vp.y + 24.0, 11.5, 0, P->subtext_r, P->subtext_g, P->subtext_b);
        draw_text_left(cr, "'Simülasyonu Başlat' düğmesine tıklayın.", vp.x + 4.0, vp.y + 42.0, 11.5, 0, P->subtext_r, P->subtext_g, P->subtext_b);
        if (ui) ui->log_max_scroll = 0.0;
        return;
    }

    double msg_w = vp.w - 72.0;
    double total_h = 0.0;
    LogScratch *local_scratch = NULL;
    LogScratch *scratch = (ui && ui->log_scratch) ? ui->log_scratch : NULL;
    if (!scratch) {
        local_scratch = (LogScratch *)calloc(1, sizeof(LogScratch));
        scratch = local_scratch;
    }
    if (!scratch) {
        return;
    }

    const double row_gap = 6.0;
    for (int i = 0; i < snap->event_count; ++i) {
        int lc = wrap_text_lines(cr, snap->events[i].message, msg_w, scratch->row_lines[i]);
        scratch->row_line_counts[i] = lc;
        scratch->row_heights[i] = 10.0 + lc * 15.0 + 8.0;
        total_h += scratch->row_heights[i] + row_gap;
    }

    double max_scroll = total_h > vp.h ? (total_h - vp.h) : 0.0;
    double scroll_off = 0.0;
    if (ui) {
        ui->log_max_scroll = max_scroll;
        if (ui->log_scroll_offset > max_scroll) ui->log_scroll_offset = max_scroll;
        if (ui->log_scroll_offset < 0.0) ui->log_scroll_offset = 0.0;
        scroll_off = ui->log_scroll_offset;
    }

    double y_start = vp.y;
    if (total_h > vp.h) {
        y_start = vp.y - max_scroll + scroll_off;
    }

    cairo_save(cr);
    cairo_rectangle(cr, vp.x - 2.0, vp.y, vp.w + 4.0, vp.h);
    cairo_clip(cr);

    double cur_y = y_start;
    for (int i = 0; i < snap->event_count; ++i) {
        double rh = scratch->row_heights[i];
        if (cur_y + rh >= vp.y - 4.0 && cur_y <= vp.y + vp.h + 4.0) {
            double ar, ag, ab;
            event_accent_rgb(snap->events[i].type, P, &ar, &ag, &ab);

            /* Hafif gölgelendirilmiş günlük satırı */
            draw_rounded_rect(cr, vp.x, cur_y, vp.w, rh, 6.0);
            cairo_set_source_rgb(cr, P->inner_r, P->inner_g, P->inner_b);
            cairo_fill_preserve(cr);
            cairo_set_source_rgb(cr, P->divider_r, P->divider_g, P->divider_b);
            cairo_set_line_width(cr, 1.0);
            cairo_stroke(cr);

            /* Sol semantik çizgi */
            draw_rounded_rect(cr, vp.x + 5.0, cur_y + 6.0, 3.0, rh - 12.0, 1.5);
            cairo_set_source_rgb(cr, ar, ag, ab);
            cairo_fill(cr);

            char tbuf[16];
            snprintf(tbuf, sizeof(tbuf), "%05.2fs", snap->events[i].timestamp_sec);
            draw_text_left(cr, tbuf, vp.x + 14.0, cur_y + 18.0, 10.2, 1, P->muted_r, P->muted_g, P->muted_b);

            for (int l = 0; l < scratch->row_line_counts[i]; ++l) {
                draw_text_left(cr,
                               scratch->row_lines[i][l],
                               vp.x + 62.0,
                               cur_y + 18.0 + l * 15.0,
                               11.0,
                               0,
                               P->text_r,
                               P->text_g,
                               P->text_b);
            }
        }
        cur_y += rh + row_gap;
    }

    cairo_restore(cr);
    free(local_scratch);
}

static void render_with_state(cairo_t *cr,
                              int width,
                              int height,
                              UiState *ui,
                              const BarberShopSnapshot *snap) {
    if (!cr || !snap || width < 640 || height < 480) {
        return;
    }

    ThemePalette P = get_palette(ui ? ui->light_theme : true);
    UiLayout L;
    compute_layout(width, height, &L);

    cairo_set_source_rgb(cr, P.bg_r, P.bg_g, P.bg_b);
    cairo_rectangle(cr, 0, 0, (double)width, (double)height);
    cairo_fill(cr);

    draw_top_command_bar(cr, &L, ui, snap, &P);
    draw_shop_floor(cr, &L, snap, &P);
    draw_customer_grid(cr, &L, snap, &P);
    draw_telemetry_strip(cr, &L, snap, &P);
    draw_event_log_panel(cr, &L, ui, snap, &P);
}

void gui_render_scene(cairo_t *cr, int width, int height, const BarberShopSnapshot *snap) {
    UiState default_ui = {
        true,
        snap ? snap->scenario : SCENARIO_BALANCED_DEMO,
        (snap && snap->haircut_duration_ms > 0) ? snap->haircut_duration_ms : 1000,
        (snap && snap->arrival_base_ms > 0) ? snap->arrival_base_ms : 300,
        HIT_NONE,
        0.0,
        0.0,
        NULL};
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
            if (!running) start_sim(app);
            break;
        case HIT_RESET:
            reset_sim(app);
            break;
        case HIT_THEME_TOGGLE:
            app->ui.light_theme = !app->ui.light_theme;
            gtk_widget_queue_draw(widget);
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
            bool clickable = (hit >= HIT_START && hit <= HIT_THEME_TOGGLE);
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

    if (snap.simulation_running || app->prev_running || snap.event_count != app->prev_event_count) {
        if (snap.event_count > app->prev_event_count) {
            app->prev_event_count = snap.event_count;
            app->ui.log_scroll_offset = 0.0;
        }
        app->prev_running = snap.simulation_running;
        gtk_widget_queue_draw(app->drawing_area);
    }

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
    const char *css = "window { background-color: #eef2f7; }\n";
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
    app.ui.light_theme = true;
    app.ui.selected_scenario = shop->scenario;
    app.ui.haircut_ms = shop->haircut_duration_ms;
    app.ui.arrival_ms = shop->arrival_base_ms;
    app.ui.hovered = HIT_NONE;
    app.ui.log_scratch = (LogScratch *)calloc(1, sizeof(LogScratch));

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

    free(app.ui.log_scratch);
    app.ui.log_scratch = NULL;
    return 0;
}
