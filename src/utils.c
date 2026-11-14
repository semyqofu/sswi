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
    // If user explicitly configured panel height > 0, respect it
    if (g_config.panel_height > 0) {
        *out_bar_h = g_config.panel_height;
        *out_bar_y = g_config.panel_at_top ? 0 : (mon_height - *out_bar_h);
        return true;
    }

    FILE *fp = popen("hyprctl layers 2>/dev/null", "r");
    if (!fp) {
        *out_bar_h = 63; // default end4pc quickshell bar height
        *out_bar_y = mon_height - 63;
        return false;
    }

    char line[512];
    char cur_mon[128] = {0};
    bool found = false;
    int detected_y = mon_height - 63;
    int detected_h = 63;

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
                    detected_h = h;
                    // In Hyprland, y is global virtual coordinate; relative to monitor bottom:
                    if (y >= mon_height / 2) {
                        detected_y = mon_height - h;
                    } else {
                        detected_y = 0; // top bar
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
    SSWI_LOG("Bar detected for monitor '%s': y=%d, h=%d", monitor_name ? monitor_name : "all", detected_y, detected_h);
    return found;
}
