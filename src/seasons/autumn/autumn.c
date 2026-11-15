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
    l->vy = l->base_speed;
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

    st->bar_len = width > 0 ? width : 1920;
    st->bar_leaves = (float*)calloc(st->bar_len, sizeof(float));

    int count = 95;
    if (count > MAX_AUTUMN_LEAVES) count = MAX_AUTUMN_LEAVES;
    st->active_leaves_count = count;

    for (int i = 0; i < count; i++) {
        init_leaf(&st->leaves[i], width, height, true);
    }

    // Seed realistic autumn leaves resting along the dock
    if (bar_y > 0 && bar_y < (float)height) {
        int initial_landed = 32;
        for (int i = 0; i < initial_landed; i++) {
            st->landed[i].active = true;
            st->landed[i].x = sswi_randf(50.0f, (float)width - 50.0f);
            st->landed[i].offset_y = sswi_randf(-1.5f, 3.5f);
            st->landed[i].size = sswi_randf(12.0f, 18.0f);

            // Lay flat on dock with gentle tilt
            float base_ang = (rand() % 2 == 0) ? 0.0f : (float)M_PI;
            st->landed[i].angle = base_ang + sswi_randf(-0.30f, 0.30f);
            st->landed[i].flatness = sswi_randf(0.38f, 0.55f);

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

static void autumn_update(SeasonInstance *inst, double dt, const AppConfig *cfg) {
    if (!inst || !inst->priv) return;
    AutumnState *st = (AutumnState*)inst->priv;
    float fdt = (float)dt;
    if (fdt > 0.1f) fdt = 0.1f;
    st->elapsed_time += fdt;

    if (fabsf(inst->target_bar_y - inst->bar_y) > 0.1f) {
        inst->bar_y += (inst->target_bar_y - inst->bar_y) * (1.0f - expf(-8.0f * fdt));
    }

    int target_count = cfg->max_flakes / 2;
    if (target_count < 20) target_count = 20;
    if (target_count > MAX_AUTUMN_LEAVES) target_count = MAX_AUTUMN_LEAVES;
    st->active_leaves_count = target_count;

    float wind_x = cfg->wind * 50.0f;
    float limit_y = inst->bar_y > 0 ? inst->bar_y : (float)inst->height;

    // 1. Update falling leaves
    for (int i = 0; i < st->active_leaves_count; i++) {
        AutumnLeaf *l = &st->leaves[i];
        if (!l->active) continue;

        l->sway_phase += l->sway_speed * fdt;
        l->angle += l->angular_vel * fdt;

        float sway = sinf(l->sway_phase) * l->sway_amp * 22.0f;
        l->x += (l->vx + wind_x + sway) * fdt;
        l->y += (l->vy * 32.0f) * fdt;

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

        // Landing check on dock
        if (l->y >= limit_y) {
            if (cfg->snow_accumulation && limit_y < (float)inst->height - 5.0f) {
                // Land as visible resting leaf on dock
                int lidx = st->landed_head;
                st->landed[lidx].active = true;
                st->landed[lidx].x = l->x;
                st->landed[lidx].offset_y = sswi_randf(-1.5f, 3.5f);
                st->landed[lidx].size = l->size * 0.95f;

                // Lay flat horizontally with slight natural tilt
                float base_ang = (rand() % 2 == 0) ? 0.0f : (float)M_PI;
                st->landed[lidx].angle = base_ang + sswi_randf(-0.35f, 0.35f);
                st->landed[lidx].flatness = sswi_randf(0.38f, 0.55f);

                st->landed[lidx].shape_type = l->shape_type;
                st->landed[lidx].r = l->r;
                st->landed[lidx].g = l->g;
                st->landed[lidx].b = l->b;
                st->landed[lidx].alpha = l->alpha;
                st->landed[lidx].max_life = sswi_randf(90.0f, 210.0f);
                st->landed[lidx].life = st->landed[lidx].max_life;

                st->landed_head = (st->landed_head + 1) % MAX_LANDED_LEAVES;
                if (st->landed_count < MAX_LANDED_LEAVES) st->landed_count++;
            }
            init_leaf(l, inst->width, inst->height, false);
        } else if (l->x < -60.0f || l->x > inst->width + 60.0f || l->y > inst->height + 30.0f) {
            init_leaf(l, inst->width, inst->height, false);
        }
    }

    // 2. Update landed leaves (fadeout, pointer push)
    for (int i = 0; i < MAX_LANDED_LEAVES; i++) {
        if (!st->landed[i].active) continue;

        st->landed[i].life -= fdt;
        if (st->landed[i].life <= 0.0f) {
            st->landed[i].active = false;
            if (st->landed_count > 0) st->landed_count--;
            continue;
        }

        // Pointer shuffle on the dock
        if (st->pointer_down) {
            float py = inst->bar_y + st->landed[i].offset_y;
            float dx = st->landed[i].x - st->drag_cur_x;
            float dy = py - st->drag_cur_y;
            float dist_sq = dx * dx + dy * dy;
            if (dist_sq < 10000.0f && dist_sq > 1.0f) {
                float dist = sqrtf(dist_sq);
                float force = (1.0f - dist / 100.0f) * 120.0f;
                st->landed[i].x += (dx / dist) * force * fdt;
                st->landed[i].angle += 2.5f * fdt;
            }
        }
    }
}

static void render_falling_leaf(cairo_t *cr, float x, float y, float s, float angle, float sway_phase, int shape_type, float r, float g, float b, float a) {
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_rotate(cr, angle);

    // 3D tumbling flutter effect
    float flip = cosf(sway_phase);
    float x_scale = fabsf(flip);
    if (x_scale < 0.20f) x_scale = 0.20f;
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
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(pat);

    // Subtle edge highlight
    cairo_set_source_rgba(cr, 1.0f, 0.85f, 0.40f, a * 0.28f);
    cairo_set_line_width(cr, 0.8f);
    cairo_stroke(cr);

    // Leaf veins
    draw_leaf_veins(cr, s, shape_type, r, g, b, a);

    cairo_restore(cr);
}

static void render_landed_leaf(cairo_t *cr, float x, float y, float s, float angle, float flatness, int shape_type, float r, float g, float b, float a) {
    cairo_save(cr);
    cairo_translate(cr, x, y);

    // 1. Soft contact shadow on dock
    cairo_save(cr);
    cairo_scale(cr, s * 0.90f, s * 0.30f);
    cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.18f * a);
    cairo_arc(cr, 0, 1.8f, 1.0, 0, 2 * M_PI);
    cairo_fill(cr);
    cairo_restore(cr);

    // 2. Rotate with gentle tilt and flatten for horizontal resting perspective
    cairo_rotate(cr, angle);
    cairo_scale(cr, 1.0f, flatness);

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
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(pat);

    cairo_set_source_rgba(cr, 1.0f, 0.80f, 0.40f, a * 0.25f);
    cairo_set_line_width(cr, 0.75f);
    cairo_stroke(cr);

    draw_leaf_veins(cr, s, shape_type, r, g, b, a);

    cairo_restore(cr);
}

static void autumn_render(SeasonInstance *inst, cairo_t *cr) {
    if (!inst || !inst->priv) return;
    AutumnState *st = (AutumnState*)inst->priv;

    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);

    // 1. Render all landed leaves on dock (clean, no artificial lines!)
    if (inst->bar_y > 0 && inst->bar_y < (float)inst->height) {
        for (int i = 0; i < MAX_LANDED_LEAVES; i++) {
            if (!st->landed[i].active) continue;

            float alpha = st->landed[i].alpha;
            if (st->landed[i].life < 8.0f) {
                alpha *= (st->landed[i].life / 8.0f);
            }
            float py = inst->bar_y + st->landed[i].offset_y;
            render_landed_leaf(cr, st->landed[i].x, py, st->landed[i].size,
                               st->landed[i].angle, st->landed[i].flatness,
                               st->landed[i].shape_type,
                               st->landed[i].r, st->landed[i].g, st->landed[i].b, alpha);
        }
    }

    // 2. Render falling leaves with tumbling flutter
    for (int i = 0; i < st->active_leaves_count; i++) {
        AutumnLeaf *l = &st->leaves[i];
        if (!l->active) continue;
        render_falling_leaf(cr, l->x, l->y, l->size, l->angle, l->sway_phase,
                            l->shape_type, l->r, l->g, l->b, l->alpha);
    }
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
        st->landed_count = 0;
        st->landed_head = 0;
    } else if (strcmp(action, "GUST") == 0 || strcmp(action, "gust") == 0) {
        // Wind gust swirls falling leaves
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
    st->drag_cur_x = x;
    st->drag_cur_y = y;
    st->last_drag_x = x;
    st->last_drag_y = y;
}

static void autumn_on_pointer_release(SeasonInstance *inst, float x, float y, guint button, double time, const AppConfig *cfg) {
    if (!inst || !inst->priv) return;
    AutumnState *st = (AutumnState*)inst->priv;
    st->pointer_down = false;
}

static void autumn_on_pointer_motion(SeasonInstance *inst, float x, float y, double time) {
    if (!inst || !inst->priv) return;
    AutumnState *st = (AutumnState*)inst->priv;
    st->last_drag_x = st->drag_cur_x;
    st->last_drag_y = st->drag_cur_y;
    st->drag_cur_x = x;
    st->drag_cur_y = y;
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
