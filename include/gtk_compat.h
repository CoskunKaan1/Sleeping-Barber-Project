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
typedef const void *gconstpointer;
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
typedef struct _GtkBox GtkBox;
typedef struct _GtkFrame GtkFrame;
typedef struct _GtkLabel GtkLabel;
typedef struct _GtkButton GtkButton;
typedef struct _GtkComboBox GtkComboBox;
typedef struct _GtkComboBoxText GtkComboBoxText;
typedef struct _GtkSpinButton GtkSpinButton;
typedef struct _GtkScrolledWindow GtkScrolledWindow;
typedef struct _GtkAdjustment GtkAdjustment;
typedef struct _GtkTextView GtkTextView;
typedef struct _GtkTextBuffer GtkTextBuffer;
typedef struct _GtkTextMark GtkTextMark;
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

typedef struct {
    void *dummy[32];
} GtkTextIter;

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
    GTK_ORIENTATION_HORIZONTAL = 0,
    GTK_ORIENTATION_VERTICAL = 1
} GtkOrientation;

typedef enum {
    GTK_POLICY_ALWAYS = 0,
    GTK_POLICY_AUTOMATIC = 1,
    GTK_POLICY_NEVER = 2
} GtkPolicyType;

typedef enum {
    GTK_WRAP_NONE = 0,
    GTK_WRAP_CHAR = 1,
    GTK_WRAP_WORD = 2,
    GTK_WRAP_WORD_CHAR = 3
} GtkWrapMode;

typedef enum {
    G_CONNECT_DEFAULT = 0
} GConnectFlags;

#define GTK_STYLE_PROVIDER_PRIORITY_APPLICATION 600

/* Tür dönüştürme makroları */
#define GTK_WIDGET(w) ((GtkWidget *)(w))
#define GTK_WINDOW(w) ((GtkWindow *)(w))
#define GTK_CONTAINER(w) ((GtkContainer *)(w))
#define GTK_BOX(w) ((GtkBox *)(w))
#define GTK_FRAME(w) ((GtkFrame *)(w))
#define GTK_LABEL(w) ((GtkLabel *)(w))
#define GTK_BUTTON(w) ((GtkButton *)(w))
#define GTK_COMBO_BOX(w) ((GtkComboBox *)(w))
#define GTK_COMBO_BOX_TEXT(w) ((GtkComboBoxText *)(w))
#define GTK_SPIN_BUTTON(w) ((GtkSpinButton *)(w))
#define GTK_SCROLLED_WINDOW(w) ((GtkScrolledWindow *)(w))
#define GTK_TEXT_VIEW(w) ((GtkTextView *)(w))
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

/* GTK yaşam döngüsü ve pencere */
void gtk_init(int *argc, char ***argv);
gboolean gtk_init_check(int *argc, char ***argv);
void gtk_main(void);
void gtk_main_quit(void);

GtkWidget *gtk_window_new(GtkWindowType type);
void gtk_window_set_title(GtkWindow *window, const gchar *title);
void gtk_window_set_default_size(GtkWindow *window, gint width, gint height);
void gtk_window_set_position(GtkWindow *window, GtkWindowPosition position);
void gtk_container_set_border_width(GtkContainer *container, guint border_width);
void gtk_container_add(GtkContainer *container, GtkWidget *widget);

/* Düzen ve widget fonksiyonları */
GtkWidget *gtk_box_new(GtkOrientation orientation, gint spacing);
void gtk_box_pack_start(GtkBox *box, GtkWidget *child, gboolean expand, gboolean fill, guint padding);
GtkWidget *gtk_frame_new(const gchar *label);
void gtk_frame_set_label(GtkFrame *frame, const gchar *label);
GtkWidget *gtk_label_new(const gchar *str);
void gtk_label_set_text(GtkLabel *label, const gchar *str);
void gtk_label_set_markup(GtkLabel *label, const gchar *str);
void gtk_label_set_xalign(GtkLabel *label, float xalign);
GtkWidget *gtk_button_new_with_label(const gchar *label);
void gtk_widget_set_sensitive(GtkWidget *widget, gboolean sensitive);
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

GtkWidget *gtk_drawing_area_new(void);

GtkWidget *gtk_combo_box_text_new(void);
void gtk_combo_box_text_append_text(GtkComboBoxText *combo_box, const gchar *text);
void gtk_combo_box_set_active(GtkComboBox *combo_box, gint index_);
gint gtk_combo_box_get_active(GtkComboBox *combo_box);

GtkWidget *gtk_spin_button_new_with_range(gdouble min, gdouble max, gdouble step);
void gtk_spin_button_set_value(GtkSpinButton *spin_button, gdouble value);
gint gtk_spin_button_get_value_as_int(GtkSpinButton *spin_button);

GtkWidget *gtk_scrolled_window_new(GtkAdjustment *hadjustment, GtkAdjustment *vadjustment);
void gtk_scrolled_window_set_policy(GtkScrolledWindow *scrolled_window,
                                    GtkPolicyType hscrollbar_policy,
                                    GtkPolicyType vscrollbar_policy);
GtkAdjustment *gtk_scrolled_window_get_vadjustment(GtkScrolledWindow *scrolled_window);
gdouble gtk_adjustment_get_upper(GtkAdjustment *adjustment);
gdouble gtk_adjustment_get_page_size(GtkAdjustment *adjustment);
void gtk_adjustment_set_value(GtkAdjustment *adjustment, gdouble value);

GtkWidget *gtk_text_view_new(void);
void gtk_text_view_set_editable(GtkTextView *text_view, gboolean setting);
void gtk_text_view_set_cursor_visible(GtkTextView *text_view, gboolean setting);
void gtk_text_view_set_wrap_mode(GtkTextView *text_view, GtkWrapMode wrap_mode);
GtkTextBuffer *gtk_text_view_get_buffer(GtkTextView *text_view);
void gtk_text_buffer_set_text(GtkTextBuffer *buffer, const gchar *text, gint len);
void gtk_text_buffer_get_end_iter(GtkTextBuffer *buffer, GtkTextIter *iter);
void gtk_text_buffer_insert(GtkTextBuffer *buffer, GtkTextIter *iter, const gchar *text, gint len);
GtkTextMark *gtk_text_buffer_create_mark(GtkTextBuffer *buffer,
                                         const gchar *mark_name,
                                         const GtkTextIter *where,
                                         gboolean left_gravity);
void gtk_text_buffer_move_mark(GtkTextBuffer *buffer,
                               GtkTextMark *mark,
                               const GtkTextIter *where);
void gtk_text_view_scroll_mark_onscreen(GtkTextView *text_view, GtkTextMark *mark);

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
