#include "seasons/autumn/autumn.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

static void init_leaf(AutumnLeaf *l, int width, int height, bool random_y) {
    l->active = true;
    l->x = sswi_randf(-40.0f, (float)width + 40.0f);
    l->y = random_y ? sswi_randf(-20.0f, (float)height) : sswi_randf(-50.0f, -10.0f);

    l->size = sswi_randf(8.5f, 16.0f);
    l->base_speed = sswi_randf(1.2f, 2.8f);
    l->vx = sswi_randf(-0.5f, 0.5f);
    l->vy = l->base_speed;
    l->angle = sswi_randf(0.0f, 6.28f);
    l->angular_vel = sswi_randf(-2.2f, 2.2f);
    l->sway_phase = sswi_randf(0.0f, 6.28f);
    l->sway_speed = sswi_randf(1.8f, 3.5f);
    l->sway_amp = sswi_randf(2.0f, 4.2f);
    l->alpha = sswi_randf(0.80f, 0.98f);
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
    if (count > MAX_AUTUMN_LEAVES) count = MAX_AUTUMN_LEAVES;
    st->active_leaves_count = count;

    for (int i = 0; i < count; i++) {
        init_leaf(&st->leaves[i], width, height, true);
    }

    // Seed initial landed leaves along the dock so autumn is instantly visible!
    if (bar_y > 0 && bar_y < (float)height) {
        int initial_landed = 40;
        for (int i = 0; i < initial_landed; i++) {
            st->landed[i].active = true;
            st->landed[i].x = sswi_randf(40.0f, (float)width - 40.0f);
            st->landed[i].offset_y = sswi_randf(-3.0f, 5.0f);
            st->landed[i].size = sswi_randf(9.0f, 15.0f);
            st->landed[i].angle = sswi_randf(-0.8f, 0.8f);
            st->landed[i].shape_type = rand() % 3;

            float c = sswi_randf(0.0f, 1.0f);
            if (c < 0.35f) {
                st->landed[i].r = 0.88f; st->landed[i].g = 0.25f; st->landed[i].b = 0.15f;
            } else if (c < 0.70f) {
                st->landed[i].r = 0.95f; st->landed[i].g = 0.55f; st->landed[i].b = 0.12f;
            } else {
                st->landed[i].r = 0.92f; st->landed[i].g = 0.78f; st->landed[i].b = 0.18f;
            }
            st->landed[i].alpha = sswi_randf(0.85f, 0.98f);
            st->landed[i].max_life = sswi_randf(120.0f, 240.0f);
            st->landed[i].life = st->landed[i].max_life;
        }
        st->landed_count = initial_landed;
        st->landed_head = initial_landed;

        for (int x = 0; x < st->bar_len; x++) {
            st->bar_leaves[x] = sswi_randf(2.0f, 5.0f);
        }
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
    if (target_count < 25) target_count = 25;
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
                l->angle += 6.0f * fdt;
            }
        }

        // Landing check on bar
        if (l->y >= limit_y) {
            if (cfg->snow_accumulation && limit_y < (float)inst->height - 5.0f) {
                // Land as visible resting leaf on dock
                int lidx = st->landed_head;
                st->landed[lidx].active = true;
                st->landed[lidx].x = l->x;
                st->landed[lidx].offset_y = sswi_randf(-3.0f, 5.0f);
                st->landed[lidx].size = l->size * 0.95f;
                st->landed[lidx].angle = l->angle * 0.5f;
                st->landed[lidx].shape_type = l->shape_type;
                st->landed[lidx].r = l->r;
                st->landed[lidx].g = l->g;
                st->landed[lidx].b = l->b;
                st->landed[lidx].alpha = l->alpha;
                st->landed[lidx].max_life = sswi_randf(100.0f, 220.0f);
                st->landed[lidx].life = st->landed[lidx].max_life;

                st->landed_head = (st->landed_head + 1) % MAX_LANDED_LEAVES;
                if (st->landed_count < MAX_LANDED_LEAVES) st->landed_count++;

                // Continuous leaf bed deposit
                int bx = (int)l->x;
                if (st->bar_leaves && bx >= 0 && bx < st->bar_len) {
                    int rad = 12;
                    for (int dx = -rad; dx <= rad; dx++) {
                        int cx = bx + dx;
                        if (cx >= 0 && cx < st->bar_len) {
                            float dist = (float)abs(dx) / (float)rad;
                            float dep = (1.0f - dist * dist) * 1.3f;
                            st->bar_leaves[cx] += dep;
                            if (st->bar_leaves[cx] > 24.0f) st->bar_leaves[cx] = 24.0f;
                        }
                    }
                }
            }
            init_leaf(l, inst->width, inst->height, false);
        } else if (l->x < -60.0f || l->x > inst->width + 60.0f || l->y > inst->height + 30.0f) {
            init_leaf(l, inst->width, inst->height, false);
        }
    }

    // 2. Update landed leaves
    for (int i = 0; i < MAX_LANDED_LEAVES; i++) {
        if (!st->landed[i].active) continue;

        st->landed[i].life -= fdt;
        if (st->landed[i].life <= 0.0f) {
            st->landed[i].active = false;
            if (st->landed_count > 0) st->landed_count--;
            continue;
        }

        // Slight drift with wind
        st->landed[i].x += wind_x * 0.04f * fdt;

        // Pointer shuffle on the dock
        if (st->pointer_down) {
            float py = inst->bar_y + st->landed[i].offset_y;
            float dx = st->landed[i].x - st->drag_cur_x;
            float dy = py - st->drag_cur_y;
            float dist_sq = dx * dx + dy * dy;
            if (dist_sq < 10000.0f && dist_sq > 1.0f) {
                float dist = sqrtf(dist_sq);
                float force = (1.0f - dist / 100.0f) * 130.0f;
                st->landed[i].x += (dx / dist) * force * fdt;
                st->landed[i].angle += 4.0f * fdt;
            }
        }
    }

    // 3. Gentle natural decay of continuous leaf bed
    if (st->bar_leaves) {
        for (int i = 0; i < st->bar_len; i++) {
            if (st->bar_leaves[i] > 0.0f) {
                st->bar_leaves[i] -= 0.02f * fdt;
                if (st->bar_leaves[i] < 0.0f) st->bar_leaves[i] = 0.0f;
            }
        }
    }
}

