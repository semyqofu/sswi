#include "ipc.h"
#include "layer.h"
#include "tray.h"
#include "config.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <fcntl.h>
#include <errno.h>

static int s_server_fd = -1;
static char s_socket_path[512] = {0};
static guint s_io_watch_id = 0;

static const char* get_socket_path(void) {
    if (s_socket_path[0] != '\0') return s_socket_path;
    const char *runtime_dir = g_get_user_runtime_dir();
    if (!runtime_dir || runtime_dir[0] == '\0') {
        runtime_dir = g_get_user_cache_dir();
    }
    g_snprintf(s_socket_path, sizeof(s_socket_path), "%s/sswi.sock", runtime_dir);
    return s_socket_path;
}

static float parse_float_safe(const char *str) {
    char buf[64];
    g_strlcpy(buf, str, sizeof(buf));
    for (int i = 0; buf[i]; i++) {
        if (buf[i] == ',') buf[i] = '.';
    }
    return (float)g_ascii_strtod(buf, NULL);
}

static bool parse_bool_toggle(const char *val, bool current) {
    while (*val == ' ') val++;
    if (g_ascii_strcasecmp(val, "toggle") == 0) return !current;
    if (g_ascii_strcasecmp(val, "1") == 0 || g_ascii_strcasecmp(val, "on") == 0 || g_ascii_strcasecmp(val, "true") == 0) return true;
    if (g_ascii_strcasecmp(val, "0") == 0 || g_ascii_strcasecmp(val, "off") == 0 || g_ascii_strcasecmp(val, "false") == 0) return false;
    return current;
}

