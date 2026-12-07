#ifndef SSWI_CONFIG_H
#define SSWI_CONFIG_H

#include "common.h"

typedef struct {
    bool enabled;
    char season[32];
    int density;              // 1: Minimal (25), 2: Very Light (50), 3: Light (100), 4: Medium (200), 5: Heavy (400), 6: Blizzard (800)
    int max_flakes;           // 10 .. 1000
    float wind;               // -3.0 .. 3.0
    float speed_factor;       // 0.5 .. 2.0
    bool snow_accumulation;   // Accumulate snow on bar
    float snow_max_height;    // Max mound height in pixels
    float snow_melt_rate;     // Height reduction per second
    bool auto_tractor;        // Auto summon tractor when mounds are big
    float auto_tractor_thresh;// Height threshold for auto tractor
    int panel_height;         // -1 = auto-detect, 0 = top bar / bottom edge (0px), >0 = bottom bar height (e.g. 40)
    float panel_offset_y;     // Vertical offset in pixels (e.g. +6px for rounded dock margin)
    bool panel_at_top;        // false = bottom, true = top
    int target_fps;           // default 40
    int fountain_height;      // 0: Off, 1: Low (~150px), 2: Medium (~260px), 3: High (~420px), 4: Max (~600px)
    bool foliage_bed;         // Organic bed / mat on panel for spring petals & autumn leaves
    bool autumn_rain;         // Enable rain streaks & splashes in autumn
    bool autumn_leaves;       // Enable falling leaves in autumn
    int summer_mode;          // 0: Balanced (meadow + fireflies), 1: Sunny Meadow (butterflies + dandelions), 2: Warm Night (fireflies + glow)
    int firework_height;      // 1: Low (~220px), 2: Medium (~380px), 3: High (~540px), 4: Very High (~720px)
    bool auto_fireworks;      // Randomly spawn New Year fireworks (3-4 per burst) and auto-launch after 15s
    bool auto_snowmen;        // Randomly spawn snowmen on the bar (up to 4 max)
} AppConfig;

extern AppConfig g_config;

void config_set_defaults(AppConfig *cfg);
bool config_load(AppConfig *cfg);
bool config_save(const AppConfig *cfg);
void config_apply_density(AppConfig *cfg, int density);
void config_set_exact_flakes(AppConfig *cfg, int flakes);
const char* config_get_path(void);

#endif // SSWI_CONFIG_H
