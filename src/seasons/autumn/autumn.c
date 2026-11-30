#include "seasons/autumn/autumn.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

static void init_leaf(AutumnLeaf *l, int width, int height, bool random_y) {
    l->active = true;
    l->x = sswi_randf(-30.0f, (float)width + 30.0f);
    l->y = random_y ? sswi_randf(-20.0f, (float)height) : sswi_randf(-60.0f, -10.0f);

    l->size = sswi_randf(13.0f, 21.0f);
    l->base_speed = sswi_randf(1.2f, 2.6f);
    l->vx = sswi_randf(-0.5f, 0.5f);
    l->vy = l->base_speed * 32.0f;
    l->angle = sswi_randf(0.0f, 6.28f);
    l->angular_vel = sswi_randf(-1.8f, 1.8f);
    l->sway_phase = sswi_randf(0.0f, 6.28f);
    l->sway_speed = sswi_randf(1.6f, 3.2f);
    l->sway_amp = sswi_randf(2.0f, 4.0f);
    l->alpha = sswi_randf(0.85f, 0.98f);

    // Distribution: 60% Maple leaves, 25% Oak leaves, 15% Birch leaves
    float s_roll = sswi_randf(0.0f, 1.0f);
    if (s_roll < 0.60f) {
        l->shape_type = 0; // Maple
    } else if (s_roll < 0.85f) {
        l->shape_type = 1; // Oak
    } else {
        l->shape_type = 2; // Birch
    }

    // Palette of autumn foliage colors
    float c_roll = sswi_randf(0.0f, 1.0f);
    if (c_roll < 0.38f) {
        // Crimson / Maple Red
        l->r = 0.88f + sswi_randf(0.0f, 0.10f);
        l->g = 0.18f + sswi_randf(0.0f, 0.08f);
        l->b = 0.12f;
    } else if (c_roll < 0.72f) {
        // Vibrant Orange / Warm Amber
        l->r = 0.96f;
        l->g = 0.48f + sswi_randf(0.0f, 0.10f);
        l->b = 0.10f;
    } else if (c_roll < 0.90f) {
        // Golden Yellow / Sugar Maple Gold
        l->r = 0.96f;
        l->g = 0.76f + sswi_randf(0.0f, 0.10f);
        l->b = 0.12f;
    } else {
        // Rustic Russet / Deep Burnt Umber
        l->r = 0.76f;
        l->g = 0.35f;
        l->b = 0.16f;
    }
}

static void init_raindrop(RainDrop *d, int width, int height, bool random_y) {
    d->active = true;
    d->x = sswi_randf(-120.0f, (float)width + 120.0f);
    d->y = random_y ? sswi_randf(-40.0f, (float)height) : sswi_randf(-140.0f, -15.0f);

    float roll = sswi_randf(0.0f, 1.0f);
    if (roll < 0.35f) {
        d->layer = 0;
        d->length = sswi_randf(12.0f, 18.0f);
        d->thickness = 0.75f;
        d->vy = sswi_randf(430.0f, 540.0f);
        d->alpha = sswi_randf(0.16f, 0.28f);
    } else if (roll < 0.80f) {
        d->layer = 1;
        d->length = sswi_randf(18.0f, 27.0f);
        d->thickness = 1.05f;
        d->vy = sswi_randf(550.0f, 680.0f);
        d->alpha = sswi_randf(0.30f, 0.45f);
    } else {
        d->layer = 2;
        d->length = sswi_randf(26.0f, 38.0f);
        d->thickness = 1.40f;
        d->vy = sswi_randf(680.0f, 820.0f);
        d->alpha = sswi_randf(0.42f, 0.62f);
    }
    d->vx = sswi_randf(-10.0f, 10.0f);
}

static void spawn_rain_splash(AutumnState *st, float x, float y, int layer, float power) {
    RainSplash *s = &st->splashes[st->splash_head];
    st->splash_head = (st->splash_head + 1) % MAX_RAIN_SPLASHES;

    s->active = true;
    s->x = x;
    s->y = y;
    s->radius = 1.4f;
    s->max_radius = ((layer == 2) ? sswi_randf(8.5f, 13.5f) : sswi_randf(5.5f, 9.0f)) * power;
    s->max_life = sswi_randf(0.24f, 0.38f);
    s->life = s->max_life;
    s->alpha = (layer == 2) ? 0.56f : 0.38f;

    s->drop1_x = x - 1.5f;
    s->drop1_y = y - 1.0f;
    s->drop1_vx = -sswi_randf(22.0f, 52.0f) * power;
    s->drop1_vy = -sswi_randf(48.0f, 92.0f) * power;

    s->drop2_x = x + 1.5f;
    s->drop2_y = y - 1.0f;
    s->drop2_vx = sswi_randf(22.0f, 52.0f) * power;
    s->drop2_vy = -sswi_randf(48.0f, 92.0f) * power;
}

// 1. Iconic 5-lobed Maple Leaf silhouette
static void draw_maple_leaf_path(cairo_t *cr, float s) {
    cairo_new_path(cr);
    cairo_move_to(cr, 0, s * 0.40f); // stem base junction

    // --- Right half of Maple leaf ---
    cairo_line_to(cr, s * 0.16f, s * 0.36f);
    cairo_line_to(cr, s * 0.38f, s * 0.32f);
    cairo_line_to(cr, s * 0.62f, s * 0.20f);  // basal lobe tip
    cairo_line_to(cr, s * 0.40f, s * 0.05f);  // sinus
    cairo_line_to(cr, s * 0.64f, -s * 0.08f); // lateral tooth
    cairo_line_to(cr, s * 0.80f, -s * 0.32f); // lateral lobe main tip
    cairo_line_to(cr, s * 0.58f, -s * 0.48f); // lateral upper tooth
    cairo_line_to(cr, s * 0.28f, -s * 0.42f); // deep sinus
    cairo_line_to(cr, s * 0.34f, -s * 0.68f); // central lobe side tooth
    cairo_line_to(cr, 0.0f, -s * 1.0f);       // central main tip

    // --- Left half of Maple leaf ---
    cairo_line_to(cr, -s * 0.34f, -s * 0.68f);
    cairo_line_to(cr, -s * 0.28f, -s * 0.42f);
    cairo_line_to(cr, -s * 0.58f, -s * 0.48f);
    cairo_line_to(cr, -s * 0.80f, -s * 0.32f);
    cairo_line_to(cr, -s * 0.64f, -s * 0.08f);
    cairo_line_to(cr, -s * 0.40f, s * 0.05f);
    cairo_line_to(cr, -s * 0.62f, s * 0.20f);
    cairo_line_to(cr, -s * 0.38f, s * 0.32f);
    cairo_line_to(cr, -s * 0.16f, s * 0.36f);
    cairo_close_path(cr);
}

