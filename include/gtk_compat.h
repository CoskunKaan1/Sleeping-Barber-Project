#ifndef GTK_COMPAT_H
#define GTK_COMPAT_H

#if defined(__has_include)
#if __has_include(<gtk/gtk.h>) && __has_include(<cairo.h>)
#define HAVE_SYSTEM_GTK_HEADERS 1
#endif
#endif

#ifdef HAVE_SYSTEM_GTK_HEADERS
#include <cairo.h>
#include <gtk/gtk.h>
#else

#include <stddef.h>
#include <sys/types.h>

/* GLib / GObject temel türleri */
typedef int gint;
typedef unsigned int guint;
typedef long glong;
typedef unsigned long gulong;
typedef char gchar;
typedef double gdouble;
typedef int gboolean;
typedef void *gpointer;
typedef ssize_t gssize;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

typedef void (*GCallback)(void);
typedef gboolean (*GSourceFunc)(gpointer user_data);
typedef void (*GClosureNotify)(gpointer data, void *closure);

typedef struct _GError GError;
typedef struct _GdkScreen GdkScreen;
typedef struct _GdkDisplay GdkDisplay;
typedef struct _GdkWindow GdkWindow;
typedef struct _GdkCursor GdkCursor;
typedef union _GdkEvent GdkEvent;
typedef struct _GtkWidget GtkWidget;
typedef struct _GtkWindow GtkWindow;
typedef struct _GtkContainer GtkContainer;
typedef struct _GtkCssProvider GtkCssProvider;
typedef struct _GtkStyleProvider GtkStyleProvider;

typedef enum {
    GDK_POINTER_MOTION_MASK = 1 << 2,
    GDK_BUTTON_PRESS_MASK   = 1 << 8,
    GDK_BUTTON_RELEASE_MASK = 1 << 9,
    GDK_LEAVE_NOTIFY_MASK   = 1 << 13,
    GDK_SCROLL_MASK         = 1 << 21,
    GDK_SMOOTH_SCROLL_MASK  = 1 << 23
} GdkEventMask;

typedef enum {
    GDK_SCROLL_UP     = 0,
    GDK_SCROLL_DOWN   = 1,
    GDK_SCROLL_LEFT   = 2,
    GDK_SCROLL_RIGHT  = 3,
    GDK_SCROLL_SMOOTH = 4
} GdkScrollDirection;

/* Cairo türleri ve sabitleri */
typedef struct _cairo cairo_t;
typedef struct _cairo_surface cairo_surface_t;

typedef enum {
    CAIRO_FORMAT_INVALID = -1,
    CAIRO_FORMAT_ARGB32 = 0,
    CAIRO_FORMAT_RGB24 = 1
} cairo_format_t;

typedef enum {
    CAIRO_FONT_SLANT_NORMAL = 0,
    CAIRO_FONT_SLANT_ITALIC = 1,
    CAIRO_FONT_SLANT_OBLIQUE = 2
} cairo_font_slant_t;

typedef enum {
    CAIRO_FONT_WEIGHT_NORMAL = 0,
    CAIRO_FONT_WEIGHT_BOLD = 1
} cairo_font_weight_t;

typedef enum {
    CAIRO_STATUS_SUCCESS = 0
} cairo_status_t;

typedef struct {
    double x_bearing;
    double y_bearing;
    double width;
    double height;
    double x_advance;
    double y_advance;
} cairo_text_extents_t;

/* GTK sabitleri */
typedef enum {
    GTK_WINDOW_TOPLEVEL = 0,
    GTK_WINDOW_POPUP = 1
} GtkWindowType;

typedef enum {
    GTK_WIN_POS_NONE = 0,
    GTK_WIN_POS_CENTER = 1
} GtkWindowPosition;

typedef enum {
    G_CONNECT_DEFAULT = 0
} GConnectFlags;

#define GTK_STYLE_PROVIDER_PRIORITY_APPLICATION 600

/* Tür dönüştürme makroları */
#define GTK_WIDGET(w) ((GtkWidget *)(w))
#define GTK_WINDOW(w) ((GtkWindow *)(w))
#define GTK_CONTAINER(w) ((GtkContainer *)(w))
#define GTK_STYLE_PROVIDER(p) ((GtkStyleProvider *)(p))
#define G_CALLBACK(f) ((GCallback)(f))

/* GLib / GObject fonksiyonları */
gulong g_signal_connect_data(gpointer instance,
                             const gchar *detailed_signal,
                             GCallback c_handler,
                             gpointer data,
                             GClosureNotify destroy_data,
                             GConnectFlags connect_flags);

