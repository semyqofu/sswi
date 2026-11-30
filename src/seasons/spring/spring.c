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
    p->vy = p->base_speed * 35.0f;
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

#define SPRING_BED_TILE_W 360
#define SPRING_BED_TILE_H 40

static cairo_surface_t* create_spring_bed_tile(void) {
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, SPRING_BED_TILE_W, SPRING_BED_TILE_H);
    cairo_t *cr = cairo_create(surf);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_GRAY);

    // 1. Soft rose-petal under-cushion recessed behind petals (fades softly before baseline)
    cairo_pattern_t *base_grad = cairo_pattern_create_linear(0, 25.0, 0, 36.0);
    cairo_pattern_add_color_stop_rgba(base_grad, 0.0, 0.86, 0.50, 0.64, 0.0);
    cairo_pattern_add_color_stop_rgba(base_grad, 0.42, 0.82, 0.44, 0.58, 0.42);
    cairo_pattern_add_color_stop_rgba(base_grad, 0.78, 0.60, 0.26, 0.40, 0.36);
    cairo_pattern_add_color_stop_rgba(base_grad, 1.0, 0.45, 0.18, 0.30, 0.0);
    cairo_set_source(cr, base_grad);
    cairo_rectangle(cr, 0, 25.0, SPRING_BED_TILE_W, 11.0);
    cairo_fill(cr);
    cairo_pattern_destroy(base_grad);

    // 2. Three overlapping layers of crisp notched miniature Sakura petals
    uint32_t rng = 0x5A7B9C31u;
    int counts[3] = { 95, 120, 85 };

    for (int layer = 0; layer < 3; layer++) {
        for (int i = 0; i < counts[layer]; i++) {
            float px = ((float)i + sswi_det_randf(&rng, 0.1f, 0.9f)) * ((float)SPRING_BED_TILE_W / (float)counts[layer]);
            float py;
            float sz;
            float sy;
            if (layer == 0) {
                py = sswi_det_randf(&rng, 22.5f, 33.5f);
                sz = sswi_det_randf(&rng, 5.8f, 8.8f);
                sy = sswi_det_randf(&rng, 0.42f, 0.62f);
            } else if (layer == 1) {
                py = sswi_det_randf(&rng, 24.0f, 34.0f);
                sz = sswi_det_randf(&rng, 5.2f, 8.2f);
                sy = sswi_det_randf(&rng, 0.40f, 0.58f);
            } else {
                py = sswi_det_randf(&rng, 25.0f, 34.2f);
                sz = sswi_det_randf(&rng, 4.6f, 7.6f);
                sy = sswi_det_randf(&rng, 0.38f, 0.56f);
            }

            float ang = (float)(M_PI * 0.5) + sswi_det_randf(&rng, -0.55f, 0.55f);
            if (sswi_det_randf(&rng, 0.0f, 1.0f) < 0.5f) ang += (float)M_PI;

            float shade = (layer == 0) ? 0.78f : ((layer == 1) ? 0.94f : 1.05f);
            float croll = sswi_det_randf(&rng, 0.0f, 1.0f);
            float r_col, g_col, b_col;
            if (croll < 0.50f) {
                r_col = 1.0f * shade; g_col = 0.72f * shade; b_col = 0.83f * shade;
            } else if (croll < 0.82f) {
                r_col = 0.96f * shade; g_col = 0.56f * shade; b_col = 0.72f * shade;
            } else {
                r_col = 1.0f * shade; g_col = 0.86f * shade; b_col = 0.92f * shade;
            }
            if (r_col > 1.0f) r_col = 1.0f;
            if (g_col > 1.0f) g_col = 1.0f;
            if (b_col > 1.0f) b_col = 1.0f;

            int wrap_offsets[3] = { 0, -SPRING_BED_TILE_W, SPRING_BED_TILE_W };
            for (int w = 0; w < 3; w++) {
                float wx = px + (float)wrap_offsets[w];
                if (wx < -14.0f || wx > SPRING_BED_TILE_W + 14.0f) continue;

                // Soft rose shadow under petal
                cairo_save(cr);
                cairo_translate(cr, wx + 0.2f, py + 1.0f);
                cairo_rotate(cr, ang);
                cairo_scale(cr, 1.0f, sy);
                draw_sakura_petal_path(cr, sz);
                cairo_set_source_rgba(cr, 0.26, 0.08, 0.16, 0.28);
                cairo_fill(cr);
                cairo_restore(cr);

                // Petal body with soft inner gradient
                cairo_save(cr);
                cairo_translate(cr, wx, py);
                cairo_rotate(cr, ang);
                cairo_scale(cr, 1.0f, sy);
                draw_sakura_petal_path(cr, sz);

                cairo_pattern_t *pg = cairo_pattern_create_linear(0, -sz * 0.7f, 0, sz * 0.6f);
                cairo_pattern_add_color_stop_rgba(pg, 0.0, fminf(1.0f, r_col * 1.06f), fminf(1.0f, g_col * 1.12f), fminf(1.0f, b_col * 1.08f), 0.95);
                cairo_pattern_add_color_stop_rgba(pg, 1.0, r_col * 0.85f, g_col * 0.72f, b_col * 0.78f, 0.95);
                cairo_set_source(cr, pg);
                cairo_fill_preserve(cr);
                cairo_pattern_destroy(pg);

                cairo_set_source_rgba(cr, 0.70, 0.30, 0.45, 0.38);
                cairo_set_line_width(cr, 0.65);
                cairo_stroke(cr);
                cairo_restore(cr);
            }
        }
    }

    cairo_destroy(cr);
    return surf;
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

    st->bed_tile = create_spring_bed_tile();

    st->bar_len = width > 0 ? width : 1920;
    st->bar_petals = (float*)calloc(st->bar_len, sizeof(float));
    for (int x = 0; x < st->bar_len; x++) {
        float wave = sinf((float)x * 0.025f) * 1.4f + cosf((float)x * 0.062f) * 0.8f + 5.0f;
        st->bar_petals[x] = fmaxf(3.0f, wave);
    }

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
            st->landed[i].offset_y = sswi_randf(-1.0f, 3.0f);
            st->landed[i].current_y = bar_y + st->landed[i].offset_y;
            st->landed[i].size = sswi_randf(8.5f, 13.0f);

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