// 2. Wavy lobed Oak Leaf silhouette
static void draw_oak_leaf_path(cairo_t *cr, float s) {
    cairo_new_path(cr);
    cairo_move_to(cr, 0, s * 0.65f); // stem junction

    // Right lobes
    cairo_curve_to(cr, s * 0.32f, s * 0.52f, s * 0.44f, s * 0.35f, s * 0.38f, s * 0.24f);
    cairo_curve_to(cr, s * 0.20f, s * 0.20f, s * 0.52f, 0.0f, s * 0.56f, -s * 0.12f);
    cairo_curve_to(cr, s * 0.28f, -s * 0.18f, s * 0.46f, -s * 0.40f, s * 0.36f, -s * 0.55f);
    cairo_curve_to(cr, s * 0.16f, -s * 0.68f, s * 0.12f, -s * 0.88f, 0, -s * 0.95f); // apex

    // Left lobes
    cairo_curve_to(cr, -s * 0.12f, -s * 0.88f, -s * 0.16f, -s * 0.68f, -s * 0.36f, -s * 0.55f);
    cairo_curve_to(cr, -s * 0.46f, -s * 0.40f, -s * 0.28f, -s * 0.18f, -s * 0.56f, -s * 0.12f);
    cairo_curve_to(cr, -s * 0.52f, 0.0f, -s * 0.20f, s * 0.20f, -s * 0.38f, s * 0.24f);
    cairo_curve_to(cr, -s * 0.44f, s * 0.35f, -s * 0.32f, s * 0.52f, 0, s * 0.65f);
    cairo_close_path(cr);
}

// 3. Slender Birch Leaf silhouette
static void draw_birch_leaf_path(cairo_t *cr, float s) {
    cairo_new_path(cr);
    cairo_move_to(cr, 0, s * 0.55f);
    cairo_curve_to(cr, s * 0.52f, s * 0.42f, s * 0.62f, s * 0.08f, s * 0.44f, -s * 0.32f);
    cairo_curve_to(cr, s * 0.28f, -s * 0.65f, s * 0.14f, -s * 0.85f, 0, -s * 1.0f);
    cairo_curve_to(cr, -s * 0.14f, -s * 0.85f, -s * 0.28f, -s * 0.65f, -s * 0.44f, -s * 0.32f);
    cairo_curve_to(cr, -s * 0.62f, s * 0.08f, -s * 0.52f, s * 0.42f, 0, s * 0.55f);
    cairo_close_path(cr);
}

static void draw_leaf_veins(cairo_t *cr, float s, int shape_type, float r, float g, float b, float a) {
    cairo_set_source_rgba(cr, r * 0.55f, g * 0.42f, b * 0.35f, a * 0.70f);
    cairo_set_line_width(cr, 1.1f);

    if (shape_type == 0) {
        // Maple leaf: central main vein + 4 radiating palm veins + stem
        cairo_move_to(cr, 0, s * 0.75f); // stem bottom
        cairo_line_to(cr, 0, -s * 0.94f); // central vein to tip
        // Lateral lobes
        cairo_move_to(cr, 0, s * 0.40f);
        cairo_line_to(cr, s * 0.74f, -s * 0.28f);
        cairo_move_to(cr, 0, s * 0.40f);
        cairo_line_to(cr, -s * 0.74f, -s * 0.28f);
        // Basal lobes
        cairo_move_to(cr, 0, s * 0.40f);
        cairo_line_to(cr, s * 0.56f, s * 0.18f);
        cairo_move_to(cr, 0, s * 0.40f);
        cairo_line_to(cr, -s * 0.56f, s * 0.18f);
        // Secondary veins on central lobe
        cairo_move_to(cr, 0, -s * 0.40f);
        cairo_line_to(cr, s * 0.28f, -s * 0.64f);
        cairo_move_to(cr, 0, -s * 0.40f);
        cairo_line_to(cr, -s * 0.28f, -s * 0.64f);
        cairo_stroke(cr);
    } else if (shape_type == 1) {
        // Oak leaf: stem + pinnate lateral veins
        cairo_move_to(cr, 0, s * 0.88f);
        cairo_line_to(cr, 0, -s * 0.90f);
        cairo_move_to(cr, 0, s * 0.35f); cairo_line_to(cr, s * 0.32f, s * 0.24f);
        cairo_move_to(cr, 0, s * 0.35f); cairo_line_to(cr, -s * 0.32f, s * 0.24f);
        cairo_move_to(cr, 0, 0.0f); cairo_line_to(cr, s * 0.46f, -s * 0.10f);
        cairo_move_to(cr, 0, 0.0f); cairo_line_to(cr, -s * 0.46f, -s * 0.10f);
        cairo_move_to(cr, 0, -s * 0.35f); cairo_line_to(cr, s * 0.30f, -s * 0.50f);
        cairo_move_to(cr, 0, -s * 0.35f); cairo_line_to(cr, -s * 0.30f, -s * 0.50f);
        cairo_stroke(cr);
    } else {
        // Birch leaf: stem + diagonal veins
        cairo_move_to(cr, 0, s * 0.78f);
        cairo_line_to(cr, 0, -s * 0.94f);
        cairo_move_to(cr, 0, s * 0.25f); cairo_line_to(cr, s * 0.38f, s * 0.08f);
        cairo_move_to(cr, 0, s * 0.25f); cairo_line_to(cr, -s * 0.38f, s * 0.08f);
        cairo_move_to(cr, 0, -s * 0.10f); cairo_line_to(cr, s * 0.34f, -s * 0.28f);
        cairo_move_to(cr, 0, -s * 0.10f); cairo_line_to(cr, -s * 0.34f, -s * 0.28f);
        cairo_move_to(cr, 0, -s * 0.45f); cairo_line_to(cr, s * 0.22f, -s * 0.62f);
        cairo_move_to(cr, 0, -s * 0.45f); cairo_line_to(cr, -s * 0.22f, -s * 0.62f);
        cairo_stroke(cr);
    }
}

#define AUTUMN_BED_TILE_W 360
#define AUTUMN_BED_TILE_H 40

static void draw_tile_leaf_shape(cairo_t *cr, float s, int shape_type) {
    if (shape_type == 0) draw_maple_leaf_path(cr, s);
    else if (shape_type == 1) draw_oak_leaf_path(cr, s);
    else draw_birch_leaf_path(cr, s);
}

