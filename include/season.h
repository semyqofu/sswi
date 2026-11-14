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
};

// Available seasons
extern const SeasonOps g_winter_ops;

const SeasonOps* season_get_ops(const char *name);

#endif // SSWI_SEASON_H