static void handle_client_command(int client_fd, const char *cmd) {
    char response[384] = "OK\n";
    if (strncmp(cmd, "TRACTOR", 7) == 0 || strncmp(cmd, "SWEEP", 5) == 0 || strncmp(cmd, "GUST", 4) == 0) {
        layer_manager_trigger_action("tractor");
        g_snprintf(response, sizeof(response), "OK: Wind sweep / tractor dispatched across screens\n");
    } else if (strncmp(cmd, "TOGGLE", 6) == 0) {
        bool new_state = !g_config.enabled;
        layer_manager_set_enabled(new_state);
        tray_update_ui();
        config_save(&g_config);
        g_snprintf(response, sizeof(response), "OK: Snowfall %s\n", new_state ? "enabled" : "paused");
    } else if (strncmp(cmd, "ENABLE", 6) == 0) {
        layer_manager_set_enabled(true);
        tray_update_ui();
        config_save(&g_config);
        g_snprintf(response, sizeof(response), "OK: Snowfall enabled\n");
    } else if (strncmp(cmd, "DISABLE", 7) == 0) {
        layer_manager_set_enabled(false);
        tray_update_ui();
        config_save(&g_config);
        g_snprintf(response, sizeof(response), "OK: Snowfall paused (0.0%% CPU)\n");
    } else if (strncmp(cmd, "CLEAR", 5) == 0) {
        layer_manager_trigger_action("clear");
        g_snprintf(response, sizeof(response), "OK: Snow drifts cleared from bar\n");
    } else if (strncmp(cmd, "SNOWMAN", 7) == 0) {
        layer_manager_trigger_action("snowman");
        g_snprintf(response, sizeof(response), "OK: Snowman summoned on the bar\n");
    } else if (strncmp(cmd, "TREE", 4) == 0) {
        layer_manager_trigger_action("tree");
        g_snprintf(response, sizeof(response), "OK: Decorated Christmas tree with gifts planted on the bar\n");
    } else if (strncmp(cmd, "FIREWORK", 8) == 0) {
        layer_manager_trigger_action("firework");
        g_snprintf(response, sizeof(response), "OK: Red-white New Year firework placed on bar (click to launch)\n");
    } else if (strncmp(cmd, "BLOOM", 5) == 0) {
        layer_manager_trigger_action("bloom");
        g_snprintf(response, sizeof(response), "OK: Flowers bloomed along the bar\n");
    } else if (strncmp(cmd, "SWARM", 5) == 0) {
        layer_manager_trigger_action("swarm");
        g_snprintf(response, sizeof(response), "OK: Summer fireflies & butterflies summoned\n");
    } else if (strncmp(cmd, "STATUS", 6) == 0) {
        char season_disp[64];
        if (strcmp(g_config.season, "autumn") == 0) {
            const char *autumn_mode = g_config.autumn_rain
                ? (g_config.autumn_leaves ? "rain+leaves" : "rain-only")
                : "leaves-only";
            g_snprintf(season_disp, sizeof(season_disp), "%s (%s)", g_config.season, autumn_mode);
        } else if (strcmp(g_config.season, "summer") == 0) {
            const char *sm_str = (g_config.summer_mode == 1) ? "meadow"
                               : ((g_config.summer_mode == 2) ? "night" : "balanced");
            g_snprintf(season_disp, sizeof(season_disp), "%s (%s)", g_config.season, sm_str);
        } else {
            g_strlcpy(season_disp, g_config.season, sizeof(season_disp));
        }
        g_snprintf(response, sizeof(response),
            "Season: %s | Enabled: %s | Density: %d (%d flakes) | Wind: %.2f | Bar: %dpx (+%.1fpx) | Fountain: level %d | Accumulation: %s | Bed: %s\n",
            season_disp, g_config.enabled ? "yes" : "no",
            g_config.density, g_config.max_flakes,
            g_config.wind, g_config.panel_height, g_config.panel_offset_y,
            g_config.fountain_height,
            g_config.snow_accumulation ? "on" : "off",
            g_config.foliage_bed ? "on" : "off");
    } else if (strncmp(cmd, "RAIN:", 5) == 0) {
        const char *val = cmd + 5;
        while (*val == ' ') val++;
        if (g_ascii_strcasecmp(val, "only") == 0) {
            g_config.autumn_rain = true;
            g_config.autumn_leaves = false;
        } else if (g_ascii_strcasecmp(val, "both") == 0) {
            g_config.autumn_rain = true;
            g_config.autumn_leaves = true;
        } else if (g_ascii_strcasecmp(val, "toggle") == 0) {
            g_config.autumn_rain = !g_config.autumn_rain;
            if (!g_config.autumn_rain) g_config.autumn_leaves = true;
        } else if (g_ascii_strcasecmp(val, "1") == 0 || g_ascii_strcasecmp(val, "on") == 0 || g_ascii_strcasecmp(val, "true") == 0) {
            g_config.autumn_rain = true;
        } else if (g_ascii_strcasecmp(val, "0") == 0 || g_ascii_strcasecmp(val, "off") == 0 || g_ascii_strcasecmp(val, "false") == 0) {
            g_config.autumn_rain = false;
            g_config.autumn_leaves = true;
        }
        config_save(&g_config);
        tray_rebuild_menu();
        g_snprintf(response, sizeof(response), "OK: Autumn weather -> rain=%s, leaves=%s\n",
                   g_config.autumn_rain ? "on" : "off",
                   g_config.autumn_leaves ? "on" : "off");
    } else if (strncmp(cmd, "SUMMERMODE:", 11) == 0) {
        const char *val = cmd + 11;
        while (*val == ' ') val++;
        if (g_ascii_strcasecmp(val, "meadow") == 0 || strcmp(val, "1") == 0) {
            g_config.summer_mode = 1;
        } else if (g_ascii_strcasecmp(val, "night") == 0 || strcmp(val, "2") == 0) {
            g_config.summer_mode = 2;
        } else {
            g_config.summer_mode = 0;
        }
        config_save(&g_config);
        tray_rebuild_menu();
        g_snprintf(response, sizeof(response), "OK: Summer atmosphere mode -> %d\n", g_config.summer_mode);
    } else if (strncmp(cmd, "BED:", 4) == 0) {
        g_config.foliage_bed = parse_bool_toggle(cmd + 4, g_config.foliage_bed);
        config_save(&g_config);
        tray_rebuild_menu();
        g_snprintf(response, sizeof(response), "OK: Dock foliage bed %s\n", g_config.foliage_bed ? "enabled" : "disabled");
    } else if (strncmp(cmd, "AUTOFW:", 7) == 0) {
        g_config.auto_fireworks = parse_bool_toggle(cmd + 7, g_config.auto_fireworks);
        config_save(&g_config);
        tray_rebuild_menu();
        g_snprintf(response, sizeof(response), "OK: Auto-fireworks %s\n", g_config.auto_fireworks ? "enabled" : "disabled");
    } else if (strncmp(cmd, "AUTOSNOWMEN:", 12) == 0) {
        g_config.auto_snowmen = parse_bool_toggle(cmd + 12, g_config.auto_snowmen);
        config_save(&g_config);
        tray_rebuild_menu();
        g_snprintf(response, sizeof(response), "OK: Auto-snowmen %s\n", g_config.auto_snowmen ? "enabled" : "disabled");
    } else if (strncmp(cmd, "QUIT", 4) == 0) {
        g_snprintf(response, sizeof(response), "OK: Shutting down SSWI daemon\n");
        write(client_fd, response, strlen(response));
        close(client_fd);
        gtk_main_quit();
        return;
    } else if (strncmp(cmd, "DENSITY:", 8) == 0) {
        int d = atoi(cmd + 8);
        config_apply_density(&g_config, d);
        config_save(&g_config);
        g_snprintf(response, sizeof(response), "OK: Density set to %d (%d flakes)\n", d, g_config.max_flakes);
    } else if (strncmp(cmd, "FLAKES:", 7) == 0) {
        int n = atoi(cmd + 7);
        config_set_exact_flakes(&g_config, n);
        config_save(&g_config);
        g_snprintf(response, sizeof(response), "OK: Snowflakes set to %d flakes\n", g_config.max_flakes);
    } else if (strncmp(cmd, "OFFSET:", 7) == 0) {
        float off = parse_float_safe(cmd + 7);
        g_config.panel_offset_y = off;
        config_save(&g_config);
        for (GList *l = g_layer_mgr.windows; l != NULL; l = l->next) {
            LayerWindow *lwin = (LayerWindow*)l->data;
            if (lwin && lwin->season_inst) {
                float target = layer_calculate_target_bar_y(lwin->height, lwin->bar_h, lwin->is_fullscreen);
                lwin->season_inst->target_bar_y = target;
            }
        }
        g_snprintf(response, sizeof(response), "OK: Panel offset set to +%.1f px\n", off);
    } else if (strncmp(cmd, "PANEL:", 6) == 0) {
        const char *val = cmd + 6;
        while (*val == ' ') val++;
        int ph = -1;
        if (g_ascii_strcasecmp(val, "auto") == 0) {
            ph = -1;
        } else {
            ph = atoi(val);
            if (ph < -1) ph = -1;
            if (ph > 200) ph = 200;
        }
        layer_manager_apply_panel_height(ph);
        tray_rebuild_menu();
        if (ph < 0) {
            g_snprintf(response, sizeof(response), "OK: Panel height set to auto-detect\n");
        } else {
            g_snprintf(response, sizeof(response), "OK: Panel height set to %d px\n", ph);
        }
    } else if (strncmp(cmd, "WIND:", 5) == 0) {
        float w = parse_float_safe(cmd + 5);
        g_config.wind = w;
        config_save(&g_config);
        g_snprintf(response, sizeof(response), "OK: Wind set to %.2f\n", w);
    } else if (strncmp(cmd, "SPEED:", 6) == 0) {
        float spd = parse_float_safe(cmd + 6);
        if (spd < 0.2f) spd = 0.2f;
        if (spd > 4.0f) spd = 4.0f;
        g_config.speed_factor = spd;
        config_save(&g_config);
        tray_rebuild_menu();
        g_snprintf(response, sizeof(response), "OK: Snow fall speed set to %.2fx\n", spd);
    } else if (strncmp(cmd, "FOUNTAIN:", 9) == 0) {
        int fh = atoi(cmd + 9);
        if (fh < 0) fh = 0;
        if (fh > 4) fh = 4;
        g_config.fountain_height = fh;
        config_save(&g_config);
        g_snprintf(response, sizeof(response), "OK: Fountain flight height set to level %d\n", fh);
    } else if (strncmp(cmd, "FWHEIGHT:", 9) == 0) {
        int fh = atoi(cmd + 9);
        if (fh < 1) fh = 1;
        if (fh > 4) fh = 4;
        g_config.firework_height = fh;
        config_save(&g_config);
        tray_rebuild_menu();
        g_snprintf(response, sizeof(response), "OK: Firework explosion height set to level %d\n", fh);
    } else if (strncmp(cmd, "MAXSNOW:", 8) == 0) {
        float mh = parse_float_safe(cmd + 8);
        if (mh < 6.0f) mh = 6.0f;
        if (mh > 150.0f) mh = 150.0f;
        g_config.snow_max_height = mh;
        g_config.auto_tractor_thresh = fmaxf(4.0f, roundf(mh * 0.70f));
        config_save(&g_config);
        tray_rebuild_menu();
        g_snprintf(response, sizeof(response), "OK: Max snow drift height set to %.0f px\n", mh);
    } else if (strncmp(cmd, "SEASON:", 7) == 0) {
        char season_name[32] = {0};
        int slen = 0;
        const char *src = cmd + 7;
        while (*src && *src != '\r' && *src != '\n' && *src != ' ' && slen < (int)sizeof(season_name) - 1) {
            season_name[slen++] = *src++;
        }
        season_name[slen] = '\0';
        layer_manager_set_season(season_name);
        g_snprintf(response, sizeof(response), "OK: Season switched to '%s'\n", g_config.season);
    } else if (strncmp(cmd, "FPS:", 4) == 0) {
        const char *val = cmd + 4;
        while (*val == ' ') val++;
        int f = 0;
        if (g_ascii_strcasecmp(val, "auto") == 0 ||
            g_ascii_strcasecmp(val, "monitor") == 0 ||
            g_ascii_strcasecmp(val, "vsync") == 0 ||
            strcmp(val, "0") == 0) {
            f = 0;
        } else {
            f = atoi(val);
            if (f > 0 && f < 15) f = 15;
            if (f > 360) f = 360;
        }
        g_config.target_fps = f;
        config_save(&g_config);
        tray_rebuild_menu();
        if (f == 0) {
            g_snprintf(response, sizeof(response), "OK: Target FPS set to 0 (Following monitor native refresh rates / VSync)\n");
        } else {
            g_snprintf(response, sizeof(response), "OK: Target FPS set to %d\n", f);
        }
    } else {
        g_snprintf(response, sizeof(response), "ERR: Unknown command '%s'\n", cmd);
    }

    write(client_fd, response, strlen(response));
    close(client_fd);
}

