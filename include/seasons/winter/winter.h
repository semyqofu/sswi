#ifndef SSWI_SEASONS_WINTER_H
#define SSWI_SEASONS_WINTER_H

#include "season.h"

#define MAX_FLAKES 1200
#define MAX_SPRAY_PARTICLES 450
#define MAX_SMOKE_PARTICLES 40
#define MAX_SNOWMEN 16

typedef struct {
    float x;
    float y;
    float vx;
    float vy;
    float base_speed;
    float radius;
    int layer;          // 0: background, 1: mid, 2: foreground
    float sway_phase;
    float sway_speed;
    float sway_amp;
    float alpha;
    bool active;
} Snowflake;

typedef struct {
    float x;
    float y;
    float vx;
    float vy;
    float radius;
    float alpha;
    float life;
    float max_life;
    bool active;
} SprayParticle;

typedef struct {
    float x;
    float y;
    float vx;
    float vy;
    float radius;
    float alpha;
    float life;
    float max_life;
    bool active;
} SmokeParticle;

typedef struct {
    bool active;
    float x;
    float y;
    float base_r;
    float mid_r;
    float head_r;
    int dir;             // 1: facing right, -1: facing left
    float wobble;
    float wobble_vel;
    float life;
    float max_life;
    float melt_ratio;
    float scarf_r;
    float scarf_g;
    float scarf_b;
} Snowman;

typedef struct {
    // Snowflakes pool
    Snowflake flakes[MAX_FLAKES];
    int active_flakes_count;

    // Cached pre-rendered snowflake surfaces for fast SIMD blitting
    cairo_surface_t *flake_sprites[3];
    int sprite_sizes[3];

    // Snow heightmap on bar
    float *bar_snow;
    float *bar_snow_temp;
    int bar_snow_len;
    float max_snow_height;
    float diffusion_timer;
    float auto_tractor_timer;

    // Tractor state
    bool tractor_active;
    float tractor_x;
    float tractor_y;
    int tractor_dir;     // 1: left-to-right, -1: right-to-left
    float tractor_speed;
    float wheel_rot;
    float beacon_phase;
    float smoke_timer;

    // Snow spray particles (launched by plow)
    SprayParticle spray[MAX_SPRAY_PARTICLES];
    // Exhaust smoke particles
    SmokeParticle smoke[MAX_SMOKE_PARTICLES];

    // Snowmen array
    Snowman snowmen[MAX_SNOWMEN];

    // Mouse pointer interaction state
    bool pointer_down;
    float drag_start_x;
    float drag_start_y;
    double drag_start_time;
    float drag_cur_x;
    float drag_cur_y;
    float drag_last_x;
    float drag_last_y;
    double drag_last_time;
    float drag_min_x;
    float drag_max_x;
    float drag_max_y;
    float drag_vel_x;
    float drag_vel_y;
    float drag_snow_gathered;

    // Global time tracker
    float elapsed_time;
} WinterState;

extern const SeasonOps g_winter_ops;

#endif // SSWI_SEASONS_WINTER_H
