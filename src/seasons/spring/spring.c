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
        p->size = sswi_randf(3.5f, 5.5f);
        p->base_speed = sswi_randf(1.0f, 1.8f);
        p->alpha = sswi_randf(0.40f, 0.65f);
        p->sway_amp = sswi_randf(1.0f, 2.0f);
    } else if (roll < 0.80f) {
        p->layer = 1;
        p->size = sswi_randf(6.0f, 9.0f);
        p->base_speed = sswi_randf(1.6f, 2.8f);
        p->alpha = sswi_randf(0.65f, 0.85f);
        p->sway_amp = sswi_randf(1.8f, 3.2f);
    } else {
        p->layer = 2;
        p->size = sswi_randf(9.5f, 13.5f);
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
        p->g = 0.72f + sswi_randf(0.0f, 0.08f);
        p->b = 0.82f + sswi_randf(0.0f, 0.08f);
    } else if (color_roll < 0.85f) {
        // Rose tint
        p->r = 0.98f;
        p->g = 0.55f + sswi_randf(0.0f, 0.08f);
        p->b = 0.70f + sswi_randf(0.0f, 0.08f);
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

    int count = 120;
    if (count > MAX_SPRING_PETALS) count = MAX_SPRING_PETALS;
    st->active_petals_count = count;

    for (int i = 0; i < count; i++) {
        init_petal(&st->petals[i], width, height, true);
    }

    // Seed initial landed petals along the bar so the user sees them immediately!
    if (bar_y > 0 && bar_y < (float)height) {
        int initial_landed = 35;
        for (int i = 0; i < initial_landed; i++) {
            st->landed[i].active = true;
            st->landed[i].x = sswi_randf(40.0f, (float)width - 40.0f);
            st->landed[i].offset_y = sswi_randf(-2.0f, 4.0f);
            st->landed[i].size = sswi_randf(6.0f, 11.0f);
            st->landed[i].angle = sswi_randf(0.0f, 6.28f);
            st->landed[i].r = 1.0f;
            st->landed[i].g = sswi_randf(0.65f, 0.80f);
            st->landed[i].b = sswi_randf(0.78f, 0.90f);
            st->landed[i].alpha = sswi_randf(0.80f, 0.95f);
            st->landed[i].max_life = sswi_randf(120.0f, 240.0f);
            st->landed[i].life = st->landed[i].max_life;
        }
        st->landed_count = initial_landed;
        st->landed_head = initial_landed;

        // Seed some soft continuous carpet
        for (int x = 0; x < st->bar_len; x++) {
            st->bar_petals[x] = sswi_randf(1.0f, 3.5f);
        }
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
    if (target_count < 25) target_count = 25;
    if (target_count > MAX_SPRING_PETALS) target_count = MAX_SPRING_PETALS;
    st->active_petals_count = target_count;

    float wind_x = cfg->wind * 45.0f;
    float limit_y = inst->bar_y > 0 ? inst->bar_y : (float)inst->height;

    // 1. Update falling petals
    for (int i = 0; i < st->active_petals_count; i++) {
        SpringPetal *p = &st->petals[i];
        if (!p->active) continue;

        p->sway_phase += p->sway_speed * fdt;
        p->angle += p->angular_vel * fdt;

        float sway = sinf(p->sway_phase) * p->sway_amp * 20.0f;
        p->x += (p->vx + wind_x + sway) * fdt;
        p->y += (p->vy * 35.0f) * fdt;

        // Pointer scatter in air
        if (st->pointer_down) {
            float dx = p->x - st->drag_cur_x;
            float dy = p->y - st->drag_cur_y;
            float dist_sq = dx * dx + dy * dy;
            if (dist_sq < 19600.0f && dist_sq > 1.0f) { // 140px radius
                float dist = sqrtf(dist_sq);
                float force = (1.0f - dist / 140.0f) * 150.0f;
                p->x += (dx / dist) * force * fdt;
                p->y += (dy / dist) * force * fdt;
                p->angle += 6.0f * fdt;
            }
        }

        // Landing on the navigation bar
        if (p->y >= limit_y) {
            if (cfg->snow_accumulation && limit_y < (float)inst->height - 5.0f) {
                // Land as visible resting petal on the dock
                int lidx = st->landed_head;
                st->landed[lidx].active = true;
                st->landed[lidx].x = p->x;
                st->landed[lidx].offset_y = sswi_randf(-2.5f, 4.5f);
                st->landed[lidx].size = p->size * 0.95f;
                st->landed[lidx].angle = p->angle + sswi_randf(-0.4f, 0.4f);
                st->landed[lidx].r = p->r;
                st->landed[lidx].g = p->g;
                st->landed[lidx].b = p->b;
                st->landed[lidx].alpha = p->alpha;
                st->landed[lidx].max_life = sswi_randf(90.0f, 200.0f); // 1.5 - 3.5 minutes on the dock!
                st->landed[lidx].life = st->landed[lidx].max_life;

                st->landed_head = (st->landed_head + 1) % MAX_LANDED_PETALS;
                if (st->landed_count < MAX_LANDED_PETALS) st->landed_count++;

                // Deposit in continuous blossom bed
                int bx = (int)p->x;
                if (st->bar_petals && bx >= 0 && bx < st->bar_len) {
                    int rad = 8;
                    for (int dx = -rad; dx <= rad; dx++) {
                        int cx = bx + dx;
                        if (cx >= 0 && cx < st->bar_len) {
                            float dist = (float)abs(dx) / (float)rad;
                            float dep = (1.0f - dist * dist) * 0.9f;
                            st->bar_petals[cx] += dep;
                            if (st->bar_petals[cx] > 16.0f) st->bar_petals[cx] = 16.0f;
                        }
                    }
                }
            }
            init_petal(p, inst->width, inst->height, false);
        } else if (p->x < -50.0f || p->x > inst->width + 50.0f || p->y > inst->height + 20.0f) {
            init_petal(p, inst->width, inst->height, false);
        }
    }

    // 2. Update landed petals (ageing, wind drift, pointer kick)
    for (int i = 0; i < MAX_LANDED_PETALS; i++) {
        if (!st->landed[i].active) continue;

        st->landed[i].life -= fdt;
        if (st->landed[i].life <= 0.0f) {
            st->landed[i].active = false;
            if (st->landed_count > 0) st->landed_count--;
            continue;
        }

        // Slight drift with wind
        st->landed[i].x += wind_x * 0.05f * fdt;

        // Pointer reaction on the dock (sweeping cursor flutters petals)
        if (st->pointer_down) {
            float py = inst->bar_y + st->landed[i].offset_y;
            float dx = st->landed[i].x - st->drag_cur_x;
            float dy = py - st->drag_cur_y;
            float dist_sq = dx * dx + dy * dy;
            if (dist_sq < 10000.0f && dist_sq > 1.0f) { // 100px
                float dist = sqrtf(dist_sq);
                float force = (1.0f - dist / 100.0f) * 120.0f;
                st->landed[i].x += (dx / dist) * force * fdt;
                st->landed[i].angle += 3.0f * fdt;
            }
        }
    }

    // 3. Gentle natural decay of continuous petal bed
    if (st->bar_petals) {
        for (int i = 0; i < st->bar_len; i++) {
            if (st->bar_petals[i] > 0.0f) {
                st->bar_petals[i] -= 0.02f * fdt;
                if (st->bar_petals[i] < 0.0f) st->bar_petals[i] = 0.0f;
            }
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
    cairo_scale(cr, size, size * 0.65f);
    cairo_arc(cr, 0, 0, 1.0, 0, 2 * M_PI);
    cairo_fill(cr);

    // Heart notch highlight on petal edge
    cairo_set_source_rgba(cr, 1.0, 0.92, 0.96, a * 0.75f);
    cairo_new_path(cr);
    cairo_arc(cr, 0.35, 0, 0.45, 0, 2 * M_PI);
    cairo_fill(cr);

    cairo_restore(cr);
}

static void spring_render(SeasonInstance *inst, cairo_t *cr) {
    if (!inst || !inst->priv) return;
    SpringState *st = (SpringState*)inst->priv;

    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);

    // 1. Render continuous petal carpet & green sprouts along the bar
    if (inst->bar_y > 0 && inst->bar_y < (float)inst->height - 2.0f && st->bar_petals) {
        float by = inst->bar_y;

        // Continuous soft pink glow bed
        cairo_save(cr);
        cairo_set_source_rgba(cr, 1.0, 0.76, 0.86, 0.55);
        cairo_new_path(cr);
        cairo_move_to(cr, 0, by + 4.0f);
        for (int x = 0; x < st->bar_len; x += 4) {
            float h = st->bar_petals[x];
            cairo_line_to(cr, (float)x, by - h * 0.5f);
        }
        cairo_line_to(cr, (float)st->bar_len, by + 4.0f);
        cairo_close_path(cr);
        cairo_fill(cr);

        // Cute green sprouts where petals accumulate
        for (int x = 10; x < st->bar_len - 10; x += 24) {
            float h = st->bar_petals[x];
            if (h > 2.5f) {
                float sx = (float)x;
                float sy = by - h * 0.5f;

                // Little stalk
                cairo_set_source_rgba(cr, 0.35, 0.82, 0.30, 0.90);
                cairo_set_line_width(cr, 1.8);
                cairo_move_to(cr, sx, sy + 1.0f);
                cairo_curve_to(cr, sx, sy - 5.0f, sx + 2.0f, sy - 8.0f, sx + 3.0f, sy - 10.0f);
                cairo_stroke(cr);

                // Leaf pair
                cairo_set_source_rgba(cr, 0.45, 0.90, 0.35, 0.92);
                cairo_arc(cr, sx + 5.0f, sy - 10.0f, 2.5, 0, 2 * M_PI);
                cairo_arc(cr, sx + 1.0f, sy - 9.0f, 2.2, 0, 2 * M_PI);
                cairo_fill(cr);

                // Small tiny blossom flower
                if (h > 6.0f) {
                    cairo_set_source_rgba(cr, 1.0, 0.50, 0.75, 0.95);
                    cairo_arc(cr, sx + 3.0f, sy - 12.0f, 2.5, 0, 2 * M_PI);
                    cairo_fill(cr);
                    cairo_set_source_rgba(cr, 1.0, 0.95, 0.30, 0.95);
                    cairo_arc(cr, sx + 3.0f, sy - 12.0f, 1.0, 0, 2 * M_PI);
                    cairo_fill(cr);
                }
            }
        }
        cairo_restore(cr);
    }

    // 2. Render all landed petals resting on the dock
    if (inst->bar_y > 0 && inst->bar_y < (float)inst->height) {
        for (int i = 0; i < MAX_LANDED_PETALS; i++) {
            if (!st->landed[i].active) continue;

            float alpha = st->landed[i].alpha;
            if (st->landed[i].life < 8.0f) {
                alpha *= (st->landed[i].life / 8.0f);
            }
            float py = inst->bar_y + st->landed[i].offset_y;
            render_petal(cr, st->landed[i].x, py, st->landed[i].size,
                         st->landed[i].angle, st->landed[i].r, st->landed[i].g, st->landed[i].b, alpha);
        }
    }

    // 3. Render falling sakura petals
    for (int i = 0; i < st->active_petals_count; i++) {
        SpringPetal *p = &st->petals[i];
        if (!p->active) continue;
        render_petal(cr, p->x, p->y, p->size, p->angle, p->r, p->g, p->b, p->alpha);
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
        // Launch a huge gust of petals
        for (int i = 0; i < st->active_petals_count; i++) {
            st->petals[i].vx += sswi_randf(40.0f, 90.0f);
            st->petals[i].angular_vel += sswi_randf(4.0f, 8.0f);
        }
    } else if (strcmp(action, "BLOOM") == 0 || strcmp(action, "bloom") == 0) {
        if (st->bar_petals) {
            for (int x = 0; x < st->bar_len; x++) {
                st->bar_petals[x] += sswi_randf(4.0f, 8.0f);
                if (st->bar_petals[x] > 16.0f) st->bar_petals[x] = 16.0f;
            }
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
