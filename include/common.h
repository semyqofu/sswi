#ifndef SSWI_COMMON_H
#define SSWI_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <time.h>
#include <gtk/gtk.h>
#include <gtk-layer-shell/gtk-layer-shell.h>

#define SSWI_APP_ID "org.sswi.desktop"
#define SSWI_APP_NAME "sswi"
#define SSWI_APP_TITLE "SSWI - System Season Weather Interactive"
#define SSWI_VERSION "0.1.0"

#define SSWI_LOG(fmt, ...) printf("[SSWI] " fmt "\n", ##__VA_ARGS__)
#define SSWI_WARN(fmt, ...) fprintf(stderr, "[SSWI WARN] " fmt "\n", ##__VA_ARGS__)
#define SSWI_ERROR(fmt, ...) fprintf(stderr, "[SSWI ERROR] " fmt "\n", ##__VA_ARGS__)

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Fast float random between min and max
static inline float sswi_randf(float min, float max) {
    return min + ((float)rand() / (float)RAND_MAX) * (max - min);
}

// Deterministic LCG float random for reproducible procedural tiles
static inline float sswi_det_randf(uint32_t *rng, float min_v, float max_v) {
    *rng = (*rng * 1664525u + 1013904223u);
    float u = (float)((*rng >> 8) & 0x00FFFFFFu) / (float)0x01000000u;
    return min_v + u * (max_v - min_v);
}

#endif // SSWI_COMMON_H
