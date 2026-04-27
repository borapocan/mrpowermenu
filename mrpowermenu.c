/* mrpowermenu.c — Power menu for mrdwm
 *
 * Compile:
 *   gcc -o mrpowermenu mrpowermenu.c \
 *       $(pkg-config --cflags --libs gtk4) -lX11 -lm \
 *       -Wno-deprecated-declarations
 *
 * Install:
 *   sudo cp mrpowermenu /usr/bin/
 */

#include <gdk/x11/gdkx.h>
#include <gtk/gtk.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── Config ─────────────────────────────────────────────────────────── */

#define BTN_SIZE   110
#define BTN_GAP     12
#define PAD         16
#define ACT_BTN_H   44

#define WIN_W  (4 * BTN_SIZE + 3 * BTN_GAP + 2 * PAD)   /* 508 */
#define WIN_H  (BTN_SIZE + 3 * PAD + 40)    /* +40 for close topbar */

#define LOCK_CMD   "mrlogin --lock"
#define LOGOUT_CMD "touch /tmp/.mrrobot-logout && pkill -TERM mrdwm"

/* ── CSS ─────────────────────────────────────────────────────────────── */

#define CSS \
"window, window > * { background: transparent; }" \
/* title bar */ \
/* main card below title */ \
".pm-close-btn {" \
"  background: rgba(255,255,255,0.07);" \
"  border-radius: 8px;" \
"  border: 1px solid rgba(255,255,255,0.07);" \
"  color: rgba(255,255,255,0.55);" \
"  font-size: 14px;" \
"  min-width: 28px;" \
"  min-height: 28px;" \
"  padding: 0;" \
"}" \
".pm-close-btn:hover {" \
"  background: rgba(220,50,50,0.30);" \
"  border-color: rgba(220,50,50,0.44);" \
"  color: #ff6b6b;" \
"}" \
".pm-topbar {" \
"  padding: 6px 8px 4px 8px;" \
"}" \
".pm-body {" \
"  background: rgba(20,20,26,0.97);" \
"  border-radius: 0;" \
"}" \
/* tiles */ \
".pm-btn {" \
"  background: rgba(255,255,255,0.07);" \
"  border-radius: 16px;" \
"  border: 1px solid rgba(255,255,255,0.07);" \
"  min-width: 110px; min-height: 110px;" \
"  padding: 0;" \
"}" \
".pm-btn:hover { background:rgba(255,255,255,0.13); border-color:rgba(255,255,255,0.14); }" \
".pm-btn:active { background:rgba(255,255,255,0.20); }" \
".pm-btn-shutdown { background:rgba(200,40,40,0.18); border-color:rgba(200,40,40,0.30); }" \
".pm-btn-shutdown:hover { background:rgba(220,50,50,0.32); border-color:rgba(220,50,50,0.44); }" \
".pm-btn-reboot  { background:rgba(210,100,20,0.15); border-color:rgba(210,100,20,0.26); }" \
".pm-btn-reboot:hover  { background:rgba(220,110,20,0.28); border-color:rgba(220,110,20,0.40); }" \
".pm-btn-lock    { background:rgba(70,90,220,0.15);  border-color:rgba(70,90,220,0.26); }" \
".pm-btn-lock:hover    { background:rgba(80,100,240,0.28); border-color:rgba(80,100,240,0.40); }" \
".pm-tile-icon { font-size:36px; color:rgba(255,255,255,0.85); }" \
".pm-btn-shutdown .pm-tile-icon { color:#ff6b6b; }" \
".pm-btn-reboot   .pm-tile-icon { color:#ffa94d; }" \
".pm-btn-lock     .pm-tile-icon { color:#748ffc; }" \
".pm-tile-label { font-size:12px; color:rgba(255,255,255,0.50); margin-top:6px; }" \
/* confirm */ \
".pm-confirm-icon  { font-size:40px; color:#ffffff; }" \
".pm-confirm-title { font-size:15px; font-weight:600; color:#ffffff; margin-top:5px; }" \
".pm-confirm-sub   { font-size:11px; color:rgba(255,255,255,0.38); margin-top:2px; }" \
/* action buttons */ \
".pm-action-btn {" \
"  border-radius: 13px;" \
"  border: 1px solid rgba(255,255,255,0.07);" \
"  min-height: 44px;" \
"  padding: 0;" \
"  font-size: 13px;" \
"  font-weight: 600;" \
"  color: #ffffff;" \
"}" \
".pm-action-btn:active { opacity:0.80; }" \
".pm-action-back     { background:rgba(255,255,255,0.07); border-color:rgba(255,255,255,0.07); }" \
".pm-action-back:hover { background:rgba(255,255,255,0.13); }" \
".pm-action-shutdown { background:rgba(200,40,40,0.18); border-color:rgba(200,40,40,0.30); }" \
".pm-action-shutdown:hover { background:rgba(220,50,50,0.32); border-color:rgba(220,50,50,0.44); }" \
".pm-action-reboot   { background:rgba(210,100,20,0.15); border-color:rgba(210,100,20,0.26); }" \
".pm-action-reboot:hover   { background:rgba(220,110,20,0.28); border-color:rgba(220,110,20,0.40); }" \
".pm-action-lock     { background:rgba(70,90,220,0.15); border-color:rgba(70,90,220,0.26); }" \
".pm-action-lock:hover     { background:rgba(80,100,240,0.28); border-color:rgba(80,100,240,0.40); }" \
".pm-action-logout   { background:rgba(255,255,255,0.07); border-color:rgba(255,255,255,0.07); }" \
".pm-action-logout:hover   { background:rgba(255,255,255,0.13); }" \
".pm-action-icon { font-size:17px; color:rgba(255,255,255,0.85); margin-right:6px; }" \
".pm-action-shutdown .pm-action-icon { color:#ff6b6b; }" \
".pm-action-reboot   .pm-action-icon { color:#ffa94d; }" \
".pm-action-lock     .pm-action-icon { color:#748ffc; }"

