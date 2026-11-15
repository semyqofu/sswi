#ifndef SSWI_SEASONS_SPRING_H
#define SSWI_SEASONS_SPRING_H

#include "season.h"

#define MAX_SPRING_PETALS 600

typedef struct {
    float x;
    float y;
    float vx;
    float vy;
    float base_speed;
    float size;
    float angle;
    float angular_vel;
    int layer;          // 0: back, 1: mid, 2: fore
    float sway_phase;
    float sway_speed;
    float sway_amp;
    float alpha;
    float r, g, b;      // Petal tint (pastel pink, rose, light magenta)
    bool active;
} SpringPetal;

typedef struct {
    // Sakura petals pool
    SpringPetal petals[MAX_SPRING_PETALS];
    int active_petals_count;

    // Bar accumulation (fallen petals & green sprouts)
    float *bar_petals;
    int bar_len;

    // Mouse pointer interaction
    bool pointer_down;
    float drag_cur_x;
    float drag_cur_y;

    float elapsed_time;
} SpringState;

extern const SeasonOps g_spring_ops;

#endif // SSWI_SEASONS_SPRING_H
