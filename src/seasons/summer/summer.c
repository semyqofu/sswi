#include "seasons/summer/summer.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

static void init_summer_particle(SummerParticle *p, int width, int height, bool random_y) {
    p->active = true;
    p->x = sswi_randf(0.0f, (float)width);
    p->y = random_y ? sswi_randf(0.0f, (float)height) : sswi_randf(-30.0f, -5.0f);

    float roll = sswi_randf(0.0f, 1.0f);
    if (roll < 0.40f) {
        // Glowing firefly
        p->type = 1;
        p->radius = sswi_randf(2.5f, 4.5f);
        p->base_speed = sswi_randf(0.5f, 1.2f);
        p->pulse_phase = sswi_randf(0.0f, 6.28f);
        p->pulse_speed = sswi_randf(2.0f, 4.0f);
        p->alpha = 0.85f;
        // Warm bioluminescent neon lime / yellow
        p->r = 0.85f;
        p->g = 1.0f;
        p->b = 0.25f;
        p->vx = sswi_randf(-1.0f, 1.0f);
        p->vy = sswi_randf(-0.5f, 0.5f);
    } else {
        // Floating dandelion seed / warm pollen
        p->type = 0;
        p->radius = sswi_randf(1.5f, 3.0f);
        p->base_speed = sswi_randf(0.6f, 1.5f);
        p->pulse_phase = sswi_randf(0.0f, 6.28f);
        p->pulse_speed = sswi_randf(1.0f, 2.0f);
        p->alpha = sswi_randf(0.5f, 0.8f);
        p->r = 1.0f;
        p->g = 0.98f;
        p->b = 0.85f;
        p->vx = sswi_randf(-0.4f, 0.4f);
        p->vy = p->base_speed;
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

    int count = 90;
    st->active_particles_count = count;
    for (int i = 0; i < count; i++) {
        init_summer_particle(&st->particles[i], width, height, true);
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

    int target_count = cfg->max_flakes / 3;
    if (target_count < 15) target_count = 15;
    if (target_count > MAX_SUMMER_PARTICLES) target_count = MAX_SUMMER_PARTICLES;
    st->active_particles_count = target_count;

    float wind_x = cfg->wind * 30.0f;

    for (int i = 0; i < st->active_particles_count; i++) {
        SummerParticle *p = &st->particles[i];
        if (!p->active) continue;

        p->pulse_phase += p->pulse_speed * fdt;

        if (p->type == 1) {
            // Firefly wandering behavior with smooth organic sine waves
            float wander_x = sinf(st->elapsed_time * 1.5f + (float)i * 0.7f) * 25.0f;
            float wander_y = cosf(st->elapsed_time * 1.2f + (float)i * 0.5f) * 20.0f;
            p->x += (wander_x + wind_x * 0.3f) * fdt;
            p->y += wander_y * fdt;

            // Glow pulsation
            p->alpha = 0.35f + 0.65f * (0.5f + 0.5f * sinf(p->pulse_phase));

            // Wrap edges gently
            if (p->x < -20.0f) p->x = (float)inst->width + 10.0f;
            if (p->x > inst->width + 20.0f) p->x = -10.0f;
            if (p->y < 50.0f) p->y = (float)inst->height - 100.0f;
            if (p->y > inst->height) p->y = 100.0f;
        } else {
            // Dandelion seed falling with gentle drift
            float speed = cfg->speed_factor > 0.1f ? cfg->speed_factor : 1.0f;
            float sway = sinf(p->pulse_phase) * 15.0f;
            p->x += (wind_x + sway) * fdt;
            p->y += (p->vy * 25.0f * speed) * fdt;

            if (p->y > inst->height + 20.0f || p->x < -30.0f || p->x > inst->width + 30.0f) {
                init_summer_particle(p, inst->width, inst->height, false);
            }
        }

        // Pointer reaction: fireflies are attracted or dodge, dandelion scatters
        if (st->pointer_down) {
            float dx = p->x - st->drag_cur_x;
            float dy = p->y - st->drag_cur_y;
            float dist_sq = dx * dx + dy * dy;
            if (dist_sq < 22500.0f && dist_sq > 1.0f) { // 150px
                float dist = sqrtf(dist_sq);
                float repel = (1.0f - dist / 150.0f) * 160.0f;
                p->x += (dx / dist) * repel * fdt;
                p->y += (dy / dist) * repel * fdt;
            }
        }
    }
}

static void summer_render(SeasonInstance *inst, cairo_t *cr) {
    if (!inst || !inst->priv) return;
    SummerState *st = (SummerState*)inst->priv;

    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_GRAY);

    for (int i = 0; i < st->active_particles_count; i++) {
        SummerParticle *p = &st->particles[i];
        if (!p->active) continue;

        if (p->type == 1) {
            // Firefly halo / radial glow
            cairo_pattern_t *pat = cairo_pattern_create_radial(p->x, p->y, 0.5, p->x, p->y, p->radius * 3.5f);
            cairo_pattern_add_color_stop_rgba(pat, 0.0, p->r, p->g, p->b, p->alpha);
            cairo_pattern_add_color_stop_rgba(pat, 0.4, p->r * 0.9f, p->g, p->b * 0.2f, p->alpha * 0.5f);
            cairo_pattern_add_color_stop_rgba(pat, 1.0, p->r, p->g, p->b, 0.0);
            cairo_set_source(cr, pat);
            cairo_arc(cr, p->x, p->y, p->radius * 3.5f, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(pat);

            // Bright core
            cairo_set_source_rgba(cr, 1.0, 1.0, 0.9, p->alpha);
            cairo_arc(cr, p->x, p->y, p->radius * 0.6f, 0, 2 * M_PI);
            cairo_fill(cr);
        } else {
            // Dandelion seed fluff: center seed + delicate filaments
            cairo_set_source_rgba(cr, p->r, p->g, p->b, p->alpha);
            cairo_arc(cr, p->x, p->y, p->radius, 0, 2 * M_PI);
            cairo_fill(cr);

            cairo_set_source_rgba(cr, p->r, p->g, p->b, p->alpha * 0.6f);
            cairo_set_line_width(cr, 1.0);
            cairo_move_to(cr, p->x, p->y);
            cairo_line_to(cr, p->x, p->y - p->radius * 3.0f);
            cairo_stroke(cr);
        }
    }
}

static void summer_resize(SeasonInstance *inst, int width, int height, float bar_y, int bar_h) {
    if (!inst) return;
    inst->width = width;
    inst->height = height;
    inst->bar_y = bar_y;
    inst->bar_h = bar_h;
}

static void summer_action(SeasonInstance *inst, const char *action) {
    // Actions e.g. "LIGHTNING" or "SUNFLARE"
}

static void summer_destroy(SeasonInstance *inst) {
    if (!inst) return;
    if (inst->priv) {
        free(inst->priv);
        inst->priv = NULL;
    }
    free(inst);
}

static void summer_on_pointer_press(SeasonInstance *inst, float x, float y, guint button, double time) {
    if (!inst || !inst->priv) return;
    SummerState *st = (SummerState*)inst->priv;
    st->pointer_down = true;
    st->drag_cur_x = x;
    st->drag_cur_y = y;
}

static void summer_on_pointer_release(SeasonInstance *inst, float x, float y, guint button, double time, const AppConfig *cfg) {
    if (!inst || !inst->priv) return;
    SummerState *st = (SummerState*)inst->priv;
    st->pointer_down = false;
}

static void summer_on_pointer_motion(SeasonInstance *inst, float x, float y, double time) {
    if (!inst || !inst->priv) return;
    SummerState *st = (SummerState*)inst->priv;
    st->drag_cur_x = x;
    st->drag_cur_y = y;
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