static cairo_surface_t* create_autumn_bed_tile(void) {
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, AUTUMN_BED_TILE_W, AUTUMN_BED_TILE_H);
    cairo_t *cr = cairo_create(surf);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_GRAY);

    // 1. Subtle lower humus/mulch cushion recessed behind leaves (fades softly before baseline)
    cairo_pattern_t *base_grad = cairo_pattern_create_linear(0, 25.0, 0, 36.0);
    cairo_pattern_add_color_stop_rgba(base_grad, 0.0, 0.44, 0.16, 0.05, 0.0);
    cairo_pattern_add_color_stop_rgba(base_grad, 0.40, 0.40, 0.14, 0.05, 0.46);
    cairo_pattern_add_color_stop_rgba(base_grad, 0.78, 0.24, 0.09, 0.03, 0.42);
    cairo_pattern_add_color_stop_rgba(base_grad, 1.0, 0.14, 0.05, 0.02, 0.0);
    cairo_set_source(cr, base_grad);
    cairo_rectangle(cr, 0, 25.0, AUTUMN_BED_TILE_W, 11.0);
    cairo_fill(cr);
    cairo_pattern_destroy(base_grad);

    // 2. Three dense overlapping layers of authentic miniature Maple, Oak & Birch leaves
    uint32_t rng = 0x9E3779B9u;
    int counts[3] = { 90, 115, 75 };

    for (int layer = 0; layer < 3; layer++) {
        for (int i = 0; i < counts[layer]; i++) {
            float lx = ((float)i + sswi_det_randf(&rng, 0.1f, 0.9f)) * ((float)AUTUMN_BED_TILE_W / (float)counts[layer]);
            float ly;
            float sz;
            float sy;
            if (layer == 0) {
                ly = sswi_det_randf(&rng, 22.0f, 33.5f);
                sz = sswi_det_randf(&rng, 7.0f, 10.5f);
                sy = sswi_det_randf(&rng, 0.42f, 0.62f);
            } else if (layer == 1) {
                ly = sswi_det_randf(&rng, 23.5f, 34.0f);
                sz = sswi_det_randf(&rng, 6.0f, 9.8f);
                sy = sswi_det_randf(&rng, 0.38f, 0.58f);
            } else {
                ly = sswi_det_randf(&rng, 24.5f, 34.2f);
                sz = sswi_det_randf(&rng, 5.5f, 8.8f);
                sy = sswi_det_randf(&rng, 0.36f, 0.56f);
            }

            // Mostly horizontal organic tilt along the dock ridge
            float ang = sswi_det_randf(&rng, -0.58f, 0.58f);
            if (sswi_det_randf(&rng, 0.0f, 1.0f) < 0.35f) ang += (float)M_PI;

            float sr = sswi_det_randf(&rng, 0.0f, 1.0f);
            int stype = (sr < 0.58f) ? 0 : (sr < 0.84f ? 1 : 2);

            float cr_col, cg_col, cb_col;
            float cr_roll = sswi_det_randf(&rng, 0.0f, 1.0f);
            float shade = (layer == 0) ? 0.68f : ((layer == 1) ? 0.88f : 1.04f);
            if (cr_roll < 0.34f) {
                cr_col = 0.86f * shade; cg_col = 0.18f * shade; cb_col = 0.10f * shade; // Maple Crimson
            } else if (cr_roll < 0.68f) {
                cr_col = 0.96f * shade; cg_col = 0.45f * shade; cb_col = 0.09f * shade; // Burnt Amber
            } else if (cr_roll < 0.90f) {
                cr_col = 0.96f * shade; cg_col = 0.74f * shade; cb_col = 0.14f * shade; // Golden Maple
            } else {
                cr_col = 0.66f * shade; cg_col = 0.28f * shade; cb_col = 0.12f * shade; // Russet Brown
            }
            if (cr_col > 1.0f) cr_col = 1.0f;
            if (cg_col > 1.0f) cg_col = 1.0f;

            // Wrap draw across seamless horizontal boundaries
            int wrap_offsets[3] = { 0, -AUTUMN_BED_TILE_W, AUTUMN_BED_TILE_W };
            for (int w = 0; w < 3; w++) {
                float wx = lx + (float)wrap_offsets[w];
                if (wx < -18.0f || wx > AUTUMN_BED_TILE_W + 18.0f) continue;

                // Subtle contact shadow beneath each leaf for 3D overlap separation
                cairo_save(cr);
                cairo_translate(cr, wx + 0.3f, ly + 1.1f);
                cairo_rotate(cr, ang);
                cairo_scale(cr, 1.02f, sy);
                draw_tile_leaf_shape(cr, sz, stype);
                cairo_set_source_rgba(cr, 0.10, 0.04, 0.02, 0.34);
                cairo_fill(cr);
                cairo_restore(cr);

                // Textured leaf body with tip-to-base warm gradient
                cairo_save(cr);
                cairo_translate(cr, wx, ly);
                cairo_rotate(cr, ang);
                cairo_scale(cr, 1.0f, sy);
                draw_tile_leaf_shape(cr, sz, stype);

                cairo_pattern_t *lg = cairo_pattern_create_linear(0, -sz, 0, sz * 0.6f);
                cairo_pattern_add_color_stop_rgba(lg, 0.0, fminf(1.0f, cr_col * 1.12f), fminf(1.0f, cg_col * 1.14f), fminf(1.0f, cb_col * 1.08f), 0.96);
                cairo_pattern_add_color_stop_rgba(lg, 1.0, cr_col * 0.72f, cg_col * 0.68f, cb_col * 0.62f, 0.96);
                cairo_set_source(cr, lg);
                cairo_fill_preserve(cr);
                cairo_pattern_destroy(lg);

                // Crisp subtle dark leaf rim so individual leaves stay readable
                cairo_set_source_rgba(cr, cr_col * 0.35f, cg_col * 0.26f, cb_col * 0.22f, 0.55);
                cairo_set_line_width(cr, 0.75);
                cairo_stroke(cr);

                // Delicate center vein on mid & front leaves
                if (layer >= 1) {
                    cairo_set_source_rgba(cr, cr_col * 0.42f, cg_col * 0.32f, cb_col * 0.26f, 0.45);
                    cairo_set_line_width(cr, 0.65);
                    cairo_move_to(cr, 0, sz * 0.45f);
                    cairo_line_to(cr, 0, -sz * 0.85f);
                    cairo_stroke(cr);
                }

                cairo_restore(cr);
            }
        }
    }

    cairo_destroy(cr);
    return surf;
}

static SeasonInstance* autumn_create(int width, int height, float bar_y, int bar_h) {
    SeasonInstance *inst = (SeasonInstance*)calloc(1, sizeof(SeasonInstance));
    AutumnState *st = (AutumnState*)calloc(1, sizeof(AutumnState));
    inst->ops = &g_autumn_ops;
    inst->priv = st;
    inst->width = width;
    inst->height = height;
    inst->bar_y = bar_y;
    inst->target_bar_y = bar_y;
    inst->bar_h = bar_h;

    st->bed_tile = create_autumn_bed_tile();

    st->bar_len = width > 0 ? width : 1920;
    st->bar_leaves = (float*)calloc(st->bar_len, sizeof(float));
    for (int x = 0; x < st->bar_len; x++) {
        float wave = sinf((float)x * 0.022f) * 1.4f + cosf((float)x * 0.055f) * 0.8f + 5.2f;
        st->bar_leaves[x] = fmaxf(3.2f, wave);
    }

    int count = 0;
    if (g_config.autumn_leaves) {
        count = g_config.max_flakes / 2;
        if (count < 20) count = 20;
        if (count > MAX_AUTUMN_LEAVES) count = MAX_AUTUMN_LEAVES;
        for (int i = 0; i < count; i++) {
            init_leaf(&st->leaves[i], width, height, true);
        }
    }
    st->active_leaves_count = count;

    int rain_init = 45 + (int)((float)g_config.max_flakes * 0.42f);
    if (rain_init < 55) rain_init = 55;
    if (rain_init > MAX_RAIN_DROPS) rain_init = MAX_RAIN_DROPS;
    st->active_rain_count = g_config.autumn_rain ? rain_init : 0;
    if (g_config.autumn_rain) {
        for (int i = 0; i < st->active_rain_count; i++) {
            init_raindrop(&st->rain[i], width, height, true);
        }
    }

    // Seed realistic autumn leaves resting along the dock if leaves mode enabled
    if (g_config.autumn_leaves && bar_y > 0 && bar_y < (float)height) {
        int initial_landed = 32;
        for (int i = 0; i < initial_landed; i++) {
            st->landed[i].active = true;
            st->landed[i].x = sswi_randf(50.0f, (float)width - 50.0f);
            st->landed[i].offset_y = sswi_randf(-1.0f, 3.5f);
            st->landed[i].current_y = bar_y + st->landed[i].offset_y;
            st->landed[i].size = sswi_randf(12.0f, 18.0f);

            // Natural varied resting orientation with gentle organic 3D curve
            st->landed[i].angle = sswi_randf(0.0f, 6.28f);
            st->landed[i].angular_vel = 0.0f;
            st->landed[i].scale_x = sswi_randf(0.86f, 0.98f);
            st->landed[i].scale_y = sswi_randf(0.85f, 0.96f);
            st->landed[i].start_scale_x = st->landed[i].scale_x;
            st->landed[i].start_scale_y = st->landed[i].scale_y;
            st->landed[i].target_scale_x = st->landed[i].scale_x;
            st->landed[i].target_scale_y = st->landed[i].scale_y;
            st->landed[i].settle_time = 0.0f;
            st->landed[i].settle_duration = 0.0f;

            float s_roll = sswi_randf(0.0f, 1.0f);
            st->landed[i].shape_type = (s_roll < 0.65f) ? 0 : ((s_roll < 0.85f) ? 1 : 2);

            float c = sswi_randf(0.0f, 1.0f);
            if (c < 0.40f) {
                // Crimson Maple
                st->landed[i].r = 0.90f; st->landed[i].g = 0.20f; st->landed[i].b = 0.12f;
            } else if (c < 0.75f) {
                // Amber Orange
                st->landed[i].r = 0.96f; st->landed[i].g = 0.52f; st->landed[i].b = 0.10f;
            } else {
                // Golden Ochre
                st->landed[i].r = 0.95f; st->landed[i].g = 0.76f; st->landed[i].b = 0.15f;
            }
            st->landed[i].alpha = sswi_randf(0.85f, 0.98f);
            st->landed[i].max_life = sswi_randf(120.0f, 240.0f);
            st->landed[i].life = st->landed[i].max_life;
        }
        st->landed_count = initial_landed;
        st->landed_head = initial_landed;
    }

    return inst;
}