/* ── State ───────────────────────────────────────────────────────────── */

typedef enum { PWR_LOCK, PWR_LOGOUT, PWR_REBOOT, PWR_SHUTDOWN } PowerAction;

static GtkApplication *app_ref        = NULL;
static GtkWidget      *window         = NULL;
static GtkWidget      *stack          = NULL;
static GtkWidget      *conf_icon_lbl  = NULL;
static GtkWidget      *conf_title_lbl = NULL;
static GtkWidget      *conf_sub_lbl   = NULL;
static GtkWidget      *conf_go_btn    = NULL;
static GtkWidget      *conf_go_icon   = NULL;
static GtkWidget      *conf_go_lbl    = NULL;
static PowerAction     pending        = PWR_SHUTDOWN;
static int mon_x = 0, mon_y = 0, mon_w = 0, mon_h = 0;

/* ── Helpers ─────────────────────────────────────────────────────────── */

static void shell_bg(const char *cmd) {
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s &", cmd);
    system(buf);
}

static void detect_cursor_monitor(void) {
    Display *d = XOpenDisplay(NULL);
    if (!d) return;
    int screen = DefaultScreen(d);
    mon_w = DisplayWidth(d, screen);
    mon_h = DisplayHeight(d, screen);
    Window root_ret, child_ret;
    int root_x, root_y, win_x, win_y;
    unsigned int mask;
    XQueryPointer(d, RootWindow(d, screen),
                  &root_ret, &child_ret,
                  &root_x, &root_y, &win_x, &win_y, &mask);
    XCloseDisplay(d);
    GdkDisplay *gdk_dpy = gdk_display_get_default();
    if (!gdk_dpy) return;
    GListModel *monitors = gdk_display_get_monitors(gdk_dpy);
    guint n = g_list_model_get_n_items(monitors);
    for (guint i = 0; i < n; i++) {
        GdkMonitor *mon = GDK_MONITOR(g_list_model_get_item(monitors, i));
        GdkRectangle g;
        gdk_monitor_get_geometry(mon, &g);
        g_object_unref(mon);
        if (root_x >= g.x && root_x < g.x + g.width &&
            root_y >= g.y && root_y < g.y + g.height) {
            mon_x = g.x; mon_y = g.y;
            mon_w = g.width; mon_h = g.height;
            return;
        }
    }
}

static void do_center(void) {
    GdkSurface *surf = gtk_native_get_surface(GTK_NATIVE(window));
    Window xwin = gdk_x11_surface_get_xid(GDK_X11_SURFACE(surf));
    Display *d = XOpenDisplay(NULL);
    if (!d) return;
    XMoveWindow(d, xwin,
                mon_x + (mon_w - WIN_W) / 2,
                mon_y + (mon_h - WIN_H) / 2);
    XRaiseWindow(d, xwin);
    XFlush(d);
    XCloseDisplay(d);
}

