#ifndef SSWI_LAYER_H
#define SSWI_LAYER_H

#include "common.h"
#include "season.h"

typedef struct {
    GtkWidget *window;
    GtkWidget *darea;
    GdkMonitor *monitor;
    char monitor_name[64];
    char monitor_model[64];
    int refresh_rate;           // Native refresh rate in Hz (e.g. 60, 100, 144)
    SeasonInstance *season_inst;
    guint tick_id;
    double last_time;
    int width;
    int height;
    float bar_y;
    int bar_h;
    bool is_fullscreen;
    int frame_count;
    double fps_timer;
    double measured_fps;
} LayerWindow;

typedef struct {
    GList *windows;
    bool enabled;
} LayerManager;

extern LayerManager g_layer_mgr;

void layer_manager_init(void);
void layer_manager_set_enabled(bool enabled);
void layer_manager_set_season(const char *name);
void layer_manager_trigger_action(const char *action);
void layer_manager_update_fullscreen(void);
void layer_manager_apply_panel_height(int panel_h);
void layer_manager_destroy(void);
void layer_window_update_input_region(LayerWindow *lwin);
float layer_calculate_target_bar_y(int height, int bar_h, bool is_fullscreen);

#endif // SSWI_LAYER_H
