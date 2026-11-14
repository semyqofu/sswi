#include "seasons/winter.h"

static void init_snowflake(Snowflake *f, int width, int height, bool random_y) {
    f->active = true;
    f->x = sswi_randf(-30.0f, (float)width + 30.0f);
    f->y = random_y ? sswi_randf(-20.0f, (float)height) : sswi_randf(-40.0f, -5.0f);

    float roll = sswi_randf(0.0f, 1.0f);
    if (roll < 0.35f) {
        // Background layer: tiny, slower, subtle
        f->layer = 0;
        f->radius = sswi_randf(1.2f, 2.2f);
        f->base_speed = sswi_randf(1.0f, 2.0f);
        f->alpha = sswi_randf(0.35f, 0.55f);
        f->sway_amp = sswi_randf(0.3f, 0.8f);
    } else if (roll < 0.80f) {
        // Midground layer: standard snowflake
        f->layer = 1;
        f->radius = sswi_randf(2.4f, 3.8f);
        f->base_speed = sswi_randf(2.0f, 3.5f);
        f->alpha = sswi_randf(0.65f, 0.85f);
        f->sway_amp = sswi_randf(0.6f, 1.4f);
    } else {
        // Foreground layer: large, fluffy, faster
        f->layer = 2;
        f->radius = sswi_randf(4.0f, 5.8f);
        f->base_speed = sswi_randf(3.2f, 4.8f);
        f->alpha = sswi_randf(0.85f, 0.98f);
        f->sway_amp = sswi_randf(1.0f, 2.2f);
    }

    f->vy = f->base_speed;
    f->vx = 0.0f;
    f->sway_phase = sswi_randf(0.0f, (float)(2.0 * M_PI));
    f->sway_speed = sswi_randf(1.2f, 3.0f);
}

static void emit_spray_particle(WinterState *st, float x, float y, int dir, float wind, float intensity) {
    for (int i = 0; i < MAX_SPRAY_PARTICLES; i++) {
        if (!st->spray[i].active) {
            st->spray[i].active = true;
            st->spray[i].x = x + sswi_randf(-4.0f, 4.0f);
            st->spray[i].y = y + sswi_randf(-6.0f, 2.0f);
            
            // Dramatic upward fountain arc
            float throw_power = sswi_randf(10.0f, 24.0f) * (0.8f + 0.4f * intensity);
            float throw_angle = (float)(M_PI * (dir > 0 ? 0.35 : 0.65) + sswi_randf(-0.25f, 0.25f));
            
            st->spray[i].vx = cosf(throw_angle) * throw_power + (wind * 1.5f);
            st->spray[i].vy = -sinf(throw_angle) * throw_power;
            st->spray[i].radius = sswi_randf(2.0f, 4.5f);
            st->spray[i].alpha = sswi_randf(0.7f, 1.0f);
            st->spray[i].max_life = sswi_randf(1.2f, 2.5f);
            st->spray[i].life = st->spray[i].max_life;
            break;
        }
    }
}

static void emit_smoke_particle(WinterState *st, float x, float y) {
    for (int i = 0; i < MAX_SMOKE_PARTICLES; i++) {
        if (!st->smoke[i].active) {
            st->smoke[i].active = true;
            st->smoke[i].x = x;
            st->smoke[i].y = y;
            st->smoke[i].vx = sswi_randf(-0.5f, 0.5f);
            st->smoke[i].vy = sswi_randf(-1.5f, -3.0f);
            st->smoke[i].radius = sswi_randf(2.5f, 4.0f);
            st->smoke[i].alpha = sswi_randf(0.4f, 0.7f);
            st->smoke[i].max_life = sswi_randf(0.8f, 1.6f);
            st->smoke[i].life = st->smoke[i].max_life;
            break;
        }
    }
}