static SpringPetal* alloc_spring_burst_slot(SpringState *st, float height) {
    for (int i = st->active_petals_count; i < MAX_SPRING_PETALS; i++) {
        if (!st->petals[i].active) return &st->petals[i];
    }
    for (int i = 0; i < st->active_petals_count; i++) {
        if (st->petals[i].y < 50.0f || st->petals[i].y > height) {
            return &st->petals[i];
        }
    }
    return NULL;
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
    if (target_count > st->active_petals_count) {
        for (int i = st->active_petals_count; i < target_count; i++) {
            if (!st->petals[i].active) {
                init_petal(&st->petals[i], inst->width, inst->height, true);
            }
        }
    }
    st->active_petals_count = target_count;

    float wind_x = cfg->wind * 45.0f;
    float limit_y = inst->bar_y > 0 ? inst->bar_y : (float)inst->height;

    // 1. Update falling & burst petals in air
    float speed = cfg->speed_factor > 0.1f ? cfg->speed_factor : 1.0f;
    float vx_drag = expf(-1.25f * fdt);
    float ang_drag = expf(-1.80f * fdt);

    for (int i = 0; i < MAX_SPRING_PETALS; i++) {
        SpringPetal *p = &st->petals[i];
        if (!p->active) continue;

        p->sway_phase += p->sway_speed * (0.4f + 0.6f * speed) * fdt;
        p->angle += p->angular_vel * (0.4f + 0.6f * speed) * fdt;
        if (fabsf(p->angular_vel) > 2.4f) {
            p->angular_vel *= ang_drag;
        }

        // True gravity / air-resistance settling toward natural terminal glide speed
        float term_vy = p->base_speed * 35.0f * speed;
        if (p->vy < term_vy) {
            p->vy += 520.0f * fdt;
            if (p->vy > term_vy) p->vy = term_vy;
        } else if (p->vy > term_vy) {
            p->vy += (term_vy - p->vy) * fminf(1.0f, 3.0f * fdt);
        }
        p->vx *= vx_drag;

        float sway = sinf(p->sway_phase) * p->sway_amp * 20.0f;
        p->x += (p->vx + wind_x + sway) * fdt;
        p->y += p->vy * fdt;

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

        // Landing check on dock (only while descending!)
        if (p->vy > 0.0f && p->y >= limit_y) {
            if (cfg->snow_accumulation && limit_y < (float)inst->height - 5.0f) {
                // Land smoothly with physical continuity into resting pose
                int lidx = st->landed_head;
                LandedPetal *lp = &st->landed[lidx];
                lp->active = true;
                lp->offset_y = sswi_randf(-1.0f, 3.0f);
                lp->start_x = p->x;
                lp->x = p->x;
                lp->coast_vx = (p->vx + wind_x * 0.35f) * 0.4f;

                lp->start_y = p->y;
                lp->target_y = inst->bar_y + lp->offset_y;
                lp->current_y = p->y;
                lp->size = p->size * 0.96f;

                // Inherit exact flight rotation and angular momentum
                lp->start_angle = p->angle;
                lp->angle = p->angle;
                lp->angular_vel = p->angular_vel * 0.6f;

                // Inherit current 3D flip width scale
                float cur_flip = cosf(p->sway_phase);
                float cur_scale_x = cur_flip;
                if (fabsf(cur_scale_x) < 0.22f) {
                    cur_scale_x = copysignf(0.22f, cur_flip);
                }
                lp->start_scale_x = cur_scale_x;
                lp->scale_x = cur_scale_x;

                // Target resting 3D proportions
                float rest_dir = (cur_flip < 0.0f) ? -1.0f : 1.0f;
                lp->target_scale_x = rest_dir * sswi_randf(0.88f, 0.98f);
                lp->start_scale_y = 1.0f;
                lp->target_scale_y = sswi_randf(0.86f, 0.96f);
                lp->scale_y = 1.0f;

                lp->settle_duration = 0.45f;
                lp->settle_time = lp->settle_duration;

                lp->r = p->r;
                lp->g = p->g;
                lp->b = p->b;
                lp->alpha = p->alpha;
                lp->max_life = sswi_randf(90.0f, 200.0f);
                lp->life = lp->max_life;

                st->landed_head = (st->landed_head + 1) % MAX_LANDED_PETALS;
                if (st->landed_count < MAX_LANDED_PETALS) st->landed_count++;

                // Deposit soft petal mulch into continuous bed
                int ix = (int)p->x;
                for (int d = -16; d <= 16; d++) {
                    int cx = ix + d;
                    if (cx >= 0 && cx < st->bar_len) {
                        float g = 0.5f * (1.0f + cosf((float)d / 16.0f * (float)M_PI));
                        st->bar_petals[cx] = fminf(st->bar_petals[cx] + 0.35f * g, 7.5f);
                    }
                }
            }
            if (i < st->active_petals_count) {
                init_petal(p, inst->width, inst->height, false);
            } else {
                p->active = false;
            }
        } else if (p->x < -60.0f || p->x > inst->width + 60.0f || p->y > inst->height + 30.0f) {
            if (i < st->active_petals_count) {
                init_petal(p, inst->width, inst->height, false);
            } else {
                p->active = false;
            }
        }
    }

    // 2. Update landed petals (settle animation, gradual fadeout, pointer push)
    for (int i = 0; i < MAX_LANDED_PETALS; i++) {
        LandedPetal *lp = &st->landed[i];
        if (!lp->active) continue;

        lp->life -= fdt;
        if (lp->life <= 0.0f) {
            lp->active = false;
            if (st->landed_count > 0) st->landed_count--;
            continue;
        }

        if (lp->settle_time > 0.0f) {
            lp->settle_time -= fdt;
            if (lp->settle_time < 0.0f) lp->settle_time = 0.0f;
            float t = 1.0f - (lp->settle_time / lp->settle_duration);
            float ease = 1.0f - (1.0f - t) * (1.0f - t);

            lp->target_y = inst->bar_y + lp->offset_y;
            lp->current_y = lp->start_y + (lp->target_y - lp->start_y) * ease;
            lp->x += lp->coast_vx * (1.0f - ease) * fdt;

            lp->angle += lp->angular_vel * (1.0f - ease) * fdt;

            lp->scale_x = lp->start_scale_x + (lp->target_scale_x - lp->start_scale_x) * ease;
            lp->scale_y = lp->start_scale_y + (lp->target_scale_y - lp->start_scale_y) * ease;
        } else {
            lp->current_y = inst->bar_y + lp->offset_y;
            lp->scale_x = lp->target_scale_x;
            lp->scale_y = lp->target_scale_y;
        }

        // Pointer shuffle on the dock
        if (st->pointer_down) {
            float py = lp->current_y;
            float dx = lp->x - st->drag_cur_x;
            float dy = py - st->drag_cur_y;
            float dist_sq = dx * dx + dy * dy;
            if (dist_sq < 10000.0f && dist_sq > 1.0f) {
                float dist = sqrtf(dist_sq);
                float force = (1.0f - dist / 100.0f) * 110.0f;
                lp->x += (dx / dist) * force * fdt;
                lp->angle += 2.0f * fdt;
            }
        }
    }

    // 3. Update wind sweep wave (tractor analogue)
    if (st->sweep_active) {
        st->sweep_x += st->sweep_dir * st->sweep_speed * fdt;
        st->sweep_wave_phase += 11.5f * fdt;

        // Clear petal bed under wind wave
        int cx0 = (int)(st->sweep_x - 50.0f);
        int cx1 = (int)(st->sweep_x + 60.0f);
        for (int cx = cx0; cx <= cx1; cx++) {
            if (cx >= 0 && cx < st->bar_len) {
                st->bar_petals[cx] = fmaxf(0.0f, st->bar_petals[cx] - 95.0f * fdt);
            }
        }

        // Catch resting petals and launch into horizontal sweeping wind stream
        for (int i = 0; i < MAX_LANDED_PETALS; i++) {
            LandedPetal *lp = &st->landed[i];
            if (!lp->active) continue;

            if (lp->x >= st->sweep_x - 65.0f && lp->x <= st->sweep_x + 65.0f) {
                lp->active = false;
                if (st->landed_count > 0) st->landed_count--;

                SpringPetal *p = alloc_spring_burst_slot(st, (float)inst->height);
                if (p) {
                    p->active = true;
                    p->layer = 1;
                    p->base_speed = sswi_randf(1.5f, 2.6f);
                    p->sway_amp = sswi_randf(1.4f, 2.8f);
                    p->sway_speed = sswi_randf(1.6f, 2.8f);
                    p->sway_phase = sswi_randf(0.0f, 6.28f);
                    p->x = lp->x;
                    p->y = lp->current_y - sswi_randf(2.0f, 12.0f);
                    p->size = lp->size;
                    p->angle = lp->angle;
                    p->angular_vel = sswi_randf(8.0f, 16.0f) * (rand() % 2 == 0 ? 1.0f : -1.0f);
                    p->vx = sswi_randf(340.0f, 600.0f) * st->sweep_dir;
                    p->vy = -sswi_randf(115.0f, 215.0f);
                    p->alpha = lp->alpha;
                    p->r = lp->r; p->g = lp->g; p->b = lp->b;
                }
            }
        }

        // Also sweep low airborne petals sideways with the gust
        for (int i = 0; i < MAX_SPRING_PETALS; i++) {
            SpringPetal *p = &st->petals[i];
            if (!p->active) continue;
            if (p->x >= st->sweep_x - 90.0f && p->x <= st->sweep_x + 75.0f &&
                p->y >= limit_y - 95.0f && p->y <= limit_y + 4.0f &&
                fabsf(p->vx) < 220.0f) {
                p->vx = sswi_randf(300.0f, 520.0f) * st->sweep_dir;
                p->vy = fminf(p->vy, -sswi_randf(80.0f, 175.0f));
                p->angular_vel = sswi_randf(6.0f, 14.0f) * (rand() % 2 == 0 ? 1.0f : -1.0f);
            }
        }

        if (st->sweep_x > (float)inst->width + 260.0f) {
            st->sweep_active = false;
        }
    }
}

