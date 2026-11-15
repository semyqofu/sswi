#ifndef SSWI_SEASONS_SUMMER_H
#define SSWI_SEASONS_SUMMER_H

#include "season.h"

#define MAX_SUMMER_PARTICLES 400

typedef struct {
    float x;
    float y;
    float vx;
    float vy;
    float base_speed;
    float radius;
    float pulse_phase;
    float pulse_speed;
    float alpha;
    int type;           // 0: dandelion fluff/seed, 1: glowing firefly
    float r, g, b;
    bool active;
} SummerParticle;

typedef struct {
    SummerParticle particles[MAX_SUMMER_PARTICLES];
    int active_particles_count;

    // Mouse pointer interaction
    bool pointer_down;
    float drag_cur_x;
    float drag_cur_y;

    float elapsed_time;
} SummerState;

extern const SeasonOps g_summer_ops;

#endif // SSWI_SEASONS_SUMMER_H
