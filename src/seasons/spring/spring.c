#include "seasons/spring/spring.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

static void init_petal(SpringPetal *p, int width, int height, bool random_y) {
    p->active = true;
    p->x = sswi_randf(-30.0f, (float)width + 30.0f);
    p->y = random_y ? sswi_randf(-20.0f, (float)height) : sswi_randf(-50.0f, -10.0f);

    float roll = sswi_randf(0.0f, 1.0f);
    if (roll < 0.35f) {
        p->layer = 0;
        p->size = sswi_randf(5.5f, 7.5f);
        p->base_speed = sswi_randf(1.1f, 1.9f);
        p->alpha = sswi_randf(0.55f, 0.75f);
        p->sway_amp = sswi_randf(1.0f, 2.0f);
    } else if (roll < 0.80f) {
        p->layer = 1;
        p->size = sswi_randf(8.0f, 11.5f);
        p->base_speed = sswi_randf(1.8f, 2.8f);
        p->alpha = sswi_randf(0.75f, 0.90f);
        p->sway_amp = sswi_randf(1.8f, 3.2f);
    } else {
        p->layer = 2;
        p->size = sswi_randf(12.0f, 16.0f);
        p->base_speed = sswi_randf(2.4f, 3.6f);
        p->alpha = sswi_randf(0.88f, 0.98f);
        p->sway_amp = sswi_randf(2.5f, 4.5f);
    }

    p->vx = sswi_randf(-0.5f, 0.5f);
    p->vy = p->base_speed;
    p->angle = sswi_randf(0.0f, 6.28f);
    p->angular_vel = sswi_randf(-2.0f, 2.0f);
    p->sway_phase = sswi_randf(0.0f, 6.28f);
    p->sway_speed = sswi_randf(1.5f, 3.0f);

    // Natural Japanese cherry blossom palette (delicate creamy pink to subtle blush rose)
    float color_roll = sswi_randf(0.0f, 1.0f);
    if (color_roll < 0.60f) {
        // Classic soft Yoshino cherry pink
        p->r = 1.0f;
        p->g = 0.72f + sswi_randf(0.0f, 0.08f);
        p->b = 0.82f + sswi_randf(0.0f, 0.06f);
    } else if (color_roll < 0.85f) {
        // Deeper Yaezakura rose blush
        p->r = 0.98f;
        p->g = 0.58f + sswi_randf(0.0f, 0.08f);
        p->b = 0.72f + sswi_randf(0.0f, 0.08f);
    } else {
        // Pure delicate pale blossom highlight
        p->r = 1.0f;
        p->g = 0.85f;
        p->b = 0.90f;
    }
}

// Authentic cherry blossom petal silhouette with iconic top notch and tapered base
static void draw_sakura_petal_path(cairo_t *cr, float s) {
    cairo_new_path(cr);
    cairo_move_to(cr, 0, s * 0.65f);
    cairo_curve_to(cr, -s * 0.38f, s * 0.42f, -s * 0.58f, -0.05f, -s * 0.50f, -s * 0.40f);
    cairo_curve_to(cr, -s * 0.44f, -s * 0.72f, -s * 0.18f, -s * 0.82f, -s * 0.04f, -s * 0.60f);
    cairo_line_to(cr, 0.0f, -s * 0.46f); // iconic V-notch dip
    cairo_line_to(cr, s * 0.04f, -s * 0.60f);
    cairo_curve_to(cr, s * 0.18f, -s * 0.82f, s * 0.44f, -s * 0.72f, s * 0.50f, -s * 0.40f);
    cairo_curve_to(cr, s * 0.58f, -0.05f, s * 0.38f, s * 0.42f, 0, s * 0.65f);
    cairo_close_path(cr);
}

