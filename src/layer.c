#include "layer.h"
#include "utils.h"
#include "config.h"

LayerManager g_layer_mgr = {0};

static gboolean on_draw(GtkWidget *widget, cairo_t *cr, gpointer user_data) {
    LayerWindow *lwin = (LayerWindow*)user_data;
    if (!lwin || !lwin->season_inst) return FALSE;

    if (!g_layer_mgr.enabled) {
        cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
        cairo_paint(cr);
        return FALSE;
    }

    lwin->season_inst->ops->render(lwin->season_inst, cr);
    return FALSE;
}

static gboolean on_frame_tick(GtkWidget *widget, GdkFrameClock *frame_clock, gpointer user_data) {
    LayerWindow *lwin = (LayerWindow*)user_data;
    if (!lwin || !lwin->season_inst || !g_layer_mgr.enabled) return G_SOURCE_CONTINUE;

    double now = utils_get_time_seconds();
    if (lwin->last_time <= 0.0) {
        lwin->last_time = now;
    }
    double dt = now - lwin->last_time;
    double min_interval = 1.0 / (double)(g_config.target_fps > 0 ? g_config.target_fps : 40);
    if (dt < min_interval) {
        return G_SOURCE_CONTINUE;
    }
    lwin->last_time = now;

    lwin->season_inst->ops->update(lwin->season_inst, dt, &g_config);
    gtk_widget_queue_draw(widget);

    return G_SOURCE_CONTINUE;
}

static void on_size_allocate(GtkWidget *widget, GtkAllocation *alloc, gpointer user_data) {
    LayerWindow *lwin = (LayerWindow*)user_data;
    if (!lwin) return;

    int w = alloc->width;
    int h = alloc->height;
    if (w <= 0 || h <= 0) return;

    lwin->width = w;
    lwin->height = h;

    // Detect bar for this monitor
    int bar_y = h - 63;
    int bar_h = 63;
    utils_detect_bar(lwin->monitor_name, h, &bar_y, &bar_h);
    lwin->bar_y = bar_y;
    lwin->bar_h = bar_h;

    const SeasonOps *ops = season_get_ops(g_config.season);
    if (!lwin->season_inst) {
        lwin->season_inst = ops->create(w, h, bar_y, bar_h);
        SSWI_LOG("Created %s season on monitor %s (%dx%d, bar_y=%d)", ops->name, lwin->monitor_name, w, h, bar_y);
    } else {
        lwin->season_inst->ops->resize(lwin->season_inst, w, h, bar_y, bar_h);
    }

    utils_make_window_click_through(lwin->window);
}

static void on_window_realize(GtkWidget *widget, gpointer user_data) {
    utils_make_window_click_through(widget);
}

static LayerWindow* create_layer_window(GdkMonitor *monitor) {
    LayerWindow *lwin = (LayerWindow*)g_malloc0(sizeof(LayerWindow));
    lwin->monitor = monitor;

    const char *model = gdk_monitor_get_model(monitor);
    if (model) {
        g_strlcpy(lwin->monitor_name, model, sizeof(lwin->monitor_name));
    } else {
        g_snprintf(lwin->monitor_name, sizeof(lwin->monitor_name), "mon-%p", (void*)monitor);
    }

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    lwin->window = win;

    gtk_layer_init_for_window(GTK_WINDOW(win));
    gtk_layer_set_monitor(GTK_WINDOW(win), monitor);
    gtk_layer_set_layer(GTK_WINDOW(win), GTK_LAYER_SHELL_LAYER_OVERLAY);
    gtk_layer_set_exclusive_zone(GTK_WINDOW(win), -1);
    gtk_layer_set_keyboard_mode(GTK_WINDOW(win), GTK_LAYER_SHELL_KEYBOARD_MODE_NONE);

    gtk_layer_set_anchor(GTK_WINDOW(win), GTK_LAYER_SHELL_EDGE_TOP, TRUE);
    gtk_layer_set_anchor(GTK_WINDOW(win), GTK_LAYER_SHELL_EDGE_BOTTOM, TRUE);
    gtk_layer_set_anchor(GTK_WINDOW(win), GTK_LAYER_SHELL_EDGE_LEFT, TRUE);
    gtk_layer_set_anchor(GTK_WINDOW(win), GTK_LAYER_SHELL_EDGE_RIGHT, TRUE);

    GdkScreen *screen = gtk_window_get_screen(GTK_WINDOW(win));
    GdkVisual *visual = gdk_screen_get_rgba_visual(screen);
    if (visual) {
        gtk_widget_set_visual(win, visual);
    }
    gtk_widget_set_app_paintable(win, TRUE);

    GtkWidget *darea = gtk_drawing_area_new();
    lwin->darea = darea;
    gtk_container_add(GTK_CONTAINER(win), darea);

    g_signal_connect(G_OBJECT(darea), "draw", G_CALLBACK(on_draw), lwin);
    g_signal_connect(G_OBJECT(darea), "size-allocate", G_CALLBACK(on_size_allocate), lwin);
    g_signal_connect(G_OBJECT(win), "realize", G_CALLBACK(on_window_realize), lwin);

    gtk_widget_show_all(win);
    utils_make_window_click_through(win);

    if (g_layer_mgr.enabled) {
        lwin->last_time = utils_get_time_seconds();
        lwin->tick_id = gtk_widget_add_tick_callback(darea, on_frame_tick, lwin, NULL);
    }

    return lwin;
}