#define g_signal_connect(instance, detailed_signal, c_handler, data) \
    g_signal_connect_data((instance), (detailed_signal), (GCallback)(c_handler), (data), NULL, G_CONNECT_DEFAULT)

guint g_timeout_add(guint interval, GSourceFunc function, gpointer data);
gboolean g_source_remove(guint tag);
void g_object_unref(gpointer object);

/* GDK / CSS fonksiyonları */
GdkScreen *gdk_screen_get_default(void);
GtkCssProvider *gtk_css_provider_new(void);
gboolean gtk_css_provider_load_from_data(GtkCssProvider *css_provider,
                                         const gchar *data,
                                         gssize length,
                                         GError **error);
void gtk_style_context_add_provider_for_screen(GdkScreen *screen,
                                               GtkStyleProvider *provider,
                                               guint priority);

/* GTK yaşam döngüsü, pencere ve tuval olayları */
gboolean gtk_init_check(int *argc, char ***argv);
void gtk_main(void);
void gtk_main_quit(void);

GtkWidget *gtk_window_new(GtkWindowType type);
void gtk_window_set_title(GtkWindow *window, const gchar *title);
void gtk_window_set_default_size(GtkWindow *window, gint width, gint height);
void gtk_window_set_position(GtkWindow *window, GtkWindowPosition position);
void gtk_container_set_border_width(GtkContainer *container, guint border_width);
void gtk_container_add(GtkContainer *container, GtkWidget *widget);

GtkWidget *gtk_drawing_area_new(void);
void gtk_widget_set_size_request(GtkWidget *widget, gint width, gint height);
void gtk_widget_show_all(GtkWidget *widget);
void gtk_widget_queue_draw(GtkWidget *widget);
gint gtk_widget_get_allocated_width(GtkWidget *widget);
gint gtk_widget_get_allocated_height(GtkWidget *widget);
void gtk_widget_add_events(GtkWidget *widget, gint events);
GdkWindow *gtk_widget_get_window(GtkWidget *widget);
GdkDisplay *gdk_window_get_display(GdkWindow *window);
GdkCursor *gdk_cursor_new_from_name(GdkDisplay *display, const gchar *name);
void gdk_window_set_cursor(GdkWindow *window, GdkCursor *cursor);
gboolean gdk_event_get_coords(const GdkEvent *event, gdouble *x_win, gdouble *y_win);
gboolean gdk_event_get_button(const GdkEvent *event, guint *button);
gboolean gdk_event_get_scroll_direction(const GdkEvent *event, GdkScrollDirection *direction);
gboolean gdk_event_get_scroll_deltas(const GdkEvent *event, gdouble *delta_x, gdouble *delta_y);

/* Cairo 2D çizim fonksiyonları */
cairo_surface_t *cairo_image_surface_create(cairo_format_t format, int width, int height);
cairo_status_t cairo_surface_write_to_png(cairo_surface_t *surface, const char *filename);
void cairo_surface_destroy(cairo_surface_t *surface);

cairo_t *cairo_create(cairo_surface_t *target);
void cairo_destroy(cairo_t *cr);
void cairo_save(cairo_t *cr);
void cairo_restore(cairo_t *cr);
void cairo_set_source_rgb(cairo_t *cr, double red, double green, double blue);
void cairo_set_source_rgba(cairo_t *cr, double red, double green, double blue, double alpha);
void cairo_set_line_width(cairo_t *cr, double width);
void cairo_rectangle(cairo_t *cr, double x, double y, double width, double height);
void cairo_move_to(cairo_t *cr, double x, double y);
void cairo_line_to(cairo_t *cr, double x, double y);
void cairo_arc(cairo_t *cr, double xc, double yc, double radius, double angle1, double angle2);
void cairo_new_sub_path(cairo_t *cr);
void cairo_close_path(cairo_t *cr);
void cairo_fill(cairo_t *cr);
void cairo_fill_preserve(cairo_t *cr);
void cairo_stroke(cairo_t *cr);
void cairo_clip(cairo_t *cr);
void cairo_select_font_face(cairo_t *cr,
                            const char *family,
                            cairo_font_slant_t slant,
                            cairo_font_weight_t weight);
void cairo_set_font_size(cairo_t *cr, double size);
void cairo_show_text(cairo_t *cr, const char *utf8);
void cairo_text_extents(cairo_t *cr, const char *utf8, cairo_text_extents_t *extents);

#endif /* HAVE_SYSTEM_GTK_HEADERS */

#endif /* GTK_COMPAT_H */
