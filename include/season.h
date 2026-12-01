#ifndef SSWI_SEASON_H
#define SSWI_SEASON_H

#include "common.h"
#include "config.h"

typedef struct SeasonOps SeasonOps;

typedef struct {
    const SeasonOps *ops;
    void *priv;
    int width;
    int height;
    float bar_y;         // Current animated Y position of bar/ground
    float target_bar_y;  // Target Y position (height if fullscreen, height - bar_h if windowed)
    int bar_h;           // Bar height (e.g. 40)
    bool is_fullscreen;  // True if active workspace has a fullscreen window
} SeasonInstance;

struct SeasonOps {
    const char *name;
    SeasonInstance* (*create)(int width, int height, float bar_y, int bar_h);
    void (*update)(SeasonInstance *inst, double dt, const AppConfig *cfg);
    void (*render)(SeasonInstance *inst, cairo_t *cr);
    void (*resize)(SeasonInstance *inst, int width, int height, float bar_y, int bar_h);
    void (*action)(SeasonInstance *inst, const char *action);
    void (*destroy)(SeasonInstance *inst);
    void (*on_pointer_press)(SeasonInstance *inst, float x, float y, guint button, double time);
    void (*on_pointer_release)(SeasonInstance *inst, float x, float y, guint button, double time, const AppConfig *cfg);
    void (*on_pointer_motion)(SeasonInstance *inst, float x, float y, double time);
};

// Available seasons
extern const SeasonOps g_winter_ops;
extern const SeasonOps g_spring_ops;
extern const SeasonOps g_summer_ops;
extern const SeasonOps g_autumn_ops;

const SeasonOps* season_get_ops(const char *name);

// Shared textured wind gust / vortex renderer used by spring, autumn & summer sweeps
enum {
    SSWI_GUST_SPRING = 0,
    SSWI_GUST_AUTUMN = 1,
    SSWI_GUST_SUMMER = 2
};
void season_render_wind_gust(cairo_t *cr, float sweep_x, float bar_y, float phase, float dir, bool is_spring);
void season_render_wind_gust_themed(cairo_t *cr, float sweep_x, float bar_y, float phase, float dir, int theme);

// Shared masked foliage-bed tile compositor used by spring & autumn
void season_render_foliage_bed_tile(cairo_t *cr, const float *bar_heights, int bar_len,
                                    cairo_surface_t *bed_tile, float bar_y, int width, float alpha,
                                    double sh_r, double sh_g, double sh_b);

#endif // SSWI_SEASON_H
