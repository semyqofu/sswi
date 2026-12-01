#include "seasons/summer/summer.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define SUMMER_BED_TILE_W 360
#define SUMMER_BED_TILE_H 40

static float summer_ease_out_cubic(float t) {
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    float inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}

static void init_summer_particle(SummerParticle *p, int width, int height, bool random_y, int summer_mode) {
    p->active = true;
    p->x = sswi_randf(-20.0f, (float)width + 20.0f);
    p->y = random_y ? sswi_randf(0.0f, (float)height) : sswi_randf(-40.0f, -6.0f);
    p->angle = sswi_randf(-0.45f, 0.45f);
    p->angular_vel = sswi_randf(-0.9f, 0.9f);
    p->pulse_phase = sswi_randf(0.0f, 6.283f);

    float roll = sswi_randf(0.0f, 1.0f);
    float firefly_thresh = 0.36f;
    float fluff_thresh = 0.76f;
    if (summer_mode == 1) {
        // Sunny meadow: lots of dandelion fluffs + golden pollen, no fireflies by default
        firefly_thresh = 0.0f;
        fluff_thresh = 0.58f;
    } else if (summer_mode == 2) {
        // Warm night: luminous fireflies + warm glowing pollen + floating fluffs
        firefly_thresh = 0.70f;
        fluff_thresh = 0.85f;
    }

    if (roll < firefly_thresh) {
        // Glowing firefly
        p->type = 1;
        p->variant = (sswi_randf(0.0f, 1.0f) < 0.72f) ? 0 : 1; // 0: lime, 1: warm amber
        p->radius = sswi_randf(2.6f, 4.4f);
        p->base_speed = sswi_randf(0.6f, 1.4f);
        p->pulse_speed = sswi_randf(1.8f, 3.8f);
        p->alpha = 0.85f;
        if (p->variant == 0) {
            p->r = 0.75f; p->g = 1.0f; p->b = 0.25f;
        } else {
            p->r = 1.0f; p->g = 0.82f; p->b = 0.22f;
        }
        p->vx = sswi_randf(-14.0f, 14.0f);
        p->vy = sswi_randf(-10.0f, 10.0f);
        if (!random_y) {
            p->y = sswi_randf(60.0f, (float)height - 60.0f);
        }
    } else if (roll < fluff_thresh) {
        // Dandelion seed parachute
        p->type = 0;
        float tier_roll = sswi_randf(0.0f, 1.0f);
        if (tier_roll < 0.35f) {
            p->variant = 0;
            p->radius = sswi_randf(7.5f, 9.5f);
            p->base_speed = sswi_randf(0.55f, 0.90f);
            p->alpha = sswi_randf(0.55f, 0.72f);
        } else if (tier_roll < 0.82f) {
            p->variant = 1;
            p->radius = sswi_randf(10.0f, 12.5f);
            p->base_speed = sswi_randf(0.80f, 1.25f);
            p->alpha = sswi_randf(0.74f, 0.90f);
        } else {
            p->variant = 2;
            p->radius = sswi_randf(13.0f, 16.0f);
            p->base_speed = sswi_randf(1.05f, 1.50f);
            p->alpha = sswi_randf(0.86f, 0.96f);
        }
        p->pulse_speed = sswi_randf(1.0f, 2.2f);
        p->r = 1.0f; p->g = 0.99f; p->b = 0.92f;
        p->vx = sswi_randf(-8.0f, 8.0f);
        p->vy = p->base_speed * 22.0f;
    } else {
        // Golden sunlit pollen / warm bokeh mote
        p->type = 2;
        p->variant = 0;
        p->radius = sswi_randf(2.0f, 3.8f);
        p->base_speed = sswi_randf(0.45f, 1.05f);
        p->pulse_speed = sswi_randf(1.4f, 2.8f);
        p->alpha = sswi_randf(0.35f, 0.68f);
        p->r = 1.0f; p->g = 0.88f; p->b = 0.42f;
        p->vx = sswi_randf(-6.0f, 6.0f);
        p->vy = p->base_speed * 14.0f;
    }
}

static void init_butterfly(SummerButterfly *b, int width, float bar_y, bool from_side) {
    b->active = true;
    b->species = (int)sswi_randf(0.0f, 3.99f);
    b->size = sswi_randf(11.0f, 16.5f);
    b->base_speed = sswi_randf(42.0f, 84.0f);
    b->wing_phase = sswi_randf(0.0f, 6.283f);
    b->wing_speed = sswi_randf(13.0f, 19.0f);
    b->wander_phase = sswi_randf(0.0f, 6.283f);
    b->wander_speed = sswi_randf(1.1f, 2.2f);
    b->perched = false;
    b->perch_flower_idx = -1;
    b->perch_timer = 0.0f;
    b->perch_cooldown = sswi_randf(2.0f, 6.0f);

    float max_y = (bar_y > 80.0f) ? (bar_y - 25.0f) : 600.0f;
    float min_y = fmaxf(50.0f, max_y - 420.0f);

    if (from_side) {
        bool left_start = (sswi_randf(0.0f, 1.0f) < 0.55f);
        b->x = left_start ? -30.0f : (float)width + 30.0f;
        b->y = sswi_randf(min_y, max_y);
        b->vx = (left_start ? 1.0f : -1.0f) * b->base_speed;
        b->vy = sswi_randf(-18.0f, 12.0f);
    } else {
        b->x = sswi_randf(40.0f, (float)width - 40.0f);
        b->y = sswi_randf(min_y, max_y);
        float dir = (sswi_randf(0.0f, 1.0f) < 0.5f) ? -1.0f : 1.0f;
        b->vx = dir * b->base_speed;
        b->vy = sswi_randf(-15.0f, 15.0f);
    }
    b->angle = atan2f(b->vy, b->vx) + (float)(M_PI * 0.5);
}

static void init_flower(SummerFlower *f, float x, bool instant_grow) {
    f->active = true;
    f->x = x;
    f->stem_h = sswi_randf(22.0f, 38.0f);
    f->sway_phase = sswi_randf(0.0f, 6.283f);
    f->sway_angle = 0.0f;
    f->sway_vel = 0.0f;
    f->grow = instant_grow ? 1.0f : 0.01f;
    f->size = sswi_randf(6.8f, 10.5f);
    f->petal_rot = sswi_randf(0.0f, 6.283f);
    f->regrow_timer = 0.0f;

    float roll = sswi_randf(0.0f, 1.0f);
    if (roll < 0.30f) {
        f->kind = 0; // White daisy
        f->seed_puffs = 0;
    } else if (roll < 0.56f) {
        f->kind = 2; // White fluffy dandelion seedhead (interactive!)
        f->seed_puffs = 8;
        f->size = sswi_randf(8.0f, 11.0f);
    } else if (roll < 0.78f) {
        f->kind = 1; // Yellow dandelion
        f->seed_puffs = 0;
    } else {
        f->kind = 3; // Meadow cornflower / violet blossom
        f->seed_puffs = 0;
    }
}

/* --- Pre-rendered Offscreen Sprite Generators --- */

