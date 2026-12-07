#include "layer.h"
#include "tray.h"
#include "utils.h"
#include "config.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <fcntl.h>
#include <errno.h>

LayerManager g_layer_mgr = {0};
static int s_hypr_socket_fd = -1;
static guint s_hypr_watch_id = 0;
static guint s_fs_timer_id = 0;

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
        lwin->fps_timer = now;
        lwin->frame_count = 0;
    }
    double dt = now - lwin->last_time;
    if (dt <= 0.0) return G_SOURCE_CONTINUE;

    // Frame rate determination:
    // If g_config.target_fps <= 0: follow this monitor's native refresh rate (e.g. 100Hz on mon1, 60Hz on mon0)
    // If g_config.target_fps > 0: clamp all monitors to the specified target FPS (e.g. 30, 40, 60)
    int target_hz = g_config.target_fps;
    if (target_hz <= 0) {
        target_hz = lwin->refresh_rate > 0 ? lwin->refresh_rate : 60;
    }

    // Safety guard interval: 88% of target frame period to filter out duplicate/spurious ticks
    // while never skipping a legitimate vblank tick due to microsecond clock jitter
    double min_interval = (1.0 / (double)target_hz) * 0.88;
    if (dt < min_interval) {
        return G_SOURCE_CONTINUE;
    }
    lwin->last_time = now;

    // Track actual FPS per monitor for diagnostics
    lwin->frame_count++;
    if (now - lwin->fps_timer >= 2.0) {
        lwin->measured_fps = (double)lwin->frame_count / (now - lwin->fps_timer);
        lwin->frame_count = 0;
        lwin->fps_timer = now;
    }

    // Protect physics simulation from huge delta jumps (e.g. after sleep or heavy stall)
    double sim_dt = dt > 0.08 ? 0.08 : dt;

    lwin->season_inst->ops->update(lwin->season_inst, sim_dt, &g_config);
    if (fabsf(lwin->bar_y - lwin->season_inst->bar_y) > 0.8f) {
        lwin->bar_y = lwin->season_inst->bar_y;
        layer_window_update_input_region(lwin);
    }
    gtk_widget_queue_draw(widget);

    return G_SOURCE_CONTINUE;
}

float layer_calculate_target_bar_y(int height, int bar_h, bool is_fullscreen) {
    if (is_fullscreen || bar_h <= 0) {
        // Lift baseline slightly above the bottom display bezel so mounds/beds/shadows remain visible
        float target = (float)height - 6.0f;
        if (target < 0.0f) target = 0.0f;
        return target;
    }
    float target = (float)(height - bar_h + g_config.panel_offset_y);
    if (target > (float)height - 6.0f) target = (float)height - 6.0f;
    return target;
}

void layer_window_update_input_region(LayerWindow *lwin) {
    if (!lwin || !lwin->window) return;
    if (!gtk_widget_get_realized(lwin->window)) return;

    if (!g_layer_mgr.enabled) {
        cairo_region_t *empty = cairo_region_create();
        gtk_widget_input_shape_combine_region(lwin->window, empty);
        cairo_region_destroy(empty);
        return;
    }

    float current_bar_y = lwin->season_inst ? lwin->season_inst->bar_y : lwin->bar_y;
    int strip_y = (int)(current_bar_y - 36.0f);
    int strip_h = 42;
    if (strip_y < 0) {
        strip_h += strip_y;
        strip_y = 0;
    }
    if (strip_y + strip_h > lwin->height) {
        strip_h = lwin->height - strip_y;
    }

    if (strip_h > 0 && lwin->width > 0) {
        cairo_rectangle_int_t rect = {
            .x = 0,
            .y = strip_y,
            .width = lwin->width,
            .height = strip_h
        };
        cairo_region_t *reg = cairo_region_create_rectangle(&rect);
        gtk_widget_input_shape_combine_region(lwin->window, reg);
        cairo_region_destroy(reg);
    } else {
        cairo_region_t *empty = cairo_region_create();
        gtk_widget_input_shape_combine_region(lwin->window, empty);
        cairo_region_destroy(empty);
    }
}

static gboolean on_button_press(GtkWidget *widget, GdkEventButton *event, gpointer user_data) {
    LayerWindow *lwin = (LayerWindow*)user_data;
    if (!lwin || !lwin->season_inst || !g_layer_mgr.enabled) return FALSE;

    if (event->button == GDK_BUTTON_PRIMARY) {
        if (lwin->season_inst->ops->on_pointer_press) {
            lwin->season_inst->ops->on_pointer_press(lwin->season_inst,
                (float)event->x, (float)event->y, event->button, utils_get_time_seconds());
        }
        return TRUE;
    }
    return FALSE;
}