static void render_spring_bed(cairo_t *cr, SpringState *st, float bar_y, int width, float alpha) {
    if (!st) return;
    season_render_foliage_bed_tile(cr, st->bar_petals, st->bar_len, st->bed_tile, bar_y, width, alpha, 0.16, 0.04, 0.10);
}

// Render a petal tumbling gracefully through the air
static void render_falling_petal(cairo_t *cr, float x, float y, float size, float angle, float sway_phase, float r, float g, float b, float a) {
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_rotate(cr, angle);

    // 3D tumbling flutter effect: width oscillates as petal flips in air
    float flip = cosf(sway_phase);
    float x_scale = flip;
    if (fabsf(x_scale) < 0.18f) x_scale = copysignf(0.18f, flip);
    cairo_scale(cr, x_scale, 1.0f);

    cairo_pattern_t *pat = cairo_pattern_create_linear(0, size * 0.65f, 0, -size * 0.75f);
    cairo_pattern_add_color_stop_rgba(pat, 0.0, 1.0f, 0.94f, 0.97f, a * 0.90f);
    cairo_pattern_add_color_stop_rgba(pat, 0.60, r, g, b, a);
    cairo_pattern_add_color_stop_rgba(pat, 1.0, r * 0.95f, g * 0.75f, b * 0.85f, a * 0.92f);

    cairo_set_source(cr, pat);
    draw_sakura_petal_path(cr, size);
    cairo_fill(cr);
    cairo_pattern_destroy(pat);

    // Delicate 3D center ridge highlight
    cairo_set_source_rgba(cr, 1.0f, 1.0f, 1.0f, a * 0.25f);
    cairo_set_line_width(cr, 0.9f);
    cairo_move_to(cr, 0, size * 0.55f);
    cairo_curve_to(cr, -size * 0.08f, size * 0.10f, size * 0.04f, -size * 0.20f, 0, -size * 0.42f);
    cairo_stroke(cr);

    cairo_restore(cr);
}