/* Set ARGB visual so compositor makes corners transparent */
static void make_window_transparent(void) {
    GdkSurface *surf = gtk_native_get_surface(GTK_NATIVE(window));
    Window xwin = gdk_x11_surface_get_xid(GDK_X11_SURFACE(surf));
    Display *xdpy = gdk_x11_display_get_xdisplay(
        GDK_X11_DISPLAY(gdk_display_get_default()));

    /* Override-redirect: remove window manager control */
    XSetWindowAttributes wa;
    wa.override_redirect = True;
    /* Set background to None so X server doesn't paint it */
    wa.background_pixmap = None;
    XChangeWindowAttributes(xdpy, xwin,
        CWOverrideRedirect | CWBackPixmap, &wa);

    /* Move to center */
    XMoveResizeWindow(xdpy, xwin,
        mon_x + (mon_w - WIN_W) / 2,
        mon_y + (mon_h - WIN_H) / 2,
        WIN_W, WIN_H);
    XRaiseWindow(xdpy, xwin);
    XFlush(xdpy);
}

static gboolean reposition(gpointer data) {
    do_center();
    return G_SOURCE_REMOVE;
}

/* ── Actions ─────────────────────────────────────────────────────────── */

static void quit_app(void) {
    gtk_widget_set_visible(window, FALSE);
    g_application_quit(G_APPLICATION(app_ref));
}

static void execute_action(void) {
    switch (pending) {
    case PWR_LOCK:     shell_bg(LOCK_CMD);             break;
    case PWR_LOGOUT:   shell_bg(LOGOUT_CMD);           break;
    case PWR_REBOOT:   shell_bg("systemctl reboot");   break;
    case PWR_SHUTDOWN: shell_bg("systemctl poweroff"); break;
    }
    quit_app();
}

static void go_back(void) {
    gtk_stack_set_visible_child_name(GTK_STACK(stack), "menu");
}

/* ── Confirm config ──────────────────────────────────────────────────── */

typedef struct {
    const char *icon;
    const char *title;
    const char *sub;
    const char *go_cls;
    const char *go_label;
} ConfCfg;

static const ConfCfg conf_cfg[] = {
    [PWR_LOCK]     = { "󰌾", "Lock screen?",  "Your session will be locked.",
                       "pm-action-lock",     "Lock"      },
    [PWR_LOGOUT]   = { "󰍃", "Log out?",      "Your session will close.",
                       "pm-action-logout",   "Log out"   },
    [PWR_REBOOT]   = { "󰑐", "Restart?",      "The system will restart.",
                       "pm-action-reboot",   "Restart"   },
    [PWR_SHUTDOWN] = { "󰐥", "Shut down?",    "The system will power off.",
                       "pm-action-shutdown", "Shut down" },
};

static void show_confirm(PowerAction action) {
    pending = action;
    const ConfCfg *c = &conf_cfg[action];
    gtk_label_set_text(GTK_LABEL(conf_icon_lbl),  c->icon);
    gtk_label_set_text(GTK_LABEL(conf_title_lbl), c->title);
    gtk_label_set_text(GTK_LABEL(conf_sub_lbl),   c->sub);
    const char *all[] = {
        "pm-action-lock","pm-action-logout",
        "pm-action-reboot","pm-action-shutdown", NULL };
    for (int i = 0; all[i]; i++)
        gtk_widget_remove_css_class(conf_go_btn, all[i]);
    gtk_widget_add_css_class(conf_go_btn, c->go_cls);
    gtk_label_set_text(GTK_LABEL(conf_go_icon), c->icon);
    gtk_label_set_text(GTK_LABEL(conf_go_lbl),  c->go_label);
    gtk_stack_set_visible_child_name(GTK_STACK(stack), "confirm");
}

/* ── Callbacks ───────────────────────────────────────────────────────── */

static void on_tile(GtkButton *b, gpointer data) { show_confirm(GPOINTER_TO_INT(data)); }
static void on_back(GtkButton *b, gpointer d)    { go_back(); }
static void on_go  (GtkButton *b, gpointer d)    { execute_action(); }
static void on_focus_leave(GtkEventController *c, gpointer d) { quit_app(); }

static gboolean on_key(GtkEventControllerKey *c, guint keyval,
                        guint code, GdkModifierType mods, gpointer d) {
    if (keyval == GDK_KEY_Escape) {
        const char *cur = gtk_stack_get_visible_child_name(GTK_STACK(stack));
        if (cur && strcmp(cur, "confirm") == 0) go_back();
        else quit_app();
        return TRUE;
    }
    return FALSE;
}