static gboolean on_button_release(GtkWidget *widget, GdkEventButton *event, gpointer user_data) {
    LayerWindow *lwin = (LayerWindow*)user_data;
    if (!lwin || !lwin->season_inst || !g_layer_mgr.enabled) return FALSE;

    if (event->button == GDK_BUTTON_PRIMARY) {
        if (lwin->season_inst->ops->on_pointer_release) {
            lwin->season_inst->ops->on_pointer_release(lwin->season_inst,
                (float)event->x, (float)event->y, event->button, utils_get_time_seconds(), &g_config);
        }
        return TRUE;
    }
    return FALSE;
}

static gboolean on_motion_notify(GtkWidget *widget, GdkEventMotion *event, gpointer user_data) {
    LayerWindow *lwin = (LayerWindow*)user_data;
    if (!lwin || !lwin->season_inst || !g_layer_mgr.enabled) return FALSE;

    if (lwin->season_inst->ops->on_pointer_motion) {
        lwin->season_inst->ops->on_pointer_motion(lwin->season_inst,
            (float)event->x, (float)event->y, utils_get_time_seconds());
    }
    return TRUE;
}

static void on_size_allocate(GtkWidget *widget, GtkAllocation *alloc, gpointer user_data) {
    LayerWindow *lwin = (LayerWindow*)user_data;
    if (!lwin) return;

    int w = alloc->width;
    int h = alloc->height;
    if (w <= 0 || h <= 0) return;

    GdkRectangle geom = {0};
    if (lwin->monitor) {
        gdk_monitor_get_geometry(lwin->monitor, &geom);
    }

    // Ignore transient pre-configure GTK sizes (e.g. default 200x200) before Wayland compositor configures the layer surface
    if (geom.width >= 400 && geom.height >= 300 && (w < geom.width / 2 || h < geom.height / 2)) {
        return;
    }

    int old_w = lwin->width;
    int old_h = lwin->height;
    lwin->width = w;
    lwin->height = h;

    // Detect bar for this monitor
    int bar_y = h - 40;
    int bar_h = 40;
    utils_detect_bar(lwin->monitor_model, h, &bar_y, &bar_h);
    lwin->bar_y = (float)bar_y;
    lwin->bar_h = bar_h;

    float target_y = layer_calculate_target_bar_y(h, bar_h, lwin->is_fullscreen);

    if (lwin->monitor) {
        int rate_mhz = gdk_monitor_get_refresh_rate(lwin->monitor);
        if (rate_mhz > 0) {
            lwin->refresh_rate = (rate_mhz + 500) / 1000;
        }
    }

    const SeasonOps *ops = season_get_ops(g_config.season);
    bool dramatic_resize = lwin->season_inst && old_w > 0 && old_h > 0 &&
                           (w > old_w * 2 || h > old_h * 2);

    if (!lwin->season_inst || dramatic_resize) {
        if (lwin->season_inst) {
            lwin->season_inst->ops->destroy(lwin->season_inst);
            lwin->season_inst = NULL;
        }
        lwin->season_inst = ops->create(w, h, target_y, bar_h);
        lwin->season_inst->target_bar_y = target_y;
        lwin->season_inst->is_fullscreen = lwin->is_fullscreen;
        SSWI_LOG("Created %s season on monitor %s (%dx%d @ %dHz, bar_y=%.0f, fs=%d)",
                 ops->name, lwin->monitor_name, w, h, lwin->refresh_rate, target_y, lwin->is_fullscreen);
    } else {
        lwin->season_inst->ops->resize(lwin->season_inst, w, h, target_y, bar_h);
    }

    layer_window_update_input_region(lwin);
}

static void on_window_realize(GtkWidget *widget, gpointer user_data) {
    LayerWindow *lwin = (LayerWindow*)user_data;
    layer_window_update_input_region(lwin);
}