static cairo_surface_t* create_summer_bed_tile(void) {
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, SUMMER_BED_TILE_W, SUMMER_BED_TILE_H);
    cairo_t *cr = cairo_create(surf);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_GRAY);

    // 1. Lush mossy meadow cushion along baseline (y=24..37, dock baseline sits at y=34)
    cairo_pattern_t *base_grad = cairo_pattern_create_linear(0, 22.0, 0, 38.0);
    cairo_pattern_add_color_stop_rgba(base_grad, 0.0, 0.14, 0.44, 0.16, 0.0);
    cairo_pattern_add_color_stop_rgba(base_grad, 0.40, 0.16, 0.50, 0.18, 0.64);
    cairo_pattern_add_color_stop_rgba(base_grad, 0.76, 0.09, 0.32, 0.11, 0.60);
    cairo_pattern_add_color_stop_rgba(base_grad, 1.0, 0.05, 0.20, 0.07, 0.0);
    cairo_set_source(cr, base_grad);
    cairo_rectangle(cr, 0, 22.0, SUMMER_BED_TILE_W, 16.0);
    cairo_fill(cr);
    cairo_pattern_destroy(base_grad);

    // 2. Three overlapping layers of crisp curved meadow grass blades + clover accents
    uint32_t rng = 0x7E4B2A91u;
    int counts[3] = { 115, 130, 95 };

    for (int layer = 0; layer < 3; layer++) {
        for (int i = 0; i < counts[layer]; i++) {
            float bx = ((float)i + sswi_det_randf(&rng, 0.05f, 0.95f)) * ((float)SUMMER_BED_TILE_W / (float)counts[layer]);
            float by = sswi_det_randf(&rng, 32.5f, 36.2f);
            float h = (layer == 0) ? sswi_det_randf(&rng, 13.0f, 22.0f)
                    : ((layer == 1) ? sswi_det_randf(&rng, 10.0f, 18.0f)
                                    : sswi_det_randf(&rng, 7.5f, 14.5f));
            float lean = sswi_det_randf(&rng, -7.5f, 7.5f);
            float bw = (layer == 0) ? sswi_det_randf(&rng, 1.6f, 2.3f) : sswi_det_randf(&rng, 1.2f, 2.0f);

            float r0, g0, b0, r1, g1, b1;
            if (layer == 0) {
                // Deep emerald shadow blades behind
                r0 = 0.07f; g0 = 0.28f; b0 = 0.10f;
                r1 = 0.18f; g1 = 0.56f; b1 = 0.20f;
            } else if (layer == 1) {
                // Vibrant meadow green blades
                r0 = 0.11f; g0 = 0.40f; b0 = 0.13f;
                r1 = 0.32f; g1 = 0.72f; b1 = 0.22f;
            } else {
                // Sun-kissed lime-gold highlights in front
                r0 = 0.18f; g0 = 0.52f; b0 = 0.15f;
                r1 = 0.56f; g1 = 0.86f; b1 = 0.28f;
            }

            int wrap_offsets[3] = { 0, -SUMMER_BED_TILE_W, SUMMER_BED_TILE_W };
            for (int w = 0; w < 3; w++) {
                float wx = bx + (float)wrap_offsets[w];
                if (wx < -12.0f || wx > SUMMER_BED_TILE_W + 12.0f) continue;

                double tip_x = (double)(wx + lean);
                double tip_y = (double)(by - h);

                cairo_new_path(cr);
                cairo_move_to(cr, (double)(wx - bw * 0.5f), (double)by);
                cairo_curve_to(cr, (double)(wx - bw * 0.35f + lean * 0.25f), (double)(by - h * 0.45f),
                               (double)(wx + lean * 0.65f), (double)(by - h * 0.80f),
                               tip_x, tip_y);
                cairo_curve_to(cr, (double)(wx + bw * 0.20f + lean * 0.65f), (double)(by - h * 0.72f),
                               (double)(wx + bw * 0.45f + lean * 0.22f), (double)(by - h * 0.38f),
                               (double)(wx + bw * 0.5f), (double)by);
                cairo_close_path(cr);

                cairo_pattern_t *pg = cairo_pattern_create_linear(wx, by, tip_x, tip_y);
                cairo_pattern_add_color_stop_rgba(pg, 0.0, r0, g0, b0, 0.94);
                cairo_pattern_add_color_stop_rgba(pg, 0.65, r1 * 0.85, g1 * 0.90, b1, 0.92);
                cairo_pattern_add_color_stop_rgba(pg, 1.0, r1, g1, b1, 0.82);
                cairo_set_source(cr, pg);
                cairo_fill(cr);
                cairo_pattern_destroy(pg);

                // Tiny clover blossom or sunlit dewdrop on select foreground blades
                if (layer == 2 && (i % 13 == 0)) {
                    cairo_set_source_rgba(cr, 1.0, 0.98, 0.82, 0.88);
                    cairo_arc(cr, tip_x * 0.6 + wx * 0.4, tip_y + h * 0.25, 1.4, 0.0, 2.0 * M_PI);
                    cairo_fill(cr);
                } else if (layer == 2 && (i % 19 == 0)) {
                    cairo_set_source_rgba(cr, 0.88, 1.0, 0.96, 0.72);
                    cairo_arc(cr, tip_x, tip_y + 1.5, 0.9, 0.0, 2.0 * M_PI);
                    cairo_fill(cr);
                }
            }
        }
    }

    cairo_destroy(cr);
    return surf;
}

static cairo_surface_t* create_firefly_sprite(int variant) {
    const int size = 48;
    const double cx = 24.0, cy = 24.0;
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, size, size);
    cairo_t *cr = cairo_create(surf);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_GRAY);

    double r = (variant == 0) ? 0.74 : 1.00;
    double g = (variant == 0) ? 1.00 : 0.82;
    double b = (variant == 0) ? 0.22 : 0.20;

    // Soft outer bioluminescent aura
    cairo_pattern_t *halo = cairo_pattern_create_radial(cx, cy, 0.5, cx, cy, 22.0);
    cairo_pattern_add_color_stop_rgba(halo, 0.0, 1.0, 1.0, 0.88, 0.98);
    cairo_pattern_add_color_stop_rgba(halo, 0.16, r, g, b, 0.78);
    cairo_pattern_add_color_stop_rgba(halo, 0.42, r * 0.85, g * 0.92, b * 0.6, 0.34);
    cairo_pattern_add_color_stop_rgba(halo, 0.75, r * 0.7, g * 0.85, b * 0.4, 0.08);
    cairo_pattern_add_color_stop_rgba(halo, 1.0, r, g, b, 0.0);
    cairo_set_source(cr, halo);
    cairo_arc(cr, cx, cy, 22.0, 0.0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(halo);

    // Subtle tiny cross shimmer
    cairo_set_source_rgba(cr, 1.0, 1.0, 0.90, 0.42);
    cairo_set_line_width(cr, 0.85);
    cairo_move_to(cr, cx - 5.5, cy);
    cairo_line_to(cr, cx + 5.5, cy);
    cairo_move_to(cr, cx, cy - 5.5);
    cairo_line_to(cr, cx, cy + 5.5);
    cairo_stroke(cr);

    // Bright incandescent center
    cairo_set_source_rgba(cr, 1.0, 1.0, 0.96, 0.98);
    cairo_arc(cr, cx, cy, 2.2, 0.0, 2.0 * M_PI);
    cairo_fill(cr);

    cairo_destroy(cr);
    return surf;
}

