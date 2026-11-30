#include "seasons/winter/winter.h"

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

static void emit_custom_spray(WinterState *st, float x, float y, float vx, float vy, float radius, float life, float alpha) {
    for (int i = 0; i < MAX_SPRAY_PARTICLES; i++) {
        if (!st->spray[i].active) {
            st->spray[i].active = true;
            st->spray[i].x = x;
            st->spray[i].y = y;
            st->spray[i].vx = vx;
            st->spray[i].vy = vy;
            st->spray[i].radius = radius;
            st->spray[i].alpha = alpha;
            st->spray[i].max_life = life;
            st->spray[i].life = life;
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
    float speed = cfg->speed_factor > 0.1f ? cfg->speed_factor : 1.0f;
    for (int i = 0; i < max_active; i++) {
        Snowflake *f = &st->flakes[i];
        f->sway_phase += f->sway_speed * (0.4f + 0.6f * speed) * (float)dt;

        float wind_push = cfg->wind * 45.0f;
        float sway = sinf(f->sway_phase) * f->sway_amp * 20.0f;
        f->x += (wind_push + sway) * (float)dt;
        f->y += f->vy * speed * 60.0f * (float)dt;

        // Check landing on bar snow
        int ix = (int)f->x;
        if (cfg->snow_accumulation && ix >= 0 && ix < width) {
            float mound_h = st->bar_snow[ix];
            float hit_y = (float)bar_y - mound_h;
            float check_range = 14.0f + 10.0f * speed;
            if (f->y >= hit_y && f->y <= hit_y + check_range) {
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
        st->wheel_rot += (st->tractor_dir * st->tractor_speed / 15.0f) * (float)dt;
        st->beacon_phase += (float)dt;
        st->tractor_y = (float)bar_y - 49.0f; // Wheels (bottom y=50) rest cleanly on the bar edge

        // Exhaust smoke emission aligned with vertical chrome stack tip
        st->smoke_timer += (float)dt;
        if (st->smoke_timer >= 0.085f) {
            st->smoke_timer = 0.0f;
            float exhaust_x = st->tractor_x + (st->tractor_dir > 0 ? 52.0f : 58.0f);
            float exhaust_y = st->tractor_y + 1.5f;
            emit_smoke_particle(st, exhaust_x, exhaust_y);
        }

        // Snowplow blade clears snow & generates spray fountain
        int plow_x = (int)(st->tractor_x + (st->tractor_dir > 0 ? 96.0f : 14.0f));
        int plow_reach = 15;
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

        // Tractor plows through any snowmen in its path!
        float blade_x = st->tractor_x + (st->tractor_dir > 0 ? 98.0f : 12.0f);
        for (int s = 0; s < MAX_SNOWMEN; s++) {
            if (st->snowmen[s].active) {
                Snowman *sm = &st->snowmen[s];
                if (fabsf(blade_x - sm->x) < 22.0f) {
                    sm->active = false;
                    for (int k = 0; k < 36; k++) {
                        float ang = (float)(M_PI * (st->tractor_dir > 0 ? sswi_randf(0.20, 0.55) : sswi_randf(0.45, 0.80)));
                        float spd = sswi_randf(14.0f, 30.0f);
                        emit_custom_spray(st,
                            sm->x + sswi_randf(-8.0f, 8.0f),
                            bar_y - sswi_randf(4.0f, 26.0f),
                            cosf(ang) * spd + cfg->wind * 2.5f,
                            -sinf(ang) * spd,
                            sswi_randf(2.5f, 5.5f),
                            sswi_randf(1.4f, 2.6f),
                            sswi_randf(0.85f, 1.0f));
                    }
                    SSWI_LOG("Tractor plowed through snowman at x=%.0f!", sm->x);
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
            p->vy += 45.0f * (float)dt; // Natural snappy gravity pulling spray back down
            p->vx += cfg->wind * 2.5f * (float)dt; // Wind drag
            p->alpha = (p->life / p->max_life);

            // Falling spray particles re-deposit snow onto the bar!
            int px = (int)p->x;
            if (cfg->snow_accumulation && p->vy > 0.0f && px >= 0 && px < width) {
                float surface_y = bar_y - st->bar_snow[px];
                if (p->y >= surface_y) {
                    float add = p->radius * 0.40f;
                    if (st->bar_snow[px] + add <= cfg->snow_max_height) {
                        st->bar_snow[px] += add;
                    }
                    p->active = false;
                    continue;
                }
            }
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

    // 6. Update Snowmen (wobble physics & slow gentle melt)
    for (int s = 0; s < MAX_SNOWMEN; s++) {
        if (st->snowmen[s].active) {
            Snowman *sm = &st->snowmen[s];
            sm->y = bar_y;
            sm->life += (float)dt;
            if (sm->life >= sm->max_life) {
                sm->active = false;
                continue;
            }
            sm->melt_ratio = 1.0f - (sm->life / sm->max_life);
            if (sm->melt_ratio <= 0.08f) {
                sm->active = false;
                continue;
            }

            // Spring wobble physics
            if (fabsf(sm->wobble) > 0.001f || fabsf(sm->wobble_vel) > 0.01f) {
                float spring_k = 42.0f;
                float damping = 7.5f;
                float acc = -spring_k * sm->wobble - damping * sm->wobble_vel;
                sm->wobble_vel += acc * (float)dt;
                sm->wobble += sm->wobble_vel * (float)dt;
            }
        }
    }
}

static void draw_tractor_wheel(cairo_t *cr, double cx, double cy, double outer_r, double rim_r, double hub_r, int lugs, double rot) {
    double tire_r = outer_r - 1.5;

    // Rotating heavy-duty angled rubber tread lugs
    cairo_set_source_rgb(cr, 0.09, 0.10, 0.12);
    for (int i = 0; i < lugs; i++) {
        double ang = rot + (double)i * (2.0 * M_PI / (double)lugs);
        cairo_save(cr);
        cairo_translate(cr, cx + cos(ang) * tire_r, cy + sin(ang) * tire_r);
        cairo_rotate(cr, ang);
        cairo_rectangle(cr, -1.2, -2.0, 2.8, 4.0);
        cairo_fill(cr);
        cairo_restore(cr);
    }

    // Tire body with radial rubber shading
    cairo_pattern_t *tire_grad = cairo_pattern_create_radial(cx - tire_r * 0.25, cy - tire_r * 0.25, rim_r * 0.8, cx, cy, tire_r);
    cairo_pattern_add_color_stop_rgb(tire_grad, 0.0, 0.24, 0.26, 0.30);
    cairo_pattern_add_color_stop_rgb(tire_grad, 0.6, 0.15, 0.16, 0.19);
    cairo_pattern_add_color_stop_rgb(tire_grad, 1.0, 0.09, 0.10, 0.12);
    cairo_set_source(cr, tire_grad);
    cairo_arc(cr, cx, cy, tire_r, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(tire_grad);

    // Subtle sidewall ring highlight
    cairo_set_source_rgba(cr, 0.40, 0.44, 0.50, 0.32);
    cairo_set_line_width(cr, 1.0);
    cairo_arc(cr, cx, cy, (tire_r + rim_r) * 0.52, 0, 2.0 * M_PI);
    cairo_stroke(cr);

    // Recessed rim outer lip shadow
    cairo_set_source_rgb(cr, 0.45, 0.36, 0.05);
    cairo_arc(cr, cx, cy, rim_r + 0.8, 0, 2.0 * M_PI);
    cairo_fill(cr);

    // Deep-dish municipal safety-yellow wheel rim
    cairo_pattern_t *rim_grad = cairo_pattern_create_radial(cx - rim_r * 0.3, cy - rim_r * 0.3, 1.0, cx, cy, rim_r);
    cairo_pattern_add_color_stop_rgb(rim_grad, 0.0, 1.00, 0.90, 0.32);
    cairo_pattern_add_color_stop_rgb(rim_grad, 0.75, 0.94, 0.76, 0.12);
    cairo_pattern_add_color_stop_rgb(rim_grad, 1.0, 0.72, 0.54, 0.06);
    cairo_set_source(cr, rim_grad);
    cairo_arc(cr, cx, cy, rim_r, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(rim_grad);

    // Inner recessed dish groove
    cairo_set_source_rgba(cr, 0.35, 0.25, 0.04, 0.55);
    cairo_set_line_width(cr, 1.1);
    cairo_arc(cr, cx, cy, rim_r * 0.68, 0, 2.0 * M_PI);
    cairo_stroke(cr);

    // Rotating structural ribs / spokes
    cairo_set_source_rgba(cr, 0.38, 0.28, 0.06, 0.75);
    cairo_set_line_width(cr, 1.4);
    for (int i = 0; i < 4; i++) {
        double ang = rot + (double)i * (M_PI / 2.0);
        cairo_move_to(cr, cx + cos(ang) * hub_r, cy + sin(ang) * hub_r);
        cairo_line_to(cr, cx + cos(ang) * (rim_r * 0.88), cy + sin(ang) * (rim_r * 0.88));
        cairo_stroke(cr);
    }

    // Lug bolts around hub
    double bolt_ring = hub_r + (rim_r - hub_r) * 0.45;
    cairo_set_source_rgb(cr, 0.22, 0.22, 0.24);
    for (int i = 0; i < 6; i++) {
        double ang = rot + (double)i * (M_PI / 3.0);
        cairo_arc(cr, cx + cos(ang) * bolt_ring, cy + sin(ang) * bolt_ring, 0.85, 0, 2.0 * M_PI);
        cairo_fill(cr);
    }

    // Center axle cap with metallic highlight
    cairo_set_source_rgb(cr, 0.22, 0.24, 0.28);
    cairo_arc(cr, cx, cy, hub_r, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_set_source_rgba(cr, 0.75, 0.80, 0.86, 0.7);
    cairo_arc(cr, cx - hub_r * 0.25, cy - hub_r * 0.25, hub_r * 0.38, 0, 2.0 * M_PI);
    cairo_fill(cr);
}

static void draw_tractor_body(cairo_t *cr, float x, float y, int dir, float wheel_rot, float beacon_phase) {
    cairo_save(cr);
    cairo_translate(cr, x, y);
    if (dir < 0) {
        cairo_scale(cr, -1.0, 1.0);
        cairo_translate(cr, -110.0, 0.0);
    }

    double bob = sin((double)beacon_phase * 28.0) * 0.42;

    // 0. Soft elliptical ground contact shadow under tractor & blade
    cairo_save(cr);
    cairo_translate(cr, 57.0, 50.5);
    cairo_scale(cr, 1.0, 0.14);
    cairo_pattern_t *sh_grad = cairo_pattern_create_radial(0, 0, 10.0, 0, 0, 54.0);
    cairo_pattern_add_color_stop_rgba(sh_grad, 0.0, 0.08, 0.14, 0.24, 0.46);
    cairo_pattern_add_color_stop_rgba(sh_grad, 0.75, 0.10, 0.16, 0.28, 0.22);
    cairo_pattern_add_color_stop_rgba(sh_grad, 1.0, 0.10, 0.16, 0.28, 0.0);
    cairo_set_source(cr, sh_grad);
    cairo_arc(cr, 0, 0, 54.0, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(sh_grad);
    cairo_restore(cr);

    // 1. Volumetric forward headlight & cab worklight cones illuminating snow ahead
    cairo_pattern_t *beam_grad = cairo_pattern_create_linear(76.0, 23.0, 168.0, 44.0);
    cairo_pattern_add_color_stop_rgba(beam_grad, 0.0, 1.0, 0.96, 0.72, 0.34);
    cairo_pattern_add_color_stop_rgba(beam_grad, 0.45, 1.0, 0.95, 0.65, 0.12);
    cairo_pattern_add_color_stop_rgba(beam_grad, 1.0, 1.0, 0.95, 0.65, 0.0);
    cairo_set_source(cr, beam_grad);
    cairo_move_to(cr, 76.0, 22.0 + bob);
    cairo_line_to(cr, 168.0, 14.0);
    cairo_line_to(cr, 168.0, 52.0);
    cairo_line_to(cr, 76.0, 25.5 + bob);
    cairo_close_path(cr);
    cairo_fill(cr);
    cairo_pattern_destroy(beam_grad);

    cairo_save(cr);
    cairo_translate(cr, 0.0, bob);

    // 2. Heavy cast-iron chassis frame, rear tow bracket, fuel tank & boarding steps
    cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
    cairo_rectangle(cr, 13.0, 30.0, 65.0, 9.0);
    cairo_fill(cr);

    // Boarding steps between axles
    cairo_set_source_rgb(cr, 0.22, 0.24, 0.28);
    cairo_rectangle(cr, 39.0, 35.0, 14.0, 10.0);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.68, 0.72, 0.78);
    cairo_rectangle(cr, 40.5, 38.0, 11.0, 1.4);
    cairo_rectangle(cr, 40.5, 42.0, 11.0, 1.4);
    cairo_fill(cr);

    // Front cast bumper / ballast block
    cairo_set_source_rgb(cr, 0.24, 0.26, 0.30);
    cairo_rectangle(cr, 73.0, 29.0, 7.0, 10.0);
    cairo_fill(cr);

    // 3. Articulated snowplow push arm & gleaming chrome hydraulic lift cylinder
    cairo_set_source_rgb(cr, 0.18, 0.20, 0.24);
    cairo_set_line_width(cr, 4.2);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_move_to(cr, 58.0, 37.0);
    cairo_line_to(cr, 92.0, 42.5);
    cairo_stroke(cr);

    // Secondary stabilizer brace
    cairo_set_line_width(cr, 2.4);
    cairo_move_to(cr, 75.0, 32.0);
    cairo_line_to(cr, 91.0, 35.0);
    cairo_stroke(cr);

    // Hydraulic cylinder barrel + bright chrome piston rod
    cairo_set_source_rgb(cr, 0.15, 0.16, 0.19);
    cairo_set_line_width(cr, 3.6);
    cairo_move_to(cr, 65.0, 28.5);
    cairo_line_to(cr, 79.0, 31.5);
    cairo_stroke(cr);
    cairo_set_source_rgb(cr, 0.85, 0.90, 0.96);
    cairo_set_line_width(cr, 1.8);
    cairo_move_to(cr, 79.0, 31.5);
    cairo_line_to(cr, 90.0, 34.0);
    cairo_stroke(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);

    // 4. Chrome vertical exhaust stack with heat shield & bouncing rain cap
    cairo_pattern_t *exh_grad = cairo_pattern_create_linear(49.5, 0.0, 53.5, 0.0);
    cairo_pattern_add_color_stop_rgb(exh_grad, 0.0, 0.26, 0.28, 0.32);
    cairo_pattern_add_color_stop_rgb(exh_grad, 0.4, 0.90, 0.93, 0.97);
    cairo_pattern_add_color_stop_rgb(exh_grad, 1.0, 0.34, 0.36, 0.40);
    cairo_set_source(cr, exh_grad);
    cairo_move_to(cr, 50.0, 19.0);
    cairo_line_to(cr, 50.0, 3.5);
    cairo_curve_to(cr, 50.0, 2.0, 51.8, 1.2, 53.5, 1.5);
    cairo_line_to(cr, 52.8, 3.8);
    cairo_line_to(cr, 52.8, 19.0);
    cairo_close_path(cr);
    cairo_fill(cr);
    cairo_pattern_destroy(exh_grad);

    // Perforated heat shield sleeve
    cairo_set_source_rgb(cr, 0.20, 0.22, 0.25);
    cairo_rectangle(cr, 49.4, 11.5, 4.0, 7.0);
    cairo_fill(cr);
    cairo_set_source_rgba(cr, 0.72, 0.76, 0.82, 0.7);
    cairo_rectangle(cr, 50.2, 12.6, 1.0, 1.2);
    cairo_rectangle(cr, 50.2, 15.0, 1.0, 1.2);
    cairo_fill(cr);

    // Hinged exhaust flapper cap jiggling with diesel rhythm
    cairo_save(cr);
    cairo_translate(cr, 50.0, 2.5);
    cairo_rotate(cr, -0.42 - 0.22 * fabs(sin((double)beacon_phase * 22.0)));
    cairo_set_source_rgb(cr, 0.24, 0.26, 0.30);
    cairo_rectangle(cr, -1.0, -1.0, 5.2, 1.3);
    cairo_fill(cr);
    cairo_restore(cr);

    // 5. Sleek tapered tractor engine hood & front radiator grille
    cairo_pattern_t *hood_grad = cairo_pattern_create_linear(44.0, 17.0, 44.0, 34.0);
    cairo_pattern_add_color_stop_rgb(hood_grad, 0.0, 1.00, 0.46, 0.18);
    cairo_pattern_add_color_stop_rgb(hood_grad, 0.4, 0.94, 0.31, 0.10);
    cairo_pattern_add_color_stop_rgb(hood_grad, 1.0, 0.70, 0.18, 0.06);
    cairo_set_source(cr, hood_grad);
    cairo_new_sub_path(cr);
    cairo_move_to(cr, 43.0, 17.5);
    cairo_line_to(cr, 71.0, 19.2);
    cairo_curve_to(cr, 75.5, 19.5, 77.2, 22.0, 77.4, 26.5);
    cairo_line_to(cr, 76.2, 33.5);
    cairo_line_to(cr, 43.0, 33.5);
    cairo_close_path(cr);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(hood_grad);
    cairo_set_source_rgb(cr, 0.56, 0.14, 0.04);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    // Hood glossy highlight stripe
    cairo_set_source_rgba(cr, 1.0, 0.85, 0.68, 0.42);
    cairo_set_line_width(cr, 1.3);
    cairo_move_to(cr, 45.0, 19.0);
    cairo_line_to(cr, 70.0, 20.5);
    cairo_stroke(cr);

    // Side ventilation cooling louvers (4 crisp slats)
    cairo_set_source_rgb(cr, 0.22, 0.08, 0.04);
    cairo_set_line_width(cr, 1.3);
    for (int i = 0; i < 4; i++) {
        double lx = 54.0 + i * 3.5;
        cairo_move_to(cr, lx, 22.8);
        cairo_line_to(cr, lx - 1.2, 28.5);
        cairo_stroke(cr);
    }

    // Slanted black radiator grille & chrome emblem bar
    cairo_set_source_rgb(cr, 0.12, 0.13, 0.15);
    cairo_move_to(cr, 72.5, 24.5);
    cairo_line_to(cr, 77.3, 25.0);
    cairo_line_to(cr, 76.4, 32.8);
    cairo_line_to(cr, 72.0, 32.8);
    cairo_close_path(cr);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.78, 0.82, 0.88);
    cairo_rectangle(cr, 73.2, 26.5, 3.6, 1.0);
    cairo_rectangle(cr, 73.0, 29.2, 3.5, 1.0);
    cairo_fill(cr);

    // Front molded headlight lens + warm glow
    cairo_set_source_rgb(cr, 0.18, 0.19, 0.22);
    cairo_arc(cr, 75.5, 22.6, 2.8, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_set_source_rgba(cr, 1.0, 0.96, 0.55, 0.98);
    cairo_arc(cr, 75.9, 22.6, 2.0, 0, 2.0 * M_PI);
    cairo_fill(cr);

    // 6. Panoramic Cab Frame, Interior, Driver & Frosted Roof
    // Cab base body
    cairo_pattern_t *cab_grad = cairo_pattern_create_linear(14.0, 8.0, 14.0, 33.0);
    cairo_pattern_add_color_stop_rgb(cab_grad, 0.0, 0.94, 0.34, 0.12);
    cairo_pattern_add_color_stop_rgb(cab_grad, 1.0, 0.76, 0.20, 0.06);
    cairo_set_source(cr, cab_grad);
    cairo_move_to(cr, 14.0, 32.5);
    cairo_line_to(cr, 16.5, 8.5);
    cairo_line_to(cr, 43.0, 8.5);
    cairo_line_to(cr, 46.2, 18.0);
    cairo_line_to(cr, 45.0, 32.5);
    cairo_close_path(cr);
    cairo_fill(cr);
    cairo_pattern_destroy(cab_grad);

    // Panoramic tinted glass cutout area
    cairo_pattern_t *glass_grad = cairo_pattern_create_linear(18.0, 10.5, 42.0, 28.0);
    cairo_pattern_add_color_stop_rgba(glass_grad, 0.0, 0.62, 0.86, 0.98, 0.88);
    cairo_pattern_add_color_stop_rgba(glass_grad, 0.6, 0.42, 0.70, 0.88, 0.82);
    cairo_pattern_add_color_stop_rgba(glass_grad, 1.0, 0.30, 0.54, 0.74, 0.85);
    cairo_set_source(cr, glass_grad);
    cairo_move_to(cr, 19.0, 26.5);
    cairo_line_to(cr, 19.8, 10.8);
    cairo_line_to(cr, 41.2, 10.8);
    cairo_line_to(cr, 43.8, 18.5);
    cairo_line_to(cr, 42.8, 26.5);
    cairo_close_path(cr);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(glass_grad);

    // Dark rubber window gasket border
    cairo_set_source_rgb(cr, 0.14, 0.16, 0.20);
    cairo_set_line_width(cr, 1.3);
    cairo_stroke_preserve(cr);

    // Clip interior details to window pane
    cairo_save(cr);
    cairo_clip(cr);

    // Driver seat backrest & tilted steering wheel inside cab
    cairo_set_source_rgb(cr, 0.16, 0.18, 0.22);
    cairo_rectangle(cr, 20.5, 18.0, 4.2, 9.0);
    cairo_fill(cr);
    cairo_set_line_width(cr, 1.5);
    cairo_move_to(cr, 38.5, 27.0);
    cairo_line_to(cr, 35.8, 20.2);
    cairo_stroke(cr);
    cairo_set_line_width(cr, 1.8);
    cairo_move_to(cr, 33.5, 21.0);
    cairo_line_to(cr, 38.0, 19.2);
    cairo_stroke(cr);

    // Operator in winter coat & red bobble hat holding steering wheel
    cairo_set_source_rgb(cr, 0.16, 0.24, 0.36); // winter parka
    cairo_arc(cr, 27.5, 25.5, 5.2, M_PI, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.22, 0.28, 0.38); // extended arm
    cairo_set_line_width(cr, 2.6);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_move_to(cr, 28.5, 23.0);
    cairo_line_to(cr, 34.5, 20.8);
    cairo_stroke(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);

    cairo_set_source_rgb(cr, 0.92, 0.76, 0.64); // face
    cairo_arc(cr, 28.2, 18.0, 3.3, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.88, 0.16, 0.14); // cozy red winter beanie
    cairo_arc(cr, 28.0, 17.2, 3.6, M_PI - 0.15, 2.0 * M_PI + 0.15);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0); // white cuff & pom-pom
    cairo_rectangle(cr, 24.4, 16.3, 7.2, 1.3);
    cairo_fill(cr);
    cairo_arc(cr, 27.6, 13.3, 1.5, 0, 2.0 * M_PI);
    cairo_fill(cr);

    // Crisp diagonal glass glare streaks
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.42);
    cairo_move_to(cr, 24.0, 26.5);
    cairo_line_to(cr, 33.5, 10.8);
    cairo_line_to(cr, 36.2, 10.8);
    cairo_line_to(cr, 26.7, 26.5);
    cairo_close_path(cr);
    cairo_fill(cr);

    cairo_restore(cr);

    // Center cab B-pillar
    cairo_set_source_rgb(cr, 0.16, 0.17, 0.21);
    cairo_rectangle(cr, 30.2, 10.8, 1.6, 15.8);
    cairo_fill(cr);

    // Side wing mirror on stalk
    cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
    cairo_set_line_width(cr, 1.1);
    cairo_move_to(cr, 42.5, 14.0);
    cairo_line_to(cr, 46.5, 14.0);
    cairo_stroke(cr);
    cairo_rectangle(cr, 45.8, 13.5, 2.0, 4.2);
    cairo_fill(cr);

    // Cab roof visor cap + snow accumulation resting on cab roof
    cairo_set_source_rgb(cr, 0.88, 0.91, 0.95);
    cairo_move_to(cr, 13.0, 9.0);
    cairo_line_to(cr, 15.0, 6.2);
    cairo_line_to(cr, 45.5, 6.2);
    cairo_line_to(cr, 47.0, 9.0);
    cairo_close_path(cr);
    cairo_fill(cr);

    // Fresh fluffy snow crest sitting on roof
    cairo_set_source_rgba(cr, 0.99, 0.995, 1.0, 0.96);
    cairo_move_to(cr, 14.2, 6.5);
    cairo_curve_to(cr, 20.0, 3.5, 36.0, 3.8, 45.2, 6.5);
    cairo_close_path(cr);
    cairo_fill(cr);

    // Roof worklight pod & rear red taillight
    cairo_set_source_rgb(cr, 0.16, 0.17, 0.20);
    cairo_rectangle(cr, 44.2, 7.6, 3.0, 2.6);
    cairo_fill(cr);
    cairo_set_source_rgba(cr, 1.0, 0.96, 0.65, 0.95);
    cairo_arc(cr, 46.9, 8.9, 1.2, 0, 2.0 * M_PI);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.90, 0.12, 0.10);
    cairo_rectangle(cr, 12.6, 27.5, 2.2, 4.2);
    cairo_fill(cr);

    // 7. Dual-Element Rotating Amber Strobe Beacon on Roof
    double strobe = (sin((double)beacon_phase * 15.0) + 1.0) * 0.5;
    // Pedestal
    cairo_set_source_rgb(cr, 0.15, 0.16, 0.18);
    cairo_rectangle(cr, 26.5, 4.2, 6.0, 2.0);
    cairo_fill(cr);
    // Volumetric halo glow
    cairo_pattern_t *beacon_glow = cairo_pattern_create_radial(29.5, 2.6, 1.0, 29.5, 2.6, 12.5);
    cairo_pattern_add_color_stop_rgba(beacon_glow, 0.0, 1.0, 0.85, 0.15, 0.65 * strobe);
    cairo_pattern_add_color_stop_rgba(beacon_glow, 0.5, 1.0, 0.65, 0.05, 0.22 * strobe);
    cairo_pattern_add_color_stop_rgba(beacon_glow, 1.0, 1.0, 0.60, 0.0, 0.0);
    cairo_set_source(cr, beacon_glow);
    cairo_arc(cr, 29.5, 2.6, 12.5, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(beacon_glow);
    // Amber glass dome & inner flash core
    cairo_set_source_rgba(cr, 1.0, 0.68, 0.04, 0.72 + 0.28 * strobe);
    cairo_arc(cr, 29.5, 4.0, 3.0, M_PI, 2.0 * M_PI);
    cairo_line_to(cr, 32.5, 4.4);
    cairo_line_to(cr, 26.5, 4.4);
    cairo_close_path(cr);
    cairo_fill(cr);
    cairo_set_source_rgba(cr, 1.0, 0.98, 0.78, 0.45 + 0.55 * strobe);
    cairo_arc(cr, 29.5 + sin((double)beacon_phase * 15.0) * 1.1, 2.5, 1.2, 0, 2.0 * M_PI);
    cairo_fill(cr);

    // 8. Rear Wheel Fender / Mudguard + Rubber Mudflap (hugged over rear tire)
    cairo_set_source_rgb(cr, 0.13, 0.14, 0.17);
    cairo_set_line_width(cr, 4.0);
    cairo_arc(cr, 24.0, 35.0, 16.5, M_PI * 0.92, M_PI * 1.66);
    cairo_stroke(cr);
    cairo_set_source_rgb(cr, 0.34, 0.36, 0.42);
    cairo_set_line_width(cr, 1.0);
    cairo_arc(cr, 24.0, 35.0, 18.0, M_PI * 0.94, M_PI * 1.65);
    cairo_stroke(cr);
    // Vertical rubber mudflap behind rear tire
    cairo_set_source_rgb(cr, 0.10, 0.11, 0.13);
    cairo_rectangle(cr, 6.2, 36.5, 2.8, 9.5);
    cairo_fill(cr);

    // 9. Heavy-Duty Concave Curved Snowplow Blade (Municipal Orange + Hazard Stripes + Snow Wave)
    // Blade mounting whip marker pole & glowing tip
    cairo_set_source_rgb(cr, 0.95, 0.45, 0.08);
    cairo_set_line_width(cr, 1.4);
    cairo_move_to(cr, 93.5, 22.0);
    cairo_line_to(cr, 94.5, 12.0);
    cairo_stroke(cr);
    cairo_set_source_rgba(cr, 1.0, 0.72, 0.12, 0.95);
    cairo_arc(cr, 94.5, 11.5, 1.8, 0, 2.0 * M_PI);
    cairo_fill(cr);

    // Define concave C-shaped curved moldboard path
    cairo_pattern_t *blade_grad = cairo_pattern_create_linear(86.0, 20.0, 102.0, 48.0);
    cairo_pattern_add_color_stop_rgb(blade_grad, 0.0, 1.00, 0.56, 0.12);
    cairo_pattern_add_color_stop_rgb(blade_grad, 0.55, 0.95, 0.36, 0.08);
    cairo_pattern_add_color_stop_rgb(blade_grad, 1.0, 0.68, 0.20, 0.04);

    cairo_new_sub_path(cr);
    cairo_move_to(cr, 91.5, 21.5);
    cairo_curve_to(cr, 96.5, 20.5, 97.5, 22.5, 96.2, 24.5);
    // Concave front scoop curve
    cairo_curve_to(cr, 91.5, 31.5, 94.0, 41.5, 103.5, 45.8);
    cairo_line_to(cr, 103.2, 49.0);
    cairo_line_to(cr, 88.2, 49.0);
    cairo_curve_to(cr, 84.8, 41.0, 85.8, 28.0, 91.5, 21.5);
    cairo_close_path(cr);

    cairo_set_source(cr, blade_grad);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(blade_grad);

    // Black & yellow diagonal hazard warning stripes along upper blade edge
    cairo_save(cr);
    cairo_clip_preserve(cr);
    cairo_set_source_rgb(cr, 0.98, 0.84, 0.10);
    cairo_rectangle(cr, 84.0, 20.0, 14.0, 7.5);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.12, 0.12, 0.14);
    for (int sx = 82; sx <= 98; sx += 5) {
        cairo_move_to(cr, (double)sx, 20.0);
        cairo_line_to(cr, (double)sx + 2.5, 20.0);
        cairo_line_to(cr, (double)sx - 1.5, 27.5);
        cairo_line_to(cr, (double)sx - 4.0, 27.5);
        cairo_close_path(cr);
        cairo_fill(cr);
    }
    cairo_restore(cr);

    // Moldboard border stroke
    cairo_set_source_rgb(cr, 0.34, 0.14, 0.04);
    cairo_set_line_width(cr, 1.1);
    cairo_stroke(cr);

    // Reinforced bolted steel bottom scraper edge
    cairo_set_source_rgb(cr, 0.24, 0.28, 0.34);
    cairo_rectangle(cr, 88.0, 46.4, 15.6, 2.8);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.72, 0.78, 0.85);
    for (int r = 0; r < 4; r++) {
        cairo_arc(cr, 90.2 + r * 3.8, 47.8, 0.65, 0, 2.0 * M_PI);
        cairo_fill(cr);
    }

    // Fresh curling snow wave gathered inside the concave blade scoop
    cairo_pattern_t *curl_snow = cairo_pattern_create_linear(94.0, 28.0, 106.0, 49.0);
    cairo_pattern_add_color_stop_rgba(curl_snow, 0.0, 1.0, 1.0, 1.0, 0.96);
    cairo_pattern_add_color_stop_rgba(curl_snow, 0.7, 0.90, 0.95, 1.0, 0.94);
    cairo_pattern_add_color_stop_rgba(curl_snow, 1.0, 0.78, 0.88, 0.98, 0.90);
    cairo_set_source(cr, curl_snow);
    cairo_move_to(cr, 94.5, 31.0);
    cairo_curve_to(cr, 99.5, 29.0, 102.0, 35.0, 105.5, 42.5);
    cairo_curve_to(cr, 107.0, 45.8, 106.5, 49.2, 103.0, 49.2);
    cairo_line_to(cr, 96.5, 49.2);
    cairo_curve_to(cr, 94.0, 43.0, 92.8, 35.0, 94.5, 31.0);
    cairo_close_path(cr);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(curl_snow);
    cairo_set_source_rgba(cr, 0.75, 0.86, 0.98, 0.65);
    cairo_set_line_width(cr, 0.9);
    cairo_stroke(cr);

    cairo_restore(cr); // End bobbing chassis transform

    // 10. Grounded Rear & Front Tractor Wheels with Rotating Treads
    draw_tractor_wheel(cr, 24.0, 35.0, 15.0, 8.4, 3.1, 14, (double)wheel_rot);
    draw_tractor_wheel(cr, 66.0, 40.0, 10.0, 5.4, 2.2, 10, (double)wheel_rot * 1.5);

    cairo_restore(cr);
}

static void draw_snowman(cairo_t *cr, const Snowman *sm, float bar_y, float wind) {
    if (!sm->active || sm->melt_ratio <= 0.01f) return;

    float ratio = sm->melt_ratio;
    float br = sm->base_r * ratio;
    float mr = sm->mid_r * ratio;
    float hr = sm->head_r * ratio;

    // Centers
    float bx = sm->x;
    float by = bar_y - br + 2.0f;

    float mx = bx + sinf(sm->wobble) * 2.5f;
    float my = by - (br + mr - 2.5f);

    float hx = bx + sinf(sm->wobble) * 5.0f;
    float hy = my - (mr + hr - 2.5f);

    cairo_save(cr);

    // 1. Soft contact shadow on bar
    cairo_save(cr);
    cairo_translate(cr, bx, bar_y + 1.0f);
    cairo_scale(cr, 1.0, 0.32);
    cairo_set_source_rgba(cr, 0.45, 0.55, 0.70, 0.35 * ratio);
    cairo_arc(cr, 0, 0, br * 1.05, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_restore(cr);

    // 2. Base Snowball
    cairo_pattern_t *grad_base = cairo_pattern_create_radial(bx - br * 0.35, by - br * 0.35, br * 0.1, bx, by, br);
    cairo_pattern_add_color_stop_rgba(grad_base, 0.0, 1.0, 1.0, 1.0, 0.98);
    cairo_pattern_add_color_stop_rgba(grad_base, 0.75, 0.92, 0.96, 1.0, 0.96);
    cairo_pattern_add_color_stop_rgba(grad_base, 1.0, 0.78, 0.86, 0.96, 0.92);
    cairo_set_source(cr, grad_base);
    cairo_arc(cr, bx, by, br, 0, 2.0 * M_PI);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 0.75, 0.85, 0.95, 0.55);
    cairo_set_line_width(cr, 1.2);
    cairo_stroke(cr);
    cairo_pattern_destroy(grad_base);

    // 3. Middle Snowball
    cairo_pattern_t *grad_mid = cairo_pattern_create_radial(mx - mr * 0.35, my - mr * 0.35, mr * 0.1, mx, my, mr);
    cairo_pattern_add_color_stop_rgba(grad_mid, 0.0, 1.0, 1.0, 1.0, 0.98);
    cairo_pattern_add_color_stop_rgba(grad_mid, 0.75, 0.92, 0.96, 1.0, 0.96);
    cairo_pattern_add_color_stop_rgba(grad_mid, 1.0, 0.78, 0.86, 0.96, 0.92);
    cairo_set_source(cr, grad_mid);
    cairo_arc(cr, mx, my, mr, 0, 2.0 * M_PI);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 0.75, 0.85, 0.95, 0.55);
    cairo_set_line_width(cr, 1.1);
    cairo_stroke(cr);
    cairo_pattern_destroy(grad_mid);

    // 4. Coal Buttons on Middle Ball
    cairo_set_source_rgb(cr, 0.16, 0.17, 0.20);
    cairo_arc(cr, mx, my - mr * 0.25f, 1.2f * ratio, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_arc(cr, mx, my + mr * 0.35f, 1.2f * ratio, 0, 2.0 * M_PI);
    cairo_fill(cr);

    // 5. Wooden Twig Arms
    cairo_set_source_rgb(cr, 0.42, 0.26, 0.15);
    cairo_set_line_width(cr, fmaxf(1.0f, 1.3f * ratio));
    // Left arm
    cairo_move_to(cr, mx - mr * 0.8f, my);
    cairo_line_to(cr, mx - mr * 1.8f, my - 5.5f * ratio);
    cairo_line_to(cr, mx - mr * 1.5f, my - 8.5f * ratio);
    cairo_stroke(cr);
    // Right arm
    cairo_move_to(cr, mx + mr * 0.8f, my);
    cairo_line_to(cr, mx + mr * 1.8f, my - 5.5f * ratio);
    cairo_line_to(cr, mx + mr * 1.5f, my - 8.5f * ratio);
    cairo_stroke(cr);

    // 6. Cozy Winter Scarf
    cairo_set_source_rgb(cr, sm->scarf_r, sm->scarf_g, sm->scarf_b);
    cairo_rectangle(cr, mx - mr * 0.85f, my - mr - 1.5f * ratio, mr * 1.7f, 3.8f * ratio);
    cairo_fill(cr);
    float tail_x = mx + (sm->dir > 0 ? -mr * 0.55f : mr * 0.55f);
    float tail_y = my - mr + 1.0f;
    cairo_move_to(cr, tail_x, tail_y);
    cairo_line_to(cr, tail_x + wind * 4.0f, tail_y + mr * 1.25f);
    cairo_set_line_width(cr, 2.8f * ratio);
    cairo_stroke(cr);

    // 7. Head Snowball
    cairo_pattern_t *grad_head = cairo_pattern_create_radial(hx - hr * 0.35, hy - hr * 0.35, hr * 0.1, hx, hy, hr);
    cairo_pattern_add_color_stop_rgba(grad_head, 0.0, 1.0, 1.0, 1.0, 0.98);
    cairo_pattern_add_color_stop_rgba(grad_head, 0.75, 0.92, 0.96, 1.0, 0.96);
    cairo_pattern_add_color_stop_rgba(grad_head, 1.0, 0.78, 0.86, 0.96, 0.92);
    cairo_set_source(cr, grad_head);
    cairo_arc(cr, hx, hy, hr, 0, 2.0 * M_PI);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 0.75, 0.85, 0.95, 0.55);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
    cairo_pattern_destroy(grad_head);

    // 8. Coal Eyes & Glints
    cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
    float eye1_x = hx + (sm->dir > 0 ? -0.8f : -2.2f) * ratio;
    float eye2_x = hx + (sm->dir > 0 ? 2.2f : 0.8f) * ratio;
    float eye_y = hy - 1.0f * ratio;
    cairo_arc(cr, eye1_x, eye_y, 1.1f * ratio, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_arc(cr, eye2_x, eye_y, 1.1f * ratio, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_arc(cr, eye1_x - 0.3f, eye_y - 0.3f, 0.4f * ratio, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_arc(cr, eye2_x - 0.3f, eye_y - 0.3f, 0.4f * ratio, 0, 2.0 * M_PI);
    cairo_fill(cr);

    // 9. Carrot Nose
    cairo_set_source_rgb(cr, 0.98, 0.46, 0.08);
    cairo_move_to(cr, hx + sm->dir * (hr * 0.35f), hy + 0.2f);
    cairo_line_to(cr, hx + sm->dir * (hr + 4.8f * ratio), hy + 1.0f * ratio);
    cairo_line_to(cr, hx + sm->dir * (hr * 0.35f), hy + 1.8f * ratio);
    cairo_close_path(cr);
    cairo_fill(cr);

    // 10. Smile (3 pebble dots)
    cairo_set_source_rgb(cr, 0.20, 0.20, 0.24);
    cairo_arc(cr, hx - 1.4f * ratio, hy + 2.5f * ratio, 0.6f * ratio, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_arc(cr, hx, hy + 2.9f * ratio, 0.6f * ratio, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_arc(cr, hx + 1.4f * ratio, hy + 2.5f * ratio, 0.6f * ratio, 0, 2.0 * M_PI);
    cairo_fill(cr);

    // 11. Cozy Beanie Hat
    cairo_set_source_rgb(cr, 0.96, 0.97, 0.99);
    cairo_rectangle(cr, hx - hr * 0.95f, hy - hr - 1.2f * ratio, hr * 1.9f, 2.4f * ratio);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, sm->scarf_r, sm->scarf_g, sm->scarf_b);
    cairo_arc(cr, hx, hy - hr - 0.8f * ratio, hr * 0.80f, M_PI, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_arc(cr, hx, hy - hr - hr * 0.80f - 1.2f * ratio, 2.2f * ratio, 0, 2.0 * M_PI);
    cairo_fill(cr);

    cairo_restore(cr);
}

static void draw_rolling_drag_preview(cairo_t *cr, WinterState *st, float bar_y) {
    if (!st->pointer_down || st->drag_snow_gathered < 4.0f) return;

    float g = st->drag_snow_gathered;
    float cur_x = st->drag_cur_x;
    float r1 = fminf(5.0f + g * 0.22f, 13.0f);
    float y1 = bar_y - r1 + 1.0f;

    cairo_save(cr);

    // Base rolling ball
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.95);
    cairo_arc(cr, cur_x, y1, r1, 0, 2.0 * M_PI);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 0.75, 0.85, 0.95, 0.60);
    cairo_set_line_width(cr, 1.2);
    cairo_stroke(cr);

    // Middle ball stacks if gathered > 10
    if (g > 10.0f) {
        float r2 = fminf(4.0f + (g - 10.0f) * 0.20f, 8.5f);
        float y2 = y1 - (r1 + r2 - 2.0f);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.95);
        cairo_arc(cr, cur_x, y2, r2, 0, 2.0 * M_PI);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 0.75, 0.85, 0.95, 0.60);
        cairo_stroke(cr);

        // Head stacks if gathered > 22
        if (g > 22.0f) {
            float r3 = fminf(3.0f + (g - 22.0f) * 0.16f, 5.5f);
            float y3 = y2 - (r2 + r3 - 2.0f);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.95);
            cairo_arc(cr, cur_x, y3, r3, 0, 2.0 * M_PI);
            cairo_fill_preserve(cr);
            cairo_set_source_rgba(cr, 0.75, 0.85, 0.95, 0.60);
            cairo_stroke(cr);
        }
    }

    cairo_restore(cr);
}

static void winter_render(SeasonInstance *inst, cairo_t *cr) {
    WinterState *st = (WinterState*)inst->priv;
    if (!st) return;

    // Clear transparent background
    cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_GRAY);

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
            float base_y = bar_y + 8.0f;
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

    // --- Pass 2.5: Snowmen standing on the Navigation Bar ---
    for (int s = 0; s < MAX_SNOWMEN; s++) {
        if (st->snowmen[s].active) {
            draw_snowman(cr, &st->snowmen[s], bar_y, g_config.wind);
        }
    }

    // --- Pass 2.6: Interactive rolling snowball preview while dragging ---
    draw_rolling_drag_preview(cr, st, bar_y);

    // --- Pass 3: Tractor Animation ---
    if (st->tractor_active) {
        draw_tractor_body(cr, st->tractor_x, st->tractor_y, st->tractor_dir, st->wheel_rot, st->beacon_phase);
    }

    // --- Pass 3.1: Exhaust Smoke Puffs (soft gradient puffs) ---
    for (int i = 0; i < MAX_SMOKE_PARTICLES; i++) {
        if (st->smoke[i].active) {
            SmokeParticle *sm = &st->smoke[i];
            double r = (double)sm->radius * 1.35;
            cairo_pattern_t *puff = cairo_pattern_create_radial((double)sm->x, (double)sm->y, r * 0.1, (double)sm->x, (double)sm->y, r);
            cairo_pattern_add_color_stop_rgba(puff, 0.0, 0.88, 0.90, 0.94, (double)sm->alpha * 0.9);
            cairo_pattern_add_color_stop_rgba(puff, 0.55, 0.80, 0.84, 0.90, (double)sm->alpha * 0.45);
            cairo_pattern_add_color_stop_rgba(puff, 1.0, 0.78, 0.82, 0.88, 0.0);
            cairo_set_source(cr, puff);
            cairo_arc(cr, (double)sm->x, (double)sm->y, r, 0, 2.0 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(puff);
        }
    }

    // --- Pass 3.2: Snow Spray Fountain Particles (Tractor plow, Mouse swipe-up flick, or Snowman poofs) ---
    for (int i = 0; i < MAX_SPRAY_PARTICLES; i++) {
        if (st->spray[i].active) {
            SprayParticle *sp = &st->spray[i];
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, (double)sp->alpha);
            cairo_arc(cr, (double)sp->x, (double)sp->y, (double)sp->radius, 0, 2.0 * M_PI);
            cairo_fill_preserve(cr);
            if (sp->radius > 3.2f && sp->alpha > 0.35f) {
                cairo_set_source_rgba(cr, 0.82, 0.92, 1.0, (double)sp->alpha * 0.75);
                cairo_set_line_width(cr, 0.8);
                cairo_stroke(cr);
            } else {
                cairo_new_path(cr);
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

static void winter_on_pointer_press(SeasonInstance *inst, float x, float y, guint button, double time) {
    WinterState *st = (WinterState*)inst->priv;
    if (!st || button != 1) return;

    st->pointer_down = true;
    st->drag_start_x = x;
    st->drag_start_y = y;
    st->drag_start_time = time;
    st->drag_cur_x = x;
    st->drag_cur_y = y;
    st->drag_last_x = x;
    st->drag_last_y = y;
    st->drag_last_time = time;
    st->drag_min_x = x;
    st->drag_max_x = x;
    st->drag_max_y = y;
    st->drag_vel_x = 0.0f;
    st->drag_vel_y = 0.0f;
    st->drag_snow_gathered = 0.0f;
}

static void winter_on_pointer_motion(SeasonInstance *inst, float x, float y, double time) {
    WinterState *st = (WinterState*)inst->priv;
    if (!st || !st->pointer_down) return;

    double dt = time - st->drag_last_time;
    if (dt > 0.0005) {
        st->drag_vel_x = (x - st->drag_last_x) / (float)dt;
        st->drag_vel_y = (y - st->drag_last_y) / (float)dt;
    }
    st->drag_last_x = st->drag_cur_x;
    st->drag_last_y = st->drag_cur_y;
    st->drag_last_time = time;
    st->drag_cur_x = x;
    st->drag_cur_y = y;

    if (x < st->drag_min_x) st->drag_min_x = x;
    if (x > st->drag_max_x) st->drag_max_x = x;
    if (y > st->drag_max_y) st->drag_max_y = y;

    // Scoop snow along path as cursor drags horizontally
    if (st->bar_snow && inst->width > 0) {
        int x0 = (int)fminf(st->drag_last_x, x);
        int x1 = (int)fmaxf(st->drag_last_x, x);
        if (x0 < 0) x0 = 0;
        if (x1 >= inst->width) x1 = inst->width - 1;

        for (int cx = x0; cx <= x1; cx++) {
            if (st->bar_snow[cx] > 0.2f) {
                float scoop = fminf(st->bar_snow[cx], 0.75f);
                st->bar_snow[cx] -= scoop;
                st->drag_snow_gathered += scoop;
            }
        }
    }
}

static void winter_on_pointer_release(SeasonInstance *inst, float x, float y, guint button, double time, const AppConfig *cfg) {
    WinterState *st = (WinterState*)inst->priv;
    if (!st || !st->pointer_down || button != 1) return;
    st->pointer_down = false;

    float dx = x - st->drag_start_x;
    float dy = y - st->drag_start_y;
    float bar_y = inst->bar_y;

    // Upward flick detection:
    // Either fast upward velocity (vel_y < -160 px/s) OR ended noticeably higher than start (dy < -16px)
    // OR jerked up from lowest point reached (drag_max_y - y > 18px)
    bool is_flick_up = (dy <= -16.0f) || (st->drag_vel_y < -160.0f) || (st->drag_max_y - y > 18.0f);

    if (is_flick_up) {
        // Action A: Upward Snow Splash / Fountain!
        float min_x = st->drag_min_x - 18.0f;
        float max_x = st->drag_max_x + 18.0f;
        if (min_x < 0.0f) min_x = 0.0f;
        if (max_x > (float)inst->width) max_x = (float)inst->width;

        // Clear remaining snow in launched region
        int ix0 = (int)min_x;
        int ix1 = (int)max_x;
        for (int cx = ix0; cx <= ix1; cx++) {
            if (cx >= 0 && cx < inst->width) {
                st->drag_snow_gathered += st->bar_snow[cx] * 0.5f;
                st->bar_snow[cx] = fmaxf(0.0f, st->bar_snow[cx] - 16.0f);
            }
        }

        int n_particles = 35 + (int)(st->drag_snow_gathered * 0.7f);
        if (n_particles > 100) n_particles = 100;

        if (cfg->fountain_height == 0) {
            st->drag_snow_gathered = 0.0f;
            return;
        }

        // Speed multiplier based on cfg->fountain_height
        float height_mult = 0.95f;
        switch (cfg->fountain_height) {
            case 1: height_mult = 0.65f; break; // ~150px
            case 2: height_mult = 0.95f; break; // ~260px (Default)
            case 3: height_mult = 1.30f; break; // ~420px
            case 4: height_mult = 1.65f; break; // ~600px
            default: height_mult = 0.95f; break;
        }

        float flick_power = fminf(fabsf(st->drag_vel_y) * 0.015f, 5.0f);

        for (int i = 0; i < n_particles; i++) {
            float ang = (float)(M_PI * sswi_randf(0.26, 0.74));
            float spd = (sswi_randf(14.0f, 22.0f) + flick_power) * height_mult;
            float px = sswi_randf(min_x, max_x);
            float py = bar_y - sswi_randf(2.0f, 12.0f);
            float vx = cosf(ang) * spd + (dx * 0.03f) + (cfg->wind * 2.0f);
            float vy = -sinf(ang) * spd;
            float r = sswi_randf(2.2f, 4.8f);
            float life = sswi_randf(1.4f, 2.4f);
            float alpha = sswi_randf(0.85f, 1.0f);
            emit_custom_spray(st, px, py, vx, vy, r, life, alpha);
        }
        st->drag_snow_gathered = 0.0f;
        SSWI_LOG("Snow flicked UP! Launched %d particles across x=[%.0f, %.0f] (level %d)",
                 n_particles, min_x, max_x, cfg->fountain_height);
    } else {
        // Action B: Horizontal drag without upward flick -> Assemble Snowman!
        // Require actual gathered snow from the panel (at least 8.0 units!)
        if (st->drag_snow_gathered >= 8.0f) {
            // Find slot (empty or oldest)
            int best_slot = -1;
            float min_ratio = 2.0f;
            for (int s = 0; s < MAX_SNOWMEN; s++) {
                if (!st->snowmen[s].active) {
                    best_slot = s;
                    break;
                }
                if (st->snowmen[s].melt_ratio < min_ratio) {
                    min_ratio = st->snowmen[s].melt_ratio;
                    best_slot = s;
                }
            }

            if (best_slot >= 0) {
                Snowman *sm = &st->snowmen[best_slot];
                sm->active = true;
                sm->x = x;
                sm->y = bar_y;
                sm->dir = (dx >= 0) ? 1 : -1;

                // Scale directly based on how much snow was scooped up
                float size_factor = 0.75f + fminf(st->drag_snow_gathered / 35.0f, 0.55f);
                sm->base_r = 13.0f * size_factor;
                sm->mid_r = 8.5f * size_factor;
                sm->head_r = 5.5f * size_factor;

                // Clear the snow on the panel where the snowman sits (snowman replaces that snow!)
                int clear_r = (int)(sm->base_r + 2.0f);
                for (int cx = (int)x - clear_r; cx <= (int)x + clear_r; cx++) {
                    if (cx >= 0 && cx < inst->width) {
                        st->bar_snow[cx] = 0.0f;
                    }
                }

                sm->wobble = 0.40f * (float)sm->dir;
                sm->wobble_vel = 15.0f;
                sm->life = 0.0f;
                sm->max_life = 180.0f; // Stays for 3 minutes!
                sm->melt_ratio = 1.0f;

                static const float colors[][3] = {
                    {0.92f, 0.20f, 0.20f}, // festive red
                    {0.18f, 0.75f, 0.55f}, // emerald teal
                    {0.20f, 0.50f, 0.95f}, // royal blue
                    {0.95f, 0.65f, 0.12f}, // golden orange
                    {0.72f, 0.25f, 0.82f}  // violet purple
                };
                int c_idx = rand() % 5;
                sm->scarf_r = colors[c_idx][0];
                sm->scarf_g = colors[c_idx][1];
                sm->scarf_b = colors[c_idx][2];

                // Spawn little celebratory snow poofs around the snowman's base
                for (int k = 0; k < 6; k++) {
                    emit_custom_spray(st,
                        sm->x + sswi_randf(-sm->base_r, sm->base_r),
                        bar_y - 2.0f,
                        sswi_randf(-2.5f, 2.5f),
                        -sswi_randf(3.0f, 7.0f),
                        sswi_randf(2.0f, 3.5f),
                        0.7f, 0.85f);
                }

                SSWI_LOG("Built snowman at x=%.0f from gathered bar snow (size=%.2f, gathered=%.1f)",
                         sm->x, size_factor, st->drag_snow_gathered);
            }
            st->drag_snow_gathered = 0.0f;
        } else {
            // Dragged on bare ground / insufficient snow: restore any tiny snow and do not spawn
            if (st->drag_snow_gathered > 0.0f && (int)x >= 0 && (int)x < inst->width) {
                st->bar_snow[(int)x] += st->drag_snow_gathered;
            }
            st->drag_snow_gathered = 0.0f;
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
        }
        for (int s = 0; s < MAX_SNOWMEN; s++) {
            st->snowmen[s].active = false;
        }
        SSWI_LOG("Snow cleared from navigation bar and snowmen removed.");
    } else if (strcmp(action, "snowman") == 0) {
        for (int s = 0; s < MAX_SNOWMEN; s++) {
            if (!st->snowmen[s].active) {
                Snowman *sm = &st->snowmen[s];
                sm->active = true;
                sm->x = inst->width * 0.5f;
                sm->y = inst->bar_y;
                sm->dir = 1;
                sm->base_r = 13.0f;
                sm->mid_r = 8.5f;
                sm->head_r = 5.5f;
                sm->wobble = 0.40f;
                sm->wobble_vel = 15.0f;
                sm->life = 0.0f;
                sm->max_life = 180.0f;
                sm->melt_ratio = 1.0f;
                sm->scarf_r = 0.92f; sm->scarf_g = 0.20f; sm->scarf_b = 0.20f;
                int clear_r = (int)(sm->base_r + 2.0f);
                for (int cx = (int)sm->x - clear_r; cx <= (int)sm->x + clear_r; cx++) {
                    if (cx >= 0 && cx < inst->width) st->bar_snow[cx] = 0.0f;
                }
                SSWI_LOG("Manual snowman spawned at center x=%.0f", sm->x);
                break;
            }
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
    .destroy = winter_destroy,
    .on_pointer_press = winter_on_pointer_press,
    .on_pointer_release = winter_on_pointer_release,
    .on_pointer_motion = winter_on_pointer_motion
};