static LayerWindow* create_layer_window(GdkMonitor *monitor) {
    LayerWindow *lwin = (LayerWindow*)g_malloc0(sizeof(LayerWindow));
    lwin->monitor = monitor;

    int rate_mhz = gdk_monitor_get_refresh_rate(monitor);
    lwin->refresh_rate = rate_mhz > 0 ? (rate_mhz + 500) / 1000 : 60;

    const char *model = gdk_monitor_get_model(monitor);
    if (model) {
        g_strlcpy(lwin->monitor_model, model, sizeof(lwin->monitor_model));
        g_strlcpy(lwin->monitor_name, model, sizeof(lwin->monitor_name));
    } else {
        g_snprintf(lwin->monitor_name, sizeof(lwin->monitor_name), "mon-%p", (void*)monitor);
    }

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    lwin->window = win;

    GdkRectangle mon_geom = {0};
    gdk_monitor_get_geometry(monitor, &mon_geom);
    if (mon_geom.width > 0 && mon_geom.height > 0) {
        gtk_window_set_default_size(GTK_WINDOW(win), mon_geom.width, mon_geom.height);
    }

    gtk_layer_init_for_window(GTK_WINDOW(win));
    gtk_layer_set_namespace(GTK_WINDOW(win), "sswi-overlay");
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

    gtk_widget_add_events(win,
        GDK_BUTTON_PRESS_MASK |
        GDK_BUTTON_RELEASE_MASK |
        GDK_POINTER_MOTION_MASK);

    GtkWidget *darea = gtk_drawing_area_new();
    lwin->darea = darea;
    gtk_container_add(GTK_CONTAINER(win), darea);

    g_signal_connect(G_OBJECT(darea), "draw", G_CALLBACK(on_draw), lwin);
    g_signal_connect(G_OBJECT(darea), "size-allocate", G_CALLBACK(on_size_allocate), lwin);
    g_signal_connect(G_OBJECT(win), "realize", G_CALLBACK(on_window_realize), lwin);
    g_signal_connect(G_OBJECT(win), "button-press-event", G_CALLBACK(on_button_press), lwin);
    g_signal_connect(G_OBJECT(win), "button-release-event", G_CALLBACK(on_button_release), lwin);
    g_signal_connect(G_OBJECT(win), "motion-notify-event", G_CALLBACK(on_motion_notify), lwin);

    gtk_widget_show_all(win);
    layer_window_update_input_region(lwin);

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
    tray_rebuild_menu();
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
    tray_rebuild_menu();
}

void layer_manager_update_fullscreen(void) {
    MonStatus mons[16];
    int n_mons = utils_get_monitors_fullscreen(mons, 16);
    if (n_mons <= 0) return;

    for (GList *l = g_layer_mgr.windows; l != NULL; l = l->next) {
        LayerWindow *lwin = (LayerWindow*)l->data;
        if (!lwin) continue;

        bool fs = false;
        for (int i = 0; i < n_mons; i++) {
            if ((lwin->monitor_model[0] && strcmp(mons[i].model, lwin->monitor_model) == 0) ||
                (lwin->monitor_name[0] && strcmp(mons[i].name, lwin->monitor_name) == 0)) {
                fs = mons[i].is_fullscreen;
                break;
            }
        }

        if (fs != lwin->is_fullscreen) {
            lwin->is_fullscreen = fs;
            if (lwin->season_inst && lwin->height > 300) {
                lwin->season_inst->is_fullscreen = fs;
                float target = layer_calculate_target_bar_y(lwin->height, lwin->bar_h, fs);
                lwin->season_inst->target_bar_y = target;
                SSWI_LOG("Monitor '%s' (%s) fullscreen -> %s (bar_y target: %.1f)",
                         lwin->monitor_name, lwin->monitor_model, fs ? "ON" : "OFF", target);
            }
        } else if (lwin->season_inst && lwin->height > 300) {
            lwin->season_inst->is_fullscreen = fs;
            lwin->season_inst->target_bar_y = layer_calculate_target_bar_y(lwin->height, lwin->bar_h, fs);
        }
    }
}

static gboolean on_hypr_socket_event(GIOChannel *source, GIOCondition condition, gpointer user_data) {
    if (condition & (G_IO_HUP | G_IO_ERR)) return G_SOURCE_REMOVE;

    char buf[1024];
    int fd = g_io_channel_unix_get_fd(source);
    while (read(fd, buf, sizeof(buf)) > 0) {}

    layer_manager_update_fullscreen();
    return G_SOURCE_CONTINUE;
}

static gboolean on_fs_heartbeat(gpointer user_data) {
    layer_manager_update_fullscreen();
    return G_SOURCE_CONTINUE;
}