static AutumnLeaf* alloc_autumn_burst_slot(AutumnState *st, float height) {
    for (int i = st->active_leaves_count; i < MAX_AUTUMN_LEAVES; i++) {
        if (!st->leaves[i].active) return &st->leaves[i];
    }
    for (int i = 0; i < st->active_leaves_count; i++) {
        if (st->leaves[i].y < 50.0f || st->leaves[i].y > height) {
            return &st->leaves[i];
        }
    }
    return NULL;
}

static void autumn_update(SeasonInstance *inst, double dt, const AppConfig *cfg) {
    if (!inst || !inst->priv) return;
    AutumnState *st = (AutumnState*)inst->priv;
    float fdt = (float)dt;
    if (fdt > 0.1f) fdt = 0.1f;
    st->elapsed_time += fdt;

    if (fabsf(inst->target_bar_y - inst->bar_y) > 0.1f) {
        inst->bar_y += (inst->target_bar_y - inst->bar_y) * (1.0f - expf(-8.0f * fdt));
    }

    int target_count = 0;
    if (cfg->autumn_leaves) {
        target_count = cfg->max_flakes / 2;
        if (target_count < 20) target_count = 20;
        if (target_count > MAX_AUTUMN_LEAVES) target_count = MAX_AUTUMN_LEAVES;
        if (target_count > st->active_leaves_count) {
            for (int i = st->active_leaves_count; i < target_count; i++) {
                if (!st->leaves[i].active) {
                    init_leaf(&st->leaves[i], inst->width, inst->height, true);
                }
            }
        }
    }
    st->active_leaves_count = target_count;

    int target_rain = 0;
    if (cfg->autumn_rain) {
        target_rain = 45 + (int)((float)cfg->max_flakes * 0.42f);
        if (target_rain < 55) target_rain = 55;
        if (target_rain > MAX_RAIN_DROPS) target_rain = MAX_RAIN_DROPS;
        if (target_rain > st->active_rain_count) {
            for (int i = st->active_rain_count; i < target_rain; i++) {
                if (!st->rain[i].active) {
                    init_raindrop(&st->rain[i], inst->width, inst->height, true);
                }
            }
        }
    }
    st->active_rain_count = target_rain;

    float wind_x = cfg->wind * 50.0f;
    float limit_y = inst->bar_y > 0 ? inst->bar_y : (float)inst->height;

    // 1. Update falling & burst leaves
    float speed = cfg->speed_factor > 0.1f ? cfg->speed_factor : 1.0f;
    float vx_drag = expf(-1.25f * fdt);
    float ang_drag = expf(-1.80f * fdt);

    for (int i = 0; i < MAX_AUTUMN_LEAVES; i++) {
        AutumnLeaf *l = &st->leaves[i];
        if (!l->active) continue;

        if (!cfg->autumn_leaves) {
            l->alpha -= 1.4f * fdt;
            if (l->alpha <= 0.0f) {
                l->active = false;
                continue;
            }
        }

        l->sway_phase += l->sway_speed * (0.4f + 0.6f * speed) * fdt;
        l->angle += l->angular_vel * (0.4f + 0.6f * speed) * fdt;
        if (fabsf(l->angular_vel) > 2.4f) {
            l->angular_vel *= ang_drag;
        }

        // True gravity / air-resistance settling toward natural terminal glide speed
        float term_vy = l->base_speed * 32.0f * speed;
        if (l->vy < term_vy) {
            l->vy += 520.0f * fdt;
            if (l->vy > term_vy) l->vy = term_vy;
        } else if (l->vy > term_vy) {
            l->vy += (term_vy - l->vy) * fminf(1.0f, 3.0f * fdt);
        }
        l->vx *= vx_drag;

        float sway = sinf(l->sway_phase) * l->sway_amp * 22.0f;
        l->x += (l->vx + wind_x + sway) * fdt;
        l->y += l->vy * fdt;

        // Pointer scatter
        if (st->pointer_down) {
            float dx = l->x - st->drag_cur_x;
            float dy = l->y - st->drag_cur_y;
            float dist_sq = dx * dx + dy * dy;
            if (dist_sq < 19600.0f && dist_sq > 1.0f) { // 140px
                float dist = sqrtf(dist_sq);
                float force = (1.0f - dist / 140.0f) * 160.0f;
                l->x += (dx / dist) * force * fdt;
                l->y += (dy / dist) * force * fdt;
                l->angle += 5.0f * fdt;
            }
        }

        // Landing check on dock (only while descending!)
        if (l->vy > 0.0f && l->y >= limit_y) {
            if (cfg->snow_accumulation && limit_y < (float)inst->height - 5.0f) {
                // Land smoothly with physical continuity into resting pose
                int lidx = st->landed_head;
                LandedLeaf *ll = &st->landed[lidx];
                ll->active = true;
                ll->offset_y = sswi_randf(-1.0f, 3.5f);
                ll->start_x = l->x;
                ll->x = l->x;
                ll->coast_vx = (l->vx + wind_x * 0.35f) * 0.4f;

                ll->start_y = l->y;
                ll->target_y = inst->bar_y + ll->offset_y;
                ll->current_y = l->y;
                ll->size = l->size * 0.96f;

                // Inherit exact flight rotation and angular momentum
                ll->start_angle = l->angle;
                ll->angle = l->angle;
                ll->angular_vel = l->angular_vel * 0.6f;

                // Inherit current 3D flip width scale
                float cur_flip = cosf(l->sway_phase);
                float cur_scale_x = cur_flip;
                if (fabsf(cur_scale_x) < 0.22f) {
                    cur_scale_x = copysignf(0.22f, cur_flip);
                }
                ll->start_scale_x = cur_scale_x;
                ll->scale_x = cur_scale_x;

                // Target resting 3D proportions
                float rest_dir = (cur_flip < 0.0f) ? -1.0f : 1.0f;
                ll->target_scale_x = rest_dir * sswi_randf(0.88f, 0.98f);
                ll->start_scale_y = 1.0f;
                ll->target_scale_y = sswi_randf(0.86f, 0.96f);
                ll->scale_y = 1.0f;

                ll->settle_duration = 0.45f;
                ll->settle_time = ll->settle_duration;

                ll->shape_type = l->shape_type;
                ll->r = l->r;
                ll->g = l->g;
                ll->b = l->b;
                ll->alpha = l->alpha;
                ll->max_life = sswi_randf(90.0f, 210.0f);
                ll->life = ll->max_life;

                st->landed_head = (st->landed_head + 1) % MAX_LANDED_LEAVES;
                if (st->landed_count < MAX_LANDED_LEAVES) st->landed_count++;

                // Deposit autumn leaf mulch into continuous bed
                int ix = (int)l->x;
                for (int d = -18; d <= 18; d++) {
                    int cx = ix + d;
                    if (cx >= 0 && cx < st->bar_len) {
                        float g = 0.5f * (1.0f + cosf((float)d / 18.0f * (float)M_PI));
                        st->bar_leaves[cx] = fminf(st->bar_leaves[cx] + 0.40f * g, 8.5f);
                    }
                }
            }
            if (i < st->active_leaves_count) {
                init_leaf(l, inst->width, inst->height, false);
            } else {
                l->active = false;
            }
        } else if (l->x < -60.0f || l->x > inst->width + 60.0f || l->y > inst->height + 30.0f) {
            if (i < st->active_leaves_count) {
                init_leaf(l, inst->width, inst->height, false);
            } else {
                l->active = false;
            }
        }
    }

    // 2. Update landed leaves (settle animation, fadeout, pointer push)
    for (int i = 0; i < MAX_LANDED_LEAVES; i++) {
        LandedLeaf *ll = &st->landed[i];
        if (!ll->active) continue;

        ll->life -= fdt;
        if (ll->life <= 0.0f) {
            ll->active = false;
            if (st->landed_count > 0) st->landed_count--;
            continue;
        }

        if (ll->settle_time > 0.0f) {
            ll->settle_time -= fdt;
            if (ll->settle_time < 0.0f) ll->settle_time = 0.0f;
            float t = 1.0f - (ll->settle_time / ll->settle_duration);
            float ease = 1.0f - (1.0f - t) * (1.0f - t);

            ll->target_y = inst->bar_y + ll->offset_y;
            ll->current_y = ll->start_y + (ll->target_y - ll->start_y) * ease;
            ll->x += ll->coast_vx * (1.0f - ease) * fdt;

            ll->angle += ll->angular_vel * (1.0f - ease) * fdt;

            ll->scale_x = ll->start_scale_x + (ll->target_scale_x - ll->start_scale_x) * ease;
            ll->scale_y = ll->start_scale_y + (ll->target_scale_y - ll->start_scale_y) * ease;
        } else {
            ll->current_y = inst->bar_y + ll->offset_y;
            ll->scale_x = ll->target_scale_x;
            ll->scale_y = ll->target_scale_y;
        }

        // Pointer shuffle on the dock
        if (st->pointer_down) {
            float py = ll->current_y;
            float dx = ll->x - st->drag_cur_x;
            float dy = py - st->drag_cur_y;
            float dist_sq = dx * dx + dy * dy;
            if (dist_sq < 10000.0f && dist_sq > 1.0f) {
                float dist = sqrtf(dist_sq);
                float force = (1.0f - dist / 100.0f) * 120.0f;
                ll->x += (dx / dist) * force * fdt;
                ll->angle += 2.5f * fdt;
            }
        }
    }

    // 3. Update wind sweep wave (tractor analogue for autumn)
    if (st->sweep_active) {
        st->sweep_x += st->sweep_dir * st->sweep_speed * fdt;
        st->sweep_wave_phase += 11.5f * fdt;

        // Clear leaf bed under wind wave
        int cx0 = (int)(st->sweep_x - 50.0f);
        int cx1 = (int)(st->sweep_x + 60.0f);
        for (int cx = cx0; cx <= cx1; cx++) {
            if (cx >= 0 && cx < st->bar_len) {
                st->bar_leaves[cx] = fmaxf(0.0f, st->bar_leaves[cx] - 95.0f * fdt);
            }
        }

        // Catch resting leaves and launch into horizontal sweeping wind stream
        for (int i = 0; i < MAX_LANDED_LEAVES; i++) {
            LandedLeaf *ll = &st->landed[i];
            if (!ll->active) continue;

            if (ll->x >= st->sweep_x - 65.0f && ll->x <= st->sweep_x + 65.0f) {
                ll->active = false;
                if (st->landed_count > 0) st->landed_count--;

                AutumnLeaf *leaf = alloc_autumn_burst_slot(st, (float)inst->height);
                if (leaf) {
                    leaf->active = true;
                    leaf->base_speed = sswi_randf(1.3f, 2.4f);
                    leaf->sway_amp = sswi_randf(2.0f, 3.6f);
                    leaf->sway_speed = sswi_randf(1.6f, 3.0f);
                    leaf->sway_phase = sswi_randf(0.0f, 6.28f);
                    leaf->x = ll->x;
                    leaf->y = ll->current_y - sswi_randf(2.0f, 12.0f);
                    leaf->size = ll->size;
                    leaf->angle = ll->angle;
                    leaf->angular_vel = sswi_randf(8.0f, 16.0f) * (rand() % 2 == 0 ? 1.0f : -1.0f);
                    leaf->vx = sswi_randf(340.0f, 600.0f) * st->sweep_dir;
                    leaf->vy = -sswi_randf(115.0f, 215.0f);
                    leaf->alpha = ll->alpha;
                    leaf->shape_type = ll->shape_type;
                    leaf->r = ll->r; leaf->g = ll->g; leaf->b = ll->b;
                }
            }
        }

        // Also sweep low airborne leaves sideways with the gust
        for (int i = 0; i < MAX_AUTUMN_LEAVES; i++) {
            AutumnLeaf *leaf = &st->leaves[i];
            if (!leaf->active) continue;
            if (leaf->x >= st->sweep_x - 90.0f && leaf->x <= st->sweep_x + 75.0f &&
                leaf->y >= limit_y - 95.0f && leaf->y <= limit_y + 4.0f &&
                fabsf(leaf->vx) < 220.0f) {
                leaf->vx = sswi_randf(300.0f, 520.0f) * st->sweep_dir;
                leaf->vy = fminf(leaf->vy, -sswi_randf(80.0f, 175.0f));
                leaf->angular_vel = sswi_randf(6.0f, 14.0f) * (rand() % 2 == 0 ? 1.0f : -1.0f);
            }
        }

        if (st->sweep_x > (float)inst->width + 260.0f) {
            st->sweep_active = false;
        }
    }

    // 4. Update Autumn Rain & Dock Impact Splashes
    float rain_wind_x = cfg->wind * 135.0f;
    for (int i = 0; i < MAX_RAIN_DROPS; i++) {
        RainDrop *d = &st->rain[i];
        if (!d->active) continue;

        float gust_push = 0.0f;
        if (st->sweep_active && d->y >= limit_y - 180.0f &&
            d->x >= st->sweep_x - 150.0f && d->x <= st->sweep_x + 120.0f) {
            gust_push = 360.0f * st->sweep_dir;
        }

        d->x += (rain_wind_x + d->vx + gust_push) * speed * fdt;
        d->y += d->vy * speed * fdt;

        // Subtle umbrella-like pointer deflection while dragging
        if (st->pointer_down) {
            float pdx = d->x - st->drag_cur_x;
            float pdy = d->y - st->drag_cur_y;
            float dist_sq = pdx * pdx + pdy * pdy;
            if (dist_sq < 12100.0f && dist_sq > 1.0f) { // 110px umbrella radius
                float dist = sqrtf(dist_sq);
                d->x += (pdx / dist) * (1.0f - dist / 110.0f) * 210.0f * fdt;
            }
        }

        float hit_y = limit_y;
        int ix = (int)d->x;
        if (cfg->autumn_leaves && cfg->foliage_bed && ix >= 0 && ix < st->bar_len) {
            hit_y = limit_y - fminf(6.0f, st->bar_leaves[ix] * 0.8f);
        }

        if (d->y >= hit_y && limit_y < (float)inst->height - 4.0f) {
            if (d->layer >= 1 && d->x >= 0.0f && d->x <= (float)inst->width) {
                spawn_rain_splash(st, d->x, hit_y + sswi_randf(-0.5f, 1.5f), d->layer, 1.0f);
            }
            if (i < st->active_rain_count && cfg->autumn_rain) {
                init_raindrop(d, inst->width, inst->height, false);
            } else {
                d->active = false;
            }
        } else if (d->y > (float)inst->height + 40.0f || d->x < -160.0f || d->x > (float)inst->width + 160.0f) {
            if (i < st->active_rain_count && cfg->autumn_rain) {
                init_raindrop(d, inst->width, inst->height, false);
            } else {
                d->active = false;
            }
        }
    }

    for (int i = 0; i < MAX_RAIN_SPLASHES; i++) {
        RainSplash *s = &st->splashes[i];
        if (!s->active) continue;

        s->life -= fdt;
        if (s->life <= 0.0f) {
            s->active = false;
            continue;
        }
        float prog = 1.0f - (s->life / s->max_life);
        float ease = 1.0f - (1.0f - prog) * (1.0f - prog);
        s->radius = 1.4f + (s->max_radius - 1.4f) * ease;

        s->drop1_x += s->drop1_vx * fdt;
        s->drop1_y += s->drop1_vy * fdt;
        s->drop1_vy += 380.0f * fdt;

        s->drop2_x += s->drop2_vx * fdt;
        s->drop2_y += s->drop2_vy * fdt;
        s->drop2_vy += 380.0f * fdt;
    }
}