// Render a petal lying on the dock with contact shadow and authentic 3D depth
static void render_landed_petal(cairo_t *cr, float x, float y, float size, float angle, float scale_x, float scale_y, float shadow_opacity, float r, float g, float b, float a) {
    // 1. Soft contact shadow on the dock beneath the petal
    if (shadow_opacity > 0.01f) {
        cairo_save(cr);
        cairo_translate(cr, x, y + size * 0.16f);
        cairo_rotate(cr, angle);
        cairo_scale(cr, fabsf(scale_x) * 1.04f, scale_y * 0.55f);
        cairo_set_source_rgba(cr, 0.0f, 0.0f, 0.0f, a * shadow_opacity);
        draw_sakura_petal_path(cr, size * 0.95f);
        cairo_fill(cr);
        cairo_restore(cr);
    }

    // 2. Petal body with rich 3D shading
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_rotate(cr, angle);
    cairo_scale(cr, scale_x, scale_y);

    cairo_pattern_t *pat = cairo_pattern_create_linear(0, size * 0.65f, 0, -size * 0.75f);
    cairo_pattern_add_color_stop_rgba(pat, 0.0, 1.0f, 0.94f, 0.97f, a * 0.92f);
    cairo_pattern_add_color_stop_rgba(pat, 0.60, r, g, b, a);
    cairo_pattern_add_color_stop_rgba(pat, 1.0, r * 0.95f, g * 0.75f, b * 0.85f, a * 0.95f);

    cairo_set_source(cr, pat);
    draw_sakura_petal_path(cr, size);
    cairo_fill(cr);
    cairo_pattern_destroy(pat);

    // Delicate 3D center ridge highlight
    cairo_set_source_rgba(cr, 1.0f, 1.0f, 1.0f, a * 0.28f);
    cairo_set_line_width(cr, 0.9f);
    cairo_move_to(cr, 0, size * 0.55f);
    cairo_curve_to(cr, -size * 0.08f, size * 0.10f, size * 0.04f, -size * 0.20f, 0, -size * 0.42f);
    cairo_stroke(cr);

    cairo_restore(cr);
}