static gboolean on_socket_incoming(GIOChannel *source, GIOCondition condition, gpointer user_data) {
    if (condition & (G_IO_ERR | G_IO_HUP)) return G_SOURCE_REMOVE;

    int client_fd = accept(s_server_fd, NULL, NULL);
    if (client_fd < 0) return G_SOURCE_CONTINUE;

    char buf[512] = {0};
    ssize_t n = read(client_fd, buf, sizeof(buf) - 1);
    if (n > 0) {
        buf[n] = '\0';
        // Trim newline
        char *nl = strchr(buf, '\n');
        if (nl) *nl = '\0';
        char *cr = strchr(buf, '\r');
        if (cr) *cr = '\0';

        handle_client_command(client_fd, buf);
    } else {
        close(client_fd);
    }

    return G_SOURCE_CONTINUE;
}

bool ipc_server_init(void) {
    const char *path = get_socket_path();

    // Check if an existing server is running
    int test_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (test_fd >= 0) {
        struct sockaddr_un addr;
        memset(&addr, 0, sizeof(addr));
        addr.sun_family = AF_UNIX;
        g_strlcpy(addr.sun_path, path, sizeof(addr.sun_path));
        if (connect(test_fd, (struct sockaddr*)&addr, sizeof(addr)) == 0) {
            close(test_fd);
            // An instance is already running!
            return false;
        }
        close(test_fd);
    }

    // Remove stale socket file if it exists
    unlink(path);

    s_server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (s_server_fd < 0) {
        SSWI_ERROR("Failed to create IPC socket: %s", strerror(errno));
        return false;
    }

    // Set non-blocking
    int flags = fcntl(s_server_fd, F_GETFL, 0);
    fcntl(s_server_fd, F_SETFL, flags | O_NONBLOCK);

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    g_strlcpy(addr.sun_path, path, sizeof(addr.sun_path));

    if (bind(s_server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        SSWI_ERROR("Failed to bind IPC socket to %s: %s", path, strerror(errno));
        close(s_server_fd);
        s_server_fd = -1;
        return false;
    }

    if (listen(s_server_fd, 8) < 0) {
        SSWI_ERROR("Failed to listen on IPC socket: %s", strerror(errno));
        close(s_server_fd);
        s_server_fd = -1;
        return false;
    }

    GIOChannel *channel = g_io_channel_unix_new(s_server_fd);
    s_io_watch_id = g_io_add_watch(channel, G_IO_IN | G_IO_ERR | G_IO_HUP, on_socket_incoming, NULL);
    g_io_channel_unref(channel);

    SSWI_LOG("IPC server listening on %s", path);
    return true;
}

void ipc_server_shutdown(void) {
    if (s_io_watch_id > 0) {
        g_source_remove(s_io_watch_id);
        s_io_watch_id = 0;
    }
    if (s_server_fd >= 0) {
        close(s_server_fd);
        s_server_fd = -1;
    }
    unlink(get_socket_path());
}

bool ipc_send_command(const char *cmd, char *response_buf, size_t response_len) {
    const char *path = get_socket_path();
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) return false;

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    g_strlcpy(addr.sun_path, path, sizeof(addr.sun_path));

    if (connect(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        close(fd);
        return false;
    }

    char send_buf[256];
    g_snprintf(send_buf, sizeof(send_buf), "%s\n", cmd);
    write(fd, send_buf, strlen(send_buf));

    if (response_buf && response_len > 0) {
        memset(response_buf, 0, response_len);
        read(fd, response_buf, response_len - 1);
    }

    close(fd);
    return true;
}
