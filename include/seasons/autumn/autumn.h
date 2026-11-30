#ifndef SSWI_SEASONS_AUTUMN_H
#define SSWI_SEASONS_AUTUMN_H

#include "season.h"

#define MAX_AUTUMN_LEAVES 500
#define MAX_LANDED_LEAVES 350
#define MAX_RAIN_DROPS 340
#define MAX_RAIN_SPLASHES 100

typedef struct {
    float x, y;
    float vx, vy;
    float length;
    float thickness;
    float alpha;
    int layer;          // 0: far fine drizzle, 1: mid crisp drop, 2: close fast streak
    bool active;
} RainDrop;

typedef struct {
    float x, y;
    float radius;
    float max_radius;
    float life;
    float max_life;
    float drop1_x, drop1_y, drop1_vx, drop1_vy;
    float drop2_x, drop2_y, drop2_vx, drop2_vy;
    float alpha;
    bool active;
} RainSplash;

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
    float x;
    float offset_y;     // Jitter relative to bar_y (-1.0f to +3.5f px)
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
    int shape_type;     // 0: maple (5-lobed), 1: oak, 2: birch
    float r, g, b;
    float alpha;
    float life;
    float max_life;
    bool active;
} LandedLeaf;

typedef struct {
    // Falling leaves pool
    AutumnLeaf leaves[MAX_AUTUMN_LEAVES];
    int active_leaves_count;

    // Autumn rain drops & dock splashes
    RainDrop rain[MAX_RAIN_DROPS];
    int active_rain_count;
    RainSplash splashes[MAX_RAIN_SPLASHES];
    int splash_head;

    // Landed leaves on dock
    LandedLeaf landed[MAX_LANDED_LEAVES];
    int landed_count;
    int landed_head;

    // Continuous leaf bed / mound along the bar
    float *bar_leaves;
    int bar_len;
    cairo_surface_t *bed_tile;

    // Wind sweep wave (tractor analogue for autumn)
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
} AutumnState;

extern const SeasonOps g_autumn_ops;

#endif // SSWI_SEASONS_AUTUMN_H