static void render_autumn_bed(cairo_t *cr, AutumnState *st, float bar_y, int width, float alpha) {
    if (!st) return;
    season_render_foliage_bed_tile(cr, st->bar_leaves, st->bar_len, st->bed_tile, bar_y, width, alpha, 0.06, 0.02, 0.01);
}

static void render_falling_leaf(cairo_t *cr, float x, float y, float s, float angle, float sway_phase, int shape_type, float r, float g, float b, float a) {
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_rotate(cr, angle);

    // 3D tumbling flutter effect
    float flip = cosf(sway_phase);
    float x_scale = flip;
    if (fabsf(x_scale) < 0.20f) x_scale = copysignf(0.20f, flip);
    cairo_scale(cr, x_scale, 1.0f);

    cairo_pattern_t *pat = cairo_pattern_create_linear(0, s * 0.40f, 0, -s * 0.90f);
    cairo_pattern_add_color_stop_rgba(pat, 0.0, r * 1.05f, g * 1.08f, b * 0.85f, a);
    cairo_pattern_add_color_stop_rgba(pat, 0.65, r, g, b, a);
    cairo_pattern_add_color_stop_rgba(pat, 1.0, r * 0.82f, g * 0.58f, b * 0.50f, a * 0.95f);
    cairo_set_source(cr, pat);

    if (shape_type == 0) {
        draw_maple_leaf_path(cr, s);
    } else if (shape_type == 1) {
        draw_oak_leaf_path(cr, s);
    } else {
        draw_birch_leaf_path(cr, s);
    }
    cairo_fill(cr);
    cairo_pattern_destroy(pat);

    // Leaf veins
    draw_leaf_veins(cr, s, shape_type, r, g, b, a);

    cairo_restore(cr);
}