static SeasonInstance* winter_create(int width, int height, float bar_y, int bar_h) {
    SeasonInstance *inst = (SeasonInstance*)g_malloc0(sizeof(SeasonInstance));
    inst->ops = &g_winter_ops;
    inst->width = width;
    inst->height = height;
    inst->bar_y = bar_y;
    inst->target_bar_y = bar_y;
    inst->bar_h = bar_h;

    WinterState *st = (WinterState*)g_malloc0(sizeof(WinterState));
    st->active_flakes_count = 260; // default medium
    st->bar_snow_len = width;
    st->bar_snow = (float*)g_malloc0(sizeof(float) * width);
    st->bar_snow_temp = (float*)g_malloc0(sizeof(float) * width);
    st->max_snow_height = 28.0f;
    st->tractor_speed = 210.0f;

    // Pre-render 3 crisp cached snowflake sprites for ultra-fast compositing
    int sizes[3] = {6, 10, 14};
    float alphas[3] = {0.48f, 0.78f, 0.95f};
    for (int k = 0; k < 3; k++) {
        st->sprite_sizes[k] = sizes[k];
        st->flake_sprites[k] = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, sizes[k], sizes[k]);
        cairo_t *scr = cairo_create(st->flake_sprites[k]);
        cairo_set_source_rgba(scr, 1.0, 1.0, 1.0, alphas[k]);
        cairo_arc(scr, sizes[k] / 2.0, sizes[k] / 2.0, sizes[k] / 2.0 - 0.6, 0, 2.0 * M_PI);
        cairo_fill(scr);
        cairo_destroy(scr);
    }

    for (int i = 0; i < MAX_FLAKES; i++) {
        init_snowflake(&st->flakes[i], width, height, true);
    }

    inst->priv = st;
    return inst;
}

static void winter_resize(SeasonInstance *inst, int width, int height, float bar_y, int bar_h) {
    WinterState *st = (WinterState*)inst->priv;
    if (width != inst->width) {
        float *new_snow = (float*)g_malloc0(sizeof(float) * width);
        float *new_temp = (float*)g_malloc0(sizeof(float) * width);
        int copy_len = width < st->bar_snow_len ? width : st->bar_snow_len;
        if (st->bar_snow && copy_len > 0) {
            memcpy(new_snow, st->bar_snow, sizeof(float) * copy_len);
        }
        g_free(st->bar_snow);
        g_free(st->bar_snow_temp);
        st->bar_snow = new_snow;
        st->bar_snow_temp = new_temp;
        st->bar_snow_len = width;
    }
    inst->width = width;
    inst->height = height;
    inst->target_bar_y = bar_y;
    inst->bar_h = bar_h;
}