static void spring_render(SeasonInstance *inst, cairo_t *cr) {
    if (!inst || !inst->priv) return;
    SpringState *st = (SpringState*)inst->priv;

    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_GRAY);

    // 1. Render soft petal bed along the dock if enabled
    if (g_config.foliage_bed && inst->bar_y > 0 && inst->bar_y < (float)inst->height) {
        render_spring_bed(cr, st, inst->bar_y, inst->width, 0.95f);
    }

    // 2. Render all landed petals resting cleanly and naturally on the dock
    if (inst->bar_y > 0 && inst->bar_y < (float)inst->height) {
        for (int i = 0; i < MAX_LANDED_PETALS; i++) {
            LandedPetal *lp = &st->landed[i];
            if (!lp->active) continue;

            float alpha = lp->alpha;
            if (lp->life < 8.0f) {
                alpha *= (lp->life / 8.0f);
            }

            float shadow_opacity = 0.24f;
            if (lp->settle_time > 0.0f) {
                float t = 1.0f - (lp->settle_time / lp->settle_duration);
                shadow_opacity *= (1.0f - (1.0f - t) * (1.0f - t));
            }

            render_landed_petal(cr, lp->x, lp->current_y, lp->size,
                                lp->angle, lp->scale_x, lp->scale_y,
                                shadow_opacity,
                                lp->r, lp->g, lp->b, alpha);
        }
    }

    // 3. Render wind sweep wave (tractor analogue)
    if (st->sweep_active) {
        season_render_wind_gust(cr, st->sweep_x, inst->bar_y, st->sweep_wave_phase, st->sweep_dir, true);
    }

    // 4. Render falling & burst sakura petals with 3D fluttering
    for (int i = 0; i < MAX_SPRING_PETALS; i++) {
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
    } else if (strcmp(action, "TRACTOR") == 0 || strcmp(action, "tractor") == 0 ||
               strcmp(action, "SWEEP") == 0 || strcmp(action, "sweep") == 0 ||
               strcmp(action, "GUST") == 0 || strcmp(action, "gust") == 0) {
        if (!st->sweep_active) {
            st->sweep_active = true;
            st->sweep_dir = 1.0f;
            st->sweep_x = -140.0f;
            st->sweep_speed = 540.0f;
            st->sweep_wave_phase = 0.0f;
            SSWI_LOG("Spring wind sweep dispatched!");
        }
    } else if (strcmp(action, "BREEZE") == 0 || strcmp(action, "breeze") == 0) {
        for (int i = 0; i < st->active_petals_count; i++) {
            st->petals[i].vx += sswi_randf(40.0f, 90.0f);
            st->petals[i].angular_vel += sswi_randf(4.0f, 8.0f);
        }
    } else if (strcmp(action, "BLOOM") == 0 || strcmp(action, "bloom") == 0) {
        // Spawn a burst of fresh petals onto the dock
        for (int i = 0; i < 20; i++) {
            int lidx = st->landed_head;
            LandedPetal *lp = &st->landed[lidx];
            lp->active = true;
            lp->x = sswi_randf(60.0f, (float)inst->width - 60.0f);
            lp->offset_y = sswi_randf(-1.0f, 3.0f);
            lp->current_y = inst->bar_y + lp->offset_y;
            lp->size = sswi_randf(9.0f, 13.5f);
            lp->angle = sswi_randf(0.0f, 6.28f);
            lp->angular_vel = 0.0f;
            lp->scale_x = sswi_randf(0.86f, 0.98f);
            lp->scale_y = sswi_randf(0.85f, 0.96f);
            lp->start_scale_x = lp->scale_x;
            lp->start_scale_y = lp->scale_y;
            lp->target_scale_x = lp->scale_x;
            lp->target_scale_y = lp->scale_y;
            lp->settle_time = 0.0f;
            lp->settle_duration = 0.0f;
            lp->r = 1.0f;
            lp->g = sswi_randf(0.68f, 0.78f);
            lp->b = sswi_randf(0.80f, 0.88f);
            lp->alpha = 0.95f;
            lp->max_life = sswi_randf(100.0f, 200.0f);
            lp->life = lp->max_life;
            st->landed_head = (st->landed_head + 1) % MAX_LANDED_PETALS;
            if (st->landed_count < MAX_LANDED_PETALS) st->landed_count++;
        }
    }
}