static void render_leaf(cairo_t *cr, float x, float y, float s, float angle, int shape_type, float r, float g, float b, float a) {
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_rotate(cr, angle);

    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_new_path(cr);

    if (shape_type == 0) {
        // Multi-lobed Maple leaf
        cairo_move_to(cr, 0, -s);
        cairo_curve_to(cr, s * 0.5f, -s * 0.7f, s * 0.8f, -s * 0.3f, s * 0.9f, 0);
        cairo_curve_to(cr, s * 0.7f, s * 0.4f, s * 0.4f, s * 0.7f, 0, s);
        cairo_curve_to(cr, -s * 0.4f, s * 0.7f, -s * 0.7f, s * 0.4f, -s * 0.9f, 0);
        cairo_curve_to(cr, -s * 0.8f, -s * 0.3f, -s * 0.5f, -s * 0.7f, 0, -s);
    } else if (shape_type == 1) {
        // Oak leaf with rounded lobes
        cairo_move_to(cr, 0, -s * 1.1f);
        cairo_curve_to(cr, s * 0.6f, -s * 0.6f, s * 0.7f, -s * 0.1f, s * 0.5f, s * 0.3f);
        cairo_curve_to(cr, s * 0.6f, s * 0.6f, s * 0.3f, s * 0.9f, 0, s);
        cairo_curve_to(cr, -s * 0.3f, s * 0.9f, -s * 0.6f, s * 0.6f, -s * 0.5f, s * 0.3f);
        cairo_curve_to(cr, -s * 0.7f, -s * 0.1f, -s * 0.6f, -s * 0.6f, 0, -s * 1.1f);
    } else {
        // Birch / teardrop leaf
        cairo_move_to(cr, 0, -s);
        cairo_curve_to(cr, s * 0.7f, -s * 0.3f, s * 0.6f, s * 0.6f, 0, s);
        cairo_curve_to(cr, -s * 0.6f, s * 0.6f, -s * 0.7f, -s * 0.3f, 0, -s);
    }
    cairo_fill(cr);

    // Stem and center vein
    cairo_set_source_rgba(cr, r * 0.65f, g * 0.65f, b * 0.65f, a * 0.95f);
    cairo_set_line_width(cr, 1.2);
    cairo_move_to(cr, 0, -s * 0.7f);
    cairo_line_to(cr, 0, s * 1.25f);
    cairo_stroke(cr);

    cairo_restore(cr);
}

static void autumn_render(SeasonInstance *inst, cairo_t *cr) {
    if (!inst || !inst->priv) return;
    AutumnState *st = (AutumnState*)inst->priv;

    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);

    // 1. Render continuous autumn leaf drift bed along the bar
    if (inst->bar_y > 0 && inst->bar_y < (float)inst->height - 2.0f && st->bar_leaves) {
        float by = inst->bar_y;

        cairo_save(cr);
        // Soft amber/golden glowing foundation bed
        cairo_set_source_rgba(cr, 0.85, 0.45, 0.12, 0.65);
        cairo_new_path(cr);
        cairo_move_to(cr, 0, by + 4.0f);
        for (int x = 0; x < st->bar_len; x += 4) {
            float h = st->bar_leaves[x];
            cairo_line_to(cr, (float)x, by - h * 0.5f);
        }
        cairo_line_to(cr, (float)st->bar_len, by + 4.0f);
        cairo_close_path(cr);
        cairo_fill(cr);

        // Warm highlight line
        cairo_set_source_rgba(cr, 0.95, 0.65, 0.20, 0.85);
        cairo_set_line_width(cr, 1.5);
        cairo_new_path(cr);
        cairo_move_to(cr, 0, by - st->bar_leaves[0] * 0.5f);
        for (int x = 4; x < st->bar_len; x += 4) {
            float h = st->bar_leaves[x];
            cairo_line_to(cr, (float)x, by - h * 0.5f);
        }
        cairo_stroke(cr);
        cairo_restore(cr);
    }

    // 2. Render all landed leaves on dock
    if (inst->bar_y > 0 && inst->bar_y < (float)inst->height) {
        for (int i = 0; i < MAX_LANDED_LEAVES; i++) {
            if (!st->landed[i].active) continue;

            float alpha = st->landed[i].alpha;
            if (st->landed[i].life < 8.0f) {
                alpha *= (st->landed[i].life / 8.0f);
            }
            float py = inst->bar_y + st->landed[i].offset_y;
            render_leaf(cr, st->landed[i].x, py, st->landed[i].size,
                        st->landed[i].angle, st->landed[i].shape_type,
                        st->landed[i].r, st->landed[i].g, st->landed[i].b, alpha);
        }
    }

    // 3. Render falling leaves
    for (int i = 0; i < st->active_leaves_count; i++) {
        AutumnLeaf *l = &st->leaves[i];
        if (!l->active) continue;
        render_leaf(cr, l->x, l->y, l->size, l->angle, l->shape_type, l->r, l->g, l->b, l->alpha);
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
            st->leaves[i].angular_vel += sswi_randf(5.0f, 10.0f);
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
