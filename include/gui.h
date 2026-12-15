#ifndef GUI_H
#define GUI_H

#include "barber_shop.h"
#include "gtk_compat.h"

typedef struct {
    int auto_close_ms;
    const char *auto_screenshot_path;
} GuiOptions;

/* Cairo 2D sahneyi verilen tuvale çizer */
void gui_render_scene(cairo_t *cr, int width, int height, const BarberShopSnapshot *snap);

/* Anlık sahneyi yüksek çözünürlüklü PNG dosyasına aktarır */
int gui_export_snapshot_png(const BarberShopSnapshot *snap, const char *filepath);

/* GTK3 masaüstü penceresini başlatır */
int gui_run(int *argc, char ***argv, BarberShop *shop, const GuiOptions *opts);

#endif /* GUI_H */