static void on_monitor_added(GdkDisplay *display, GdkMonitor *monitor, gpointer user_data) {
    SSWI_LOG("Monitor connected, creating overlay surface...");
    LayerWindow *lwin = create_layer_window(monitor);
    g_layer_mgr.windows = g_list_append(g_layer_mgr.windows, lwin);
}

static void on_monitor_removed(GdkDisplay *display, GdkMonitor *monitor, gpointer user_data) {
    SSWI_LOG("Monitor disconnected, removing overlay surface...");
    GList *iter = g_layer_mgr.windows;
    while (iter) {
        LayerWindow *lwin = (LayerWindow*)iter->data;
        if (lwin->monitor == monitor) {
            if (lwin->tick_id) {
                gtk_widget_remove_tick_callback(lwin->darea, lwin->tick_id);
            }
            if (lwin->season_inst) {
                lwin->season_inst->ops->destroy(lwin->season_inst);
            }
            gtk_widget_destroy(lwin->window);
            g_layer_mgr.windows = g_list_remove_link(g_layer_mgr.windows, iter);
            g_list_free_1(iter);
            g_free(lwin);
            break;
        }
        iter = iter->next;
    }
}

void layer_manager_init(void) {
    g_layer_mgr.enabled = g_config.enabled;

    GdkDisplay *display = gdk_display_get_default();
    if (!display) {
        SSWI_ERROR("Failed to get default GdkDisplay!");
        return;
    }

    g_signal_connect(G_OBJECT(display), "monitor-added", G_CALLBACK(on_monitor_added), NULL);
    g_signal_connect(G_OBJECT(display), "monitor-removed", G_CALLBACK(on_monitor_removed), NULL);

    int n_monitors = gdk_display_get_n_monitors(display);
    SSWI_LOG("Initializing layer surfaces for %d monitor(s)...", n_monitors);
    for (int i = 0; i < n_monitors; i++) {
        GdkMonitor *mon = gdk_display_get_monitor(display, i);
        LayerWindow *lwin = create_layer_window(mon);
        g_layer_mgr.windows = g_list_append(g_layer_mgr.windows, lwin);
    }
}

void layer_manager_set_enabled(bool enabled) {
    g_layer_mgr.enabled = enabled;
    g_config.enabled = enabled;

    for (GList *l = g_layer_mgr.windows; l != NULL; l = l->next) {
        LayerWindow *lwin = (LayerWindow*)l->data;
        if (enabled) {
            if (!lwin->tick_id && lwin->darea) {
                lwin->last_time = utils_get_time_seconds();
                lwin->tick_id = gtk_widget_add_tick_callback(lwin->darea, on_frame_tick, lwin, NULL);
            }
        } else {
            if (lwin->tick_id && lwin->darea) {
                gtk_widget_remove_tick_callback(lwin->darea, lwin->tick_id);
                lwin->tick_id = 0;
            }
            // Repaint once to clear transparent surface
            gtk_widget_queue_draw(lwin->darea);
        }
    }
    SSWI_LOG("Snowfall %s (CPU tick %s)", enabled ? "ENABLED" : "PAUSED", enabled ? "active" : "sleeping (0.0% CPU)");
}

void layer_manager_trigger_action(const char *action) {
    if (!action) return;
    SSWI_LOG("Broadcasting action: '%s'", action);
    for (GList *l = g_layer_mgr.windows; l != NULL; l = l->next) {
        LayerWindow *lwin = (LayerWindow*)l->data;
        if (lwin && lwin->season_inst && lwin->season_inst->ops->action) {
            lwin->season_inst->ops->action(lwin->season_inst, action);
        }
    }
}

void layer_manager_destroy(void) {
    GList *iter = g_layer_mgr.windows;
    while (iter) {
        LayerWindow *lwin = (LayerWindow*)iter->data;
        if (lwin->tick_id) {
            gtk_widget_remove_tick_callback(lwin->darea, lwin->tick_id);
            lwin->tick_id = 0;
        }
        if (lwin->season_inst) {
            lwin->season_inst->ops->destroy(lwin->season_inst);
        }
        gtk_widget_destroy(lwin->window);
        g_free(lwin);
        iter = iter->next;
    }
    g_list_free(g_layer_mgr.windows);
    g_layer_mgr.windows = NULL;
}