static SeasonInstance* spring_create(int width, int height, float bar_y, int bar_h) {
    SeasonInstance *inst = (SeasonInstance*)calloc(1, sizeof(SeasonInstance));
    SpringState *st = (SpringState*)calloc(1, sizeof(SpringState));
    inst->ops = &g_spring_ops;
    inst->priv = st;
    inst->width = width;
    inst->height = height;
    inst->bar_y = bar_y;
    inst->target_bar_y = bar_y;
    inst->bar_h = bar_h;

    st->bar_len = width > 0 ? width : 1920;
    st->bar_petals = (float*)calloc(st->bar_len, sizeof(float));

    int count = 110;
    if (count > MAX_SPRING_PETALS) count = MAX_SPRING_PETALS;
    st->active_petals_count = count;

    for (int i = 0; i < count; i++) {
        init_petal(&st->petals[i], width, height, true);
    }

    // Seed realistic resting petals along the dock
    if (bar_y > 0 && bar_y < (float)height) {
        int initial_landed = 28;
        for (int i = 0; i < initial_landed; i++) {
            st->landed[i].active = true;
            st->landed[i].x = sswi_randf(50.0f, (float)width - 50.0f);
            st->landed[i].offset_y = sswi_randf(-1.5f, 3.5f);
            st->landed[i].size = sswi_randf(8.5f, 13.0f);

            // Lay flat on dock with gentle tilt
            float base_ang = (rand() % 2 == 0) ? 0.0f : (float)M_PI;
            st->landed[i].angle = base_ang + sswi_randf(-0.30f, 0.30f);
            st->landed[i].flatness = sswi_randf(0.38f, 0.55f);

            st->landed[i].r = 1.0f;
            st->landed[i].g = sswi_randf(0.68f, 0.78f);
            st->landed[i].b = sswi_randf(0.78f, 0.88f);
            st->landed[i].alpha = sswi_randf(0.82f, 0.95f);
            st->landed[i].max_life = sswi_randf(120.0f, 240.0f);
            st->landed[i].life = st->landed[i].max_life;
        }
        st->landed_count = initial_landed;
        st->landed_head = initial_landed;
    }

    return inst;
}

static void spring_update(SeasonInstance *inst, double dt, const AppConfig *cfg) {
    if (!inst || !inst->priv) return;
    SpringState *st = (SpringState*)inst->priv;
    float fdt = (float)dt;
    if (fdt > 0.1f) fdt = 0.1f;
    st->elapsed_time += fdt;

    // Smooth transition of bar_y
    if (fabsf(inst->target_bar_y - inst->bar_y) > 0.1f) {
        inst->bar_y += (inst->target_bar_y - inst->bar_y) * (1.0f - expf(-8.0f * fdt));
    }

    int target_count = cfg->max_flakes / 2;
    if (target_count < 20) target_count = 20;
    if (target_count > MAX_SPRING_PETALS) target_count = MAX_SPRING_PETALS;
    st->active_petals_count = target_count;

    float wind_x = cfg->wind * 45.0f;
    float limit_y = inst->bar_y > 0 ? inst->bar_y : (float)inst->height;

    // 1. Update falling petals in air
    for (int i = 0; i < st->active_petals_count; i++) {
        SpringPetal *p = &st->petals[i];
        if (!p->active) continue;

        p->sway_phase += p->sway_speed * fdt;
        p->angle += p->angular_vel * fdt;

        float sway = sinf(p->sway_phase) * p->sway_amp * 20.0f;
        p->x += (p->vx + wind_x + sway) * fdt;
        p->y += (p->vy * 35.0f) * fdt;

        // Pointer reaction in air
        if (st->pointer_down) {
            float dx = p->x - st->drag_cur_x;
            float dy = p->y - st->drag_cur_y;
            float dist_sq = dx * dx + dy * dy;
            if (dist_sq < 19600.0f && dist_sq > 1.0f) { // 140px radius
                float dist = sqrtf(dist_sq);
                float force = (1.0f - dist / 140.0f) * 150.0f;
                p->x += (dx / dist) * force * fdt;
                p->y += (dy / dist) * force * fdt;
                p->angle += 5.0f * fdt;
            }
        }

        // Landing check on dock
        if (p->y >= limit_y) {
            if (cfg->snow_accumulation && limit_y < (float)inst->height - 5.0f) {
                // Land as a realistic, horizontally resting petal on the dock
                int lidx = st->landed_head;
                st->landed[lidx].active = true;
                st->landed[lidx].x = p->x;
                st->landed[lidx].offset_y = sswi_randf(-1.5f, 3.5f);
                st->landed[lidx].size = p->size * 0.95f;

                // Rest flat horizontally with slight natural rotation
                float base_ang = (rand() % 2 == 0) ? 0.0f : (float)M_PI;
                st->landed[lidx].angle = base_ang + sswi_randf(-0.35f, 0.35f);
                st->landed[lidx].flatness = sswi_randf(0.38f, 0.55f);

                st->landed[lidx].r = p->r;
                st->landed[lidx].g = p->g;
                st->landed[lidx].b = p->b;
                st->landed[lidx].alpha = p->alpha;
                st->landed[lidx].max_life = sswi_randf(90.0f, 200.0f);
                st->landed[lidx].life = st->landed[lidx].max_life;

                st->landed_head = (st->landed_head + 1) % MAX_LANDED_PETALS;
                if (st->landed_count < MAX_LANDED_PETALS) st->landed_count++;
            }
            init_petal(p, inst->width, inst->height, false);
        } else if (p->x < -50.0f || p->x > inst->width + 50.0f || p->y > inst->height + 20.0f) {
            init_petal(p, inst->width, inst->height, false);
        }
    }

    // 2. Update landed petals (gradual fadeout, pointer push)
    for (int i = 0; i < MAX_LANDED_PETALS; i++) {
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
            if (dist_sq < 10000.0f && dist_sq > 1.0f) { // 100px
                float dist = sqrtf(dist_sq);
                float force = (1.0f - dist / 100.0f) * 110.0f;
                st->landed[i].x += (dx / dist) * force * fdt;
                st->landed[i].angle += 2.0f * fdt;
            }
        }
    }
}