/* ── Widget builders ─────────────────────────────────────────────────── */

static GtkWidget *make_action_btn(const char *icon_str, const char *label_str,
                                   const char *cls, GCallback cb,
                                   GtkWidget **icon_out, GtkWidget **lbl_out) {
    GtkWidget *btn = gtk_button_new();
    gtk_widget_add_css_class(btn, "pm-action-btn");
    gtk_widget_add_css_class(btn, cls);
    gtk_widget_set_hexpand(btn, TRUE);
    gtk_widget_set_size_request(btn, -1, ACT_BTN_H);

    GtkWidget *inner = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_halign(inner, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(inner, GTK_ALIGN_CENTER);

    GtkWidget *ico = gtk_label_new(icon_str);
    gtk_widget_add_css_class(ico, "pm-action-icon");
    gtk_box_append(GTK_BOX(inner), ico);
    if (icon_out) *icon_out = ico;

    GtkWidget *lbl = gtk_label_new(label_str);
    gtk_box_append(GTK_BOX(inner), lbl);
    if (lbl_out) *lbl_out = lbl;

    gtk_button_set_child(GTK_BUTTON(btn), inner);
    g_signal_connect(btn, "clicked", cb, NULL);
    return btn;
}

static GtkWidget *make_tile(const char *icon, const char *label,
                             const char *cls, PowerAction action) {
    GtkWidget *btn = gtk_button_new();
    gtk_widget_add_css_class(btn, "pm-btn");
    if (cls) gtk_widget_add_css_class(btn, cls);
    gtk_widget_set_size_request(btn, BTN_SIZE, BTN_SIZE);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);

    GtkWidget *ico = gtk_label_new(icon);
    gtk_widget_add_css_class(ico, "pm-tile-icon");
    gtk_box_append(GTK_BOX(box), ico);

    GtkWidget *lbl = gtk_label_new(label);
    gtk_widget_add_css_class(lbl, "pm-tile-label");
    gtk_box_append(GTK_BOX(box), lbl);

    gtk_button_set_child(GTK_BUTTON(btn), box);
    g_signal_connect(btn, "clicked", G_CALLBACK(on_tile), GINT_TO_POINTER(action));
    return btn;
}

/* ── Build UI ────────────────────────────────────────────────────────── */