static void winter_update(SeasonInstance *inst, double dt, const AppConfig *cfg) {
    WinterState *st = (WinterState*)inst->priv;
    if (!st) return;

    if (dt > 0.1) dt = 0.1; // clamp delta time for stability
    st->elapsed_time += (float)dt;

    // Smoothly animate bar_y towards target_bar_y (glide to bottom in fullscreen, back up in windowed)
    if (fabsf(inst->bar_y - inst->target_bar_y) > 0.2f) {
        float anim_speed = 10.0f;
        inst->bar_y += (inst->target_bar_y - inst->bar_y) * fminf(1.0f, anim_speed * (float)dt);
    } else {
        inst->bar_y = inst->target_bar_y;
    }

    int max_active = cfg->max_flakes;
    if (max_active > MAX_FLAKES) max_active = MAX_FLAKES;
    st->active_flakes_count = max_active;

    float bar_y = inst->bar_y;
    int width = inst->width;
    int height = inst->height;

    // 1. Update Snowflakes
    for (int i = 0; i < max_active; i++) {
        Snowflake *f = &st->flakes[i];
        f->sway_phase += f->sway_speed * (float)dt;

        float wind_push = cfg->wind * 45.0f;
        float sway = sinf(f->sway_phase) * f->sway_amp * 20.0f;
        f->x += (wind_push + sway) * (float)dt;
        f->y += f->vy * cfg->speed_factor * 60.0f * (float)dt;

        // Check landing on bar snow
        int ix = (int)f->x;
        if (cfg->snow_accumulation && ix >= 0 && ix < width) {
            float mound_h = st->bar_snow[ix];
            float hit_y = (float)bar_y - mound_h;
            if (f->y >= hit_y && f->y <= hit_y + 14.0f) {
                // Deposit snow in a smooth Gaussian/cosine footprint
                float deposit = f->radius * 1.5f;
                int footprint = 14;
                for (int dx = -footprint; dx <= footprint; dx++) {
                    int cx = ix + dx;
                    if (cx >= 0 && cx < width) {
                        float falloff = cosf((float)dx / (float)footprint * (float)(M_PI / 2.0));
                        float add = deposit * falloff;
                        if (st->bar_snow[cx] + add > cfg->snow_max_height) {
                            st->bar_snow[cx] = cfg->snow_max_height;
                        } else {
                            st->bar_snow[cx] += add;
                        }
                    }
                }
                // Respawn snowflake
                init_snowflake(f, width, height, false);
                continue;
            }
        }

        // Screen wrap or reset
        if (f->y > (float)height + 15.0f) {
            init_snowflake(f, width, height, false);
        } else if (f->x < -60.0f) {
            f->x = (float)width + 40.0f;
        } else if (f->x > (float)width + 60.0f) {
            f->x = -40.0f;
        }
    }

    // 2. Snow Mound Physics: Slump (Angle of Repose) & Gentle Melt
    if (cfg->snow_accumulation && st->bar_snow && width > 2) {
        st->diffusion_timer += (float)dt;
        if (st->diffusion_timer >= 0.06f) { // Run ~16 times a second
            st->diffusion_timer = 0.0f;
            float total_snow = 0.0f;
            float max_snow = 0.0f;

            // Slump filter (angle of repose): smooth steep spikes naturally without flattening volume
            for (int pass = 0; pass < 2; pass++) {
                for (int x = 1; x < width - 1; x++) {
                    float diff = st->bar_snow[x] - st->bar_snow[x + 1];
                    if (diff > 1.6f) {
                        float shift = (diff - 1.6f) * 0.35f;
                        st->bar_snow[x] -= shift;
                        st->bar_snow[x + 1] += shift;
                    } else if (diff < -1.6f) {
                        float shift = (-diff - 1.6f) * 0.35f;
                        st->bar_snow[x] += shift;
                        st->bar_snow[x + 1] -= shift;
                    }
                }
            }

            // Gentle slow melting (only if snow is visible)
            float melt = cfg->snow_melt_rate * 0.06f;
            for (int x = 0; x < width; x++) {
                if (st->bar_snow[x] > 0.0f) {
                    st->bar_snow[x] -= melt;
                    if (st->bar_snow[x] < 0.0f) st->bar_snow[x] = 0.0f;
                }
                float val = st->bar_snow[x];
                total_snow += val;
                if (val > max_snow) max_snow = val;
            }

            // Auto tractor check
            if (cfg->auto_tractor && !st->tractor_active) {
                float avg_snow = total_snow / (float)width;
                if (avg_snow >= cfg->auto_tractor_thresh || max_snow >= cfg->snow_max_height * 0.85f) {
                    st->auto_tractor_timer += 0.06f;
                    if (st->auto_tractor_timer > 3.0f) { // wait 3 sec before summoning
                        st->tractor_active = true;
                        st->tractor_x = -130.0f;
                        st->tractor_dir = 1;
                        st->auto_tractor_timer = 0.0f;
                        SSWI_LOG("Auto-summoning tractor! Snow avg: %.1f px, max: %.1f px", avg_snow, max_snow);
                    }
                } else {
                    st->auto_tractor_timer = 0.0f;
                }
            }
        }
    }

    // 3. Tractor Update
    if (st->tractor_active) {
        st->tractor_x += st->tractor_dir * st->tractor_speed * (float)dt;
        st->wheel_rot += (st->tractor_dir * st->tractor_speed / 14.0f) * (float)dt;
        st->beacon_phase += (float)dt;
        st->tractor_y = (float)bar_y - 48.0f; // Tractor rests right on the bar edge

        // Exhaust smoke emission
        st->smoke_timer += (float)dt;
        if (st->smoke_timer >= 0.10f) {
            st->smoke_timer = 0.0f;
            float exhaust_x = st->tractor_x + (st->tractor_dir > 0 ? 48.0f : 42.0f);
            float exhaust_y = st->tractor_y + 8.0f;
            emit_smoke_particle(st, exhaust_x, exhaust_y);
        }

        // Snowplow blade clears snow & generates spray fountain
        int plow_x = (int)(st->tractor_x + (st->tractor_dir > 0 ? 78.0f : 12.0f));
        int plow_reach = 14;
        for (int dx = -plow_reach; dx <= plow_reach; dx++) {
            int cx = plow_x + dx;
            if (cx >= 0 && cx < width) {
                float snow_cleared = st->bar_snow[cx];
                if (snow_cleared > 1.2f) {
                    st->bar_snow[cx] = 0.0f; // Clear snow!
                    
                    // Emit spray particles proportional to cleared snow
                    int spray_count = (int)(snow_cleared * 0.45f) + 1;
                    if (spray_count > 6) spray_count = 6;
                    for (int s = 0; s < spray_count; s++) {
                        emit_spray_particle(st, (float)cx, (float)bar_y - 12.0f, st->tractor_dir, cfg->wind, snow_cleared / st->max_snow_height);
                    }
                }
            }
        }

        // Check if tractor reached off-screen end
        if ((st->tractor_dir > 0 && st->tractor_x > (float)width + 140.0f) ||
            (st->tractor_dir < 0 && st->tractor_x < -160.0f)) {
            st->tractor_active = false;
            SSWI_LOG("Tractor finished snow clearing run.");
        }
    }

    // 4. Update Snow Spray Particles
    for (int i = 0; i < MAX_SPRAY_PARTICLES; i++) {
        if (st->spray[i].active) {
            SprayParticle *p = &st->spray[i];
            p->life -= (float)dt;
            if (p->life <= 0.0f) {
                p->active = false;
                continue;
            }
            p->x += p->vx * (float)dt * 60.0f;
            p->y += p->vy * (float)dt * 60.0f;
            p->vy += 28.0f * (float)dt; // Gravity pulling spray back down!
            p->vx += cfg->wind * 3.0f * (float)dt; // Wind drag
            p->alpha = (p->life / p->max_life);
        }
    }

    // 5. Update Smoke Particles
    for (int i = 0; i < MAX_SMOKE_PARTICLES; i++) {
        if (st->smoke[i].active) {
            SmokeParticle *sm = &st->smoke[i];
            sm->life -= (float)dt;
            if (sm->life <= 0.0f) {
                sm->active = false;
                continue;
            }
            sm->x += (sm->vx + cfg->wind * 0.8f) * (float)dt * 60.0f;
            sm->y += sm->vy * (float)dt * 60.0f;
            sm->radius += 2.5f * (float)dt; // Smoke expands
            sm->alpha = (sm->life / sm->max_life) * 0.5f;
        }
    }
}