static void render_landed_leaf(cairo_t *cr, float x, float y, float s, float angle, float scale_x, float scale_y, float shadow_opacity, int shape_type, float r, float g, float b, float a) {
    // 1. Soft contact shadow on the dock beneath the leaf
    if (shadow_opacity > 0.01f) {
        cairo_save(cr);
        cairo_translate(cr, x, y + s * 0.15f);
        cairo_rotate(cr, angle);
        cairo_scale(cr, fabsf(scale_x) * 1.04f, scale_y * 0.52f);
        cairo_set_source_rgba(cr, 0.0f, 0.0f, 0.0f, a * shadow_opacity);
        if (shape_type == 0) {
            draw_maple_leaf_path(cr, s * 0.95f);
        } else if (shape_type == 1) {
            draw_oak_leaf_path(cr, s * 0.95f);
        } else {
            draw_birch_leaf_path(cr, s * 0.95f);
        }
        cairo_fill(cr);
        cairo_restore(cr);
    }

    // 2. Leaf body with rich 3D shading
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_rotate(cr, angle);
    cairo_scale(cr, scale_x, scale_y);

    cairo_pattern_t *pat = cairo_pattern_create_linear(0, s * 0.40f, 0, -s * 0.90f);
    cairo_pattern_add_color_stop_rgba(pat, 0.0, r * 1.06f, g * 1.08f, b * 0.85f, a);
    cairo_pattern_add_color_stop_rgba(pat, 0.65, r, g, b, a);
    cairo_pattern_add_color_stop_rgba(pat, 1.0, r * 0.80f, g * 0.55f, b * 0.45f, a * 0.95f);
    cairo_set_source(cr, pat);

    if (shape_type == 0) {
        draw_maple_leaf_path(cr, s);
    } else if (shape_type == 1) {
        draw_oak_leaf_path(cr, s);
    } else {
        draw_birch_leaf_path(cr, s);
    }
    cairo_fill(cr);
    cairo_pattern_destroy(pat);

    draw_leaf_veins(cr, s, shape_type, r, g, b, a);

    cairo_restore(cr);
}

