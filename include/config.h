#ifndef SSWI_CONFIG_H
#define SSWI_CONFIG_H

#include "common.h"

typedef struct {
    bool enabled;
    char season[32];
    int density;              // 1: Light, 2: Medium, 3: Heavy, 4: Blizzard
    int max_flakes;           // 100 .. 1000
    float wind;               // -3.0 .. 3.0
    float speed_factor;       // 0.5 .. 2.0
    bool snow_accumulation;   // Accumulate snow on bar
    float snow_max_height;    // Max mound height in pixels
    float snow_melt_rate;     // Height reduction per second
    bool auto_tractor;        // Auto summon tractor when mounds are big
    float auto_tractor_thresh;// Height threshold for auto tractor
    int panel_height;         // 0 = auto-detect, or >0 (e.g. 63)
    bool panel_at_top;        // false = bottom, true = top
    int target_fps;           // default 60
} AppConfig;

extern AppConfig g_config;

void config_set_defaults(AppConfig *cfg);
bool config_load(AppConfig *cfg);
bool config_save(const AppConfig *cfg);
void config_apply_density(AppConfig *cfg, int density);
const char* config_get_path(void);

#endif // SSWI_CONFIG_H
