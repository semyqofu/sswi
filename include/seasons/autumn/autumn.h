#ifndef SSWI_SEASONS_AUTUMN_H
#define SSWI_SEASONS_AUTUMN_H

#include "season.h"

#define MAX_AUTUMN_LEAVES 500

typedef struct {
    float x;
    float y;
    float vx;
    float vy;
    float base_speed;
    float size;
    float angle;
    float angular_vel;
    int shape_type;     // 0: maple, 1: oak, 2: birch/oval
    float sway_phase;
    float sway_speed;
    float sway_amp;
    float alpha;
    float r, g, b;      // Autumn colors (golden, amber, crimson, rustic orange)
    bool active;
} AutumnLeaf;

typedef struct {
    AutumnLeaf leaves[MAX_AUTUMN_LEAVES];
    int active_leaves_count;

    // Bar accumulation (fallen leaf mounds)
    float *bar_leaves;
    int bar_len;

    // Mouse pointer interaction
    bool pointer_down;
    float drag_cur_x;
    float drag_cur_y;

    float elapsed_time;
} AutumnState;

extern const SeasonOps g_autumn_ops;

#endif // SSWI_SEASONS_AUTUMN_H
