#ifndef GUI_H
#define GUI_H

#include "barber_shop.h"
#include "gtk_compat.h"

typedef struct {
    int auto_close_ms;
    const char *auto_screenshot_path;
} GuiOptions;

/* Tam pencere Cairo 2D arayüzünü verilen tuvale çizer (çalıştırılabilir kontroller dahil) */
void gui_render_scene(cairo_t *cr, int width, int height, const BarberShopSnapshot *snap);

/* Anlık tam arayüzü 16:9 yüksek çözünürlüklü PNG dosyasına aktarır */
int gui_export_snapshot_png(const BarberShopSnapshot *snap, const char *filepath);

/* GTK3 masaüstü penceresini başlatır */
int gui_run(int *argc, char ***argv, BarberShop *shop, const GuiOptions *opts);

#endif /* GUI_H */