static void draw_tractor_body(cairo_t *cr, float x, float y, int dir, float wheel_rot, float beacon_phase) {
    cairo_save(cr);
    cairo_translate(cr, x, y);
    if (dir < 0) {
        cairo_scale(cr, -1.0, 1.0);
        cairo_translate(cr, -90.0, 0.0);
    }

    // 1. Chassis
    cairo_set_source_rgb(cr, 0.18, 0.19, 0.22);
    cairo_rectangle(cr, 14, 32, 62, 10);
    cairo_fill(cr);

    // 2. Engine Hood (Bright Winter Orange/Red)
    cairo_set_source_rgb(cr, 0.95, 0.35, 0.12);
    cairo_new_sub_path(cr);
    cairo_arc(cr, 65, 26, 6, -M_PI / 2.0, 0);
    cairo_line_to(cr, 71, 38);
    cairo_line_to(cr, 42, 38);
    cairo_line_to(cr, 42, 20);
    cairo_line_to(cr, 65, 20);
    cairo_close_path(cr);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.72, 0.20, 0.06);
    cairo_set_line_width(cr, 1.2);
    cairo_stroke(cr);

    // Grille & Headlight
    cairo_set_source_rgb(cr, 0.12, 0.12, 0.12);
    cairo_rectangle(cr, 67, 26, 4, 10);
    cairo_fill(cr);

    cairo_set_source_rgba(cr, 1.0, 0.95, 0.35, 0.95);
    cairo_arc(cr, 71, 23, 2.8, 0, 2.0 * M_PI);
    cairo_fill(cr);

    // 3. Cabin Body
    cairo_set_source_rgb(cr, 0.90, 0.30, 0.10);
    cairo_rectangle(cr, 16, 10, 26, 28);
    cairo_fill(cr);

    // Cabin White Snow Roof
    cairo_set_source_rgb(cr, 0.96, 0.97, 0.99);
    cairo_rectangle(cr, 13, 8, 32, 4);
    cairo_fill(cr);

    // Glass Window
    cairo_set_source_rgba(cr, 0.55, 0.82, 0.95, 0.85);
    cairo_rectangle(cr, 20, 14, 20, 16);
    cairo_fill(cr);

    // Window glare line
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.55);
    cairo_move_to(cr, 22, 28);
    cairo_line_to(cr, 36, 14);
    cairo_set_line_width(cr, 1.5);
    cairo_stroke(cr);

    // Driver in winter beanie!
    cairo_set_source_rgb(cr, 0.18, 0.18, 0.22);
    cairo_arc(cr, 28, 22, 4.5, 0, 2.0 * M_PI); // head
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.88, 0.15, 0.15); // red hat
    cairo_arc(cr, 28, 20, 4.2, M_PI, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0); // pom-pom
    cairo_arc(cr, 28, 15.5, 1.8, 0, 2.0 * M_PI);
    cairo_fill(cr);

    // 4. Exhaust Pipe
    cairo_set_source_rgb(cr, 0.28, 0.28, 0.30);
    cairo_rectangle(cr, 46, 6, 3, 14);
    cairo_fill(cr);
    cairo_rectangle(cr, 47, 5, 4, 3);
    cairo_fill(cr);

    // 5. Flashing Amber Beacon
    float strobe = (sinf(beacon_phase * 16.0f) + 1.0f) * 0.5f;
    cairo_set_source_rgba(cr, 1.0, 0.72, 0.05, 0.5f + 0.5f * strobe);
    cairo_arc(cr, 29, 6, 3.5, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_set_source_rgba(cr, 1.0, 0.85, 0.2, 0.3f * strobe);
    cairo_arc(cr, 29, 6, 9.0, 0, 2.0 * M_PI);
    cairo_fill(cr);

    // 6. Snow Plow Blade (Front Wedge)
    cairo_set_source_rgb(cr, 0.42, 0.48, 0.54);
    cairo_move_to(cr, 70, 36);
    cairo_line_to(cr, 86, 22);
    cairo_line_to(cr, 89, 44);
    cairo_line_to(cr, 74, 44);
    cairo_close_path(cr);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.22, 0.28, 0.34);
    cairo_set_line_width(cr, 1.5);
    cairo_stroke(cr);

    // Frost on blade
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.85);
    cairo_rectangle(cr, 74, 41, 16, 3);
    cairo_fill(cr);

    // 7. Large Rear Wheel
    cairo_set_source_rgb(cr, 0.12, 0.13, 0.15); // Tire
    cairo_arc(cr, 22, 42, 14, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.95, 0.82, 0.15); // Yellow Rim
    cairo_arc(cr, 22, 42, 8, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.3, 0.3, 0.3); // Spokes
    for (int i = 0; i < 4; i++) {
        double ang = (double)wheel_rot + i * (M_PI / 2.0);
        cairo_move_to(cr, 22 + cos(ang) * 2.0, 42 + sin(ang) * 2.0);
        cairo_line_to(cr, 22 + cos(ang) * 7.5, 42 + sin(ang) * 7.5);
        cairo_set_line_width(cr, 2.0);
        cairo_stroke(cr);
    }
    cairo_arc(cr, 22, 42, 3, 0, 2.0 * M_PI);
    cairo_fill(cr);

    // 8. Small Front Wheel
    cairo_set_source_rgb(cr, 0.12, 0.13, 0.15);
    cairo_arc(cr, 60, 44, 9, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.95, 0.82, 0.15);
    cairo_arc(cr, 60, 44, 5, 0, 2.0 * M_PI);
    cairo_fill(cr);
    for (int i = 0; i < 4; i++) {
        double ang = (double)wheel_rot * 1.5 + i * (M_PI / 2.0);
        cairo_move_to(cr, 60 + cos(ang) * 1.5, 44 + sin(ang) * 1.5);
        cairo_line_to(cr, 60 + cos(ang) * 4.5, 44 + sin(ang) * 4.5);
        cairo_set_line_width(cr, 1.5);
        cairo_stroke(cr);
    }
    cairo_arc(cr, 60, 44, 2, 0, 2.0 * M_PI);
    cairo_fill(cr);

    cairo_restore(cr);
}