static cairo_surface_t* create_dandelion_sprite(int dim) {
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, dim, dim);
    cairo_t *cr = cairo_create(surf);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_GRAY);

    double cx = dim * 0.5;
    double cy = dim * 0.5;
    double sc = dim / 40.0;

    cairo_save(cr);
    cairo_translate(cr, cx, cy);
    cairo_scale(cr, sc, sc);

    // Soft airy puff aura around the pappus crown
    cairo_pattern_t *aura = cairo_pattern_create_radial(0.0, -5.5, 1.0, 0.0, -5.5, 13.0);
    cairo_pattern_add_color_stop_rgba(aura, 0.0, 1.0, 1.0, 0.96, 0.24);
    cairo_pattern_add_color_stop_rgba(aura, 0.55, 1.0, 0.98, 0.92, 0.10);
    cairo_pattern_add_color_stop_rgba(aura, 1.0, 1.0, 0.98, 0.92, 0.0);
    cairo_set_source(cr, aura);
    cairo_arc(cr, 0.0, -5.5, 13.0, 0.0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(aura);

    // Delicate fan of 7 curved pappus filaments from crown apex (0, -2.5)
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_source_rgba(cr, 1.0, 0.99, 0.95, 0.86);
    cairo_set_line_width(cr, 0.85);
    const double angles[7] = { -1.15, -0.78, -0.40, 0.0, 0.40, 0.78, 1.15 };
    const double lens[7]   = {  8.8,  10.2,  11.0, 11.4, 11.0, 10.2,  8.8 };
    for (int i = 0; i < 7; i++) {
        double a = angles[i] - M_PI * 0.5;
        double ex = cos(a) * lens[i];
        double ey = -2.5 + sin(a) * lens[i];
        double ctrl_x = ex * 0.55;
        double ctrl_y = -2.5 + sin(a) * (lens[i] * 0.35);
        cairo_move_to(cr, 0.0, -2.5);
        cairo_curve_to(cr, ctrl_x * 0.5, ctrl_y, ctrl_x, ey * 0.82, ex, ey);
        cairo_stroke(cr);
    }

    // Slender beak stalk connecting pappus to achene seed
    cairo_set_source_rgba(cr, 0.96, 0.94, 0.86, 0.88);
    cairo_set_line_width(cr, 1.0);
    cairo_move_to(cr, 0.0, -2.5);
    cairo_line_to(cr, 0.0, 6.2);
    cairo_stroke(cr);

    // Warm golden-brown achene seed teardrop at bottom
    cairo_save(cr);
    cairo_translate(cr, 0.0, 7.6);
    cairo_scale(cr, 0.62, 1.25);
    cairo_set_source_rgba(cr, 0.82, 0.66, 0.36, 0.96);
    cairo_arc(cr, 0.0, 0.0, 1.7, 0.0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_restore(cr);

    cairo_restore(cr);
    cairo_destroy(cr);
    return surf;
}

static cairo_surface_t* create_pollen_sprite(void) {
    const int size = 16;
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, size, size);
    cairo_t *cr = cairo_create(surf);

    cairo_pattern_t *pat = cairo_pattern_create_radial(8.0, 8.0, 0.3, 8.0, 8.0, 7.5);
    cairo_pattern_add_color_stop_rgba(pat, 0.0, 1.0, 0.98, 0.80, 0.92);
    cairo_pattern_add_color_stop_rgba(pat, 0.35, 1.0, 0.88, 0.40, 0.45);
    cairo_pattern_add_color_stop_rgba(pat, 1.0, 1.0, 0.84, 0.25, 0.0);
    cairo_set_source(cr, pat);
    cairo_arc(cr, 8.0, 8.0, 7.5, 0.0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(pat);

    cairo_destroy(cr);
    return surf;
}

static cairo_surface_t* create_butterfly_wing_sprite(int species) {
    // Draws the right-side wing pair (attached along x=3.0, vertical center y=32.0)
    const int w = 48, h = 64;
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    cairo_t *cr = cairo_create(surf);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_GRAY);

    double r1 = 0.98, g1 = 0.50, b1 = 0.12; // Base wing color
    double r2 = 0.99, g2 = 0.78, b2 = 0.22; // Inner highlight
    double rim_r = 0.12, rim_g = 0.09, rim_b = 0.08;

    if (species == 1) {
        // Morpho sky blue
        r1 = 0.14; g1 = 0.58; b1 = 0.98;
        r2 = 0.42; g2 = 0.88; b2 = 1.00;
        rim_r = 0.08; rim_g = 0.12; rim_b = 0.26;
    } else if (species == 2) {
        // Brimstone sunlit lemon
        r1 = 0.96; g1 = 0.88; b1 = 0.22;
        r2 = 1.00; g2 = 0.98; b2 = 0.58;
        rim_r = 0.62; rim_g = 0.66; rim_b = 0.16;
    } else if (species == 3) {
        // Lilac fritillary
        r1 = 0.82; g1 = 0.48; b1 = 0.94;
        r2 = 0.98; g2 = 0.78; b2 = 0.96;
        rim_r = 0.26; rim_g = 0.12; rim_b = 0.34;
    }

    cairo_save(cr);
    cairo_translate(cr, 3.0, 32.0);

    // Forewing (upper large wing)
    cairo_new_path(cr);
    cairo_move_to(cr, 0.0, -3.0);
    cairo_curve_to(cr, 12.0, -26.0, 34.0, -29.0, 41.0, -16.0);
    cairo_curve_to(cr, 42.0, -5.0, 30.0, 4.0, 0.0, 3.0);
    cairo_close_path(cr);

    cairo_pattern_t *fg = cairo_pattern_create_linear(0.0, 0.0, 40.0, -18.0);
    cairo_pattern_add_color_stop_rgba(fg, 0.0, r2, g2, b2, 0.96);
    cairo_pattern_add_color_stop_rgba(fg, 0.68, r1, g1, b1, 0.94);
    cairo_pattern_add_color_stop_rgba(fg, 1.0, rim_r, rim_g, rim_b, 0.95);
    cairo_set_source(cr, fg);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(fg);
    cairo_set_source_rgba(cr, rim_r, rim_g, rim_b, 0.85);
    cairo_set_line_width(cr, 1.8);
    cairo_stroke(cr);

    // Hindwing (lower scalloped wing)
    cairo_new_path(cr);
    cairo_move_to(cr, 0.0, 2.0);
    cairo_curve_to(cr, 25.0, 2.0, 33.0, 14.0, 24.0, 25.0);
    cairo_curve_to(cr, 14.0, 29.0, 3.0, 22.0, 0.0, 10.0);
    cairo_close_path(cr);

    cairo_pattern_t *hg = cairo_pattern_create_linear(0.0, 2.0, 26.0, 24.0);
    cairo_pattern_add_color_stop_rgba(hg, 0.0, r2, g2, b2, 0.95);
    cairo_pattern_add_color_stop_rgba(hg, 0.72, r1, g1, b1, 0.92);
    cairo_pattern_add_color_stop_rgba(hg, 1.0, rim_r, rim_g, rim_b, 0.94);
    cairo_set_source(cr, hg);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(hg);
    cairo_set_source_rgba(cr, rim_r, rim_g, rim_b, 0.82);
    cairo_set_line_width(cr, 1.5);
    cairo_stroke(cr);

    // Delicate wing veins
    cairo_set_source_rgba(cr, rim_r, rim_g, rim_b, 0.45);
    cairo_set_line_width(cr, 0.85);
    cairo_move_to(cr, 2.0, -2.0);
    cairo_line_to(cr, 34.0, -14.0);
    cairo_move_to(cr, 2.0, -1.0);
    cairo_line_to(cr, 32.0, -5.0);
    cairo_move_to(cr, 2.0, 4.0);
    cairo_line_to(cr, 21.0, 17.0);
    cairo_move_to(cr, 2.0, 6.0);
    cairo_line_to(cr, 13.0, 21.0);
    cairo_stroke(cr);

    // Decorative spots / rim pearls
    if (species == 0 || species == 1 || species == 3) {
        cairo_set_source_rgba(cr, 1.0, 0.98, 0.92, 0.85);
        cairo_arc(cr, 36.0, -14.0, 1.5, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_arc(cr, 34.0, -8.5, 1.2, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_arc(cr, 24.0, 18.0, 1.2, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
    } else {
        // Brimstone warm orange eyespot
        cairo_set_source_rgba(cr, 0.96, 0.56, 0.14, 0.88);
        cairo_arc(cr, 21.0, -10.5, 2.3, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_arc(cr, 14.0, 14.5, 1.8, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
    }

    cairo_restore(cr);
    cairo_destroy(cr);
    return surf;
}

static cairo_surface_t* create_flower_head_sprite(int kind) {
    const int dim = 36;
    const double cx = 18.0, cy = 18.0;
    const double s = 12.5;
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, dim, dim);
    cairo_t *cr = cairo_create(surf);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_GRAY);

    cairo_translate(cr, cx, cy);

    if (kind == 0) {
        // White Daisy: two layered petal rings + warm golden-amber textured center
        for (int p = 0; p < 12; p++) {
            double ang = p * (2.0 * M_PI / 12.0);
            cairo_save(cr);
            cairo_rotate(cr, ang);
            cairo_move_to(cr, 0.0, 0.0);
            cairo_curve_to(cr, -s * 0.21, -s * 0.45, -s * 0.17, -s * 0.98, 0.0, -s * 1.04);
            cairo_curve_to(cr, s * 0.17, -s * 0.98, s * 0.21, -s * 0.45, 0.0, 0.0);
            cairo_close_path(cr);
            if (p % 2 == 0) {
                cairo_set_source_rgba(cr, 0.99, 0.99, 1.00, 0.97);
            } else {
                cairo_set_source_rgba(cr, 0.92, 0.94, 0.98, 0.94);
            }
            cairo_fill_preserve(cr);
            cairo_set_source_rgba(cr, 0.72, 0.78, 0.88, 0.36);
            cairo_set_line_width(cr, 0.6);
            cairo_stroke(cr);
            cairo_restore(cr);
        }
        cairo_pattern_t *cg = cairo_pattern_create_radial(-1.2, -1.2, 0.4, 0.0, 0.0, s * 0.36);
        cairo_pattern_add_color_stop_rgba(cg, 0.0, 1.00, 0.94, 0.45, 1.0);
        cairo_pattern_add_color_stop_rgba(cg, 0.65, 0.98, 0.76, 0.12, 1.0);
        cairo_pattern_add_color_stop_rgba(cg, 1.0, 0.86, 0.56, 0.06, 1.0);
        cairo_set_source(cr, cg);
        cairo_arc(cr, 0.0, 0.0, s * 0.36, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(cg);
    } else if (kind == 1) {
        // Vibrant Yellow Dandelion
        for (int p = 0; p < 16; p++) {
            double ang = p * (2.0 * M_PI / 16.0);
            cairo_save(cr);
            cairo_rotate(cr, ang);
            cairo_move_to(cr, -s * 0.09, 0.0);
            cairo_line_to(cr, -s * 0.13, -s * 0.94);
            cairo_line_to(cr, 0.0, -s * 1.04);
            cairo_line_to(cr, s * 0.13, -s * 0.94);
            cairo_line_to(cr, s * 0.09, 0.0);
            cairo_close_path(cr);
            cairo_set_source_rgba(cr, (p % 2 == 0) ? 1.0 : 0.96, (p % 2 == 0) ? 0.88 : 0.74, 0.10, 0.96);
            cairo_fill(cr);
            cairo_restore(cr);
        }
        cairo_set_source_rgba(cr, 0.94, 0.64, 0.08, 0.98);
        cairo_arc(cr, 0.0, 0.0, s * 0.30, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
    } else if (kind == 2) {
        // Fluffy White Dandelion Seedhead
        cairo_set_source_rgba(cr, 0.22, 0.58, 0.22, 0.95);
        cairo_arc(cr, 0.0, s * 0.15, s * 0.24, 0.0, M_PI);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, 0.86, 0.84, 0.70, 0.95);
        cairo_arc(cr, 0.0, 0.0, s * 0.24, 0.0, 2.0 * M_PI);
        cairo_fill(cr);

        cairo_pattern_t *puff = cairo_pattern_create_radial(0.0, 0.0, s * 0.15, 0.0, 0.0, s * 1.15);
        cairo_pattern_add_color_stop_rgba(puff, 0.0, 1.0, 1.0, 0.98, 0.54);
        cairo_pattern_add_color_stop_rgba(puff, 0.65, 0.98, 0.98, 0.96, 0.44);
        cairo_pattern_add_color_stop_rgba(puff, 1.0, 1.0, 1.0, 1.0, 0.0);
        cairo_set_source(cr, puff);
        cairo_arc(cr, 0.0, 0.0, s * 1.15, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(puff);

        cairo_set_source_rgba(cr, 1.0, 1.0, 0.98, 0.84);
        cairo_set_line_width(cr, 0.78);
        for (int k = 0; k < 16; k++) {
            double a = (double)k * (2.0 * M_PI / 16.0);
            double rx = cos(a) * s * 1.04;
            double ry = sin(a) * s * 1.04;
            cairo_move_to(cr, cos(a) * s * 0.20, sin(a) * s * 0.20);
            cairo_line_to(cr, rx, ry);
            cairo_stroke(cr);
            cairo_arc(cr, rx * 0.92, ry * 0.92, 0.95, 0.0, 2.0 * M_PI);
            cairo_fill(cr);
        }
    } else if (kind == 3) {
        // Meadow Azure/Violet Cornflower
        for (int p = 0; p < 9; p++) {
            double ang = p * (2.0 * M_PI / 9.0);
            cairo_save(cr);
            cairo_rotate(cr, ang);
            cairo_move_to(cr, 0.0, 0.0);
            cairo_line_to(cr, -s * 0.24, -s * 0.88);
            cairo_line_to(cr, -s * 0.07, -s * 0.72);
            cairo_line_to(cr, 0.0, -s * 1.00);
            cairo_line_to(cr, s * 0.07, -s * 0.72);
            cairo_line_to(cr, s * 0.24, -s * 0.88);
            cairo_close_path(cr);
            cairo_pattern_t *cp = cairo_pattern_create_linear(0.0, 0.0, 0.0, -s);
            cairo_pattern_add_color_stop_rgba(cp, 0.0, 0.28, 0.36, 0.88, 0.96);
            cairo_pattern_add_color_stop_rgba(cp, 0.7, 0.46, 0.62, 1.00, 0.95);
            cairo_pattern_add_color_stop_rgba(cp, 1.0, 0.68, 0.76, 1.00, 0.92);
            cairo_set_source(cr, cp);
            cairo_fill(cr);
            cairo_pattern_destroy(cp);
            cairo_restore(cr);
        }
        cairo_set_source_rgba(cr, 0.16, 0.18, 0.52, 0.98);
        cairo_arc(cr, 0.0, 0.0, s * 0.28, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, 0.72, 0.66, 0.96, 0.85);
        cairo_arc(cr, -s * 0.07, -s * 0.07, s * 0.10, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
    } else {
        // Kind 4: Bare blown dandelion receptacle with 2 tiny stray wisps
        cairo_set_source_rgba(cr, 0.22, 0.58, 0.22, 0.95);
        cairo_arc(cr, 0.0, s * 0.14, s * 0.24, 0.0, M_PI);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, 0.86, 0.84, 0.70, 0.95);
        cairo_arc(cr, 0.0, 0.0, s * 0.24, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, 1.0, 1.0, 0.96, 0.65);
        cairo_set_line_width(cr, 0.75);
        cairo_move_to(cr, -s * 0.14, -s * 0.14);
        cairo_line_to(cr, -s * 0.45, -s * 0.52);
        cairo_move_to(cr, s * 0.12, -s * 0.16);
        cairo_line_to(cr, s * 0.36, -s * 0.54);
        cairo_stroke(cr);
    }

    cairo_destroy(cr);
    return surf;
}

static SummerParticle* alloc_summer_burst_slot(SummerState *st, float height) {
    for (int i = st->active_particles_count; i < MAX_SUMMER_PARTICLES; i++) {
        if (!st->particles[i].active) return &st->particles[i];
    }
    for (int i = 0; i < st->active_particles_count; i++) {
        if (st->particles[i].y < 50.0f || st->particles[i].y > height) {
            return &st->particles[i];
        }
    }
    return NULL;
}

static void release_dandelion_puffs(SummerState *st, float x, float y, int count, float wind_x, float base_vy) {
    for (int i = 0; i < count; i++) {
        SummerParticle *p = alloc_summer_burst_slot(st, 2000.0f);
        if (!p) break;
        p->active = true;
        p->type = 0;
        p->variant = i % 3;
        p->x = x + sswi_randf(-5.0f, 5.0f);
        p->y = y + sswi_randf(-5.0f, 5.0f);
        p->radius = 9.0f + p->variant * 2.5f;
        p->base_speed = sswi_randf(0.65f, 1.15f);
        p->pulse_phase = sswi_randf(0.0f, 6.283f);
        p->pulse_speed = sswi_randf(1.2f, 2.4f);
        p->angle = sswi_randf(-0.4f, 0.4f);
        p->angular_vel = sswi_randf(-2.5f, 2.5f);
        p->alpha = sswi_randf(0.78f, 0.95f);
        p->r = 1.0f; p->g = 0.99f; p->b = 0.92f;

        float spread = sswi_randf(-0.65f, 0.65f);
        p->vx = sinf(spread) * sswi_randf(80.0f, 190.0f) + wind_x * 1.4f;
        p->vy = -cosf(spread) * sswi_randf(0.75f, 1.15f) * base_vy;
    }
}

static SeasonInstance* summer_create(int width, int height, float bar_y, int bar_h) {
    SeasonInstance *inst = (SeasonInstance*)calloc(1, sizeof(SeasonInstance));
    SummerState *st = (SummerState*)calloc(1, sizeof(SummerState));
    inst->ops = &g_summer_ops;
    inst->priv = st;
    inst->width = width;
    inst->height = height;
    inst->bar_y = bar_y;
    inst->target_bar_y = bar_y;
    inst->bar_h = bar_h;

    st->bed_tile = create_summer_bed_tile();
    st->firefly_sprites[0] = create_firefly_sprite(0);
    st->firefly_sprites[1] = create_firefly_sprite(1);
    st->dandelion_sprites[0] = create_dandelion_sprite(28);
    st->dandelion_sprites[1] = create_dandelion_sprite(36);
    st->dandelion_sprites[2] = create_dandelion_sprite(44);
    st->pollen_sprite = create_pollen_sprite();
    for (int s = 0; s < 4; s++) {
        st->butterfly_wing_sprites[s] = create_butterfly_wing_sprite(s);
    }
    for (int k = 0; k < 5; k++) {
        st->flower_head_sprites[k] = create_flower_head_sprite(k);
    }

    st->bar_len = width > 0 ? width : 1920;
    st->bar_grass = (float*)calloc(st->bar_len, sizeof(float));
    for (int x = 0; x < st->bar_len; x++) {
        float wave = sinf((float)x * 0.022f) * 1.1f + cosf((float)x * 0.058f) * 0.65f + 4.4f;
        st->bar_grass[x] = fmaxf(2.8f, wave);
    }

    int count = g_config.max_flakes;
    if (count < 25) count = 25;
    if (count > MAX_SUMMER_PARTICLES) count = MAX_SUMMER_PARTICLES;
    st->active_particles_count = count;
    for (int i = 0; i < count; i++) {
        init_summer_particle(&st->particles[i], width, height, true, g_config.summer_mode);
    }

    int bcount = (g_config.summer_mode == 2) ? 3 : ((g_config.summer_mode == 1) ? 12 : 8);
    st->active_butterflies_count = bcount;
    for (int i = 0; i < bcount; i++) {
        init_butterfly(&st->butterflies[i], width, bar_y, false);
    }

    // Seed cheerful wildflowers along the dock bed
    if (bar_y > 0 && bar_y < (float)height && g_config.snow_accumulation) {
        int initial_flowers = width / 95;
        if (initial_flowers < 8) initial_flowers = 8;
        if (initial_flowers > 24) initial_flowers = 24;
        for (int i = 0; i < initial_flowers; i++) {
            float fx = ((float)i + sswi_randf(0.15f, 0.85f)) * ((float)width / (float)initial_flowers);
            init_flower(&st->flowers[i], fx, true);
        }
        st->flower_head = initial_flowers % MAX_SUMMER_FLOWERS;
    }

    return inst;
}

static void summer_update(SeasonInstance *inst, double dt, const AppConfig *cfg) {
    if (!inst || !inst->priv) return;
    SummerState *st = (SummerState*)inst->priv;
    float fdt = (float)dt;
    if (fdt > 0.1f) fdt = 0.1f;
    st->elapsed_time += fdt;

    if (fabsf(inst->target_bar_y - inst->bar_y) > 0.1f) {
        inst->bar_y += (inst->target_bar_y - inst->bar_y) * (1.0f - expf(-8.0f * fdt));
    }

    int target_count = (cfg->max_flakes * 2) / 3;
    if (target_count < 20) target_count = 20;
    if (target_count > MAX_SUMMER_PARTICLES) target_count = MAX_SUMMER_PARTICLES;
    if (target_count > st->active_particles_count) {
        for (int i = st->active_particles_count; i < target_count; i++) {
            if (!st->particles[i].active) {
                init_summer_particle(&st->particles[i], inst->width, inst->height, true, cfg->summer_mode);
            }
        }
    }
    st->active_particles_count = target_count;

    int target_b = (cfg->summer_mode == 2) ? 3 : ((cfg->summer_mode == 1) ? 13 : 8);
    if (cfg->density >= 5 && cfg->summer_mode != 2) target_b += 3;
    if (target_b > MAX_SUMMER_BUTTERFLIES) target_b = MAX_SUMMER_BUTTERFLIES;
    if (target_b > st->active_butterflies_count) {
        for (int i = st->active_butterflies_count; i < target_b; i++) {
            if (!st->butterflies[i].active) {
                init_butterfly(&st->butterflies[i], inst->width, inst->bar_y, true);
            }
        }
    }
    st->active_butterflies_count = target_b;

    float wind_x = cfg->wind * 34.0f;
    float speed = cfg->speed_factor > 0.1f ? cfg->speed_factor : 1.0f;
    float limit_y = inst->bar_y > 0 ? inst->bar_y : (float)inst->height;

    // 1. Update Wind Sweep Wave (warm summer breeze)
    if (st->sweep_active) {
        st->sweep_x += st->sweep_dir * st->sweep_speed * fdt;
        st->sweep_wave_phase += 10.5f * fdt;

        // Bend grass down briefly as gust passes and smoothly bounce back
        if (st->bar_grass) {
            int ix0 = (int)(st->sweep_x - 130.0f);
            int ix1 = (int)(st->sweep_x + 95.0f);
            for (int cx = ix0; cx <= ix1; cx++) {
                if (cx >= 0 && cx < st->bar_len) {
                    float dist_w = fabsf((float)cx - st->sweep_x);
                    if (dist_w < 85.0f) {
                        st->bar_grass[cx] = fmaxf(1.8f, st->bar_grass[cx] - 8.5f * fdt);
                    }
                }
            }
        }

        // Gust bends flowers and blows seeds off fluffy dandelions
        for (int i = 0; i < MAX_SUMMER_FLOWERS; i++) {
            SummerFlower *fl = &st->flowers[i];
            if (!fl->active) continue;
            float dx = fl->x - st->sweep_x;
            if (dx > -70.0f && dx < 90.0f) {
                fl->sway_vel += st->sweep_dir * 8.5f * fdt;
                if (fl->kind == 2 && fl->seed_puffs > 0 && fl->grow > 0.85f && fabsf(dx) < 35.0f) {
                    int release = fl->seed_puffs;
                    fl->seed_puffs = 0;
                    fl->regrow_timer = sswi_randf(10.0f, 18.0f);
                    float top_y = limit_y - fl->stem_h * fl->grow;
                    release_dandelion_puffs(st, fl->x, top_y, release + 3, 95.0f * st->sweep_dir, 260.0f);
                }
            }
        }

        // Gust sweeps nearby butterflies & air particles forward
        for (int i = 0; i < st->active_butterflies_count; i++) {
            SummerButterfly *b = &st->butterflies[i];
            if (!b->active) continue;
            float dx = b->x - st->sweep_x;
            float dy = b->y - limit_y;
            if (fabsf(dx) < 150.0f && dy > -140.0f && dy < 20.0f) {
                b->perched = false;
                b->perch_cooldown = 3.0f;
                b->vx += st->sweep_dir * 180.0f * fdt;
                b->vy -= 140.0f * fdt;
            }
        }

        for (int i = 0; i < MAX_SUMMER_PARTICLES; i++) {
            SummerParticle *p = &st->particles[i];
            if (!p->active) continue;
            float dx = p->x - st->sweep_x;
            float dy = p->y - limit_y;
            if (dx > -120.0f && dx < 120.0f && dy > -130.0f && dy < 20.0f) {
                p->vx += st->sweep_dir * 145.0f * fdt;
                p->vy -= 120.0f * fdt;
            }
        }

        if ((st->sweep_dir > 0 && st->sweep_x > inst->width + 260.0f) ||
            (st->sweep_dir < 0 && st->sweep_x < -260.0f)) {
            st->sweep_active = false;
        }
    }

    // 2. Smoothly restore meadow grass height when foliage_bed & accumulation are enabled
    if (st->bar_grass && cfg->snow_accumulation && cfg->foliage_bed) {
        for (int x = 0; x < st->bar_len; x++) {
            float target = sinf((float)x * 0.022f) * 1.1f + cosf((float)x * 0.058f) * 0.65f + 4.4f;
            if (target < 2.8f) target = 2.8f;
            if (st->bar_grass[x] > 0.05f && st->bar_grass[x] < target) {
                st->bar_grass[x] += (target - st->bar_grass[x]) * fminf(1.0f, 1.2f * fdt);
            }
        }
    }

    // 3. Update meadow flowers (growth, wind sway spring, dandelion seedhead regrow)
    st->puff_spawn_timer += fdt;
    bool try_ambient_puff = (st->puff_spawn_timer > 3.8f);
    if (try_ambient_puff) st->puff_spawn_timer = 0.0f;

    for (int i = 0; i < MAX_SUMMER_FLOWERS; i++) {
        SummerFlower *fl = &st->flowers[i];
        if (!fl->active) continue;

        if (fl->grow < 1.0f) {
            fl->grow += 0.85f * fdt;
            if (fl->grow > 1.0f) fl->grow = 1.0f;
        }

        fl->sway_phase += (1.3f + 0.5f * fabsf(cfg->wind)) * fdt;
        float wind_target = cfg->wind * 0.14f + sinf(fl->sway_phase + fl->x * 0.015f) * (0.06f + 0.05f * fabsf(cfg->wind));

        if (st->pointer_down) {
            float dx = fl->x - st->drag_cur_x;
            float dy = (limit_y - fl->stem_h * 0.5f) - st->drag_cur_y;
            float d2 = dx * dx + dy * dy;
            if (d2 < 3600.0f) {
                float push = (dx >= 0.0f ? 1.0f : -1.0f) * (1.0f - sqrtf(d2) / 60.0f) * 0.45f;
                wind_target += push;
            }
        }

        // Damped harmonic spring for natural flower stem swaying
        float spring_f = (wind_target - fl->sway_angle) * 18.0f;
        fl->sway_vel += spring_f * fdt;
        fl->sway_vel *= expf(-3.8f * fdt);
        fl->sway_angle += fl->sway_vel * fdt;
        if (fl->sway_angle > 0.75f) fl->sway_angle = 0.75f;
        if (fl->sway_angle < -0.75f) fl->sway_angle = -0.75f;

        if (fl->kind == 2) {
            if (fl->seed_puffs == 0) {
                fl->regrow_timer -= fdt;
                if (fl->regrow_timer <= 0.0f) {
                    fl->seed_puffs = 8;
                    fl->grow = 0.25f; // Blooms back up cleanly
                }
            } else if (try_ambient_puff && fabsf(cfg->wind) > 0.4f && (i % 3 == 0)) {
                try_ambient_puff = false;
                if (fl->seed_puffs > 2) fl->seed_puffs--;
                float top_y = limit_y - fl->stem_h * fl->grow;
                release_dandelion_puffs(st, fl->x, top_y, 1, wind_x, 85.0f);
            }
        }
    }

    // 4. Update airborne particles (dandelion fluffs, fireflies, golden pollen)
    float vx_drag = expf(-1.2f * fdt);
    for (int i = 0; i < MAX_SUMMER_PARTICLES; i++) {
        SummerParticle *p = &st->particles[i];
        if (!p->active) continue;

        p->pulse_phase += p->pulse_speed * fdt;

        if (p->type == 1) {
            // Firefly organic drifting + glowing pulse
            float wander_x = sinf(st->elapsed_time * 1.35f + (float)i * 0.73f) * 28.0f;
            float wander_y = cosf(st->elapsed_time * 1.15f + (float)i * 0.57f) * 20.0f;
            p->vx *= vx_drag;
            p->x += (p->vx + wander_x + wind_x * 0.35f) * speed * fdt;
            p->y += (p->vy * 0.3f + wander_y) * speed * fdt;
            p->vy *= vx_drag;

            p->alpha = 0.28f + 0.72f * (0.5f + 0.5f * sinf(p->pulse_phase));

            if (cfg->summer_mode == 1 && p->alpha < 0.32f) {
                if (i < st->active_particles_count) {
                    init_summer_particle(p, inst->width, inst->height, false, cfg->summer_mode);
                } else {
                    p->active = false;
                }
                continue;
            }

            if (p->x < -25.0f) p->x = (float)inst->width + 15.0f;
            if (p->x > (float)inst->width + 25.0f) p->x = -15.0f;
            if (p->y < 40.0f) p->y = fmaxf(80.0f, limit_y - 60.0f);
            if (p->y > limit_y - 6.0f) p->y = 90.0f;

            if (i >= st->active_particles_count) p->active = false;
        } else {
            // Dandelion fluff / pollen aerodynamic float
            float term_vy = p->base_speed * ((p->type == 0) ? 22.0f : 15.0f) * speed;
            if (p->vy < term_vy) {
                p->vy += 320.0f * fdt;
                if (p->vy > term_vy) p->vy = term_vy;
            } else if (p->vy > term_vy) {
                p->vy += (term_vy - p->vy) * fminf(1.0f, 2.8f * fdt);
            }
            p->vx *= vx_drag;

            float sway = sinf(p->pulse_phase) * ((p->type == 0) ? 20.0f : 12.0f);
            p->x += (p->vx + wind_x + sway) * fdt;
            p->y += p->vy * fdt;

            if (p->type == 0) {
                p->angle = sinf(p->pulse_phase * 0.8f) * 0.28f + atan2f(p->vx + wind_x, 180.0f) * 0.4f;
            } else {
                p->alpha = 0.28f + 0.42f * (0.5f + 0.5f * sinf(p->pulse_phase));
            }

            if (p->y > limit_y - 2.0f || p->x < -40.0f || p->x > (float)inst->width + 40.0f || p->y < -120.0f) {
                if (i < st->active_particles_count) {
                    init_summer_particle(p, inst->width, inst->height, false, cfg->summer_mode);
                } else {
                    p->active = false;
                }
            }
        }

        // Mouse pointer gentle scatter
        if (st->pointer_down) {
            float dx = p->x - st->drag_cur_x;
            float dy = p->y - st->drag_cur_y;
            float dist_sq = dx * dx + dy * dy;
            if (dist_sq < 22500.0f && dist_sq > 1.0f) {
                float dist = sqrtf(dist_sq);
                float repel = (1.0f - dist / 150.0f) * 185.0f;
                p->x += (dx / dist) * repel * fdt;
                p->y += (dy / dist) * repel * fdt;
            }
        }
    }

    // 5. Update animated butterflies (flight paths + perching on flowers)
    for (int i = 0; i < MAX_SUMMER_BUTTERFLIES; i++) {
        SummerButterfly *b = &st->butterflies[i];
        if (!b->active) continue;

        if (i >= st->active_butterflies_count) {
            b->active = false;
            continue;
        }

        if (b->perched) {
            b->wing_phase += 3.2f * fdt; // Gentle resting wing fan
            b->perch_timer -= fdt;

            if (b->perch_flower_idx >= 0 && b->perch_flower_idx < MAX_SUMMER_FLOWERS &&
                st->flowers[b->perch_flower_idx].active) {
                SummerFlower *fl = &st->flowers[b->perch_flower_idx];
                float ease = summer_ease_out_cubic(fl->grow);
                float bend = sinf(fl->sway_angle) * fl->stem_h * ease * 0.45f;
                b->x = fl->x + bend;
                b->y = limit_y - fl->stem_h * ease + 2.0f;
                b->angle = fl->sway_angle * 0.6f;
            } else {
                b->perched = false;
            }

            // Startle if cursor or sweep is near
            if (st->pointer_down) {
                float dx = b->x - st->drag_cur_x;
                float dy = b->y - st->drag_cur_y;
                if (dx * dx + dy * dy < 8000.0f) b->perch_timer = 0.0f;
            }

            if (b->perch_timer <= 0.0f) {
                b->perched = false;
                b->perch_cooldown = sswi_randf(4.5f, 10.0f);
                b->vx = sswi_randf(-55.0f, 55.0f) + wind_x * 0.4f;
                if (fabsf(b->vx) < 25.0f) b->vx = (b->vx >= 0 ? 35.0f : -35.0f);
                b->vy = -sswi_randf(45.0f, 80.0f);
            }
        } else {
            b->wing_phase += b->wing_speed * fdt;
            b->wander_phase += b->wander_speed * fdt;
            if (b->perch_cooldown > 0.0f) b->perch_cooldown -= fdt;

            // Flapping lift + organic flutter steering
            float target_vx = cosf(b->wander_phase * 0.45f + (float)i) * b->base_speed + wind_x * 0.25f;
            float target_vy = sinf(b->wander_phase * 1.15f + (float)i * 1.7f) * 34.0f;

            // Keep gently within preferred flight altitude band above dock
            float ceiling_y = fmaxf(45.0f, limit_y - 430.0f);
            float floor_y = fmaxf(65.0f, limit_y - 22.0f);
            if (b->y < ceiling_y) target_vy += 45.0f;
            if (b->y > floor_y) target_vy -= 48.0f;

            // Attract to an available flower occasionally when cooldown finishes
            if (b->perch_cooldown <= 0.0f && cfg->snow_accumulation && limit_y < (float)inst->height - 5.0f) {
                int best_idx = -1;
                float best_d2 = 110.0f * 110.0f;
                for (int fi = 0; fi < MAX_SUMMER_FLOWERS; fi++) {
                    SummerFlower *fl = &st->flowers[fi];
                    if (!fl->active || fl->grow < 0.85f) continue;
                    float fy = limit_y - fl->stem_h;
                    float dx = fl->x - b->x;
                    float dy = fy - b->y;
                    float d2 = dx * dx + dy * dy;
                    if (d2 < best_d2) {
                        best_d2 = d2;
                        best_idx = fi;
                    }
                }
                if (best_idx >= 0) {
                    SummerFlower *fl = &st->flowers[best_idx];
                    float fx = fl->x;
                    float fy = limit_y - fl->stem_h * fl->grow;
                    float dx = fx - b->x;
                    float dy = fy - b->y;
                    float dist = sqrtf(dx * dx + dy * dy);
                    if (dist < 10.0f) {
                        b->perched = true;
                        b->perch_flower_idx = best_idx;
                        b->perch_timer = sswi_randf(2.4f, 5.2f);
                        b->vx = 0.0f;
                        b->vy = 0.0f;
                        continue;
                    } else {
                        target_vx = (dx / dist) * b->base_speed * 0.85f;
                        target_vy = (dy / dist) * b->base_speed * 0.85f;
                    }
                }
            }

            b->vx += (target_vx - b->vx) * fminf(1.0f, 2.2f * fdt);
            b->vy += (target_vy - b->vy) * fminf(1.0f, 2.6f * fdt);
            b->x += b->vx * speed * fdt;
            b->y += b->vy * speed * fdt;

            float desired_ang = atan2f(b->vy, b->vx) + (float)(M_PI * 0.5);
            float diff = desired_ang - b->angle;
            while (diff > (float)M_PI) diff -= (float)(2.0 * M_PI);
            while (diff < -(float)M_PI) diff += (float)(2.0 * M_PI);
            b->angle += diff * fminf(1.0f, 5.0f * fdt);

            if (b->x < -45.0f) b->x = (float)inst->width + 35.0f;
            if (b->x > (float)inst->width + 45.0f) b->x = -35.0f;

            if (st->pointer_down) {
                float dx = b->x - st->drag_cur_x;
                float dy = b->y - st->drag_cur_y;
                float d2 = dx * dx + dy * dy;
                if (d2 < 22500.0f && d2 > 1.0f) {
                    float d = sqrtf(d2);
                    b->vx += (dx / d) * 240.0f * fdt;
                    b->vy += ((dy / d) * 240.0f - 80.0f) * fdt;
                }
            }
        }
    }
}

/* --- Flower Rendering --- */

static void render_flower(cairo_t *cr, const SummerState *st, const SummerFlower *fl, float bar_y) {
    float ease = summer_ease_out_cubic(fl->grow);
    if (ease <= 0.03f) return;

    float h = fl->stem_h * ease;
    float base_x = fl->x;
    float base_y = bar_y + 1.5f;
    float bend_x = sinf(fl->sway_angle) * h * 0.45f;
    float top_x = base_x + bend_x;
    float top_y = bar_y - h;

    // 1. Curved green stem
    cairo_set_source_rgba(cr, 0.20, 0.62, 0.22, 0.94);
    cairo_set_line_width(cr, 1.85);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_move_to(cr, base_x, base_y);
    cairo_curve_to(cr, base_x + bend_x * 0.15, base_y - h * 0.38,
                   base_x + bend_x * 0.55, base_y - h * 0.72,
                   top_x, top_y);
    cairo_stroke(cr);

    // 2. Small pair of basal leaves
    if (ease > 0.35f) {
        double leaf_sc = ease;
        cairo_save(cr);
        cairo_translate(cr, base_x + bend_x * 0.12, base_y - h * 0.28);
        cairo_set_source_rgba(cr, 0.22, 0.66, 0.24, 0.92);
        cairo_move_to(cr, 0.0, 0.0);
        cairo_curve_to(cr, -4.5 * leaf_sc, -3.5 * leaf_sc, -8.5 * leaf_sc, -5.0 * leaf_sc, -10.0 * leaf_sc, -2.5 * leaf_sc);
        cairo_curve_to(cr, -6.5 * leaf_sc, 0.2 * leaf_sc, -2.5 * leaf_sc, 0.8 * leaf_sc, 0.0, 0.0);
        cairo_close_path(cr);
        cairo_fill(cr);

        cairo_move_to(cr, 0.0, -1.5);
        cairo_curve_to(cr, 4.5 * leaf_sc, -4.5 * leaf_sc, 8.0 * leaf_sc, -5.5 * leaf_sc, 9.5 * leaf_sc, -3.2 * leaf_sc);
        cairo_curve_to(cr, 6.0 * leaf_sc, -0.5 * leaf_sc, 2.5 * leaf_sc, -0.4 * leaf_sc, 0.0, -1.5);
        cairo_close_path(cr);
        cairo_fill(cr);
        cairo_restore(cr);
    }

    // 3. Cached HD blossom / seedhead sprite at top
    int sprite_idx = fl->kind;
    if (fl->kind == 2 && fl->seed_puffs <= 0) {
        sprite_idx = 4; // Bare blown dandelion receptacle
    }
    if (sprite_idx < 0 || sprite_idx > 4) sprite_idx = 0;

    cairo_surface_t *hs = st->flower_head_sprites[sprite_idx];
    if (hs) {
        double sc = ((double)fl->size * (double)ease) / 12.5;
        cairo_save(cr);
        cairo_translate(cr, top_x, top_y);
        cairo_rotate(cr, fl->sway_angle * 0.7 + fl->petal_rot * 0.15);
        cairo_scale(cr, sc, sc);
        cairo_set_source_surface(cr, hs, -18.0, -18.0);
        if (fl->kind == 2 && fl->seed_puffs > 0 && fl->seed_puffs < 8) {
            cairo_paint_with_alpha(cr, 0.45 + 0.55 * ((double)fl->seed_puffs / 8.0));
        } else {
            cairo_paint(cr);
        }
        cairo_restore(cr);
    }
}

/* --- Butterfly Rendering using cached wing sprite --- */

static void render_butterfly(cairo_t *cr, SummerState *st, const SummerButterfly *b, float limit_y) {
    if (!st->butterfly_wing_sprites[b->species]) return;

    float raw_flap = sinf(b->wing_phase);
    float flap = b->perched
        ? (0.32f + 0.62f * (0.5f + 0.5f * raw_flap))
        : (0.28f + 0.72f * fabsf(raw_flap));
    double sc = (double)b->size / 36.0;

    // Soft dock contact shadow when flying near panel or perched
    if (b->y > limit_y - 55.0f) {
        float dist_factor = 1.0f - fminf(1.0f, fmaxf(0.0f, (limit_y - b->y) / 55.0f));
        cairo_save(cr);
        cairo_translate(cr, (double)b->x, (double)(limit_y + 2.0f));
        cairo_scale(cr, sc * 22.0 * flap, sc * 5.5);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.22 * dist_factor);
        cairo_arc(cr, 0.0, 0.0, 1.0, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_restore(cr);
    }

    cairo_save(cr);
    cairo_translate(cr, (double)b->x, (double)b->y);
    cairo_rotate(cr, (double)b->angle);

    cairo_surface_t *wing_surf = st->butterfly_wing_sprites[b->species];

    // Right wing pair (scaled horizontally for 3D wing flap)
    cairo_save(cr);
    cairo_scale(cr, sc * (double)flap, sc);
    cairo_set_source_surface(cr, wing_surf, -3.0, -32.0);
    cairo_paint(cr);
    cairo_restore(cr);

    // Left mirrored wing pair
    cairo_save(cr);
    cairo_scale(cr, -sc * (double)flap, sc);
    cairo_set_source_surface(cr, wing_surf, -3.0, -32.0);
    cairo_paint(cr);
    cairo_restore(cr);

    // Slender butterfly thorax, abdomen & delicate antennae with subtle rim highlight
    cairo_set_source_rgba(cr, 0.28, 0.24, 0.22, 0.96);
    cairo_save(cr);
    cairo_scale(cr, sc * 1.45, sc * 6.8);
    cairo_arc(cr, 0.0, 0.2, 1.0, 0.0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_restore(cr);

    cairo_set_source_rgba(cr, 0.72, 0.66, 0.56, 0.55);
    cairo_set_line_width(cr, fmax(0.7, 1.3 * sc));
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_move_to(cr, 0.0, -6.0 * sc);
    cairo_curve_to(cr, -3.0 * sc, -12.0 * sc, -5.0 * sc, -15.0 * sc, -6.5 * sc, -16.5 * sc);
    cairo_move_to(cr, 0.0, -6.0 * sc);
    cairo_curve_to(cr, 3.0 * sc, -12.0 * sc, 5.0 * sc, -15.0 * sc, 6.5 * sc, -16.5 * sc);
    cairo_stroke(cr);

    cairo_restore(cr);
}

/* --- Main Summer Render --- */

static void summer_render(SeasonInstance *inst, cairo_t *cr) {
    if (!inst || !inst->priv) return;
    SummerState *st = (SummerState*)inst->priv;

    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_GRAY);

    float limit_y = inst->bar_y > 0 ? inst->bar_y : (float)inst->height;

    // 1. Lush meadow grass bed along the dock (when bed enabled)
    if (g_config.foliage_bed && inst->bar_y > 0 && inst->bar_y < (float)inst->height) {
        season_render_foliage_bed_tile(cr, st->bar_grass, st->bar_len, st->bed_tile,
                                       inst->bar_y, inst->width, 0.96f, 0.04, 0.16, 0.05);
    }

    // 2. Meadow flowers and fluffy dandelions on the dock
    if (inst->bar_y > 0 && inst->bar_y < (float)inst->height) {
        for (int i = 0; i < MAX_SUMMER_FLOWERS; i++) {
            SummerFlower *fl = &st->flowers[i];
            if (!fl->active) continue;
            render_flower(cr, st, fl, inst->bar_y);
        }
    }

    // 3. Warm summer wind sweep wave (tractor analogue)
    if (st->sweep_active) {
        season_render_wind_gust_themed(cr, st->sweep_x, inst->bar_y, st->sweep_wave_phase, st->sweep_dir, SSWI_GUST_SUMMER);
    }

    // 4. Cached air particles (golden pollen, dandelion seed parachutes, glowing fireflies)
    for (int i = 0; i < MAX_SUMMER_PARTICLES; i++) {
        SummerParticle *p = &st->particles[i];
        if (!p->active) continue;

        if (p->type == 1) {
            // Firefly rendered via pre-cached radial glow sprite
            cairo_surface_t *fs = st->firefly_sprites[p->variant & 1];
            if (fs) {
                double sc = (double)p->radius / 3.2;
                cairo_save(cr);
                cairo_translate(cr, (double)p->x, (double)p->y);
                cairo_scale(cr, sc, sc);
                cairo_set_source_surface(cr, fs, -24.0, -24.0);
                cairo_paint_with_alpha(cr, (double)p->alpha);
                cairo_restore(cr);
            }
        } else if (p->type == 0) {
            // Dandelion parachute seed via cached tier sprite
            int tier = p->variant;
            if (tier < 0) tier = 0;
            if (tier > 2) tier = 2;
            cairo_surface_t *ds = st->dandelion_sprites[tier];
            if (ds) {
                int dim = cairo_image_surface_get_width(ds);
                cairo_save(cr);
                cairo_translate(cr, (double)p->x, (double)p->y);
                cairo_rotate(cr, (double)p->angle);
                cairo_set_source_surface(cr, ds, -dim * 0.5, -dim * 0.5);
                cairo_paint_with_alpha(cr, (double)p->alpha);
                cairo_restore(cr);
            }
        } else {
            // Sunlit golden pollen mote via cached sprite
            if (st->pollen_sprite) {
                double sc = (double)p->radius / 2.6;
                cairo_save(cr);
                cairo_translate(cr, (double)p->x, (double)p->y);
                cairo_scale(cr, sc, sc);
                cairo_set_source_surface(cr, st->pollen_sprite, -8.0, -8.0);
                cairo_paint_with_alpha(cr, (double)p->alpha);
                cairo_restore(cr);
            }
        }
    }

    // 5. Animated butterflies fluttering above the dock and perching on flowers
    for (int i = 0; i < st->active_butterflies_count; i++) {
        SummerButterfly *b = &st->butterflies[i];
        if (!b->active) continue;
        render_butterfly(cr, st, b, limit_y);
    }
}

static void summer_resize(SeasonInstance *inst, int width, int height, float bar_y, int bar_h) {
    if (!inst || !inst->priv) return;
    SummerState *st = (SummerState*)inst->priv;
    inst->width = width;
    inst->height = height;
    inst->bar_y = bar_y;
    inst->target_bar_y = bar_y;
    inst->bar_h = bar_h;

    if (width != st->bar_len && width > 0) {
        float *new_bar = (float*)calloc(width, sizeof(float));
        int copy_len = width < st->bar_len ? width : st->bar_len;
        if (st->bar_grass) {
            memcpy(new_bar, st->bar_grass, copy_len * sizeof(float));
            free(st->bar_grass);
        }
        for (int x = copy_len; x < width; x++) {
            float wave = sinf((float)x * 0.022f) * 1.1f + cosf((float)x * 0.058f) * 0.65f + 4.4f;
            new_bar[x] = fmaxf(2.8f, wave);
        }
        st->bar_grass = new_bar;
        st->bar_len = width;
    }
}

static void summer_action(SeasonInstance *inst, const char *action) {
    if (!inst || !inst->priv || !action) return;
    SummerState *st = (SummerState*)inst->priv;

    if (strcmp(action, "CLEAR") == 0 || strcmp(action, "clear") == 0) {
        if (st->bar_grass) {
            memset(st->bar_grass, 0, st->bar_len * sizeof(float));
        }
        for (int i = 0; i < MAX_SUMMER_FLOWERS; i++) {
            st->flowers[i].active = false;
        }
        for (int i = 0; i < st->active_butterflies_count; i++) {
            st->butterflies[i].perched = false;
        }
    } else if (strcmp(action, "TRACTOR") == 0 || strcmp(action, "tractor") == 0 ||
               strcmp(action, "SWEEP") == 0 || strcmp(action, "sweep") == 0 ||
               strcmp(action, "GUST") == 0 || strcmp(action, "gust") == 0) {
        if (!st->sweep_active) {
            st->sweep_active = true;
            st->sweep_dir = 1.0f;
            st->sweep_x = -140.0f;
            st->sweep_speed = 540.0f;
            st->sweep_wave_phase = 0.0f;
            SSWI_LOG("Summer warm breeze sweep dispatched!");
        }
    } else if (strcmp(action, "BREEZE") == 0 || strcmp(action, "breeze") == 0) {
        for (int i = 0; i < st->active_particles_count; i++) {
            st->particles[i].vx += sswi_randf(45.0f, 110.0f);
            st->particles[i].vy -= sswi_randf(20.0f, 55.0f);
        }
        for (int i = 0; i < MAX_SUMMER_FLOWERS; i++) {
            SummerFlower *fl = &st->flowers[i];
            if (!fl->active) continue;
            fl->sway_vel += sswi_randf(4.0f, 7.5f);
            if (fl->kind == 2 && fl->seed_puffs > 0 && fl->grow > 0.8f) {
                int rel = (fl->seed_puffs + 1) / 2;
                fl->seed_puffs -= rel;
                if (fl->seed_puffs <= 0) fl->regrow_timer = sswi_randf(10.0f, 16.0f);
                float fy = (inst->bar_y > 0 ? inst->bar_y : inst->height) - fl->stem_h * fl->grow;
                release_dandelion_puffs(st, fl->x, fy, rel + 2, 110.0f, 220.0f);
            }
        }
    } else if (strcmp(action, "SWARM") == 0 || strcmp(action, "swarm") == 0) {
        // Burst of bioluminescent fireflies + flutter of butterflies
        float limit_y = inst->bar_y > 0 ? inst->bar_y : (float)inst->height;
        for (int i = 0; i < 24; i++) {
            SummerParticle *p = alloc_summer_burst_slot(st, (float)inst->height);
            if (!p) break;
            p->active = true;
            p->type = 1;
            p->variant = i % 2;
            p->x = sswi_randf(60.0f, (float)inst->width - 60.0f);
            p->y = sswi_randf(fmaxf(60.0f, limit_y - 360.0f), fmaxf(90.0f, limit_y - 24.0f));
            p->radius = sswi_randf(3.0f, 4.6f);
            p->base_speed = sswi_randf(0.8f, 1.5f);
            p->pulse_phase = sswi_randf(0.0f, 6.283f);
            p->pulse_speed = sswi_randf(2.2f, 4.0f);
            p->alpha = 0.95f;
            p->vx = sswi_randf(-30.0f, 30.0f);
            p->vy = sswi_randf(-25.0f, 15.0f);
        }
        for (int i = 0; i < st->active_butterflies_count; i++) {
            st->butterflies[i].perched = false;
            st->butterflies[i].vy -= sswi_randf(30.0f, 70.0f);
        }
        SSWI_LOG("Summer firefly & butterfly swarm summoned!");
    } else if (strcmp(action, "BLOOM") == 0 || strcmp(action, "bloom") == 0 ||
               strcmp(action, "FLOWER") == 0 || strcmp(action, "flower") == 0) {
        // Grow grass bed back and sprout a batch of fresh meadow flowers
        if (st->bar_grass) {
            for (int x = 0; x < st->bar_len; x++) {
                float wave = sinf((float)x * 0.022f) * 1.1f + cosf((float)x * 0.058f) * 0.65f + 4.4f;
                if (st->bar_grass[x] < wave) st->bar_grass[x] = fmaxf(2.8f, wave);
            }
        }
        for (int k = 0; k < 10; k++) {
            float fx = sswi_randf(50.0f, (float)inst->width - 50.0f);
            int slot = st->flower_head;
            st->flower_head = (st->flower_head + 1) % MAX_SUMMER_FLOWERS;
            init_flower(&st->flowers[slot], fx, false);
        }
        SSWI_LOG("Summer meadow flowers bloomed on the dock!");
    }
}

static void summer_destroy(SeasonInstance *inst) {
    if (!inst) return;
    if (inst->priv) {
        SummerState *st = (SummerState*)inst->priv;
        if (st->bed_tile) cairo_surface_destroy(st->bed_tile);
        if (st->firefly_sprites[0]) cairo_surface_destroy(st->firefly_sprites[0]);
        if (st->firefly_sprites[1]) cairo_surface_destroy(st->firefly_sprites[1]);
        for (int i = 0; i < 3; i++) {
            if (st->dandelion_sprites[i]) cairo_surface_destroy(st->dandelion_sprites[i]);
        }
        if (st->pollen_sprite) cairo_surface_destroy(st->pollen_sprite);
        for (int i = 0; i < 4; i++) {
            if (st->butterfly_wing_sprites[i]) cairo_surface_destroy(st->butterfly_wing_sprites[i]);
        }
        for (int i = 0; i < 5; i++) {
            if (st->flower_head_sprites[i]) cairo_surface_destroy(st->flower_head_sprites[i]);
        }
        if (st->bar_grass) free(st->bar_grass);
        free(st);
        inst->priv = NULL;
    }
    free(inst);
}

static void summer_on_pointer_press(SeasonInstance *inst, float x, float y, guint button, double time) {
    if (!inst || !inst->priv) return;
    SummerState *st = (SummerState*)inst->priv;
    st->pointer_down = true;
    st->drag_start_x = x;
    st->drag_start_y = y;
    st->drag_cur_x = x;
    st->drag_cur_y = y;
    st->last_drag_x = x;
    st->last_drag_y = y;
    st->drag_min_x = x;
    st->drag_max_x = x;
    st->drag_max_y = y;
    st->drag_start_time = time;
    st->drag_last_time = time;
    st->drag_vel_y = 0.0f;
}

static void summer_on_pointer_release(SeasonInstance *inst, float x, float y, guint button, double time, const AppConfig *cfg) {
    if (!inst || !inst->priv) return;
    SummerState *st = (SummerState*)inst->priv;
    if (!st->pointer_down || button != 1) return;
    st->pointer_down = false;

    float dx = x - st->drag_start_x;
    float dy = y - st->drag_start_y;
    float bar_y = inst->bar_y;

    bool is_flick_up = (dy <= -16.0f) || (st->drag_vel_y < -160.0f) || (st->drag_max_y - y > 18.0f);
    if (is_flick_up && cfg->fountain_height > 0) {
        float min_x = st->drag_min_x - 28.0f;
        float max_x = st->drag_max_x + 28.0f;
        if (min_x < 0.0f) min_x = 0.0f;
        if (max_x > (float)inst->width) max_x = (float)inst->width;

        float base_v0 = 475.0f;
        switch (cfg->fountain_height) {
            case 1: base_v0 = 335.0f; break;
            case 2: base_v0 = 475.0f; break;
            case 3: base_v0 = 620.0f; break;
            case 4: base_v0 = 760.0f; break;
            default: base_v0 = 475.0f; break;
        }
        float flick_bonus = fminf(fabsf(st->drag_vel_y) * 0.04f, 40.0f);

        int launched = 0;

        // Blow seeds off fluffy dandelions in the flick zone
        for (int i = 0; i < MAX_SUMMER_FLOWERS; i++) {
            SummerFlower *fl = &st->flowers[i];
            if (!fl->active) continue;
            if (fl->x >= min_x - 16.0f && fl->x <= max_x + 16.0f) {
                fl->sway_vel += (dx >= 0 ? 5.0f : -5.0f);
                if (fl->kind == 2 && fl->seed_puffs > 0 && fl->grow > 0.7f) {
                    int rel = fl->seed_puffs;
                    fl->seed_puffs = 0;
                    fl->regrow_timer = sswi_randf(10.0f, 16.0f);
                    float top_y = bar_y - fl->stem_h * fl->grow;
                    release_dandelion_puffs(st, fl->x, top_y, rel, dx * 0.35f + cfg->wind * 25.0f, base_v0 * 0.85f);
                    launched += rel;
                }
            }
        }

        // Launch fountain of dandelion parachutes, golden pollen & firefly sparks
        int burst_count = 22;
        for (int k = 0; k < burst_count; k++) {
            SummerParticle *p = alloc_summer_burst_slot(st, (float)inst->height);
            if (!p) break;

            p->active = true;
            float r_type = sswi_randf(0.0f, 1.0f);
            if (r_type < 0.55f) {
                p->type = 0;
                p->variant = k % 3;
                p->radius = 9.0f + p->variant * 2.5f;
                p->base_speed = sswi_randf(0.7f, 1.2f);
                p->alpha = sswi_randf(0.80f, 0.96f);
            } else if (r_type < 0.85f || cfg->summer_mode == 1) {
                p->type = 2;
                p->variant = 0;
                p->radius = sswi_randf(2.6f, 4.2f);
                p->base_speed = sswi_randf(0.6f, 1.1f);
                p->alpha = sswi_randf(0.65f, 0.92f);
            } else {
                p->type = 1;
                p->variant = k % 2;
                p->radius = sswi_randf(2.8f, 4.2f);
                p->base_speed = sswi_randf(0.8f, 1.4f);
                p->alpha = 0.95f;
            }

            p->x = sswi_randf(min_x, max_x);
            p->y = bar_y - sswi_randf(2.0f, 12.0f);
            p->pulse_phase = sswi_randf(0.0f, 6.283f);
            p->pulse_speed = sswi_randf(1.5f, 3.0f);
            p->angle = sswi_randf(-0.4f, 0.4f);

            float ang = (float)(M_PI * sswi_randf(0.32, 0.68));
            float spd = sswi_randf(0.82f, 1.02f) * (base_v0 + flick_bonus);
            p->vx = cosf(ang) * spd * 0.68f + (dx * 0.42f) + (cfg->wind * 25.0f);
            p->vy = -sinf(ang) * spd;
            launched++;
        }

        // Startle butterflies near flick
        for (int i = 0; i < st->active_butterflies_count; i++) {
            SummerButterfly *b = &st->butterflies[i];
            if (!b->active) continue;
            if (b->x >= min_x - 40.0f && b->x <= max_x + 40.0f && b->y > bar_y - 120.0f) {
                b->perched = false;
                b->vy = -sswi_randf(90.0f, 160.0f);
                b->vx += dx * 0.5f;
            }
        }

        SSWI_LOG("Summer dandelion fountain flicked! %d particles launched (level %d)", launched, cfg->fountain_height);
    }
}

static void summer_on_pointer_motion(SeasonInstance *inst, float x, float y, double time) {
    if (!inst || !inst->priv) return;
    SummerState *st = (SummerState*)inst->priv;
    if (!st->pointer_down) return;

    float dt_ptr = (float)(time - st->drag_last_time);
    if (dt_ptr > 0.001f) {
        st->drag_vel_y = (y - st->last_drag_y) / dt_ptr;
    }
    st->last_drag_x = st->drag_cur_x;
    st->last_drag_y = st->drag_cur_y;
    st->drag_cur_x = x;
    st->drag_cur_y = y;
    st->drag_last_time = time;

    if (x < st->drag_min_x) st->drag_min_x = x;
    if (x > st->drag_max_x) st->drag_max_x = x;
    if (y > st->drag_max_y) st->drag_max_y = y;
}

const SeasonOps g_summer_ops = {
    .name = "summer",
    .create = summer_create,
    .update = summer_update,
    .render = summer_render,
    .resize = summer_resize,
    .action = summer_action,
    .destroy = summer_destroy,
    .on_pointer_press = summer_on_pointer_press,
    .on_pointer_release = summer_on_pointer_release,
    .on_pointer_motion = summer_on_pointer_motion,
};
