#ifndef SSWI_SEASONS_SUMMER_H
#define SSWI_SEASONS_SUMMER_H

#include "season.h"

#define MAX_SUMMER_PARTICLES 480
#define MAX_SUMMER_BUTTERFLIES 18
#define MAX_SUMMER_FLOWERS 36

typedef struct {
    float x;
    float y;
    float vx;
    float vy;
    float base_speed;
    float radius;
    float angle;
    float angular_vel;
    float pulse_phase;
    float pulse_speed;
    float alpha;
    int type;           // 0: dandelion seed fluff, 1: glowing firefly, 2: golden pollen mote
    int variant;        // Firefly glow palette (0: lime, 1: amber) or sprite tier
    float r, g, b;
    bool active;
} SummerParticle;

typedef struct {
    float x;
    float y;
    float vx;
    float vy;
    float base_speed;
    float size;
    float angle;        // Heading tilt
    float wing_phase;   // Flapping animation phase
    float wing_speed;   // Flapping speed (slow when perched, fast in flight)
    int species;        // 0: Monarch orange, 1: Morpho sky blue, 2: Brimstone yellow, 3: Lilac fritillary
    float wander_phase;
    float wander_speed;
    bool perched;
    int perch_flower_idx;
    float perch_timer;
    float perch_cooldown;
    bool active;
} SummerButterfly;

typedef struct {
    float x;
    float stem_h;
    float sway_phase;
    float sway_angle;
    float sway_vel;
    float grow;         // 0.0 -> 1.0 smooth bloom growth
    float size;
    int kind;           // 0: white daisy, 1: yellow dandelion, 2: fluffy white dandelion seedhead, 3: violet cornflower
    int seed_puffs;     // Remaining puffball density for kind==2 (0..8), regenerates over time
    float regrow_timer; // Countdown until blown dandelion regrows seeds
    float petal_rot;
    bool active;
} SummerFlower;

typedef struct {
    // Air particles: dandelion fluffs, fireflies, golden pollen
    SummerParticle particles[MAX_SUMMER_PARTICLES];
    int active_particles_count;

    // Animated butterflies
    SummerButterfly butterflies[MAX_SUMMER_BUTTERFLIES];
    int active_butterflies_count;

    // Meadow flowers growing on the dock bed
    SummerFlower flowers[MAX_SUMMER_FLOWERS];
    int flower_head;

    // Continuous lush grass bed along the bar
    float *bar_grass;
    int bar_len;
    cairo_surface_t *bed_tile;

    // Pre-rendered sprite caches (zero per-frame pattern allocations)
    cairo_surface_t *firefly_sprites[2];       // 0: bioluminescent lime, 1: warm amber
    cairo_surface_t *dandelion_sprites[3];     // Small, medium, large seed parachutes
    cairo_surface_t *pollen_sprite;            // Soft golden sunlight dust mote
    cairo_surface_t *butterfly_wing_sprites[4];// Detailed right-side wing pair for each species
    cairo_surface_t *flower_head_sprites[5];   // 0: daisy, 1: yellow dandelion, 2: fluffy puffball, 3: cornflower, 4: bare blown receptacle

    // Warm summer breeze sweep (tractor analogue)
    bool sweep_active;
    float sweep_x;
    float sweep_speed;
    float sweep_dir;
    float sweep_wave_phase;

    // Ambient dandelion puff release timer
    float puff_spawn_timer;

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
} SummerState;

extern const SeasonOps g_summer_ops;

#endif // SSWI_SEASONS_SUMMER_H
