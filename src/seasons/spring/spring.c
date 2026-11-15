#include "seasons/spring/spring.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

static void init_petal(SpringPetal *p, int width, int height, bool random_y) {
    p->active = true;
    p->x = sswi_randf(-40.0f, (float)width + 40.0f);
    p->y = random_y ? sswi_randf(-20.0f, (float)height) : sswi_randf(-50.0f, -10.0f);

    float roll = sswi_randf(0.0f, 1.0f);
    if (roll < 0.35f) {
        p->layer = 0;
        p->size = sswi_randf(3.0f, 5.0f);
        p->base_speed = sswi_randf(1.0f, 1.8f);
        p->alpha = sswi_randf(0.40f, 0.65f);
        p->sway_amp = sswi_randf(1.0f, 2.0f);
    } else if (roll < 0.80f) {
        p->layer = 1;
        p->size = sswi_randf(5.5f, 8.5f);
        p->base_speed = sswi_randf(1.6f, 2.8f);
        p->alpha = sswi_randf(0.65f, 0.85f);
        p->sway_amp = sswi_randf(1.8f, 3.2f);
    } else {
        p->layer = 2;
        p->size = sswi_randf(9.0f, 13.0f);
        p->base_speed = sswi_randf(2.4f, 3.6f);
        p->alpha = sswi_randf(0.85f, 0.98f);
        p->sway_amp = sswi_randf(2.5f, 4.5f);
    }

    p->vx = sswi_randf(-0.5f, 0.5f);
    p->vy = p->base_speed;
    p->angle = sswi_randf(0.0f, 6.28f);
    p->angular_vel = sswi_randf(-2.5f, 2.5f);
    p->sway_phase = sswi_randf(0.0f, 6.28f);
    p->sway_speed = sswi_randf(1.5f, 3.0f);

    // Sakura pink / cherry blossom color variation
    float color_roll = sswi_randf(0.0f, 1.0f);
    if (color_roll < 0.60f) {
        // Delicate soft blossom pink
        p->r = 1.0f;
        p->g = 0.73f + sswi_randf(0.0f, 0.08f);
        p->b = 0.82f + sswi_randf(0.0f, 0.08f);
    } else if (color_roll < 0.85f) {
        // Rose tint
        p->r = 0.98f;
        p->g = 0.58f + sswi_randf(0.0f, 0.08f);
        p->b = 0.72f + sswi_randf(0.0f, 0.08f);
    } else {
        // White-pink highlight
        p->r = 1.0f;
        p->g = 0.88f;
        p->b = 0.92f;
    }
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

    int count = 120; // Default spring petal count
    if (count > MAX_SPRING_PETALS) count = MAX_SPRING_PETALS;
    st->active_petals_count = count;

    for (int i = 0; i < count; i++) {
        init_petal(&st->petals[i], width, height, true);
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

    for (int i = 0; i < st->active_petals_count; i++) {
        SpringPetal *p = &st->petals[i];
        if (!p->active) continue;

        p->sway_phase += p->sway_speed * fdt;
        p->angle += p->angular_vel * fdt;

        float sway = sinf(p->sway_phase) * p->sway_amp * 20.0f;
        p->x += (p->vx + wind_x + sway) * fdt;
        p->y += (p->vy * 35.0f) * fdt;

        // Interaction with pointer
        if (st->pointer_down) {
            float dx = p->x - st->drag_cur_x;
            float dy = p->y - st->drag_cur_y;
            float dist_sq = dx * dx + dy * dy;
            if (dist_sq < 14400.0f && dist_sq > 1.0f) { // 120px radius
                float dist = sqrtf(dist_sq);
                float force = (1.0f - dist / 120.0f) * 120.0f;
                p->x += (dx / dist) * force * fdt;
                p->y += (dy / dist) * force * fdt;
                p->angle += 5.0f * fdt;
            }
        }

        // Check landing on bar or off-screen
        float limit_y = inst->bar_y > 0 ? inst->bar_y : (float)inst->height;
        if (p->y >= limit_y) {
            int bx = (int)p->x;
            if (bx >= 0 && bx < st->bar_len && st->bar_petals) {
                st->bar_petals[bx] += 0.5f;
                if (st->bar_petals[bx] > 15.0f) st->bar_petals[bx] = 15.0f;
            }
            init_petal(p, inst->width, inst->height, false);
        } else if (p->x < -50.0f || p->x > inst->width + 50.0f || p->y > inst->height + 20.0f) {
            init_petal(p, inst->width, inst->height, false);
        }
    }

    // Slowly decay accumulated petals on bar
    for (int i = 0; i < st->bar_len; i++) {
        if (st->bar_petals[i] > 0.0f) {
            st->bar_petals[i] -= 0.08f * fdt;
            if (st->bar_petals[i] < 0.0f) st->bar_petals[i] = 0.0f;
        }
    }
}

static void render_petal(cairo_t *cr, float x, float y, float size, float angle, float r, float g, float b, float a) {
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_rotate(cr, angle);

    // Draw stylized cherry blossom petal
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_new_path(cr);
    cairo_scale(cr, size, size * 0.6f);
    cairo_arc(cr, 0, 0, 1.0, 0, 2 * M_PI);
    cairo_fill(cr);

    // Highlight notch
    cairo_set_source_rgba(cr, 1.0, 0.9, 0.95, a * 0.7f);
    cairo_new_path(cr);
    cairo_arc(cr, 0.3, 0, 0.4, 0, 2 * M_PI);
    cairo_fill(cr);

    cairo_restore(cr);
}

static void spring_render(SeasonInstance *inst, cairo_t *cr) {
    if (!inst || !inst->priv) return;
    SpringState *st = (SpringState*)inst->priv;

    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);

    // 1. Render falling sakura petals
    for (int i = 0; i < st->active_petals_count; i++) {
        SpringPetal *p = &st->petals[i];
        if (!p->active) continue;
        render_petal(cr, p->x, p->y, p->size, p->angle, p->r, p->g, p->b, p->alpha);
    }

    // 2. Render accumulated petals & gentle green moss/sprouts on navigation bar
    if (inst->bar_y > 0 && inst->bar_y < inst->height) {
        float by = inst->bar_y;
        for (int x = 0; x < st->bar_len; x += 3) {
            float h = st->bar_petals[x];
            if (h > 0.5f) {
                // Soft pink petal mound
                cairo_set_source_rgba(cr, 1.0, 0.75, 0.85, 0.75);
                cairo_arc(cr, (float)x, by - h * 0.5f, h * 0.8f + 1.0f, 0, M_PI);
                cairo_fill(cr);

                // Small green sprout if petal layer is thick enough
                if (h > 4.0f) {
                    cairo_set_source_rgba(cr, 0.4, 0.85, 0.3, 0.85);
                    cairo_set_line_width(cr, 1.5);
                    cairo_move_to(cr, (float)x, by - h * 0.5f);
                    cairo_line_to(cr, (float)x - 2.0f, by - h - 3.0f);
                    cairo_stroke(cr);
                }
            }
        }
    }
}

static void spring_resize(SeasonInstance *inst, int width, int height, float bar_y, int bar_h) {
    if (!inst || !inst->priv) return;
    SpringState *st = (SpringState*)inst->priv;
    inst->width = width;
    inst->height = height;
    inst->bar_y = bar_y;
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
    if (strcmp(action, "CLEAR") == 0) {
        if (st->bar_petals) {
            memset(st->bar_petals, 0, st->bar_len * sizeof(float));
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
}

static void spring_on_pointer_release(SeasonInstance *inst, float x, float y, guint button, double time, const AppConfig *cfg) {
    if (!inst || !inst->priv) return;
    SpringState *st = (SpringState*)inst->priv;
    st->pointer_down = false;
}

static void spring_on_pointer_motion(SeasonInstance *inst, float x, float y, double time) {
    if (!inst || !inst->priv) return;
    SpringState *st = (SpringState*)inst->priv;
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