static void winter_render(SeasonInstance *inst, cairo_t *cr) {
    WinterState *st = (WinterState*)inst->priv;
    if (!st) return;

    // Clear transparent background
    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);

    int count = st->active_flakes_count;
    int width = inst->width;
    float bar_y = inst->bar_y;

    // --- Pass 1: Background & Midground Snowflakes using fast cached blit ---
    for (int i = 0; i < count; i++) {
        Snowflake *f = &st->flakes[i];
        if (f->layer < 2) {
            int l = f->layer;
            int half = st->sprite_sizes[l] / 2;
            cairo_set_source_surface(cr, st->flake_sprites[l], (double)(f->x - half), (double)(f->y - half));
            cairo_paint(cr);
        }
    }

    // --- Pass 2: Snow Mound on the Navigation Bar / Ground ---
    if (st->bar_snow && width > 2) {
        float max_h = 0.0f;
        for (int x = 0; x < width; x += 16) {
            if (st->bar_snow[x] > max_h) max_h = st->bar_snow[x];
        }

        if (max_h > 0.5f) {
            float base_y = bar_y + 4.0f;
            if (base_y > (float)inst->height) base_y = (float)inst->height;

            cairo_pattern_t *grad = cairo_pattern_create_linear(0, bar_y - st->max_snow_height, 0, base_y);
            cairo_pattern_add_color_stop_rgba(grad, 0.0, 1.0, 1.0, 1.0, 0.98);    // Pure white crest
            cairo_pattern_add_color_stop_rgba(grad, 0.65, 0.92, 0.96, 1.0, 0.95); // Subtle ice-blue
            cairo_pattern_add_color_stop_rgba(grad, 1.0, 0.80, 0.88, 0.98, 0.92); // Shadow base

            // Snow mound polygon
            cairo_move_to(cr, 0, (double)base_y);
            for (int x = 0; x < width; x += 4) {
                float h = st->bar_snow[x];
                cairo_line_to(cr, (double)x, (double)(bar_y - h));
            }
            cairo_line_to(cr, (double)width, (double)(bar_y - st->bar_snow[width - 1]));
            cairo_line_to(cr, (double)width, (double)base_y);
            cairo_close_path(cr);

            cairo_set_source(cr, grad);
            cairo_fill(cr);
            cairo_pattern_destroy(grad);

            // Bright white crest highlight curve
            cairo_move_to(cr, 0, (double)(bar_y - st->bar_snow[0]));
            for (int x = 4; x < width; x += 4) {
                cairo_line_to(cr, (double)x, (double)(bar_y - st->bar_snow[x]));
            }
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.95);
            cairo_set_line_width(cr, 1.8);
            cairo_stroke(cr);

            // Subtle crystal sparkles on snow mounds
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.90);
            for (int x = 20; x < width - 20; x += 50) {
                float h = st->bar_snow[x];
                if (h > 4.0f) {
                    float sparkle = sinf(st->elapsed_time * 4.5f + (float)x * 0.12f);
                    if (sparkle > 0.65f) {
                        float sy = bar_y - h + 1.0f;
                        cairo_new_sub_path(cr);
                        cairo_arc(cr, (double)x, (double)sy, 1.5, 0, 2.0 * M_PI);
                    }
                }
            }
            cairo_fill(cr);
        }
    }

    // --- Pass 3: Tractor Animation ---
    if (st->tractor_active) {
        // Draw tractor
        draw_tractor_body(cr, st->tractor_x, st->tractor_y, st->tractor_dir, st->wheel_rot, st->beacon_phase);

        // Draw exhaust smoke puffs
        for (int i = 0; i < MAX_SMOKE_PARTICLES; i++) {
            if (st->smoke[i].active) {
                SmokeParticle *sm = &st->smoke[i];
                cairo_set_source_rgba(cr, 0.85, 0.88, 0.92, (double)sm->alpha);
                cairo_arc(cr, (double)sm->x, (double)sm->y, (double)sm->radius, 0, 2.0 * M_PI);
                cairo_fill(cr);
            }
        }

        // Draw snow spray fountain particles
        for (int i = 0; i < MAX_SPRAY_PARTICLES; i++) {
            if (st->spray[i].active) {
                SprayParticle *sp = &st->spray[i];
                cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, (double)sp->alpha);
                cairo_arc(cr, (double)sp->x, (double)sp->y, (double)sp->radius, 0, 2.0 * M_PI);
                cairo_fill(cr);
            }
        }
    }

    // --- Pass 4: Foreground Snowflakes (Layer 2) using cached blit ---
    int half_fg = st->sprite_sizes[2] / 2;
    for (int i = 0; i < count; i++) {
        Snowflake *f = &st->flakes[i];
        if (f->layer == 2) {
            cairo_set_source_surface(cr, st->flake_sprites[2], (double)(f->x - half_fg), (double)(f->y - half_fg));
            cairo_paint(cr);
        }
    }
}