static void setup_hyprland_socket(void) {
    const char *runtime_dir = g_get_user_runtime_dir();
    const char *his = g_getenv("HYPRLAND_INSTANCE_SIGNATURE");
    if (!his || !runtime_dir) return;

    char sock_path[512];
    g_snprintf(sock_path, sizeof(sock_path), "%s/hypr/%s/.socket2.sock", runtime_dir, his);

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return;

    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    g_strlcpy(addr.sun_path, sock_path, sizeof(addr.sun_path));

    if (connect(fd, (struct sockaddr*)&addr, sizeof(addr)) == 0) {
        GIOChannel *channel = g_io_channel_unix_new(fd);
        s_hypr_watch_id = g_io_add_watch(channel, G_IO_IN | G_IO_HUP | G_IO_ERR, on_hypr_socket_event, NULL);
        g_io_channel_unref(channel);
        s_hypr_socket_fd = fd;
        SSWI_LOG("Connected to Hyprland socket2 for instant fullscreen events");
    } else {
        close(fd);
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

    setup_hyprland_socket();
    layer_manager_update_fullscreen();
    s_fs_timer_id = g_timeout_add(600, on_fs_heartbeat, NULL);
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
        layer_window_update_input_region(lwin);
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

void layer_manager_set_season(const char *name) {
    if (!name || strlen(name) == 0) return;
    strncpy(g_config.season, name, sizeof(g_config.season) - 1);
    g_config.season[sizeof(g_config.season) - 1] = '\0';
    config_save(&g_config);

    const SeasonOps *ops = season_get_ops(name);
    for (GList *l = g_layer_mgr.windows; l != NULL; l = l->next) {
        LayerWindow *lwin = (LayerWindow*)l->data;
        if (!lwin) continue;
        if (lwin->season_inst) {
            lwin->season_inst->ops->destroy(lwin->season_inst);
            lwin->season_inst = NULL;
        }
        int w = lwin->width;
        int h = lwin->height;
        if (w <= 0 || h <= 0) {
            continue;
        }
        int bar_h = lwin->bar_h;
        if (g_config.panel_height >= 0) {
            bar_h = g_config.panel_height;
            lwin->bar_h = bar_h;
        } else {
            int detected_y = 0, detected_h = 0;
            utils_detect_bar(lwin->monitor_model, h, &detected_y, &detected_h);
            bar_h = detected_h;
            lwin->bar_h = bar_h;
        }
        float target_y = layer_calculate_target_bar_y(h, bar_h, lwin->is_fullscreen);

        lwin->season_inst = ops->create(w, h, target_y, bar_h);
        lwin->season_inst->target_bar_y = target_y;
        lwin->season_inst->is_fullscreen = lwin->is_fullscreen;
        layer_window_update_input_region(lwin);
        gtk_widget_queue_draw(lwin->darea);
    }
    tray_rebuild_menu();
    SSWI_LOG("Switched season to '%s'", name);
}

void layer_manager_apply_panel_height(int panel_h) {
    g_config.panel_height = panel_h;
    config_save(&g_config);
    SSWI_LOG("Panel height set to: %d px", panel_h);

    for (GList *l = g_layer_mgr.windows; l != NULL; l = l->next) {
        LayerWindow *lwin = (LayerWindow*)l->data;
        if (!lwin) continue;
        int bar_y = 0, bar_h = 0;
        if (panel_h >= 0) {
            bar_h = panel_h;
            bar_y = (bar_h > 0) ? (lwin->height - bar_h) : (lwin->height - 6);
        } else {
            utils_detect_bar(lwin->monitor_model, lwin->height, &bar_y, &bar_h);
        }
        lwin->bar_y = (float)bar_y;
        lwin->bar_h = bar_h;

        float target = layer_calculate_target_bar_y(lwin->height, bar_h, lwin->is_fullscreen);
        if (lwin->season_inst) {
            lwin->season_inst->target_bar_y = target;
            lwin->season_inst->ops->resize(lwin->season_inst, lwin->width, lwin->height, target, bar_h);
        }
        layer_window_update_input_region(lwin);
    }
}

void layer_manager_destroy(void) {
    if (s_fs_timer_id) {
        g_source_remove(s_fs_timer_id);
        s_fs_timer_id = 0;
    }
    if (s_hypr_watch_id) {
        g_source_remove(s_hypr_watch_id);
        s_hypr_watch_id = 0;
    }
    if (s_hypr_socket_fd >= 0) {
        close(s_hypr_socket_fd);
        s_hypr_socket_fd = -1;
    }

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
