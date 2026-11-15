#include "seasons/autumn/autumn.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

static void init_leaf(AutumnLeaf *l, int width, int height, bool random_y) {
    l->active = true;
    l->x = sswi_randf(-40.0f, (float)width + 40.0f);
    l->y = random_y ? sswi_randf(-20.0f, (float)height) : sswi_randf(-50.0f, -10.0f);

    l->size = sswi_randf(8.0f, 15.0f);
    l->base_speed = sswi_randf(1.2f, 2.8f);
    l->vx = sswi_randf(-0.5f, 0.5f);
    l->vy = l->base_speed;
    l->angle = sswi_randf(0.0f, 6.28f);
    l->angular_vel = sswi_randf(-2.0f, 2.0f);
    l->sway_phase = sswi_randf(0.0f, 6.28f);
    l->sway_speed = sswi_randf(1.8f, 3.5f);
    l->sway_amp = sswi_randf(2.0f, 4.0f);
    l->alpha = sswi_randf(0.75f, 0.95f);
    l->shape_type = rand() % 3;

    // Palette of autumn foliage colors
    float c_roll = sswi_randf(0.0f, 1.0f);
    if (c_roll < 0.30f) {
        // Crimson / Maple Red
        l->r = 0.88f + sswi_randf(0.0f, 0.1f);
        l->g = 0.22f + sswi_randf(0.0f, 0.08f);
        l->b = 0.15f;
    } else if (c_roll < 0.65f) {
        // Vibrant Orange / Amber
        l->r = 0.95f;
        l->g = 0.52f + sswi_randf(0.0f, 0.12f);
        l->b = 0.12f;
    } else if (c_roll < 0.88f) {
        // Golden Yellow
        l->r = 0.95f;
        l->g = 0.78f + sswi_randf(0.0f, 0.1f);
        l->b = 0.15f;
    } else {
        // Rustic Russet / Brownish-Gold
        l->r = 0.75f;
        l->g = 0.40f;
        l->b = 0.18f;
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

    int count = 100;
    st->active_leaves_count = count;
    for (int i = 0; i < count; i++) {
        init_leaf(&st->leaves[i], width, height, true);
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
            if (dist_sq < 16900.0f && dist_sq > 1.0f) { // 130px
                float dist = sqrtf(dist_sq);
                float force = (1.0f - dist / 130.0f) * 140.0f;
                l->x += (dx / dist) * force * fdt;
                l->y += (dy / dist) * force * fdt;
                l->angle += 6.0f * fdt;
            }
        }

        // Landing check on bar
        float limit_y = inst->bar_y > 0 ? inst->bar_y : (float)inst->height;
        if (l->y >= limit_y) {
            int bx = (int)l->x;
            if (bx >= 0 && bx < st->bar_len && st->bar_leaves) {
                st->bar_leaves[bx] += 0.8f;
                if (st->bar_leaves[bx] > 20.0f) st->bar_leaves[bx] = 20.0f;
            }
            init_leaf(l, inst->width, inst->height, false);
        } else if (l->x < -60.0f || l->x > inst->width + 60.0f || l->y > inst->height + 30.0f) {
            init_leaf(l, inst->width, inst->height, false);
        }
    }

    // Slowly decay leaf piles
    for (int i = 0; i < st->bar_len; i++) {
        if (st->bar_leaves[i] > 0.0f) {
            st->bar_leaves[i] -= 0.05f * fdt;
            if (st->bar_leaves[i] < 0.0f) st->bar_leaves[i] = 0.0f;
        }
    }
}

static void render_leaf(cairo_t *cr, AutumnLeaf *l) {
    cairo_save(cr);
    cairo_translate(cr, l->x, l->y);
    cairo_rotate(cr, l->angle);

    cairo_set_source_rgba(cr, l->r, l->g, l->b, l->alpha);

    float s = l->size;
    cairo_new_path(cr);
    // Draw stylized multi-lobed leaf
    cairo_move_to(cr, 0, -s);
    cairo_curve_to(cr, s * 0.8f, -s * 0.4f, s * 0.7f, s * 0.5f, 0, s);
    cairo_curve_to(cr, -s * 0.7f, s * 0.5f, -s * 0.8f, -s * 0.4f, 0, -s);
    cairo_fill(cr);

    // Stem and leaf vein
    cairo_set_source_rgba(cr, l->r * 0.7f, l->g * 0.7f, l->b * 0.7f, l->alpha * 0.9f);
    cairo_set_line_width(cr, 1.2);
    cairo_move_to(cr, 0, -s * 0.8f);
    cairo_line_to(cr, 0, s * 1.2f);
    cairo_stroke(cr);

    cairo_restore(cr);
}

static void autumn_render(SeasonInstance *inst, cairo_t *cr) {
    if (!inst || !inst->priv) return;
    AutumnState *st = (AutumnState*)inst->priv;

    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);

    // 1. Render falling leaves
    for (int i = 0; i < st->active_leaves_count; i++) {
        AutumnLeaf *l = &st->leaves[i];
        if (!l->active) continue;
        render_leaf(cr, l);
    }

    // 2. Render accumulated leaf pile on bar
    if (inst->bar_y > 0 && inst->bar_y < inst->height) {
        float by = inst->bar_y;
        for (int x = 0; x < st->bar_len; x += 4) {
            float h = st->bar_leaves[x];
            if (h > 0.5f) {
                // Autumn warm leaf drift
                cairo_set_source_rgba(cr, 0.85, 0.45, 0.15, 0.85);
                cairo_arc(cr, (float)x, by - h * 0.4f, h * 0.7f + 2.0f, 0, M_PI);
                cairo_fill(cr);
            }
        }
    }
}

static void autumn_resize(SeasonInstance *inst, int width, int height, float bar_y, int bar_h) {
    if (!inst || !inst->priv) return;
    AutumnState *st = (AutumnState*)inst->priv;
    inst->width = width;
    inst->height = height;
    inst->bar_y = bar_y;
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
    if (strcmp(action, "CLEAR") == 0) {
        if (st->bar_leaves) {
            memset(st->bar_leaves, 0, st->bar_len * sizeof(float));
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
}

static void autumn_on_pointer_release(SeasonInstance *inst, float x, float y, guint button, double time, const AppConfig *cfg) {
    if (!inst || !inst->priv) return;
    AutumnState *st = (AutumnState*)inst->priv;
    st->pointer_down = false;
}

static void autumn_on_pointer_motion(SeasonInstance *inst, float x, float y, double time) {
    if (!inst || !inst->priv) return;
    AutumnState *st = (AutumnState*)inst->priv;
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
