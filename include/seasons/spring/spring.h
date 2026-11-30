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
    float offset_y;     // Jitter relative to bar_y (-1.0f to +3.0f px)
    float current_y;    // Dynamic Y position during landing settle
    float size;
    float angle;        // Current rotation angle
    float angular_vel;  // Decelerating angular velocity during settle
    float scale_x;      // Current 3D roll/flip width scale
    float scale_y;      // Current height scale
    float start_x;
    float coast_vx;
    float start_y;
    float target_y;
    float start_angle;
    float start_scale_x;
    float target_scale_x;
    float start_scale_y;
    float target_scale_y;
    float settle_time;  // Remaining settle duration in seconds
    float settle_duration; // Total settle duration (~0.45s)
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
    cairo_surface_t *bed_tile;

    // Wind sweep wave (tractor analogue for spring)
    bool sweep_active;
    float sweep_x;
    float sweep_speed;
    float sweep_dir;
    float sweep_wave_phase;

    // Mouse pointer interaction & flick fountain
    bool pointer_down;
    float drag_start_x;
    float drag_start_y;
    float drag_cur_x;
    float drag_cur_y;
    float last_drag_x;
    float last_drag_y;
    float drag_min_x;
    float drag_max_x;
    float drag_max_y;
    float drag_vel_y;
    double drag_start_time;
    double drag_last_time;

    float elapsed_time;
} SpringState;

extern const SeasonOps g_spring_ops;

#endif // SSWI_SEASONS_SPRING_H