static void build_ui(GtkApplication *app) {
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_string(css, CSS);
    gtk_style_context_add_provider_for_display(
        gdk_display_get_default(),
        GTK_STYLE_PROVIDER(css),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    window = gtk_application_window_new(app);
    gtk_window_set_decorated(GTK_WINDOW(window), FALSE);
    gtk_window_set_title(GTK_WINDOW(window), "mrpowermenu");
    gtk_window_set_resizable(GTK_WINDOW(window), FALSE);
    gtk_widget_set_size_request(window, WIN_W, WIN_H);

    GtkEventController *fc = gtk_event_controller_focus_new();
    g_signal_connect(fc, "leave", G_CALLBACK(on_focus_leave), NULL);
    gtk_widget_add_controller(window, fc);

    GtkEventControllerKey *kc = GTK_EVENT_CONTROLLER_KEY(
        gtk_event_controller_key_new());
    g_signal_connect(kc, "key-pressed", G_CALLBACK(on_key), NULL);
    gtk_widget_add_controller(window, GTK_EVENT_CONTROLLER(kc));

    /* Root vbox */
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_overflow(root, GTK_OVERFLOW_HIDDEN);
    gtk_window_set_child(GTK_WINDOW(window), root);


    /* ── Body ── */
    GtkWidget *body = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_add_css_class(body, "pm-body");
    gtk_widget_set_hexpand(body, TRUE);
    gtk_widget_set_vexpand(body, TRUE);
    gtk_box_append(GTK_BOX(root), body);

    stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(stack),
        GTK_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT);
    gtk_stack_set_transition_duration(GTK_STACK(stack), 160);
    gtk_widget_set_hexpand(stack, TRUE);
    gtk_widget_set_vexpand(stack, TRUE);
    gtk_box_append(GTK_BOX(body), stack);

    /* ════ PAGE 1: menu ════ */
    GtkWidget *menu_page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_hexpand(menu_page, TRUE);
    gtk_widget_set_vexpand(menu_page, TRUE);

    /* top bar: close button aligned right */
    GtkWidget *topbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_add_css_class(topbar, "pm-topbar");
    GtkWidget *spacer = gtk_label_new("");
    gtk_widget_set_hexpand(spacer, TRUE);
    gtk_box_append(GTK_BOX(topbar), spacer);
    GtkWidget *close_btn = gtk_button_new_with_label("✕");
    gtk_widget_add_css_class(close_btn, "pm-close-btn");
    g_signal_connect_swapped(close_btn, "clicked", G_CALLBACK(quit_app), NULL);
    gtk_box_append(GTK_BOX(topbar), close_btn);
    gtk_box_append(GTK_BOX(menu_page), topbar);

    GtkWidget *tile_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, BTN_GAP);
    gtk_widget_set_halign(tile_row, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(tile_row, GTK_ALIGN_CENTER);
    gtk_widget_set_hexpand(tile_row, TRUE);
    gtk_widget_set_vexpand(tile_row, TRUE);
    gtk_box_append(GTK_BOX(menu_page), tile_row);

    gtk_box_append(GTK_BOX(tile_row), make_tile("󰌾", "Lock",     "pm-btn-lock",    PWR_LOCK));
    gtk_box_append(GTK_BOX(tile_row), make_tile("󰍃", "Log out",  NULL,             PWR_LOGOUT));
    gtk_box_append(GTK_BOX(tile_row), make_tile("󰑐", "Restart",  "pm-btn-reboot",  PWR_REBOOT));
    gtk_box_append(GTK_BOX(tile_row), make_tile("󰐥", "Shut down","pm-btn-shutdown", PWR_SHUTDOWN));

    gtk_stack_add_named(GTK_STACK(stack), menu_page, "menu");

    /* ════ PAGE 2: confirm ════ */
    GtkWidget *conf_page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_hexpand(conf_page, TRUE);
    gtk_widget_set_vexpand(conf_page, TRUE);
    gtk_widget_set_valign(conf_page, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_start(conf_page, PAD);
    gtk_widget_set_margin_end(conf_page, PAD);
    gtk_widget_set_margin_top(conf_page, PAD);
    gtk_widget_set_margin_bottom(conf_page, PAD);

    GtkWidget *text_col = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_widget_set_halign(text_col, GTK_ALIGN_CENTER);

    conf_icon_lbl = gtk_label_new("󰐥");
    gtk_widget_add_css_class(conf_icon_lbl, "pm-confirm-icon");
    gtk_widget_set_halign(conf_icon_lbl, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(text_col), conf_icon_lbl);

    conf_title_lbl = gtk_label_new("Shut down?");
    gtk_widget_add_css_class(conf_title_lbl, "pm-confirm-title");
    gtk_widget_set_halign(conf_title_lbl, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(text_col), conf_title_lbl);

    conf_sub_lbl = gtk_label_new("The system will power off.");
    gtk_widget_add_css_class(conf_sub_lbl, "pm-confirm-sub");
    gtk_widget_set_halign(conf_sub_lbl, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(text_col), conf_sub_lbl);

    gtk_box_append(GTK_BOX(conf_page), text_col);

    GtkWidget *btn_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, BTN_GAP);
    gtk_widget_set_hexpand(btn_row, TRUE);

    GtkWidget *back_btn = make_action_btn("󰁍", "Back",
        "pm-action-back", G_CALLBACK(on_back), NULL, NULL);
    gtk_box_append(GTK_BOX(btn_row), back_btn);

    conf_go_btn = make_action_btn("󰐥", "Shut down",
        "pm-action-shutdown", G_CALLBACK(on_go),
        &conf_go_icon, &conf_go_lbl);
    gtk_box_append(GTK_BOX(btn_row), conf_go_btn);

    gtk_box_append(GTK_BOX(conf_page), btn_row);
    gtk_stack_add_named(GTK_STACK(stack), conf_page, "confirm");

    gtk_stack_set_visible_child_name(GTK_STACK(stack), "menu");
}

/* ── Activate ────────────────────────────────────────────────────────── */

static void activate(GtkApplication *app, gpointer data) {
    app_ref = app;
    build_ui(app);
    detect_cursor_monitor();
    gtk_widget_realize(window);
    make_window_transparent();
    gtk_widget_set_visible(window, TRUE);
    gtk_window_present(GTK_WINDOW(window));
    g_idle_add(reposition, NULL);
}

/* ── Main ────────────────────────────────────────────────────────────── */

int main(int argc, char *argv[]) {
    GtkApplication *app = gtk_application_new(
        "com.mrrobot.mrpowermenu",
        G_APPLICATION_NON_UNIQUE);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