// Render a petal tumbling gracefully through the air
static void render_falling_petal(cairo_t *cr, float x, float y, float size, float angle, float sway_phase, float r, float g, float b, float a) {
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_rotate(cr, angle);

    // 3D tumbling flutter effect: width oscillates as petal flips in air
    float flip = cosf(sway_phase);
    float x_scale = fabsf(flip);
    if (x_scale < 0.18f) x_scale = 0.18f;
    cairo_scale(cr, x_scale, 1.0f);

    cairo_pattern_t *pat = cairo_pattern_create_linear(0, size * 0.65f, 0, -size * 0.75f);
    cairo_pattern_add_color_stop_rgba(pat, 0.0, 1.0f, 0.94f, 0.97f, a * 0.90f);
    cairo_pattern_add_color_stop_rgba(pat, 0.65, r, g, b, a);
    cairo_pattern_add_color_stop_rgba(pat, 1.0, r * 0.95f, g * 0.85f, b * 0.90f, a * 0.92f);

    cairo_set_source(cr, pat);
    draw_sakura_petal_path(cr, size);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(pat);

    // Subtle edge highlight
    cairo_set_source_rgba(cr, 1.0f, 0.85f, 0.92f, a * 0.35f);
    cairo_set_line_width(cr, 0.75f);
    cairo_stroke(cr);

    cairo_restore(cr);
}

// Render a petal lying flat on the dock in 2.5D perspective
static void render_landed_petal(cairo_t *cr, float x, float y, float size, float angle, float flatness, float r, float g, float b, float a) {
    cairo_save(cr);
    cairo_translate(cr, x, y);

    // 1. Soft delicate drop shadow under the resting petal
    cairo_save(cr);
    cairo_scale(cr, size * 0.85f, size * 0.28f);
    cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.16f * a);
    cairo_arc(cr, 0, 1.6f, 1.0, 0, 2 * M_PI);
    cairo_fill(cr);
    cairo_restore(cr);

    // 2. Rotate with gentle natural tilt and flatten for horizontal resting perspective
    cairo_rotate(cr, angle);
    cairo_scale(cr, 1.0f, flatness);

    cairo_pattern_t *pat = cairo_pattern_create_linear(0, size * 0.65f, 0, -size * 0.75f);
    cairo_pattern_add_color_stop_rgba(pat, 0.0, 1.0f, 0.94f, 0.97f, a * 0.92f);
    cairo_pattern_add_color_stop_rgba(pat, 0.65, r, g, b, a);
    cairo_pattern_add_color_stop_rgba(pat, 1.0, r * 0.95f, g * 0.85f, b * 0.90f, a * 0.95f);

    cairo_set_source(cr, pat);
    draw_sakura_petal_path(cr, size);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(pat);

    // Delicate translucent border
    cairo_set_source_rgba(cr, 1.0f, 0.80f, 0.88f, a * 0.30f);
    cairo_set_line_width(cr, 0.75f);
    cairo_stroke(cr);

    cairo_restore(cr);
}

static void spring_render(SeasonInstance *inst, cairo_t *cr) {
    if (!inst || !inst->priv) return;
    SpringState *st = (SpringState*)inst->priv;

    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);

    // 1. Render all landed petals resting cleanly and naturally on the dock
    if (inst->bar_y > 0 && inst->bar_y < (float)inst->height) {
        for (int i = 0; i < MAX_LANDED_PETALS; i++) {
            if (!st->landed[i].active) continue;

            float alpha = st->landed[i].alpha;
            if (st->landed[i].life < 8.0f) {
                alpha *= (st->landed[i].life / 8.0f);
            }
            float py = inst->bar_y + st->landed[i].offset_y;
            render_landed_petal(cr, st->landed[i].x, py, st->landed[i].size,
                                st->landed[i].angle, st->landed[i].flatness,
                                st->landed[i].r, st->landed[i].g, st->landed[i].b, alpha);
        }
    }

    // 2. Render falling sakura petals with 3D fluttering
    for (int i = 0; i < st->active_petals_count; i++) {
        SpringPetal *p = &st->petals[i];
        if (!p->active) continue;
        render_falling_petal(cr, p->x, p->y, p->size, p->angle, p->sway_phase, p->r, p->g, p->b, p->alpha);
    }
}

