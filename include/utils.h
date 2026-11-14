#ifndef SSWI_UTILS_H
#define SSWI_UTILS_H

#include "common.h"

typedef struct {
    char name[64];
    char model[64];
    int active_ws;
    bool is_fullscreen;
} MonStatus;

// Detect panel bar position and height on Hyprland for given monitor
bool utils_detect_bar(const char *monitor_name, int mon_height, int *out_bar_y, int *out_bar_h);

// Query active workspaces and fullscreen status for all connected monitors
int utils_get_monitors_fullscreen(MonStatus *out_mons, int max_mons);

// Make a GTK window pass all mouse clicks through
void utils_make_window_click_through(GtkWidget *window);

// Get current time in seconds (monotonic)
double utils_get_time_seconds(void);

#endif // SSWI_UTILS_H
