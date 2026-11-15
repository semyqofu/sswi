#ifndef SSWI_SEASONS_SPRING_H
#define SSWI_SEASONS_SPRING_H

#include "season.h"

#define MAX_SPRING_PETALS 600
#define MAX_LANDED_PETALS 450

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
    float x;
    float offset_y;     // Jitter relative to bar_y (-2.0f to +3.0f px)
    float size;
    float angle;        // Horizontal resting angle
    float flatness;     // Perspective compression (0.35f to 0.58f)
    float r, g, b;
    float alpha;
    float life;
    float max_life;
    bool active;
} LandedPetal;

typedef struct {
    // Sakura petals pool (falling)
    SpringPetal petals[MAX_SPRING_PETALS];
    int active_petals_count;

    // Landed petals lying on the panel
    LandedPetal landed[MAX_LANDED_PETALS];
    int landed_count;
    int landed_head;

    // Continuous petal bed / mound along the bar
    float *bar_petals;
    int bar_len;

    // Mouse pointer interaction
    bool pointer_down;
    float drag_cur_x;
    float drag_cur_y;
    float last_drag_x;
    float last_drag_y;

    float elapsed_time;
} SpringState;

extern const SeasonOps g_spring_ops;

#endif // SSWI_SEASONS_SPRING_H