static void spring_resize(SeasonInstance *inst, int width, int height, float bar_y, int bar_h) {
    if (!inst || !inst->priv) return;
    SpringState *st = (SpringState*)inst->priv;
    inst->width = width;
    inst->height = height;
    inst->bar_y = bar_y;
    inst->target_bar_y = bar_y;
    inst->bar_h = bar_h;

    if (width != st->bar_len && width > 0) {
        float *new_bar = (float*)calloc(width, sizeof(float));
        int copy_len = width < st->bar_len ? width : st->bar_len;
        if (st->bar_petals) {
            memcpy(new_bar, st->bar_petals, copy_len * sizeof(float));
            free(st->bar_petals);
        }
        st->bar_petals = new_bar;
        st->bar_len = width;
    }
}

static void spring_action(SeasonInstance *inst, const char *action) {
    if (!inst || !inst->priv || !action) return;
    SpringState *st = (SpringState*)inst->priv;

    if (strcmp(action, "CLEAR") == 0 || strcmp(action, "clear") == 0) {
        if (st->bar_petals) {
            memset(st->bar_petals, 0, st->bar_len * sizeof(float));
        }
        for (int i = 0; i < MAX_LANDED_PETALS; i++) {
            st->landed[i].active = false;
        }
        st->landed_count = 0;
        st->landed_head = 0;
    } else if (strcmp(action, "BREEZE") == 0 || strcmp(action, "breeze") == 0) {
        for (int i = 0; i < st->active_petals_count; i++) {
            st->petals[i].vx += sswi_randf(40.0f, 90.0f);
            st->petals[i].angular_vel += sswi_randf(4.0f, 8.0f);
        }
    } else if (strcmp(action, "BLOOM") == 0 || strcmp(action, "bloom") == 0) {
        // Spawn a burst of fresh petals onto the dock
        for (int i = 0; i < 20; i++) {
            int lidx = st->landed_head;
            st->landed[lidx].active = true;
            st->landed[lidx].x = sswi_randf(60.0f, (float)inst->width - 60.0f);
            st->landed[lidx].offset_y = sswi_randf(-1.5f, 3.5f);
            st->landed[lidx].size = sswi_randf(9.0f, 13.5f);
            float base_ang = (rand() % 2 == 0) ? 0.0f : (float)M_PI;
            st->landed[lidx].angle = base_ang + sswi_randf(-0.35f, 0.35f);
            st->landed[lidx].flatness = sswi_randf(0.38f, 0.55f);
            st->landed[lidx].r = 1.0f;
            st->landed[lidx].g = sswi_randf(0.68f, 0.78f);
            st->landed[lidx].b = sswi_randf(0.80f, 0.88f);
            st->landed[lidx].alpha = 0.95f;
            st->landed[lidx].max_life = sswi_randf(100.0f, 200.0f);
            st->landed[lidx].life = st->landed[lidx].max_life;
            st->landed_head = (st->landed_head + 1) % MAX_LANDED_PETALS;
            if (st->landed_count < MAX_LANDED_PETALS) st->landed_count++;
        }
    }
}

static void spring_destroy(SeasonInstance *inst) {
    if (!inst) return;
    if (inst->priv) {
        SpringState *st = (SpringState*)inst->priv;
        if (st->bar_petals) {
            free(st->bar_petals);
            st->bar_petals = NULL;
        }
        free(st);
        inst->priv = NULL;
    }
    free(inst);
}

static void spring_on_pointer_press(SeasonInstance *inst, float x, float y, guint button, double time) {
    if (!inst || !inst->priv) return;
    SpringState *st = (SpringState*)inst->priv;
    st->pointer_down = true;
    st->drag_cur_x = x;
    st->drag_cur_y = y;
    st->last_drag_x = x;
    st->last_drag_y = y;
}

static void spring_on_pointer_release(SeasonInstance *inst, float x, float y, guint button, double time, const AppConfig *cfg) {
    if (!inst || !inst->priv) return;
    SpringState *st = (SpringState*)inst->priv;
    st->pointer_down = false;
}

static void spring_on_pointer_motion(SeasonInstance *inst, float x, float y, double time) {
    if (!inst || !inst->priv) return;
    SpringState *st = (SpringState*)inst->priv;
    st->last_drag_x = st->drag_cur_x;
    st->last_drag_y = st->drag_cur_y;
    st->drag_cur_x = x;
    st->drag_cur_y = y;
}

const SeasonOps g_spring_ops = {
    .name = "spring",
    .create = spring_create,
    .update = spring_update,
    .render = spring_render,
    .resize = spring_resize,
    .action = spring_action,
    .destroy = spring_destroy,
    .on_pointer_press = spring_on_pointer_press,
    .on_pointer_release = spring_on_pointer_release,
    .on_pointer_motion = spring_on_pointer_motion,
};