static void render_rain_layer(cairo_t *cr, AutumnState *st, float limit_y, int width, float wind, float speed, bool foreground) {
    float base_vx = wind * 135.0f;
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);

    for (int i = 0; i < MAX_RAIN_DROPS; i++) {
        RainDrop *d = &st->rain[i];
        if (!d->active) continue;
        if (foreground ? (d->layer < 2) : (d->layer >= 2)) continue;

        float eff_vx = base_vx + d->vx;
        if (st->sweep_active && d->y >= limit_y - 180.0f &&
            d->x >= st->sweep_x - 150.0f && d->x <= st->sweep_x + 120.0f) {
            eff_vx += 360.0f * st->sweep_dir;
        }

        float vx_s = eff_vx * speed;
        float vy_s = d->vy * speed;
        float mag = sqrtf(vx_s * vx_s + vy_s * vy_s);
        if (mag < 1.0f) continue;

        float ux = vx_s / mag;
        float uy = vy_s / mag;
        float tx = d->x - ux * d->length;
        float ty = d->y - uy * d->length;

        if (tx < -40.0f && d->x < -40.0f) continue;
        if (tx > (float)width + 40.0f && d->x > (float)width + 40.0f) continue;

        float m1x = d->x - ux * (d->length * 0.62f);
        float m1y = d->y - uy * (d->length * 0.62f);
        float m2x = d->x - ux * (d->length * 0.28f);
        float m2y = d->y - uy * (d->length * 0.28f);

        // Seamless 3-segment streak: soft tail -> mid body -> luminous drop tip (zero double-stroke seams)
        cairo_set_source_rgba(cr, 0.68, 0.82, 0.96, (double)d->alpha * 0.22);
        cairo_set_line_width(cr, (double)d->thickness * 0.72);
        cairo_move_to(cr, (double)tx, (double)ty);
        cairo_line_to(cr, (double)m1x, (double)m1y);
        cairo_stroke(cr);

        cairo_set_source_rgba(cr, 0.78, 0.89, 0.99, (double)d->alpha * 0.56);
        cairo_set_line_width(cr, (double)d->thickness * 0.85);
        cairo_move_to(cr, (double)m1x, (double)m1y);
        cairo_line_to(cr, (double)m2x, (double)m2y);
        cairo_stroke(cr);

        cairo_set_source_rgba(cr, 0.90, 0.96, 1.00, (double)d->alpha * 0.88);
        cairo_set_line_width(cr, (double)d->thickness * 0.92);
        cairo_move_to(cr, (double)m2x, (double)m2y);
        cairo_line_to(cr, (double)d->x, (double)d->y);
        cairo_stroke(cr);
    }
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
}

