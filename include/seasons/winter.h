#ifndef SSWI_SEASONS_WINTER_H
#define SSWI_SEASONS_WINTER_H

#include "season.h"

#define MAX_FLAKES 1200
#define MAX_SPRAY_PARTICLES 250
#define MAX_SMOKE_PARTICLES 40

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

    // Global time tracker
    float elapsed_time;
} WinterState;

extern const SeasonOps g_winter_ops;

#endif // SSWI_SEASONS_WINTER_H
