#include "utils.h"
#include "config.h"
#include <ctype.h>

double utils_get_time_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

void utils_make_window_click_through(GtkWidget *window) {
    if (!window) return;
    cairo_region_t *empty = cairo_region_create();
    gtk_widget_input_shape_combine_region(window, empty);
    cairo_region_destroy(empty);
}

bool utils_detect_bar(const char *monitor_name, int mon_height, int *out_bar_y, int *out_bar_h) {
    // 0 px explicitly means top bar / no bottom bar -> anchor effects cleanly at bottom bezel
    if (g_config.panel_height == 0) {
        *out_bar_h = 0;
        *out_bar_y = mon_height - 6;
        return true;
    }

    // Explicit bottom bar height > 0
    if (g_config.panel_height > 0) {
        *out_bar_h = g_config.panel_height;
        *out_bar_y = g_config.panel_at_top ? (int)g_config.panel_offset_y : (mon_height - *out_bar_h + (int)g_config.panel_offset_y);
        return true;
    }

    // < 0: Auto-detect Hyprland layer surfaces
    FILE *fp = popen("hyprctl layers 2>/dev/null", "r");
    if (!fp) {
        *out_bar_h = 40;
        *out_bar_y = mon_height - 40 + (int)g_config.panel_offset_y;
        return false;
    }

    char line[512];
    char cur_mon[128] = {0};
    bool found = false;
    int detected_y = mon_height - 40 + (int)g_config.panel_offset_y;
    int detected_h = 40;

    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "Monitor ", 8) == 0) {
            sscanf(line, "Monitor %127s", cur_mon);
            char *colon = strchr(cur_mon, ':');
            if (colon) *colon = '\0';
        } else if (strstr(line, "xywh:") && (strstr(line, "bar") || strstr(line, "waybar") || strstr(line, "quickshell:bar"))) {
            // Check if matches monitor (or match first if monitor_name is null)
            if (!monitor_name || cur_mon[0] == '\0' || strcmp(cur_mon, monitor_name) == 0) {
                int x, y, w, h;
                char *p = strstr(line, "xywh:");
                if (p && sscanf(p, "xywh: %d %d %d %d", &x, &y, &w, &h) == 4) {
                    // In Hyprland, y is global virtual coordinate; check whether bar sits at bottom or top
                    if (y >= mon_height / 2) {
                        detected_h = h;
                        detected_y = mon_height - h + (int)g_config.panel_offset_y;
                    } else {
                        // Top bar detected -> sit snow/leaves/meadow cleanly at bottom screen edge (0 px bar)
                        detected_h = 0;
                        detected_y = mon_height - 6;
                    }
                    found = true;
                    if (monitor_name && strcmp(cur_mon, monitor_name) == 0) {
                        break;
                    }
                }
            }
        }
    }
    pclose(fp);

    *out_bar_h = detected_h;
    *out_bar_y = detected_y;
    SSWI_LOG("Bar detected for monitor '%s': y=%d, h=%d (offset=+%.1f)",
             monitor_name ? monitor_name : "all", detected_y, detected_h, g_config.panel_offset_y);
    return found;
}

int utils_get_monitors_fullscreen(MonStatus *out_mons, int max_mons) {
    FILE *fp = popen("hyprctl monitors 2>/dev/null; echo '---SPLIT---'; hyprctl workspaces 2>/dev/null", "r");
    if (!fp) return 0;

    char line[512];
    int count = 0;
    bool in_workspaces = false;
    int ws_fs[128] = {0};
    int cur_ws = -1;

    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "---SPLIT---", 11) == 0) {
            in_workspaces = true;
            continue;
        }

        if (!in_workspaces) {
            if (strncmp(line, "Monitor ", 8) == 0 && count < max_mons) {
                sscanf(line, "Monitor %63s", out_mons[count].name);
                char *sp = strchr(out_mons[count].name, '(');
                if (sp) *sp = '\0';
                sp = strchr(out_mons[count].name, ' ');
                if (sp) *sp = '\0';
                out_mons[count].model[0] = '\0';
                out_mons[count].active_ws = 1;
                count++;
            } else if (count > 0 && strstr(line, "model:")) {
                char *p = strstr(line, "model:");
                if (p) {
                    p += 6;
                    while (*p == ' ' || *p == '\t') p++;
                    char *nl = strchr(p, '\n');
                    if (nl) *nl = '\0';
                    g_strlcpy(out_mons[count - 1].model, p, sizeof(out_mons[count - 1].model));
                }
            } else if (count > 0 && strstr(line, "active workspace:")) {
                int ws = 0;
                char *p = strstr(line, "active workspace:");
                if (p && sscanf(p, "active workspace: %d", &ws) == 1) {
                    out_mons[count - 1].active_ws = ws;
                }
            }
        } else {
            if (strncmp(line, "workspace ", 10) == 0) {
                cur_ws = -1;
                sscanf(line, "workspace %d", &cur_ws);
            } else if (cur_ws >= 0 && cur_ws < 128 && strstr(line, "hasfullscreen:")) {
                int fs = 0;
                char *p = strstr(line, "hasfullscreen:");
                if (p && sscanf(p, "hasfullscreen: %d", &fs) == 1) {
                    ws_fs[cur_ws] = fs;
                }
            }
        }
    }
    pclose(fp);

    for (int i = 0; i < count; i++) {
        int ws = out_mons[i].active_ws;
        out_mons[i].is_fullscreen = (ws >= 0 && ws < 128) ? (ws_fs[ws] != 0) : false;
    }
    return count;
}