static void spring_destroy(SeasonInstance *inst) {
    if (!inst) return;
    if (inst->priv) {
        SpringState *st = (SpringState*)inst->priv;
        if (st->bed_tile) {
            cairo_surface_destroy(st->bed_tile);
            st->bed_tile = NULL;
        }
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

static void spring_on_pointer_release(SeasonInstance *inst, float x, float y, guint button, double time, const AppConfig *cfg) {
    if (!inst || !inst->priv) return;
    SpringState *st = (SpringState*)inst->priv;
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
        for (int i = 0; i < MAX_LANDED_PETALS; i++) {
            LandedPetal *lp = &st->landed[i];
            if (!lp->active) continue;

            if (lp->x >= min_x && lp->x <= max_x) {
                lp->active = false;
                if (st->landed_count > 0) st->landed_count--;

                SpringPetal *p = alloc_spring_burst_slot(st, (float)inst->height);
                if (p) {
                    p->active = true;
                    p->layer = 1;
                    p->base_speed = sswi_randf(1.5f, 2.6f);
                    p->sway_amp = sswi_randf(1.4f, 2.8f);
                    p->sway_speed = sswi_randf(1.6f, 2.8f);
                    p->sway_phase = sswi_randf(0.0f, 6.28f);
                    p->x = lp->x;
                    p->y = bar_y - sswi_randf(2.0f, 10.0f);
                    p->size = lp->size;
                    p->angle = lp->angle;
                    p->angular_vel = sswi_randf(-7.0f, 7.0f);

                    float ang = (float)(M_PI * sswi_randf(0.30, 0.70));
                    float spd = sswi_randf(0.84f, 1.03f) * (base_v0 + flick_bonus);
                    p->vx = cosf(ang) * spd * 0.72f + (dx * 0.45f) + (cfg->wind * 25.0f);
                    p->vy = -sinf(ang) * spd;
                    p->alpha = lp->alpha;
                    p->r = lp->r; p->g = lp->g; p->b = lp->b;
                    launched++;
                }
            }
        }

        // Scoop bed in launched region
        int ix0 = (int)min_x;
        int ix1 = (int)max_x;
        for (int cx = ix0; cx <= ix1; cx++) {
            if (cx >= 0 && cx < st->bar_len) {
                st->bar_petals[cx] = fmaxf(0.0f, st->bar_petals[cx] - 4.5f);
            }
        }

        int needed = 20 - launched;
        for (int k = 0; k < needed; k++) {
            SpringPetal *p = alloc_spring_burst_slot(st, (float)inst->height);
            if (!p) break;
            init_petal(p, inst->width, inst->height, false);
            p->x = sswi_randf(min_x, max_x);
            p->y = bar_y - sswi_randf(2.0f, 10.0f);
            float ang = (float)(M_PI * sswi_randf(0.30, 0.70));
            float spd = sswi_randf(0.82f, 1.02f) * (base_v0 + flick_bonus);
            p->vx = cosf(ang) * spd * 0.72f + (dx * 0.40f) + (cfg->wind * 25.0f);
            p->vy = -sinf(ang) * spd;
            p->angular_vel = sswi_randf(-7.0f, 7.0f);
            launched++;
        }
        SSWI_LOG("Petal fountain flicked! %d petals launched (level %d)", launched, cfg->fountain_height);
    }
}

static void spring_on_pointer_motion(SeasonInstance *inst, float x, float y, double time) {
    if (!inst || !inst->priv) return;
    SpringState *st = (SpringState*)inst->priv;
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