static void winter_action(SeasonInstance *inst, const char *action) {
    WinterState *st = (WinterState*)inst->priv;
    if (!st) return;

    if (strcmp(action, "tractor") == 0) {
        if (!st->tractor_active) {
            st->tractor_active = true;
            st->tractor_x = -130.0f;
            st->tractor_dir = 1;
            st->auto_tractor_timer = 0.0f;
            SSWI_LOG("Manual tractor dispatch triggered!");
        }
    } else if (strcmp(action, "clear") == 0) {
        if (st->bar_snow && inst->width > 0) {
            memset(st->bar_snow, 0, sizeof(float) * inst->width);
            SSWI_LOG("Snow cleared from navigation bar.");
        }
    }
}

static void winter_destroy(SeasonInstance *inst) {
    if (!inst) return;
    WinterState *st = (WinterState*)inst->priv;
    if (st) {
        for (int k = 0; k < 3; k++) {
            if (st->flake_sprites[k]) cairo_surface_destroy(st->flake_sprites[k]);
        }
        g_free(st->bar_snow);
        g_free(st->bar_snow_temp);
        g_free(st);
    }
    g_free(inst);
}

const SeasonOps g_winter_ops = {
    .name = "winter",
    .create = winter_create,
    .update = winter_update,
    .render = winter_render,
    .resize = winter_resize,
    .action = winter_action,
    .destroy = winter_destroy
};