static void render_rain_splashes(cairo_t *cr, AutumnState *st) {
    for (int i = 0; i < MAX_RAIN_SPLASHES; i++) {
        RainSplash *s = &st->splashes[i];
        if (!s->active) continue;

        float fade = s->life / s->max_life;
        float a = s->alpha * fade;

        // Expanding flat water ripple ring on panel surface
        cairo_save(cr);
        cairo_translate(cr, (double)s->x, (double)s->y);
        cairo_scale(cr, 1.0, 0.28);
        cairo_set_source_rgba(cr, 0.80, 0.91, 1.0, (double)a * 0.75);
        cairo_set_line_width(cr, 1.3);
        cairo_arc(cr, 0.0, 0.0, (double)s->radius, 0.0, 2.0 * M_PI);
        cairo_stroke(cr);
        cairo_restore(cr);

        // Two tiny arcing bounce droplets
        cairo_set_source_rgba(cr, 0.86, 0.94, 1.0, (double)a);
        cairo_arc(cr, (double)s->drop1_x, (double)s->drop1_y, 1.15, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_arc(cr, (double)s->drop2_x, (double)s->drop2_y, 1.15, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
    }
}

static void autumn_render(SeasonInstance *inst, cairo_t *cr) {
    if (!inst || !inst->priv) return;
    AutumnState *st = (AutumnState*)inst->priv;

    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_GRAY);

    float limit_y = inst->bar_y > 0 ? inst->bar_y : (float)inst->height;
    float speed = g_config.speed_factor > 0.1f ? g_config.speed_factor : 1.0f;

    // 0. Far & mid background rain streaks
    render_rain_layer(cr, st, limit_y, inst->width, g_config.wind, speed, false);

    // 1. Render autumn mulch bed on dock if leaves & bed enabled
    if (g_config.autumn_leaves && g_config.foliage_bed && inst->bar_y > 0 && inst->bar_y < (float)inst->height) {
        render_autumn_bed(cr, st, inst->bar_y, inst->width, 0.95f);
    }

    // 2. Render all landed leaves on dock
    if (g_config.autumn_leaves && inst->bar_y > 0 && inst->bar_y < (float)inst->height) {
        for (int i = 0; i < MAX_LANDED_LEAVES; i++) {
            LandedLeaf *ll = &st->landed[i];
            if (!ll->active) continue;

            float alpha = ll->alpha;
            if (ll->life < 8.0f) {
                alpha *= (ll->life / 8.0f);
            }

            float shadow_opacity = 0.25f;
            if (ll->settle_time > 0.0f) {
                float t = 1.0f - (ll->settle_time / ll->settle_duration);
                shadow_opacity *= (1.0f - (1.0f - t) * (1.0f - t));
            }

            render_landed_leaf(cr, ll->x, ll->current_y, ll->size,
                               ll->angle, ll->scale_x, ll->scale_y,
                               shadow_opacity,
                               ll->shape_type,
                               ll->r, ll->g, ll->b, alpha);
        }
    }

    // 2.5. Render dock rain splashes & ripples
    render_rain_splashes(cr, st);

    // 3. Render wind sweep wave (tractor analogue)
    if (st->sweep_active) {
        season_render_wind_gust(cr, st->sweep_x, inst->bar_y, st->sweep_wave_phase, st->sweep_dir, false);
    }

    // 4. Render falling & burst leaves with tumbling flutter
    for (int i = 0; i < MAX_AUTUMN_LEAVES; i++) {
        AutumnLeaf *l = &st->leaves[i];
        if (!l->active) continue;
        render_falling_leaf(cr, l->x, l->y, l->size, l->angle, l->sway_phase,
                            l->shape_type, l->r, l->g, l->b, l->alpha);
    }

    // 5. Foreground fast rain streaks for depth parallax
    render_rain_layer(cr, st, limit_y, inst->width, g_config.wind, speed, true);
}

static void autumn_resize(SeasonInstance *inst, int width, int height, float bar_y, int bar_h) {
    if (!inst || !inst->priv) return;
    AutumnState *st = (AutumnState*)inst->priv;
    inst->width = width;
    inst->height = height;
    inst->bar_y = bar_y;
    inst->target_bar_y = bar_y;
    inst->bar_h = bar_h;

    if (width != st->bar_len && width > 0) {
        float *new_bar = (float*)calloc(width, sizeof(float));
        int copy_len = width < st->bar_len ? width : st->bar_len;
        if (st->bar_leaves) {
            memcpy(new_bar, st->bar_leaves, copy_len * sizeof(float));
            free(st->bar_leaves);
        }
        st->bar_leaves = new_bar;
        st->bar_len = width;
    }
}

static void autumn_action(SeasonInstance *inst, const char *action) {
    if (!inst || !inst->priv || !action) return;
    AutumnState *st = (AutumnState*)inst->priv;

    if (strcmp(action, "CLEAR") == 0 || strcmp(action, "clear") == 0) {
        if (st->bar_leaves) {
            memset(st->bar_leaves, 0, st->bar_len * sizeof(float));
        }
        for (int i = 0; i < MAX_LANDED_LEAVES; i++) {
            st->landed[i].active = false;
        }
        for (int i = 0; i < MAX_RAIN_SPLASHES; i++) {
            st->splashes[i].active = false;
        }
        st->landed_count = 0;
        st->landed_head = 0;
    } else if (strcmp(action, "TRACTOR") == 0 || strcmp(action, "tractor") == 0 ||
               strcmp(action, "SWEEP") == 0 || strcmp(action, "sweep") == 0) {
        if (!st->sweep_active) {
            st->sweep_active = true;
            st->sweep_dir = 1.0f;
            st->sweep_x = -140.0f;
            st->sweep_speed = 540.0f;
            st->sweep_wave_phase = 0.0f;
            SSWI_LOG("Autumn wind sweep dispatched!");
        }
    } else if (strcmp(action, "GUST") == 0 || strcmp(action, "gust") == 0) {
        if (!st->sweep_active) {
            st->sweep_active = true;
            st->sweep_dir = 1.0f;
            st->sweep_x = -140.0f;
            st->sweep_speed = 540.0f;
            st->sweep_wave_phase = 0.0f;
        }
        for (int i = 0; i < st->active_leaves_count; i++) {
            st->leaves[i].vx += sswi_randf(40.0f, 100.0f);
            st->leaves[i].angular_vel += sswi_randf(4.0f, 8.0f);
        }
    }
}

static void autumn_destroy(SeasonInstance *inst) {
    if (!inst) return;
    if (inst->priv) {
        AutumnState *st = (AutumnState*)inst->priv;
        if (st->bed_tile) {
            cairo_surface_destroy(st->bed_tile);
            st->bed_tile = NULL;
        }
        if (st->bar_leaves) {
            free(st->bar_leaves);
            st->bar_leaves = NULL;
        }
        free(st);
        inst->priv = NULL;
    }
    free(inst);
}

static void autumn_on_pointer_press(SeasonInstance *inst, float x, float y, guint button, double time) {
    if (!inst || !inst->priv) return;
    AutumnState *st = (AutumnState*)inst->priv;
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

static void autumn_on_pointer_release(SeasonInstance *inst, float x, float y, guint button, double time, const AppConfig *cfg) {
    if (!inst || !inst->priv) return;
    AutumnState *st = (AutumnState*)inst->priv;
    if (!st->pointer_down || button != 1) return;
    st->pointer_down = false;

    float dx = x - st->drag_start_x;
    float dy = y - st->drag_start_y;
    float bar_y = inst->bar_y;

    bool is_flick_up = (dy <= -16.0f) || (st->drag_vel_y < -160.0f) || (st->drag_max_y - y > 18.0f);

    if (is_flick_up && cfg->fountain_height > 0) {
        float min_x = st->drag_min_x - 24.0f;
        float max_x = st->drag_max_x + 24.0f;
        if (min_x < 0.0f) min_x = 0.0f;
        if (max_x > (float)inst->width) max_x = (float)inst->width;

        if (!cfg->autumn_leaves) {
            if (cfg->autumn_rain) {
                for (int i = 0; i < 14; i++) {
                    spawn_rain_splash(st, sswi_randf(min_x, max_x), bar_y, 2, 1.35f);
                }
            }
            return;
        }

        float base_v0 = 475.0f;
        switch (cfg->fountain_height) {
            case 1: base_v0 = 335.0f; break; // Low (~150px)
            case 2: base_v0 = 475.0f; break; // Medium (~260px)
            case 3: base_v0 = 620.0f; break; // High (~420px)
            case 4: base_v0 = 760.0f; break; // Max (~600px)
            default: base_v0 = 475.0f; break;
        }

        float flick_bonus = fminf(fabsf(st->drag_vel_y) * 0.04f, 40.0f);

        int launched = 0;
        for (int i = 0; i < MAX_LANDED_LEAVES; i++) {
            LandedLeaf *ll = &st->landed[i];
            if (!ll->active) continue;

            if (ll->x >= min_x && ll->x <= max_x) {
                ll->active = false;
                if (st->landed_count > 0) st->landed_count--;

                AutumnLeaf *leaf = alloc_autumn_burst_slot(st, (float)inst->height);
                if (leaf) {
                    leaf->active = true;
                    leaf->base_speed = sswi_randf(1.3f, 2.4f);
                    leaf->sway_amp = sswi_randf(2.0f, 3.6f);
                    leaf->sway_speed = sswi_randf(1.6f, 3.0f);
                    leaf->sway_phase = sswi_randf(0.0f, 6.28f);
                    leaf->x = ll->x;
                    leaf->y = bar_y - sswi_randf(2.0f, 10.0f);
                    leaf->size = ll->size;
                    leaf->angle = ll->angle;
                    leaf->angular_vel = sswi_randf(-7.0f, 7.0f);

                    float ang = (float)(M_PI * sswi_randf(0.30, 0.70));
                    float spd = sswi_randf(0.84f, 1.03f) * (base_v0 + flick_bonus);
                    leaf->vx = cosf(ang) * spd * 0.72f + (dx * 0.45f) + (cfg->wind * 25.0f);
                    leaf->vy = -sinf(ang) * spd;
                    leaf->alpha = ll->alpha;
                    leaf->shape_type = ll->shape_type;
                    leaf->r = ll->r; leaf->g = ll->g; leaf->b = ll->b;
                    launched++;
                }
            }
        }

        // Scoop leaf bed in launched region
        int ix0 = (int)min_x;
        int ix1 = (int)max_x;
        for (int cx = ix0; cx <= ix1; cx++) {
            if (cx >= 0 && cx < st->bar_len) {
                st->bar_leaves[cx] = fmaxf(0.0f, st->bar_leaves[cx] - 4.5f);
            }
        }

        int needed = 20 - launched;
        for (int k = 0; k < needed; k++) {
            AutumnLeaf *leaf = alloc_autumn_burst_slot(st, (float)inst->height);
            if (!leaf) break;
            init_leaf(leaf, inst->width, inst->height, false);
            leaf->x = sswi_randf(min_x, max_x);
            leaf->y = bar_y - sswi_randf(2.0f, 10.0f);
            float ang = (float)(M_PI * sswi_randf(0.30, 0.70));
            float spd = sswi_randf(0.82f, 1.02f) * (base_v0 + flick_bonus);
            leaf->vx = cosf(ang) * spd * 0.72f + (dx * 0.40f) + (cfg->wind * 25.0f);
            leaf->vy = -sinf(ang) * spd;
            leaf->angular_vel = sswi_randf(-7.0f, 7.0f);
            launched++;
        }
        SSWI_LOG("Autumn leaf fountain flicked! %d leaves launched (level %d)", launched, cfg->fountain_height);
    }
}

static void autumn_on_pointer_motion(SeasonInstance *inst, float x, float y, double time) {
    if (!inst || !inst->priv) return;
    AutumnState *st = (AutumnState*)inst->priv;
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

const SeasonOps g_autumn_ops = {
    .name = "autumn",
    .create = autumn_create,
    .update = autumn_update,
    .render = autumn_render,
    .resize = autumn_resize,
    .action = autumn_action,
    .destroy = autumn_destroy,
    .on_pointer_press = autumn_on_pointer_press,
    .on_pointer_release = autumn_on_pointer_release,
    .on_pointer_motion = autumn_on_pointer_motion,
};
