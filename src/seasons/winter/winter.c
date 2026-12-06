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
            st->spray[i].max_life = sswi_randf(2.2f, 3.4f);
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

static cairo_surface_t* create_tractor_body_sprite(void);
static cairo_surface_t* create_tractor_wheel_sprite(double outer_r, double rim_r, double hub_r, int lugs);
static cairo_surface_t* create_firework_rocket_sprite(void);
static cairo_surface_t* create_fw_spark_sprite(int color_idx);
static void spawn_snowman_at(WinterState *st, int width, float bar_y, float x, int dir, float size_factor);

static float find_clear_bar_x(const WinterState *st, int width, float default_x, float margin,
                              float min_fw_dist, float min_tree_dist, float min_sm_dist) {
    if (width <= (int)(margin * 2.2f)) return default_x;
    float best_x = default_x;
    for (int attempt = 0; attempt < 28; attempt++) {
        float cand = sswi_randf(margin, (float)width - margin);
        bool clear = true;
        for (int f = 0; f < MAX_FIREWORKS && clear; f++) {
            if (st->fireworks[f].active && fabsf(cand - st->fireworks[f].x) < min_fw_dist) clear = false;
        }
        for (int t = 0; t < MAX_TREES && clear; t++) {
            if (st->trees[t].active && fabsf(cand - st->trees[t].x) < min_tree_dist) clear = false;
        }
        for (int s = 0; s < MAX_SNOWMEN && clear; s++) {
            if (st->snowmen[s].active && fabsf(cand - st->snowmen[s].x) < min_sm_dist) clear = false;
        }
        best_x = cand;
        if (clear) break;
    }
    return best_x;
}

static void ignite_firework(FireworkRocket *fw, float bar_y, int firework_height_level) {
    fw->phase = FW_IGNITING;
    fw->ignite_timer = 0.16f;
    fw->burst_color_idx = rand() % 5; // 0:Gold, 1:Green, 2:Red, 3:Blue, 4:Pink

    float rise_px = 380.0f;
    switch (firework_height_level) {
        case 1: rise_px = 220.0f; break;
        case 2: rise_px = 380.0f; break;
        case 3: rise_px = 540.0f; break;
        case 4: rise_px = 720.0f; break;
        default: rise_px = 380.0f; break;
    }
    fw->target_explode_y = fmaxf(68.0f, bar_y - rise_px + sswi_randf(-16.0f, 16.0f));
}

static FireworkRocket* spawn_firework_on_bar(WinterState *st, int width, float bar_y) {
    int slot = -1;
    for (int f = 0; f < MAX_FIREWORKS; f++) {
        if (!st->fireworks[f].active) {
            slot = f;
            break;
        }
    }
    if (slot < 0) {
        slot = st->firework_head;
        st->firework_head = (st->firework_head + 1) % MAX_FIREWORKS;
    }

    float fx = find_clear_bar_x(st, width, width * 0.65f, 80.0f, 44.0f, 55.0f, 44.0f);
    FireworkRocket *fw = &st->fireworks[slot];
    fw->active = true;
    fw->phase = FW_IDLE;
    fw->x = fx;
    fw->y = bar_y;
    fw->vx = 0.0f;
    fw->vy = 0.0f;
    fw->angle = 0.0f;
    fw->wobble = sswi_randf(-0.14f, 0.14f);
    fw->wobble_vel = 4.5f;
    fw->grow_progress = 0.0f;
    fw->fuse_phase = sswi_randf(0.0f, 6.28f);
    fw->idle_timer = 0.0f;
    fw->ignite_timer = 0.0f;
    fw->trail_timer = 0.0f;
    fw->target_explode_y = fmaxf(68.0f, bar_y - 380.0f);
    fw->burst_color_idx = rand() % 5;

    for (int k = 0; k < 8; k++) {
        emit_custom_spray(st,
            fw->x + sswi_randf(-10.0f, 10.0f),
            bar_y - sswi_randf(2.0f, 14.0f),
            sswi_randf(-2.5f, 2.5f),
            -sswi_randf(2.5f, 6.0f),
            sswi_randf(1.5f, 2.8f),
            0.65f, 0.88f);
    }
    return fw;
}

static const float FW_PALETTE_RGB[6][3] = {
    {1.00f, 0.86f, 0.24f}, // 0: Gold
    {0.22f, 0.96f, 0.40f}, // 1: Green
    {1.00f, 0.22f, 0.22f}, // 2: Red
    {0.24f, 0.68f, 1.00f}, // 3: Blue
    {1.00f, 0.34f, 0.78f}, // 4: Pink
    {1.00f, 0.72f, 0.22f}  // 5: Rocket exhaust flame
};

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
    st->max_snow_height = (g_config.snow_max_height >= 6.0f) ? g_config.snow_max_height : 26.0f;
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

    // Pre-render detailed tractor body & wheels so tractor animation causes zero FPS drop
    st->tractor_body_sprite = create_tractor_body_sprite();
    st->tractor_wheel_rear  = create_tractor_wheel_sprite(15.0, 8.4, 3.1, 14);
    st->tractor_wheel_front = create_tractor_wheel_sprite(10.0, 5.4, 2.2, 10);

    // Pre-render soft radial exhaust smoke puff (32x32)
    st->smoke_sprite = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 32, 32);
    {
        cairo_t *scr = cairo_create(st->smoke_sprite);
        cairo_pattern_t *puff = cairo_pattern_create_radial(16.0, 16.0, 1.6, 16.0, 16.0, 15.0);
        cairo_pattern_add_color_stop_rgba(puff, 0.0, 0.88, 0.90, 0.94, 0.90);
        cairo_pattern_add_color_stop_rgba(puff, 0.55, 0.80, 0.84, 0.90, 0.45);
        cairo_pattern_add_color_stop_rgba(puff, 1.0, 0.78, 0.82, 0.88, 0.0);
        cairo_set_source(scr, puff);
        cairo_arc(scr, 16.0, 16.0, 15.0, 0, 2.0 * M_PI);
        cairo_fill(scr);
        cairo_pattern_destroy(puff);
        cairo_destroy(scr);
    }

    // Pre-render 4 spray particle sizes with crisp rim on larger snow clumps (12x12)
    static const double spray_radii[4] = { 2.0, 2.8, 3.6, 4.4 };
    for (int k = 0; k < 4; k++) {
        st->spray_sprites[k] = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 12, 12);
        cairo_t *scr = cairo_create(st->spray_sprites[k]);
        cairo_set_antialias(scr, CAIRO_ANTIALIAS_GRAY);
        double r = spray_radii[k];
        cairo_set_source_rgba(scr, 1.0, 1.0, 1.0, 1.0);
        cairo_arc(scr, 6.0, 6.0, r, 0, 2.0 * M_PI);
        if (r > 3.2) {
            cairo_fill_preserve(scr);
            cairo_set_source_rgba(scr, 0.82, 0.92, 1.0, 0.75);
            cairo_set_line_width(scr, 0.8);
            cairo_stroke(scr);
        } else {
            cairo_fill(scr);
        }
        cairo_destroy(scr);
    }

    // Pre-render detailed red-and-white New Year firework rocket & spark sprites
    st->firework_rocket_sprite = create_firework_rocket_sprite();
    for (int c = 0; c < 6; c++) {
        st->fw_spark_sprites[c] = create_fw_spark_sprite(c);
    }

    for (int i = 0; i < MAX_FLAKES; i++) {
        init_snowflake(&st->flakes[i], width, height, true);
    }

    st->auto_firework_timer = sswi_randf(18.0f, 38.0f);
    st->auto_snowman_timer = sswi_randf(15.0f, 35.0f);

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
    st->max_snow_height = (cfg->snow_max_height >= 6.0f) ? cfg->snow_max_height : 26.0f;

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

            // Gentle slow melting (plus smooth settle down if snow_max_height was lowered at runtime)
            float melt = cfg->snow_melt_rate * 0.06f;
            float settle_excess = 24.0f * 0.06f;
            for (int x = 0; x < width; x++) {
                if (st->bar_snow[x] > st->max_snow_height) {
                    st->bar_snow[x] -= settle_excess;
                    if (st->bar_snow[x] < st->max_snow_height) st->bar_snow[x] = st->max_snow_height;
                } else if (st->bar_snow[x] > 0.0f) {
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

    // 4. Update Snow Spray Particles (pass through panel and fall cleanly off bottom edge)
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
            p->vy += 45.0f * (float)dt; // Natural snappy gravity pulling spray down
            p->vx += cfg->wind * 2.5f * (float)dt; // Wind drag

            if (p->y > (float)height + 16.0f || p->x < -60.0f || p->x > (float)width + 60.0f) {
                p->active = false;
                continue;
            }

            float life_frac = p->life / p->max_life;
            p->alpha = fminf(1.0f, life_frac * 2.0f);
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

    // 6. Update Snowmen (assembly animation, wobble physics & slow gentle melt)
    for (int s = 0; s < MAX_SNOWMEN; s++) {
        if (st->snowmen[s].active) {
            Snowman *sm = &st->snowmen[s];
            sm->y = bar_y;
            if (sm->build_progress < 1.0f) {
                sm->build_progress += (float)dt * 1.18f;
                if (sm->build_progress > 1.0f) sm->build_progress = 1.0f;
            }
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

    // 7. Update Decorated Christmas Trees (grow pop-in & gentle cursor sway)
    for (int t = 0; t < MAX_TREES; t++) {
        if (st->trees[t].active) {
            ChristmasTree *tr = &st->trees[t];
            tr->y = bar_y;
            if (tr->grow_progress < 1.0f) {
                tr->grow_progress += (float)dt * 1.45f;
                if (tr->grow_progress > 1.0f) tr->grow_progress = 1.0f;
            }
            if (fabsf(tr->wobble) > 0.001f || fabsf(tr->wobble_vel) > 0.01f) {
                float spring_k = 36.0f;
                float damping = 6.2f;
                float acc = -spring_k * tr->wobble - damping * tr->wobble_vel;
                tr->wobble_vel += acc * (float)dt;
                tr->wobble += tr->wobble_vel * (float)dt;
            }
        }
    }

    // 8. Update New Year Firework Rockets (idle, ignition, supersonic climb, and burst)
    for (int i = 0; i < MAX_FIREWORKS; i++) {
        FireworkRocket *fw = &st->fireworks[i];
        if (!fw->active) continue;

        if (fw->phase == FW_IDLE) {
            fw->y = bar_y;
            if (fw->grow_progress < 1.0f) {
                fw->grow_progress += (float)dt * 2.2f;
                if (fw->grow_progress > 1.0f) fw->grow_progress = 1.0f;
            }
            if (cfg->auto_fireworks) {
                fw->idle_timer += (float)dt;
                fw->fuse_phase += (float)dt * (fw->idle_timer >= 11.0f ? 20.0f : 7.5f);
                if (fw->idle_timer >= 15.0f) {
                    ignite_firework(fw, bar_y, cfg->firework_height);
                    SSWI_LOG("Firework auto-ignited after 15s at x=%.0f!", fw->x);
                    continue;
                }
            } else {
                fw->fuse_phase += (float)dt * 7.5f;
            }
            if (fabsf(fw->wobble) > 0.001f || fabsf(fw->wobble_vel) > 0.01f) {
                float acc = -42.0f * fw->wobble - 6.8f * fw->wobble_vel;
                fw->wobble_vel += acc * (float)dt;
                fw->wobble += fw->wobble_vel * (float)dt;
            }
        } else if (fw->phase == FW_IGNITING) {
            fw->y = bar_y;
            fw->ignite_timer -= (float)dt;
            fw->fuse_phase += (float)dt * 28.0f;
            fw->wobble = sinf(fw->fuse_phase * 2.4f) * 0.07f;

            // Emit sizzling fuse sparks at nozzle base
            if (sswi_randf(0.0f, 1.0f) < 0.75f) {
                int sidx = st->fw_spark_head;
                st->fw_spark_head = (st->fw_spark_head + 1) % MAX_FIREWORK_SPARKS;
                FireworkSpark *sp = &st->fw_sparks[sidx];
                sp->active = true;
                sp->x = fw->x + sswi_randf(-3.0f, 3.0f);
                sp->y = bar_y - 12.0f;
                sp->prev_x = sp->x; sp->prev_y = sp->y;
                sp->tail_x = sp->x; sp->tail_y = sp->y;
                sp->vx = sswi_randf(-65.0f, 65.0f);
                sp->vy = -sswi_randf(20.0f, 75.0f);
                sp->gravity = 240.0f;
                sp->drag = 2.0f;
                sp->size = sswi_randf(0.65f, 1.15f);
                sp->max_life = sswi_randf(0.18f, 0.34f);
                sp->life = sp->max_life;
                sp->alpha = 1.0f;
                sp->color_idx = 5;
                sp->glitter = true;
                sp->glitter_phase = sswi_randf(0.0f, 6.28f);
            }

            if (fw->ignite_timer <= 0.0f) {
                fw->phase = FW_FLYING;
                fw->vy = -270.0f;
                fw->vx = sswi_randf(-20.0f, 20.0f) + cfg->wind * 12.0f;
                fw->trail_timer = 0.0f;
                fw->wobble = 0.0f;
                fw->wobble_vel = 0.0f;
                for (int k = 0; k < 14; k++) {
                    int sidx = st->fw_spark_head;
                    st->fw_spark_head = (st->fw_spark_head + 1) % MAX_FIREWORK_SPARKS;
                    FireworkSpark *sp = &st->fw_sparks[sidx];
                    sp->active = true;
                    sp->x = fw->x + sswi_randf(-4.0f, 4.0f);
                    sp->y = bar_y - 8.0f;
                    sp->prev_x = sp->x; sp->prev_y = sp->y;
                    sp->tail_x = sp->x; sp->tail_y = sp->y;
                    float ang = (float)(M_PI * sswi_randf(0.15, 0.85));
                    float pwr = sswi_randf(60.0f, 160.0f);
                    sp->vx = cosf(ang) * pwr * (k % 2 == 0 ? 1.0f : -1.0f);
                    sp->vy = -sinf(ang) * pwr * 0.55f;
                    sp->gravity = 280.0f;
                    sp->drag = 2.5f;
                    sp->size = sswi_randf(0.8f, 1.4f);
                    sp->max_life = sswi_randf(0.28f, 0.52f);
                    sp->life = sp->max_life;
                    sp->alpha = 1.0f;
                    sp->color_idx = 5;
                    sp->glitter = false;
                    sp->glitter_phase = 0.0f;
                }
            }
        } else if (fw->phase == FW_FLYING) {
            fw->vy -= 980.0f * (float)dt;
            if (fw->vy < -880.0f) fw->vy = -880.0f;
            fw->vx += (sinf(st->elapsed_time * 11.0f + (float)i * 1.9f) * 35.0f + cfg->wind * 12.0f) * (float)dt;

            fw->x += fw->vx * (float)dt;
            fw->y += fw->vy * (float)dt;
            fw->angle = atan2f(fw->vx, -fw->vy) * 0.65f;

            // Exhaust jet sparks and puff of smoke behind climbing rocket
            fw->trail_timer += (float)dt;
            while (fw->trail_timer >= 0.010f) {
                fw->trail_timer -= 0.010f;
                float noz_x = fw->x - sinf(fw->angle) * 14.0f;
                float noz_y = fw->y - 14.0f + cosf(fw->angle) * 2.0f;
                for (int t = 0; t < 2; t++) {
                    int sidx = st->fw_spark_head;
                    st->fw_spark_head = (st->fw_spark_head + 1) % MAX_FIREWORK_SPARKS;
                    FireworkSpark *sp = &st->fw_sparks[sidx];
                    sp->active = true;
                    sp->x = noz_x + sswi_randf(-2.5f, 2.5f);
                    sp->y = noz_y + sswi_randf(-2.0f, 3.0f);
                    sp->prev_x = sp->x; sp->prev_y = sp->y;
                    sp->tail_x = sp->x; sp->tail_y = sp->y;
                    sp->vx = fw->vx * 0.15f + sswi_randf(-32.0f, 32.0f);
                    sp->vy = sswi_randf(80.0f, 175.0f);
                    sp->gravity = 220.0f;
                    sp->drag = 2.4f;
                    sp->size = sswi_randf(0.70f, 1.30f);
                    sp->max_life = sswi_randf(0.22f, 0.42f);
                    sp->life = sp->max_life;
                    sp->alpha = 0.96f;
                    sp->color_idx = 5;
                    sp->glitter = (t == 1);
                    sp->glitter_phase = sswi_randf(0.0f, 6.28f);
                }
                if (sswi_randf(0.0f, 1.0f) < 0.25f) {
                    emit_smoke_particle(st, noz_x, noz_y + 4.0f);
                }
            }

            // Detonate at configured altitude!
            if (fw->y <= fw->target_explode_y || fw->y < 45.0f) {
                float ex = fw->x;
                float ey = fw->y - 24.0f;
                if (ey < 35.0f) ey = 35.0f;
                int col = fw->burst_color_idx;
                if (col < 0 || col > 4) col = rand() % 5;

                // Flash burst halo
                int bidx = st->fw_burst_head;
                st->fw_burst_head = (st->fw_burst_head + 1) % MAX_FIREWORK_BURSTS;
                FireworkBurst *fb = &st->fw_bursts[bidx];
                fb->active = true;
                fb->x = ex;
                fb->y = ey;
                fb->max_radius = sswi_randf(95.0f, 128.0f);
                fb->max_life = 0.45f;
                fb->life = fb->max_life;
                fb->color_idx = col;

                // Outer chrysanthemum sphere (~72 bright trailing streamers)
                for (int s = 0; s < 72; s++) {
                    int sidx = st->fw_spark_head;
                    st->fw_spark_head = (st->fw_spark_head + 1) % MAX_FIREWORK_SPARKS;
                    FireworkSpark *sp = &st->fw_sparks[sidx];
                    float ang = ((float)s / 72.0f) * (float)(2.0 * M_PI) + sswi_randf(-0.035f, 0.035f);
                    float shell_r = sswi_randf(0.84f, 1.08f);
                    float spd = 300.0f * shell_r;

                    sp->active = true;
                    sp->x = ex;
                    sp->y = ey;
                    sp->prev_x = ex; sp->prev_y = ey;
                    sp->tail_x = ex; sp->tail_y = ey;
                    sp->vx = cosf(ang) * spd + cfg->wind * 14.0f;
                    sp->vy = sinf(ang) * spd * 0.92f - 22.0f;
                    sp->gravity = 110.0f;
                    sp->drag = 2.05f;
                    sp->size = sswi_randf(1.10f, 1.65f);
                    sp->max_life = sswi_randf(1.25f, 1.85f);
                    sp->life = sp->max_life;
                    sp->alpha = 1.0f;
                    sp->color_idx = col;
                    sp->glitter = true;
                    sp->glitter_phase = sswi_randf(0.0f, 6.28f);
                }

                // Inner radiant crown & twinkling stars (~32 sparks)
                for (int s = 0; s < 32; s++) {
                    int sidx = st->fw_spark_head;
                    st->fw_spark_head = (st->fw_spark_head + 1) % MAX_FIREWORK_SPARKS;
                    FireworkSpark *sp = &st->fw_sparks[sidx];
                    float ang = sswi_randf(0.0f, (float)(2.0 * M_PI));
                    float spd = sswi_randf(85.0f, 195.0f);

                    sp->active = true;
                    sp->x = ex;
                    sp->y = ey;
                    sp->prev_x = ex; sp->prev_y = ey;
                    sp->tail_x = ex; sp->tail_y = ey;
                    sp->vx = cosf(ang) * spd;
                    sp->vy = sinf(ang) * spd - 12.0f;
                    sp->gravity = 92.0f;
                    sp->drag = 2.35f;
                    sp->size = sswi_randf(0.90f, 1.35f);
                    sp->max_life = sswi_randf(1.00f, 1.55f);
                    sp->life = sp->max_life;
                    sp->alpha = 1.0f;
                    sp->color_idx = (s % 5 == 0) ? 0 : col; // Subtle gold accents inside burst
                    sp->glitter = true;
                    sp->glitter_phase = sswi_randf(0.0f, 6.28f);
                }

                fw->active = false;
                SSWI_LOG("New Year firework exploded at (%.0f, %.0f) with color #%d!", ex, ey, col);
            }
        }
    }

    // 9. Update Firework Flash Bursts & Sparks
    for (int i = 0; i < MAX_FIREWORK_BURSTS; i++) {
        FireworkBurst *fb = &st->fw_bursts[i];
        if (!fb->active) continue;
        fb->life -= (float)dt;
        if (fb->life <= 0.0f) fb->active = false;
    }

    float fw_fdt = (float)dt;
    for (int i = 0; i < MAX_FIREWORK_SPARKS; i++) {
        FireworkSpark *sp = &st->fw_sparks[i];
        if (!sp->active) continue;

        sp->life -= fw_fdt;
        if (sp->life <= 0.0f) {
            sp->active = false;
            continue;
        }

        sp->prev_x = sp->x;
        sp->prev_y = sp->y;

        float drag_k = expf(-sp->drag * fw_fdt);
        sp->vx = sp->vx * drag_k + cfg->wind * 18.0f * fw_fdt;
        sp->vy = sp->vy * drag_k + sp->gravity * fw_fdt;
        sp->x += sp->vx * fw_fdt;
        sp->y += sp->vy * fw_fdt;

        sp->tail_x = sp->x - sp->vx * 0.052f;
        sp->tail_y = sp->y - sp->vy * 0.052f;

        float frac = sp->life / sp->max_life;
        float base_a = (frac > 0.35f) ? 1.0f : (frac / 0.35f);
        if (sp->glitter && frac < 0.50f) {
            sp->glitter_phase += fw_fdt * 34.0f;
            base_a *= (0.45f + 0.55f * (0.5f + 0.5f * sinf(sp->glitter_phase)));
        }
        sp->alpha = base_a;
    }

    // 10. Periodic random auto-spawn for New Year fireworks (3-4 spawned sequentially) & snowmen (max 4)
    if (!inst->is_fullscreen && width > 220) {
        if (cfg->auto_fireworks) {
            int waiting_fw = 0;
            for (int i = 0; i < MAX_FIREWORKS; i++) {
                if (st->fireworks[i].active && st->fireworks[i].phase != FW_FLYING) waiting_fw++;
            }
            const int max_waiting = 6;

            if (st->auto_fw_batch_rem > 0) {
                st->auto_fw_step_timer -= (float)dt;
                if (st->auto_fw_step_timer <= 0.0f) {
                    if (waiting_fw < max_waiting) {
                        FireworkRocket *fw = spawn_firework_on_bar(st, width, bar_y);
                        st->auto_fw_batch_rem--;
                        st->auto_fw_step_timer = (st->auto_fw_batch_rem > 0) ? sswi_randf(0.9f, 2.4f) : 0.0f;
                        SSWI_LOG("Auto-spawned firework at x=%.0f (%d left in salvo)", fw->x, st->auto_fw_batch_rem);
                    } else {
                        st->auto_fw_batch_rem = 0;
                    }
                }
            } else {
                st->auto_firework_timer -= (float)dt;
                if (st->auto_firework_timer <= 0.0f) {
                    st->auto_firework_timer = sswi_randf(45.0f, 75.0f);
                    if (waiting_fw < max_waiting) {
                        int batch = 3 + (rand() % 2); // 3-4 fireworks appearing gradually one by one
                        int can_spawn = max_waiting - waiting_fw;
                        if (batch > can_spawn) batch = can_spawn;
                        FireworkRocket *fw = spawn_firework_on_bar(st, width, bar_y);
                        st->auto_fw_batch_rem = batch - 1;
                        st->auto_fw_step_timer = (st->auto_fw_batch_rem > 0) ? sswi_randf(0.9f, 2.4f) : 0.0f;
                        SSWI_LOG("Started gradual salvo of %d fireworks (first at x=%.0f, next batch in %.0fs)",
                                 batch, fw->x, st->auto_firework_timer);
                    }
                }
            }
        } else {
            st->auto_fw_batch_rem = 0;
        }

        if (cfg->auto_snowmen) {
            st->auto_snowman_timer -= (float)dt;
            if (st->auto_snowman_timer <= 0.0f) {
                st->auto_snowman_timer = sswi_randf(40.0f, 75.0f);
                int active_sm = 0;
                for (int s = 0; s < MAX_SNOWMEN; s++) {
                    if (st->snowmen[s].active) active_sm++;
                }
                if (active_sm < 4) {
                    float sx = find_clear_bar_x(st, width, width * 0.45f, 75.0f, 48.0f, 70.0f, 65.0f);
                    int dir = (rand() % 2) ? 1 : -1;
                    float sz = sswi_randf(0.88f, 1.12f);
                    spawn_snowman_at(st, width, bar_y, sx, dir, sz);
                    SSWI_LOG("Auto-spawned snowman #%d/4 at x=%.0f (next in %.0fs)",
                             active_sm + 1, sx, st->auto_snowman_timer);
                }
            }
        }
    }
}

static cairo_surface_t* create_tractor_wheel_sprite(double outer_r, double rim_r, double hub_r, int lugs) {
    int dim = (outer_r > 12.0) ? 34 : 24;
    double cx = dim * 0.5;
    double cy = dim * 0.5;
    double tire_r = outer_r - 1.5;

    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, dim, dim);
    cairo_t *cr = cairo_create(surf);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_GRAY);

    // Rotating heavy-duty angled rubber tread lugs
    cairo_set_source_rgb(cr, 0.09, 0.10, 0.12);
    for (int i = 0; i < lugs; i++) {
        double ang = (double)i * (2.0 * M_PI / (double)lugs);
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

    // Structural ribs / spokes
    cairo_set_source_rgba(cr, 0.38, 0.28, 0.06, 0.75);
    cairo_set_line_width(cr, 1.4);
    for (int i = 0; i < 4; i++) {
        double ang = (double)i * (M_PI / 2.0);
        cairo_move_to(cr, cx + cos(ang) * hub_r, cy + sin(ang) * hub_r);
        cairo_line_to(cr, cx + cos(ang) * (rim_r * 0.88), cy + sin(ang) * (rim_r * 0.88));
        cairo_stroke(cr);
    }

    // Lug bolts around hub
    double bolt_ring = hub_r + (rim_r - hub_r) * 0.45;
    cairo_set_source_rgb(cr, 0.22, 0.22, 0.24);
    for (int i = 0; i < 6; i++) {
        double ang = (double)i * (M_PI / 3.0);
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

    cairo_destroy(cr);
    return surf;
}

static cairo_surface_t* create_tractor_body_sprite(void) {
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 176, 72);
    cairo_t *cr = cairo_create(surf);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_GRAY);
    cairo_translate(cr, 0.0, 12.0);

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

    // 1. Volumetric forward headlight cone illuminating snow ahead
    cairo_pattern_t *beam_grad = cairo_pattern_create_linear(76.0, 23.0, 168.0, 44.0);
    cairo_pattern_add_color_stop_rgba(beam_grad, 0.0, 1.0, 0.96, 0.72, 0.34);
    cairo_pattern_add_color_stop_rgba(beam_grad, 0.45, 1.0, 0.95, 0.65, 0.12);
    cairo_pattern_add_color_stop_rgba(beam_grad, 1.0, 1.0, 0.95, 0.65, 0.0);
    cairo_set_source(cr, beam_grad);
    cairo_move_to(cr, 76.0, 22.0);
    cairo_line_to(cr, 168.0, 14.0);
    cairo_line_to(cr, 168.0, 52.0);
    cairo_line_to(cr, 76.0, 25.5);
    cairo_close_path(cr);
    cairo_fill(cr);
    cairo_pattern_destroy(beam_grad);

    // 2. Heavy cast-iron chassis frame, rear tow bracket, fuel tank & boarding steps
    cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
    cairo_rectangle(cr, 13.0, 30.0, 65.0, 9.0);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.22, 0.24, 0.28);
    cairo_rectangle(cr, 39.0, 35.0, 14.0, 10.0);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.68, 0.72, 0.78);
    cairo_rectangle(cr, 40.5, 38.0, 11.0, 1.4);
    cairo_rectangle(cr, 40.5, 42.0, 11.0, 1.4);
    cairo_fill(cr);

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

    cairo_set_line_width(cr, 2.4);
    cairo_move_to(cr, 75.0, 32.0);
    cairo_line_to(cr, 91.0, 35.0);
    cairo_stroke(cr);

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

    // 4. Chrome vertical exhaust stack with perforated heat shield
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

    cairo_set_source_rgb(cr, 0.20, 0.22, 0.25);
    cairo_rectangle(cr, 49.4, 11.5, 4.0, 7.0);
    cairo_fill(cr);
    cairo_set_source_rgba(cr, 0.72, 0.76, 0.82, 0.7);
    cairo_rectangle(cr, 50.2, 12.6, 1.0, 1.2);
    cairo_rectangle(cr, 50.2, 15.0, 1.0, 1.2);
    cairo_fill(cr);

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

    cairo_set_source_rgba(cr, 1.0, 0.85, 0.68, 0.42);
    cairo_set_line_width(cr, 1.3);
    cairo_move_to(cr, 45.0, 19.0);
    cairo_line_to(cr, 70.0, 20.5);
    cairo_stroke(cr);

    cairo_set_source_rgb(cr, 0.22, 0.08, 0.04);
    cairo_set_line_width(cr, 1.3);
    for (int i = 0; i < 4; i++) {
        double lx = 54.0 + i * 3.5;
        cairo_move_to(cr, lx, 22.8);
        cairo_line_to(cr, lx - 1.2, 28.5);
        cairo_stroke(cr);
    }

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

    cairo_set_source_rgb(cr, 0.18, 0.19, 0.22);
    cairo_arc(cr, 75.5, 22.6, 2.8, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_set_source_rgba(cr, 1.0, 0.96, 0.55, 0.98);
    cairo_arc(cr, 75.9, 22.6, 2.0, 0, 2.0 * M_PI);
    cairo_fill(cr);

    // 6. Panoramic Cab Frame, Interior, Driver & Frosted Roof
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

    cairo_set_source_rgb(cr, 0.14, 0.16, 0.20);
    cairo_set_line_width(cr, 1.3);
    cairo_stroke_preserve(cr);

    cairo_save(cr);
    cairo_clip(cr);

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

    cairo_set_source_rgb(cr, 0.16, 0.24, 0.36);
    cairo_arc(cr, 27.5, 25.5, 5.2, M_PI, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.22, 0.28, 0.38);
    cairo_set_line_width(cr, 2.6);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_move_to(cr, 28.5, 23.0);
    cairo_line_to(cr, 34.5, 20.8);
    cairo_stroke(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);

    cairo_set_source_rgb(cr, 0.92, 0.76, 0.64);
    cairo_arc(cr, 28.2, 18.0, 3.3, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.88, 0.16, 0.14);
    cairo_arc(cr, 28.0, 17.2, 3.6, M_PI - 0.15, 2.0 * M_PI + 0.15);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_rectangle(cr, 24.4, 16.3, 7.2, 1.3);
    cairo_fill(cr);
    cairo_arc(cr, 27.6, 13.3, 1.5, 0, 2.0 * M_PI);
    cairo_fill(cr);

    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.42);
    cairo_move_to(cr, 24.0, 26.5);
    cairo_line_to(cr, 33.5, 10.8);
    cairo_line_to(cr, 36.2, 10.8);
    cairo_line_to(cr, 26.7, 26.5);
    cairo_close_path(cr);
    cairo_fill(cr);

    cairo_restore(cr);

    cairo_set_source_rgb(cr, 0.16, 0.17, 0.21);
    cairo_rectangle(cr, 30.2, 10.8, 1.6, 15.8);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.14, 0.15, 0.18);
    cairo_set_line_width(cr, 1.1);
    cairo_move_to(cr, 42.5, 14.0);
    cairo_line_to(cr, 46.5, 14.0);
    cairo_stroke(cr);
    cairo_rectangle(cr, 45.8, 13.5, 2.0, 4.2);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.88, 0.91, 0.95);
    cairo_move_to(cr, 13.0, 9.0);
    cairo_line_to(cr, 15.0, 6.2);
    cairo_line_to(cr, 45.5, 6.2);
    cairo_line_to(cr, 47.0, 9.0);
    cairo_close_path(cr);
    cairo_fill(cr);

    cairo_set_source_rgba(cr, 0.99, 0.995, 1.0, 0.96);
    cairo_move_to(cr, 14.2, 6.5);
    cairo_curve_to(cr, 20.0, 3.5, 36.0, 3.8, 45.2, 6.5);
    cairo_close_path(cr);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.16, 0.17, 0.20);
    cairo_rectangle(cr, 44.2, 7.6, 3.0, 2.6);
    cairo_fill(cr);
    cairo_set_source_rgba(cr, 1.0, 0.96, 0.65, 0.95);
    cairo_arc(cr, 46.9, 8.9, 1.2, 0, 2.0 * M_PI);
    cairo_fill(cr);

    cairo_set_source_rgb(cr, 0.90, 0.12, 0.10);
    cairo_rectangle(cr, 12.6, 27.5, 2.2, 4.2);
    cairo_fill(cr);

    // Beacon pedestal
    cairo_set_source_rgb(cr, 0.15, 0.16, 0.18);
    cairo_rectangle(cr, 26.5, 4.2, 6.0, 2.0);
    cairo_fill(cr);

    // 8. Rear Wheel Fender / Mudguard + Rubber Mudflap
    cairo_set_source_rgb(cr, 0.13, 0.14, 0.17);
    cairo_set_line_width(cr, 4.0);
    cairo_arc(cr, 24.0, 35.0, 16.5, M_PI * 0.92, M_PI * 1.66);
    cairo_stroke(cr);
    cairo_set_source_rgb(cr, 0.34, 0.36, 0.42);
    cairo_set_line_width(cr, 1.0);
    cairo_arc(cr, 24.0, 35.0, 18.0, M_PI * 0.94, M_PI * 1.65);
    cairo_stroke(cr);
    cairo_set_source_rgb(cr, 0.10, 0.11, 0.13);
    cairo_rectangle(cr, 6.2, 36.5, 2.8, 9.5);
    cairo_fill(cr);

    // 9. Heavy-Duty Concave Curved Snowplow Blade + Hazard Stripes + Snow Wave
    cairo_set_source_rgb(cr, 0.95, 0.45, 0.08);
    cairo_set_line_width(cr, 1.4);
    cairo_move_to(cr, 93.5, 22.0);
    cairo_line_to(cr, 94.5, 12.0);
    cairo_stroke(cr);
    cairo_set_source_rgba(cr, 1.0, 0.72, 0.12, 0.95);
    cairo_arc(cr, 94.5, 11.5, 1.8, 0, 2.0 * M_PI);
    cairo_fill(cr);

    cairo_pattern_t *blade_grad = cairo_pattern_create_linear(86.0, 20.0, 102.0, 48.0);
    cairo_pattern_add_color_stop_rgb(blade_grad, 0.0, 1.00, 0.56, 0.12);
    cairo_pattern_add_color_stop_rgb(blade_grad, 0.55, 0.95, 0.36, 0.08);
    cairo_pattern_add_color_stop_rgb(blade_grad, 1.0, 0.68, 0.20, 0.04);

    cairo_new_sub_path(cr);
    cairo_move_to(cr, 91.5, 21.5);
    cairo_curve_to(cr, 96.5, 20.5, 97.5, 22.5, 96.2, 24.5);
    cairo_curve_to(cr, 91.5, 31.5, 94.0, 41.5, 103.5, 45.8);
    cairo_line_to(cr, 103.2, 49.0);
    cairo_line_to(cr, 88.2, 49.0);
    cairo_curve_to(cr, 84.8, 41.0, 85.8, 28.0, 91.5, 21.5);
    cairo_close_path(cr);

    cairo_set_source(cr, blade_grad);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(blade_grad);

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

    cairo_set_source_rgb(cr, 0.34, 0.14, 0.04);
    cairo_set_line_width(cr, 1.1);
    cairo_stroke(cr);

    cairo_set_source_rgb(cr, 0.24, 0.28, 0.34);
    cairo_rectangle(cr, 88.0, 46.4, 15.6, 2.8);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0.72, 0.78, 0.85);
    for (int r = 0; r < 4; r++) {
        cairo_arc(cr, 90.2 + r * 3.8, 47.8, 0.65, 0, 2.0 * M_PI);
        cairo_fill(cr);
    }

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

    cairo_destroy(cr);
    return surf;
}

static void draw_tractor_cached(cairo_t *cr, const WinterState *st) {
    cairo_save(cr);
    cairo_translate(cr, (double)st->tractor_x, (double)st->tractor_y);
    if (st->tractor_dir < 0) {
        cairo_scale(cr, -1.0, 1.0);
        cairo_translate(cr, -110.0, 0.0);
    }

    double bob = sin((double)st->beacon_phase * 28.0) * 0.42;

    // 1. Blit pre-rendered chassis, hood, cab, interior, plow & headlight beam
    if (st->tractor_body_sprite) {
        cairo_set_source_surface(cr, st->tractor_body_sprite, 0.0, bob - 12.0);
        cairo_paint(cr);
    }

    // 2. Dynamic hinged exhaust flapper cap jiggling with diesel rhythm
    cairo_save(cr);
    cairo_translate(cr, 50.0, 2.5 + bob);
    cairo_rotate(cr, -0.42 - 0.22 * fabs(sin((double)st->beacon_phase * 22.0)));
    cairo_set_source_rgb(cr, 0.24, 0.26, 0.30);
    cairo_rectangle(cr, -1.0, -1.0, 5.2, 1.3);
    cairo_fill(cr);
    cairo_restore(cr);

    // 3. Dynamic dual-element rotating amber strobe beacon
    double strobe = (sin((double)st->beacon_phase * 15.0) + 1.0) * 0.5;
    cairo_pattern_t *beacon_glow = cairo_pattern_create_radial(29.5, 2.6 + bob, 1.0, 29.5, 2.6 + bob, 12.5);
    cairo_pattern_add_color_stop_rgba(beacon_glow, 0.0, 1.0, 0.85, 0.15, 0.65 * strobe);
    cairo_pattern_add_color_stop_rgba(beacon_glow, 0.5, 1.0, 0.65, 0.05, 0.22 * strobe);
    cairo_pattern_add_color_stop_rgba(beacon_glow, 1.0, 1.0, 0.60, 0.0, 0.0);
    cairo_set_source(cr, beacon_glow);
    cairo_arc(cr, 29.5, 2.6 + bob, 12.5, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(beacon_glow);

    cairo_set_source_rgba(cr, 1.0, 0.68, 0.04, 0.72 + 0.28 * strobe);
    cairo_arc(cr, 29.5, 4.0 + bob, 3.0, M_PI, 2.0 * M_PI);
    cairo_line_to(cr, 32.5, 4.4 + bob);
    cairo_line_to(cr, 26.5, 4.4 + bob);
    cairo_close_path(cr);
    cairo_fill(cr);
    cairo_set_source_rgba(cr, 1.0, 0.98, 0.78, 0.45 + 0.55 * strobe);
    cairo_arc(cr, 29.5 + sin((double)st->beacon_phase * 15.0) * 1.1, 2.5 + bob, 1.2, 0, 2.0 * M_PI);
    cairo_fill(cr);

    // 4. Blit rotating rear & front tractor wheel sprites
    if (st->tractor_wheel_rear) {
        cairo_save(cr);
        cairo_translate(cr, 24.0, 35.0);
        cairo_rotate(cr, (double)st->wheel_rot);
        cairo_set_source_surface(cr, st->tractor_wheel_rear, -17.0, -17.0);
        cairo_paint(cr);
        cairo_restore(cr);
    }
    if (st->tractor_wheel_front) {
        cairo_save(cr);
        cairo_translate(cr, 66.0, 40.0);
        cairo_rotate(cr, (double)st->wheel_rot * 1.5);
        cairo_set_source_surface(cr, st->tractor_wheel_front, -12.0, -12.0);
        cairo_paint(cr);
        cairo_restore(cr);
    }

    cairo_restore(cr);
}

static inline float clamp01f(float v) {
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

static inline float ease_out_back_soft(float t) {
    float c1 = 1.35f;
    float c3 = c1 + 1.0f;
    float u = t - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

static void draw_shaded_snowball(cairo_t *cr, float cx, float cy, float r, float roll_angle, float stroke_w, float alpha) {
    if (r <= 0.3f || alpha <= 0.01f) return;

    cairo_pattern_t *grad = cairo_pattern_create_radial(cx - r * 0.35, cy - r * 0.35, r * 0.08, cx, cy, r);
    cairo_pattern_add_color_stop_rgba(grad, 0.0, 1.0, 1.0, 1.0, 0.99 * alpha);
    cairo_pattern_add_color_stop_rgba(grad, 0.72, 0.92, 0.96, 1.0, 0.96 * alpha);
    cairo_pattern_add_color_stop_rgba(grad, 1.0, 0.77, 0.86, 0.96, 0.93 * alpha);
    cairo_set_source(cr, grad);
    cairo_arc(cr, (double)cx, (double)cy, (double)r, 0.0, 2.0 * M_PI);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(grad);

    // Subtle rolling snow texture patches when spinning
    if (fabsf(roll_angle) > 0.001f && r > 4.0f) {
        cairo_save(cr);
        cairo_clip_preserve(cr);
        cairo_set_source_rgba(cr, 0.78, 0.88, 0.98, 0.45 * alpha);
        for (int i = 0; i < 4; i++) {
            float ang = roll_angle + (float)i * (float)(M_PI * 0.5);
            float dist = r * (0.45f + (i % 2) * 0.16f);
            float sx = cx + cosf(ang) * dist;
            float sy = cy + sinf(ang) * dist;
            cairo_arc(cr, (double)sx, (double)sy, (double)(r * 0.16f), 0.0, 2.0 * M_PI);
            cairo_fill(cr);
        }
        cairo_restore(cr);
    }

    cairo_set_source_rgba(cr, 0.74, 0.85, 0.96, 0.58 * alpha);
    cairo_set_line_width(cr, (double)stroke_w);
    cairo_stroke(cr);
}

static void draw_snowman(cairo_t *cr, const Snowman *sm, float bar_y, float wind) {
    if (!sm->active || sm->melt_ratio <= 0.01f) return;

    float ratio = sm->melt_ratio;
    float bp = clamp01f(sm->build_progress);

    float t1 = clamp01f(bp / 0.34f);
    float t2 = clamp01f((bp - 0.24f) / 0.34f);
    float t3 = clamp01f((bp - 0.48f) / 0.32f);
    float t4 = clamp01f((bp - 0.72f) / 0.28f);

    float s1 = (bp >= 1.0f) ? 1.0f : (0.35f + 0.65f * ease_out_back_soft(t1));
    float br = sm->base_r * ratio * s1;
    float mr = sm->mid_r * ratio * ((bp >= 1.0f) ? 1.0f : (0.55f + 0.45f * ease_out_back_soft(t2)));
    float hr = sm->head_r * ratio * ((bp >= 1.0f) ? 1.0f : (0.55f + 0.45f * ease_out_back_soft(t3)));

    // Centers + vertical drop arcs during stacking
    float bx = sm->x;
    float by = bar_y - br + 2.0f;

    float mid_drop = (1.0f - t2) * (1.0f - t2) * 20.0f * ratio;
    float mx = bx + sinf(sm->wobble) * 2.5f;
    float my = by - (br + sm->mid_r * ratio - 2.5f) - mid_drop;

    float head_drop = (1.0f - t3) * (1.0f - t3) * 16.0f * ratio;
    float hx = bx + sinf(sm->wobble) * 5.0f;
    float hy = my - (sm->mid_r * ratio + sm->head_r * ratio - 2.5f) - head_drop;

    cairo_save(cr);

    // 1. Soft contact shadow on bar
    cairo_save(cr);
    cairo_translate(cr, bx, bar_y + 1.0f);
    cairo_scale(cr, 1.0, 0.32);
    cairo_set_source_rgba(cr, 0.45, 0.55, 0.70, 0.35 * ratio * clamp01f(t1 * 1.4f));
    cairo_arc(cr, 0, 0, br * 1.05, 0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_restore(cr);

    // 2. Base Snowball with subtle landing squash
    float sq1 = (t1 > 0.4f && t1 < 1.0f) ? sinf((t1 - 0.4f) / 0.6f * (float)M_PI) * 0.12f : 0.0f;
    cairo_save(cr);
    cairo_translate(cr, bx, by);
    cairo_scale(cr, 1.0 + sq1, 1.0 - sq1 * 0.85);
    draw_shaded_snowball(cr, 0.0f, 0.0f, br, 0.0f, 1.2f, 1.0f);
    cairo_restore(cr);

    // 3. Middle Snowball (drops in after base)
    if (t2 > 0.01f) {
        float sq2 = (t2 > 0.55f && t2 < 1.0f) ? sinf((t2 - 0.55f) / 0.45f * (float)M_PI) * 0.14f : 0.0f;
        cairo_save(cr);
        cairo_translate(cr, mx, my);
        cairo_scale(cr, 1.0 + sq2, 1.0 - sq2 * 0.85);
        draw_shaded_snowball(cr, 0.0f, 0.0f, mr, 0.0f, 1.1f, clamp01f(t2 * 2.0f));
        cairo_restore(cr);
    }

    // 4. Coal Buttons & Wooden Twig Arms (pop in smoothly in Stage 4)
    if (t4 > 0.02f) {
        float apop = (bp >= 1.0f) ? 1.0f : ease_out_back_soft(t4);
        float aalpha = clamp01f(t4 * 1.5f);

        cairo_set_source_rgba(cr, 0.16, 0.17, 0.20, aalpha);
        cairo_arc(cr, mx, my - mr * 0.25f, 1.2f * ratio * apop, 0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_arc(cr, mx, my + mr * 0.35f, 1.2f * ratio * apop, 0, 2.0 * M_PI);
        cairo_fill(cr);

        cairo_set_source_rgba(cr, 0.42, 0.26, 0.15, aalpha);
        cairo_set_line_width(cr, fmaxf(1.0f, 1.3f * ratio));
        cairo_move_to(cr, mx - mr * 0.8f, my);
        cairo_line_to(cr, mx - mr * (0.8f + 1.0f * apop), my - 5.5f * ratio * apop);
        cairo_line_to(cr, mx - mr * (0.8f + 0.7f * apop), my - 8.5f * ratio * apop);
        cairo_stroke(cr);
        cairo_move_to(cr, mx + mr * 0.8f, my);
        cairo_line_to(cr, mx + mr * (0.8f + 1.0f * apop), my - 5.5f * ratio * apop);
        cairo_line_to(cr, mx + mr * (0.8f + 0.7f * apop), my - 8.5f * ratio * apop);
        cairo_stroke(cr);

        // Cozy Winter Scarf
        cairo_set_source_rgba(cr, sm->scarf_r, sm->scarf_g, sm->scarf_b, aalpha);
        cairo_rectangle(cr, mx - mr * 0.85f * apop, my - mr - 1.5f * ratio, mr * 1.7f * apop, 3.8f * ratio);
        cairo_fill(cr);
        float tail_x = mx + (sm->dir > 0 ? -mr * 0.55f : mr * 0.55f);
        float tail_y = my - mr + 1.0f;
        cairo_move_to(cr, tail_x, tail_y);
        cairo_line_to(cr, tail_x + wind * 4.0f, tail_y + mr * 1.25f * apop);
        cairo_set_line_width(cr, 2.8f * ratio);
        cairo_stroke(cr);
    }

    // 5. Head Snowball (drops in after middle)
    if (t3 > 0.01f) {
        float sq3 = (t3 > 0.55f && t3 < 1.0f) ? sinf((t3 - 0.55f) / 0.45f * (float)M_PI) * 0.14f : 0.0f;
        cairo_save(cr);
        cairo_translate(cr, hx, hy);
        cairo_scale(cr, 1.0 + sq3, 1.0 - sq3 * 0.85);
        draw_shaded_snowball(cr, 0.0f, 0.0f, hr, 0.0f, 1.0f, clamp01f(t3 * 2.0f));
        cairo_restore(cr);
    }

    // 6. Face & Cozy Beanie Hat (pop in Stage 4)
    if (t4 > 0.02f) {
        float apop = (bp >= 1.0f) ? 1.0f : ease_out_back_soft(t4);
        float aalpha = clamp01f(t4 * 1.5f);

        cairo_set_source_rgba(cr, 0.14, 0.15, 0.18, aalpha);
        float eye1_x = hx + (sm->dir > 0 ? -0.8f : -2.2f) * ratio;
        float eye2_x = hx + (sm->dir > 0 ? 2.2f : 0.8f) * ratio;
        float eye_y = hy - 1.0f * ratio;
        cairo_arc(cr, eye1_x, eye_y, 1.1f * ratio * apop, 0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_arc(cr, eye2_x, eye_y, 1.1f * ratio * apop, 0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, aalpha);
        cairo_arc(cr, eye1_x - 0.3f, eye_y - 0.3f, 0.4f * ratio * apop, 0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_arc(cr, eye2_x - 0.3f, eye_y - 0.3f, 0.4f * ratio * apop, 0, 2.0 * M_PI);
        cairo_fill(cr);

        // Carrot Nose
        cairo_set_source_rgba(cr, 0.98, 0.46, 0.08, aalpha);
        cairo_move_to(cr, hx + sm->dir * (hr * 0.35f), hy + 0.2f);
        cairo_line_to(cr, hx + sm->dir * (hr + 4.8f * ratio * apop), hy + 1.0f * ratio);
        cairo_line_to(cr, hx + sm->dir * (hr * 0.35f), hy + 1.8f * ratio);
        cairo_close_path(cr);
        cairo_fill(cr);

        // Smile (3 pebble dots)
        cairo_set_source_rgba(cr, 0.20, 0.20, 0.24, aalpha);
        cairo_arc(cr, hx - 1.4f * ratio, hy + 2.5f * ratio, 0.6f * ratio * apop, 0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_arc(cr, hx, hy + 2.9f * ratio, 0.6f * ratio * apop, 0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_arc(cr, hx + 1.4f * ratio, hy + 2.5f * ratio, 0.6f * ratio * apop, 0, 2.0 * M_PI);
        cairo_fill(cr);

        // Cozy Beanie Hat (drops slightly onto head)
        float hat_drop = (1.0f - t4) * (1.0f - t4) * 8.0f * ratio;
        cairo_set_source_rgba(cr, 0.96, 0.97, 0.99, aalpha);
        cairo_rectangle(cr, hx - hr * 0.95f, hy - hr - 1.2f * ratio - hat_drop, hr * 1.9f, 2.4f * ratio);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, sm->scarf_r, sm->scarf_g, sm->scarf_b, aalpha);
        cairo_arc(cr, hx, hy - hr - 0.8f * ratio - hat_drop, hr * 0.80f, M_PI, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, aalpha);
        cairo_arc(cr, hx, hy - hr - hr * 0.80f - 1.2f * ratio - hat_drop, 2.2f * ratio * apop, 0, 2.0 * M_PI);
        cairo_fill(cr);
    }

    cairo_restore(cr);
}

static void draw_gift_box(cairo_t *cr, double x, double y, double w, double h, double rot,
                          double pr, double pg, double pb, double rr, double rg, double rb) {
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_rotate(cr, rot);

    // Subtle ground shadow under gift box
    cairo_set_source_rgba(cr, 0.05, 0.08, 0.14, 0.35);
    cairo_rectangle(cr, -w * 0.52, -1.0, w * 1.04, 2.5);
    cairo_fill(cr);

    // Box body (bottom-aligned to y=0)
    cairo_pattern_t *bg = cairo_pattern_create_linear(0, -h, 0, 0);
    cairo_pattern_add_color_stop_rgb(bg, 0.0, pr, pg, pb);
    cairo_pattern_add_color_stop_rgb(bg, 1.0, pr * 0.70, pg * 0.70, pb * 0.70);
    cairo_set_source(cr, bg);
    cairo_rectangle(cr, -w * 0.5, -h, w, h);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(bg);
    cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.25);
    cairo_set_line_width(cr, 0.6);
    cairo_stroke(cr);

    // Overhanging box lid strip + subtle lid shadow
    cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.28);
    cairo_rectangle(cr, -w * 0.5, -h + 2.2, w, 1.1);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, fmin(1.0, pr * 1.12), fmin(1.0, pg * 1.12), fmin(1.0, pb * 1.12));
    cairo_rectangle(cr, -w * 0.55, -h - 0.6, w * 1.10, 2.6);
    cairo_fill(cr);

    // Vertical & horizontal satin ribbons
    cairo_set_source_rgb(cr, rr, rg, rb);
    cairo_rectangle(cr, -1.1, -h - 0.6, 2.2, h + 0.6);
    cairo_rectangle(cr, -w * 0.5, -h * 0.45, w, 1.8);
    cairo_fill(cr);

    // 2-loop festive bow perched on top of lid
    cairo_set_line_width(cr, 1.15);
    cairo_move_to(cr, 0.0, -h - 0.6);
    cairo_curve_to(cr, -3.6, -h - 3.6, -3.8, -h - 0.2, 0.0, -h - 0.6);
    cairo_curve_to(cr, 3.8, -h - 0.2, 3.6, -h - 3.6, 0.0, -h - 0.6);
    cairo_stroke_preserve(cr);
    cairo_fill(cr);

    cairo_restore(cr);
}

static void draw_christmas_tree(cairo_t *cr, const ChristmasTree *tr, float bar_y, float elapsed_time) {
    if (!tr->active) return;

    float gp = clamp01f(tr->grow_progress);
    float sc = tr->scale * ((gp >= 1.0f) ? 1.0f : (0.15f + 0.85f * ease_out_back_soft(gp)));

    cairo_save(cr);
    cairo_translate(cr, (double)tr->x, (double)bar_y);
    cairo_rotate(cr, (double)(tr->wobble * 0.14f));
    cairo_scale(cr, (double)sc, (double)sc);

    // 1. Soft contact shadow on dock beneath tree & gifts
    cairo_save(cr);
    cairo_translate(cr, 0.0, 1.5);
    cairo_scale(cr, 1.0, 0.22);
    cairo_pattern_t *sh = cairo_pattern_create_radial(0.0, 0.0, 4.0, 0.0, 0.0, 31.0);
    cairo_pattern_add_color_stop_rgba(sh, 0.0, 0.08, 0.14, 0.22, 0.48);
    cairo_pattern_add_color_stop_rgba(sh, 1.0, 0.08, 0.14, 0.22, 0.0);
    cairo_set_source(cr, sh);
    cairo_arc(cr, 0.0, 0.0, 31.0, 0.0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(sh);
    cairo_restore(cr);

    // 2. Cozy crimson velvet tree skirt with golden trim + warm bark trunk
    cairo_set_source_rgb(cr, 0.72, 0.10, 0.14);
    cairo_save(cr);
    cairo_translate(cr, 0.0, 0.5);
    cairo_scale(cr, 1.0, 0.26);
    cairo_arc(cr, 0.0, 0.0, 15.0, 0.0, 2.0 * M_PI);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.96, 0.80, 0.24);
    cairo_set_line_width(cr, 2.2);
    cairo_stroke(cr);
    cairo_restore(cr);

    cairo_pattern_t *trunk_g = cairo_pattern_create_linear(-4.5, 0.0, 4.5, 0.0);
    cairo_pattern_add_color_stop_rgb(trunk_g, 0.0, 0.34, 0.20, 0.10);
    cairo_pattern_add_color_stop_rgb(trunk_g, 0.5, 0.48, 0.30, 0.16);
    cairo_pattern_add_color_stop_rgb(trunk_g, 1.0, 0.24, 0.14, 0.07);
    cairo_set_source(cr, trunk_g);
    cairo_rectangle(cr, -4.2, -13.0, 8.4, 13.5);
    cairo_fill(cr);
    cairo_pattern_destroy(trunk_g);

    // 3. Four overlapping lush evergreen pine tiers with serrated branch tips & snow frost
    static const double tier_top[4]   = { -28.0, -41.0, -54.0, -67.0 };
    static const double tier_bot[4]   = { -9.5,  -22.0, -35.0, -48.5 };
    static const double tier_hw[4]    = { 24.0,  19.5,  14.5,   9.5  };
    static const double tier_top_w[4] = {  7.0,   5.2,   3.2,   0.0  };

    for (int t = 0; t < 4; t++) {
        double top_y = tier_top[t];
        double bot_y = tier_bot[t];
        double hw = tier_hw[t];
        double tw = tier_top_w[t];

        cairo_new_path(cr);
        cairo_move_to(cr, -tw, top_y);
        cairo_curve_to(cr, -hw * 0.45, top_y + (bot_y - top_y) * 0.48, -hw * 0.85, bot_y - 3.5, -hw, bot_y);

        // Serrated hanging pine needle tufts across bottom edge
        int tufts = 6 - t;
        for (int k = 0; k < tufts; k++) {
            double x0 = -hw + (2.0 * hw * (double)k) / (double)tufts;
            double x1 = -hw + (2.0 * hw * (double)(k + 1)) / (double)tufts;
            double xm = 0.5 * (x0 + x1);
            cairo_line_to(cr, xm, bot_y + 2.2);
            cairo_line_to(cr, x1, bot_y - 0.8);
        }

        cairo_curve_to(cr, hw * 0.85, bot_y - 3.5, hw * 0.45, top_y + (bot_y - top_y) * 0.48, tw, top_y);
        cairo_close_path(cr);

        cairo_pattern_t *pine = cairo_pattern_create_linear(0.0, top_y, 0.0, bot_y + 2.5);
        cairo_pattern_add_color_stop_rgb(pine, 0.0, 0.16, 0.54, 0.28);
        cairo_pattern_add_color_stop_rgb(pine, 0.65, 0.08, 0.36, 0.18);
        cairo_pattern_add_color_stop_rgb(pine, 1.0, 0.04, 0.22, 0.11);
        cairo_set_source(cr, pine);
        cairo_fill_preserve(cr);
        cairo_pattern_destroy(pine);

        cairo_set_source_rgba(cr, 0.03, 0.16, 0.08, 0.65);
        cairo_set_line_width(cr, 0.8);
        cairo_stroke(cr);

        // Fresh frosted snow dusted on upper pine ridges
        cairo_set_source_rgba(cr, 0.94, 0.98, 1.00, 0.84);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_width(cr, 2.0 - t * 0.2);
        cairo_move_to(cr, -hw * 0.88, bot_y - 1.5);
        cairo_curve_to(cr, -hw * 0.48, bot_y - 3.2, -hw * 0.22, bot_y - 0.5, 0.0, bot_y - 2.0);
        cairo_curve_to(cr, hw * 0.22, bot_y - 0.5, hw * 0.48, bot_y - 3.2, hw * 0.88, bot_y - 1.5);
        cairo_stroke(cr);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
    }

    // 4. Draped golden tinsel garlands across tree tiers
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_source_rgba(cr, 1.0, 0.84, 0.22, 0.88);
    cairo_set_line_width(cr, 1.5);
    cairo_move_to(cr, -18.5, -14.5);
    cairo_curve_to(cr, -4.0, -10.0, 8.0, -12.5, 19.5, -17.5);
    cairo_stroke(cr);
    cairo_move_to(cr, -14.5, -27.5);
    cairo_curve_to(cr, -2.0, -22.5, 7.0, -25.0, 15.0, -30.0);
    cairo_stroke(cr);
    cairo_move_to(cr, -10.0, -40.5);
    cairo_curve_to(cr, 0.0, -36.0, 6.0, -39.0, 10.5, -43.5);
    cairo_stroke(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);

    // 5. Glossy ornamental glass baubles
    static const double bauble_pos[8][5] = {
        { -12.0, -16.0, 2.4, 0.92, 0.14 }, // ruby (b=0.18 handled below)
        {   5.5, -15.0, 2.3, 0.20, 0.55 }, // royal blue
        {  14.0, -18.0, 2.1, 0.98, 0.78 }, // gold
        {  -7.5, -28.5, 2.2, 0.96, 0.74 }, // gold
        {   8.0, -29.5, 2.3, 0.90, 0.16 }, // ruby
        {  -1.5, -39.5, 2.0, 0.22, 0.62 }, // blue
        {   5.0, -43.0, 1.9, 0.92, 0.18 }, // ruby
        {  -3.5, -52.5, 1.8, 0.98, 0.80 }  // gold
    };
    static const double bauble_b[8] = { 0.18, 0.94, 0.16, 0.16, 0.22, 0.96, 0.30, 0.20 };
    for (int b = 0; b < 8; b++) {
        double bx = bauble_pos[b][0], by = bauble_pos[b][1], br = bauble_pos[b][2];
        cairo_set_source_rgb(cr, bauble_pos[b][3], bauble_pos[b][4], bauble_b[b]);
        cairo_arc(cr, bx, by, br, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        // Glossy specular shine
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.78);
        cairo_arc(cr, bx - br * 0.32, by - br * 0.32, br * 0.34, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
    }

    // 6. Twinkling colorful fairy string lights with soft halos
    static const double lights[12][2] = {
        { -17.0, -14.0 }, { -5.0, -12.5 }, { 8.5, -13.5 }, { 18.0, -17.0 },
        { -12.5, -26.5 }, { -1.0, -25.0 }, { 10.5, -27.5 },
        {  -8.0, -39.5 }, {  2.5, -38.5 }, {  8.5, -42.0 },
        {  -4.5, -50.5 }, {  3.5, -54.0 }
    };
    static const double lcol[4][3] = {
        { 1.00, 0.82, 0.22 }, // warm gold
        { 1.00, 0.28, 0.32 }, // ruby red
        { 0.32, 0.90, 1.00 }, // ice cyan
        { 0.38, 1.00, 0.56 }  // festive emerald
    };
    for (int l = 0; l < 12; l++) {
        double lx = lights[l][0], ly = lights[l][1];
        int ci = l % 4;
        float tw = 0.40f + 0.60f * (0.5f + 0.5f * sinf(elapsed_time * 3.8f + tr->light_phase + (float)l * 1.47f));
        double gr = 4.6 * (double)tw;
        cairo_pattern_t *lg = cairo_pattern_create_radial(lx, ly, 0.2, lx, ly, gr);
        cairo_pattern_add_color_stop_rgba(lg, 0.0, lcol[ci][0], lcol[ci][1], lcol[ci][2], 0.85 * tw);
        cairo_pattern_add_color_stop_rgba(lg, 1.0, lcol[ci][0], lcol[ci][1], lcol[ci][2], 0.0);
        cairo_set_source(cr, lg);
        cairo_arc(cr, lx, ly, gr, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(lg);

        cairo_set_source_rgba(cr, 1.0, 0.98, 0.92, 0.55 + 0.45 * tw);
        cairo_arc(cr, lx, ly, 1.05, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
    }

    // 7. Radiant 5-Pointed Golden Star Topper
    double star_y = -68.5;
    float star_pulse = 0.72f + 0.28f * sinf(elapsed_time * 3.0f + tr->light_phase);
    cairo_pattern_t *sg = cairo_pattern_create_radial(0.0, star_y, 1.0, 0.0, star_y, 13.0);
    cairo_pattern_add_color_stop_rgba(sg, 0.0, 1.0, 0.92, 0.42, 0.62 * star_pulse);
    cairo_pattern_add_color_stop_rgba(sg, 1.0, 1.0, 0.80, 0.18, 0.0);
    cairo_set_source(cr, sg);
    cairo_arc(cr, 0.0, star_y, 13.0, 0.0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(sg);

    cairo_new_path(cr);
    for (int p = 0; p < 10; p++) {
        double r_pt = (p % 2 == 0) ? 5.6 : 2.4;
        double a_pt = -M_PI * 0.5 + (double)p * (M_PI / 5.0);
        double sx = cos(a_pt) * r_pt;
        double sy = star_y + sin(a_pt) * r_pt;
        if (p == 0) cairo_move_to(cr, sx, sy);
        else cairo_line_to(cr, sx, sy);
    }
    cairo_close_path(cr);
    cairo_set_source_rgb(cr, 1.0, 0.86, 0.22);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.84, 0.54, 0.06);
    cairo_set_line_width(cr, 0.7);
    cairo_stroke(cr);

    // 8. Wrapped Christmas Gift Boxes with ribbons & bows arranged around base
    float gift_pop = (gp >= 1.0f) ? 1.0f : clamp01f((gp - 0.35f) / 0.65f);
    if (gift_pop > 0.02f) {
        draw_gift_box(cr, -17.0, 1.5, 9.0, 7.5 * gift_pop, -0.05, 0.86, 0.16, 0.20, 1.00, 0.84, 0.22); // Crimson + Gold
        draw_gift_box(cr,  -8.0, 2.0, 7.5, 9.2 * gift_pop,  0.03, 0.18, 0.44, 0.86, 0.94, 0.96, 1.00); // Blue + Silver
        draw_gift_box(cr,  11.5, 2.0, 9.5, 8.2 * gift_pop,  0.04, 0.96, 0.74, 0.16, 0.84, 0.14, 0.18); // Gold + Red
        draw_gift_box(cr,  20.0, 1.5, 7.0, 6.2 * gift_pop, -0.04, 0.16, 0.66, 0.38, 0.92, 0.18, 0.22); // Emerald + Red
    }

    cairo_restore(cr);
}

static cairo_surface_t* create_firework_rocket_sprite(void) {
    // Rocket silhouette: 40x64, resting anchor point at (20.0, 60.0)
    const int W = 40, H = 64;
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, W, H);
    cairo_t *cr = cairo_create(surf);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_GRAY);

    const double cx = 20.0;

    // 1. Slender wooden stabilizing guide stick (mounted neatly near center down to anchor y=59.5)
    cairo_pattern_t *wood = cairo_pattern_create_linear(cx + 0.5, 0.0, cx + 2.7, 0.0);
    cairo_pattern_add_color_stop_rgb(wood, 0.0, 0.88, 0.68, 0.42);
    cairo_pattern_add_color_stop_rgb(wood, 0.6, 0.72, 0.50, 0.26);
    cairo_pattern_add_color_stop_rgb(wood, 1.0, 0.50, 0.32, 0.15);
    cairo_set_source(cr, wood);
    cairo_move_to(cr, cx + 0.5, 41.0);
    cairo_line_to(cr, cx + 2.6, 41.0);
    cairo_line_to(cr, cx + 2.3, 59.5);
    cairo_line_to(cr, cx + 0.8, 59.5);
    cairo_close_path(cr);
    cairo_fill(cr);
    cairo_pattern_destroy(wood);

    // 2. Metallic copper/graphite exhaust nozzle cone (y=42.8..47.0)
    cairo_pattern_t *noz = cairo_pattern_create_linear(cx - 4.0, 0.0, cx + 4.0, 0.0);
    cairo_pattern_add_color_stop_rgb(noz, 0.0, 0.36, 0.38, 0.44);
    cairo_pattern_add_color_stop_rgb(noz, 0.35, 0.68, 0.70, 0.76);
    cairo_pattern_add_color_stop_rgb(noz, 1.0, 0.18, 0.20, 0.24);
    cairo_set_source(cr, noz);
    cairo_move_to(cr, cx - 3.6, 42.8);
    cairo_line_to(cr, cx + 3.6, 42.8);
    cairo_line_to(cr, cx + 2.6, 47.0);
    cairo_line_to(cr, cx - 2.6, 47.0);
    cairo_close_path(cr);
    cairo_fill(cr);
    cairo_pattern_destroy(noz);

    // 3. Swept red aerodynamic tail fins with white crisp trim
    for (int side = -1; side <= 1; side += 2) {
        double s = (double)side;
        cairo_save(cr);
        cairo_new_path(cr);
        cairo_move_to(cr, cx + s * 5.6, 36.8);
        cairo_line_to(cr, cx + s * 11.4, 42.6);
        cairo_line_to(cr, cx + s * 11.4, 46.8);
        cairo_line_to(cr, cx + s * 6.0, 44.0);
        cairo_close_path(cr);
        cairo_set_source_rgb(cr, side < 0 ? 0.92 : 0.72, 0.11, 0.14);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 1.0, 0.96, 0.96, 0.85);
        cairo_set_line_width(cr, 0.75);
        cairo_stroke(cr);
        cairo_restore(cr);
    }

    // 4. Cylindrical rocket body (x=14.0..26.0, y=26.2..43.2) with candy-cane red & white stripes + 3D shading
    double bx = cx - 6.0, by = 26.2, bw = 12.0, bh = 17.0;
    cairo_save(cr);
    cairo_rectangle(cr, bx, by, bw, bh);
    cairo_clip(cr);

    // Base crisp white wrap
    cairo_set_source_rgb(cr, 0.97, 0.98, 1.00);
    cairo_rectangle(cr, bx, by, bw, bh);
    cairo_fill(cr);

    // Diagonal festive crimson stripes
    cairo_set_source_rgb(cr, 0.88, 0.11, 0.15);
    for (int k = -1; k <= 3; k++) {
        double y0 = by + (double)k * 8.2;
        cairo_move_to(cr, bx - 1.0, y0);
        cairo_line_to(cr, bx + bw + 1.0, y0 - 5.2);
        cairo_line_to(cr, bx + bw + 1.0, y0 - 1.2);
        cairo_line_to(cr, bx - 1.0, y0 + 4.0);
        cairo_close_path(cr);
        cairo_fill(cr);
    }

    // Cylindrical 3D specular highlight (left) & ambient roll-off shadow (right)
    cairo_pattern_t *cyl = cairo_pattern_create_linear(bx, 0.0, bx + bw, 0.0);
    cairo_pattern_add_color_stop_rgba(cyl, 0.00, 0.10, 0.04, 0.06, 0.22);
    cairo_pattern_add_color_stop_rgba(cyl, 0.24, 1.00, 1.00, 1.00, 0.28);
    cairo_pattern_add_color_stop_rgba(cyl, 0.55, 1.00, 1.00, 1.00, 0.00);
    cairo_pattern_add_color_stop_rgba(cyl, 1.00, 0.08, 0.02, 0.04, 0.36);
    cairo_set_source(cr, cyl);
    cairo_rectangle(cr, bx, by, bw, bh);
    cairo_fill(cr);
    cairo_pattern_destroy(cyl);
    cairo_restore(cr);

    // Crisp outer rim of body cylinder
    cairo_set_source_rgba(cr, 0.45, 0.08, 0.10, 0.72);
    cairo_set_line_width(cr, 0.75);
    cairo_rectangle(cr, bx, by, bw, bh);
    cairo_stroke(cr);

    // Festive golden metallic collars (top & bottom of cylinder)
    cairo_pattern_t *gold_band = cairo_pattern_create_linear(bx, 0.0, bx + bw, 0.0);
    cairo_pattern_add_color_stop_rgb(gold_band, 0.0, 0.80, 0.54, 0.12);
    cairo_pattern_add_color_stop_rgb(gold_band, 0.3, 1.00, 0.92, 0.52);
    cairo_pattern_add_color_stop_rgb(gold_band, 1.0, 0.68, 0.42, 0.08);
    cairo_set_source(cr, gold_band);
    cairo_rectangle(cr, bx - 0.3, by, bw + 0.6, 1.8);
    cairo_fill(cr);
    cairo_rectangle(cr, bx - 0.3, by + bh - 1.6, bw + 0.6, 1.8);
    cairo_fill(cr);
    cairo_pattern_destroy(gold_band);

    // Small golden-trimmed star emblem on front of rocket
    cairo_new_path(cr);
    for (int p = 0; p < 10; p++) {
        double r_pt = (p % 2 == 0) ? 3.2 : 1.4;
        double a_pt = -M_PI * 0.5 + (double)p * (M_PI / 5.0);
        double sx = cx + cos(a_pt) * r_pt;
        double sy = (by + bh * 0.50) + sin(a_pt) * r_pt;
        if (p == 0) cairo_move_to(cr, sx, sy);
        else cairo_line_to(cr, sx, sy);
    }
    cairo_close_path(cr);
    cairo_set_source_rgb(cr, 1.0, 0.92, 0.32);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0.68, 0.10, 0.12);
    cairo_set_line_width(cr, 0.65);
    cairo_stroke(cr);

    // 5. Pointed festive red nose cone (y=13.5..26.5) with white collar & 3D gloss
    cairo_new_path(cr);
    cairo_move_to(cr, cx, 13.5);
    cairo_curve_to(cr, cx + 3.2, 18.0, cx + 6.4, 22.8, cx + 7.6, 26.5);
    cairo_line_to(cr, cx - 7.6, 26.5);
    cairo_curve_to(cr, cx - 6.4, 22.8, cx - 3.2, 18.0, cx, 13.5);
    cairo_close_path(cr);

    cairo_pattern_t *cone = cairo_pattern_create_linear(cx - 7.5, 20.0, cx + 7.5, 22.0);
    cairo_pattern_add_color_stop_rgb(cone, 0.00, 0.82, 0.12, 0.15);
    cairo_pattern_add_color_stop_rgb(cone, 0.28, 1.00, 0.36, 0.34);
    cairo_pattern_add_color_stop_rgb(cone, 0.65, 0.88, 0.10, 0.14);
    cairo_pattern_add_color_stop_rgb(cone, 1.00, 0.54, 0.05, 0.08);
    cairo_set_source(cr, cone);
    cairo_fill_preserve(cr);
    cairo_pattern_destroy(cone);
    cairo_set_source_rgba(cr, 0.46, 0.06, 0.08, 0.78);
    cairo_set_line_width(cr, 0.75);
    cairo_stroke(cr);

    // Glossy white tip & base rim on nose cone
    cairo_set_source_rgba(cr, 1.0, 0.98, 0.98, 0.94);
    cairo_arc(cr, cx, 14.3, 1.35, 0.0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_set_line_width(cr, 1.2);
    cairo_move_to(cr, cx - 7.2, 26.3);
    cairo_line_to(cr, cx + 7.2, 26.3);
    cairo_stroke(cr);

    cairo_destroy(cr);
    return surf;
}

static cairo_surface_t* create_fw_spark_sprite(int color_idx) {
    const int dim = 20;
    const double c = 10.0;
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, dim, dim);
    cairo_t *cr = cairo_create(surf);

    double r = FW_PALETTE_RGB[color_idx][0];
    double g = FW_PALETTE_RGB[color_idx][1];
    double b = FW_PALETTE_RGB[color_idx][2];

    cairo_pattern_t *glow = cairo_pattern_create_radial(c, c, 0.3, c, c, 9.2);
    cairo_pattern_add_color_stop_rgba(glow, 0.00, 1.0, 1.0, 0.98, 1.00);
    cairo_pattern_add_color_stop_rgba(glow, 0.22, r * 0.5 + 0.5, g * 0.5 + 0.5, b * 0.5 + 0.5, 0.92);
    cairo_pattern_add_color_stop_rgba(glow, 0.48, r, g, b, 0.52);
    cairo_pattern_add_color_stop_rgba(glow, 0.80, r, g, b, 0.12);
    cairo_pattern_add_color_stop_rgba(glow, 1.00, r, g, b, 0.00);
    cairo_set_source(cr, glow);
    cairo_arc(cr, c, c, 9.2, 0.0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(glow);

    cairo_destroy(cr);
    return surf;
}

static void draw_firework_rocket(cairo_t *cr, const WinterState *st, const FireworkRocket *fw, float bar_y) {
    if (!st->firework_rocket_sprite) return;

    float gp = clamp01f(fw->grow_progress);
    float ease_sc = (fw->phase == FW_IDLE && gp < 1.0f) ? ease_out_back_soft(gp) : 1.0f;
    if (ease_sc <= 0.02f) return;

    // 1. Soft snow shadow & neat miniature 3D firework launch box on dock
    if (fw->phase == FW_IDLE || fw->phase == FW_IGNITING) {
        cairo_save(cr);
        cairo_translate(cr, (double)fw->x + 1.5, (double)(bar_y + 1.2f));
        cairo_scale(cr, 1.0, 0.34);
        cairo_set_source_rgba(cr, 0.25, 0.35, 0.48, 0.36 * ease_sc);
        cairo_arc(cr, 0.0, 0.0, 10.5, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_restore(cr);

        // Centered cleanly beneath the guide stick (stick center at +1.55)
        cairo_save(cr);
        cairo_translate(cr, (double)fw->x + 1.5, (double)bar_y);
        cairo_scale(cr, (double)ease_sc, (double)ease_sc);

        double bw = 13.0, bh = 8.5;
        double bx = -bw * 0.5, by = -bh + 0.5;
        double r_corn = 1.6;

        // Rounded box silhouette path
        cairo_new_path(cr);
        cairo_arc(cr, bx + bw - r_corn, by + r_corn, r_corn, -M_PI * 0.5, 0.0);
        cairo_arc(cr, bx + bw - r_corn, by + bh - r_corn, r_corn, 0.0, M_PI * 0.5);
        cairo_arc(cr, bx + r_corn, by + bh - r_corn, r_corn, M_PI * 0.5, M_PI);
        cairo_arc(cr, bx + r_corn, by + r_corn, r_corn, M_PI, M_PI * 1.5);
        cairo_close_path(cr);

        // 3D shaded festive crimson crate body
        cairo_pattern_t *box_grad = cairo_pattern_create_linear(bx, 0.0, bx + bw, 0.0);
        cairo_pattern_add_color_stop_rgb(box_grad, 0.00, 0.78, 0.14, 0.18);
        cairo_pattern_add_color_stop_rgb(box_grad, 0.32, 0.90, 0.20, 0.22);
        cairo_pattern_add_color_stop_rgb(box_grad, 1.00, 0.48, 0.06, 0.10);
        cairo_set_source(cr, box_grad);
        cairo_fill_preserve(cr);
        cairo_pattern_destroy(box_grad);

        cairo_set_source_rgba(cr, 0.34, 0.05, 0.07, 0.85);
        cairo_set_line_width(cr, 0.75);
        cairo_stroke(cr);

        // Subtle gold rim along top lid & base bevel
        cairo_set_source_rgba(cr, 0.98, 0.84, 0.30, 0.92);
        cairo_set_line_width(cr, 0.95);
        cairo_move_to(cr, bx + 1.0, by + 1.3);
        cairo_line_to(cr, bx + bw - 1.0, by + 1.3);
        cairo_stroke(cr);

        // Subtle vertical gold ribbon/latch accent in the middle
        cairo_set_source_rgba(cr, 0.98, 0.84, 0.30, 0.88);
        cairo_rectangle(cr, -1.1, by + 1.5, 2.2, bh - 2.2);
        cairo_fill(cr);

        // Small dark launch socket on top edge around the wooden stick
        cairo_set_source_rgba(cr, 0.14, 0.08, 0.08, 0.85);
        cairo_save(cr);
        cairo_translate(cr, 0.0, by + 0.4);
        cairo_scale(cr, 1.0, 0.42);
        cairo_arc(cr, 0.0, 0.0, 2.3, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_restore(cr);

        cairo_restore(cr);
    }

    // 2. Rocket body sprite (scaled/rotated around bottom anchor or center of flight)
    cairo_save(cr);
    if (fw->phase == FW_FLYING) {
        cairo_translate(cr, (double)fw->x, (double)fw->y);
        cairo_rotate(cr, (double)fw->angle);
    } else {
        cairo_translate(cr, (double)fw->x, (double)fw->y);
        cairo_rotate(cr, (double)fw->wobble);
        cairo_scale(cr, (double)ease_sc, (double)ease_sc);
    }

    // Engine flame glow during climb
    if (fw->phase == FW_FLYING) {
        float flicker = 0.78f + 0.22f * sinf(st->elapsed_time * 48.0f + fw->x);
        cairo_pattern_t *jet = cairo_pattern_create_radial(0.0, -10.0, 1.0, 0.0, -7.0, 14.0 * flicker);
        cairo_pattern_add_color_stop_rgba(jet, 0.0, 1.0, 0.98, 0.82, 0.95);
        cairo_pattern_add_color_stop_rgba(jet, 0.45, 1.0, 0.66, 0.14, 0.65);
        cairo_pattern_add_color_stop_rgba(jet, 1.0, 0.95, 0.22, 0.04, 0.0);
        cairo_set_source(cr, jet);
        cairo_arc(cr, 0.0, -7.0, 14.0 * flicker, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(jet);
    }

    // Blit cached rocket sprite anchored at (20.0, 60.0)
    cairo_set_source_surface(cr, st->firework_rocket_sprite, -20.0, -60.0);
    cairo_paint(cr);

    // Dynamic dangling fuse & tiny glowing ember spark when idle/igniting
    if (fw->phase == FW_IDLE || fw->phase == FW_IGNITING) {
        cairo_set_source_rgb(cr, 0.25, 0.22, 0.20);
        cairo_set_line_width(cr, 1.15);
        cairo_move_to(cr, -0.5, -13.0);
        cairo_curve_to(cr, -4.5, -11.0, -7.0, -8.5, -5.8, -6.2);
        cairo_stroke(cr);

        bool about_to_launch = (fw->phase == FW_IDLE && g_config.auto_fireworks && fw->idle_timer >= 11.0f);
        float ember = (fw->phase == FW_IGNITING || about_to_launch)
            ? (0.75f + 0.25f * sinf(fw->fuse_phase))
            : (0.45f + 0.55f * (0.5f + 0.5f * sinf(fw->fuse_phase)));
        double er = (fw->phase == FW_IGNITING) ? 5.2 : (about_to_launch ? 4.4 : 3.2);
        cairo_pattern_t *eg = cairo_pattern_create_radial(-5.8, -6.2, 0.2, -5.8, -6.2, er);
        cairo_pattern_add_color_stop_rgba(eg, 0.0, 1.0, 0.98, 0.85, ember);
        cairo_pattern_add_color_stop_rgba(eg, 0.45, 1.0, 0.58, 0.12, ember * 0.72);
        cairo_pattern_add_color_stop_rgba(eg, 1.0, 1.0, 0.25, 0.05, 0.0);
        cairo_set_source(cr, eg);
        cairo_arc(cr, -5.8, -6.2, er, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(eg);
    }

    cairo_restore(cr);
}

static void draw_firework_effects(cairo_t *cr, const WinterState *st) {
    // 1. Expanding radial flash halos on explosion
    for (int i = 0; i < MAX_FIREWORK_BURSTS; i++) {
        const FireworkBurst *fb = &st->fw_bursts[i];
        if (!fb->active) continue;
        float t = 1.0f - (fb->life / fb->max_life);
        float ease_t = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
        float radius = 10.0f + fb->max_radius * ease_t;
        float a = (1.0f - t) * (1.0f - t);
        int c = (fb->color_idx >= 0 && fb->color_idx < 6) ? fb->color_idx : 0;

        cairo_pattern_t *halo = cairo_pattern_create_radial(fb->x, fb->y, 1.0, fb->x, fb->y, radius);
        cairo_pattern_add_color_stop_rgba(halo, 0.0, 1.0, 1.0, 0.96, a * 0.85);
        cairo_pattern_add_color_stop_rgba(halo, 0.35, FW_PALETTE_RGB[c][0], FW_PALETTE_RGB[c][1], FW_PALETTE_RGB[c][2], a * 0.45);
        cairo_pattern_add_color_stop_rgba(halo, 1.0, FW_PALETTE_RGB[c][0], FW_PALETTE_RGB[c][1], FW_PALETTE_RGB[c][2], 0.0);
        cairo_set_source(cr, halo);
        cairo_arc(cr, fb->x, fb->y, radius, 0.0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(halo);
    }

    // 2. Trailing spark streaks + fast cached radiant spark heads
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    for (int i = 0; i < MAX_FIREWORK_SPARKS; i++) {
        const FireworkSpark *sp = &st->fw_sparks[i];
        if (!sp->active) continue;

        int c = (sp->color_idx >= 0 && sp->color_idx < 6) ? sp->color_idx : 0;
        float r = FW_PALETTE_RGB[c][0];
        float g = FW_PALETTE_RGB[c][1];
        float b = FW_PALETTE_RGB[c][2];

        float dx = sp->x - sp->tail_x;
        float dy = sp->y - sp->tail_y;
        if (dx * dx + dy * dy > 1.5f) {
            cairo_set_source_rgba(cr, r, g, b, (double)sp->alpha * 0.65);
            cairo_set_line_width(cr, fmax(1.0, (double)sp->size * 1.35));
            cairo_move_to(cr, (double)sp->tail_x, (double)sp->tail_y);
            cairo_line_to(cr, (double)sp->x, (double)sp->y);
            cairo_stroke(cr);
        }

        cairo_surface_t *ss = st->fw_spark_sprites[c];
        if (ss) {
            double sc = (double)sp->size * 0.46;
            cairo_save(cr);
            cairo_translate(cr, (double)sp->x, (double)sp->y);
            cairo_scale(cr, sc, sc);
            cairo_set_source_surface(cr, ss, -10.0, -10.0);
            cairo_paint_with_alpha(cr, (double)sp->alpha);
            cairo_restore(cr);
        }
    }
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
}

static void draw_rolling_drag_preview(cairo_t *cr, WinterState *st, float bar_y) {
    if (!st->pointer_down || st->drag_snow_gathered < 1.5f) return;

    float g = st->drag_snow_gathered;
    float cur_x = st->drag_cur_x;
    float r1 = fminf(4.0f + g * 0.26f, 13.0f);
    float y1 = bar_y - r1 + 1.5f;

    cairo_save(cr);

    // Subtle soft dock contact shadow underneath rolling snowball
    cairo_save(cr);
    cairo_translate(cr, (double)cur_x, (double)(bar_y + 1.5f));
    cairo_scale(cr, 1.0, 0.30);
    cairo_set_source_rgba(cr, 0.42, 0.54, 0.70, 0.36);
    cairo_arc(cr, 0.0, 0.0, (double)(r1 * 1.15f), 0.0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_restore(cr);

    // Main rotating rolled base snowball
    draw_shaded_snowball(cr, cur_x, y1, r1, st->drag_roll_angle, 1.2f, 0.96f);

    // Middle ball smoothly emerges as gathered snow grows (8.5 -> 16.0+)
    if (g > 8.5f) {
        float grow2 = clamp01f((g - 8.5f) / 6.0f);
        float r2 = fminf(4.2f + (g - 8.5f) * 0.24f, 8.5f) * ease_out_back_soft(grow2);
        float y2 = y1 - (r1 + r2 - 2.0f);
        draw_shaded_snowball(cr, cur_x, y2, r2, -st->drag_roll_angle * 0.65f, 1.1f, clamp01f(grow2 * 1.5f));

        // Head ball smoothly emerges as gathered snow grows (17.5 -> 25.0+)
        if (g > 17.5f) {
            float grow3 = clamp01f((g - 17.5f) / 6.0f);
            float r3 = fminf(3.0f + (g - 17.5f) * 0.20f, 5.5f) * ease_out_back_soft(grow3);
            float y3 = y2 - (r2 + r3 - 2.0f);
            draw_shaded_snowball(cr, cur_x, y3, r3, st->drag_roll_angle * 0.45f, 1.0f, clamp01f(grow3 * 1.5f));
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

    // --- Pass 2.4: Decorated Christmas Trees with Gifts ---
    for (int t = 0; t < MAX_TREES; t++) {
        if (st->trees[t].active) {
            draw_christmas_tree(cr, &st->trees[t], bar_y, st->elapsed_time);
        }
    }

    // --- Pass 2.45: Red & White New Year Firework Rockets ---
    for (int f = 0; f < MAX_FIREWORKS; f++) {
        if (st->fireworks[f].active) {
            draw_firework_rocket(cr, st, &st->fireworks[f], bar_y);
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
        draw_tractor_cached(cr, st);
    }

    // --- Pass 3.1: Exhaust Smoke Puffs (fast cached sprite blits) ---
    if (st->smoke_sprite) {
        for (int i = 0; i < MAX_SMOKE_PARTICLES; i++) {
            if (st->smoke[i].active) {
                SmokeParticle *sm = &st->smoke[i];
                double sc = ((double)sm->radius * 1.35) / 15.0;
                cairo_save(cr);
                cairo_translate(cr, (double)sm->x, (double)sm->y);
                cairo_scale(cr, sc, sc);
                cairo_set_source_surface(cr, st->smoke_sprite, -16.0, -16.0);
                cairo_paint_with_alpha(cr, (double)sm->alpha);
                cairo_restore(cr);
            }
        }
    }

    // --- Pass 3.2: Snow Spray Fountain Particles (fast cached sprite blits) ---
    for (int i = 0; i < MAX_SPRAY_PARTICLES; i++) {
        if (st->spray[i].active) {
            SprayParticle *sp = &st->spray[i];
            int idx = 0;
            if (sp->radius >= 4.0f) idx = 3;
            else if (sp->radius >= 3.2f) idx = 2;
            else if (sp->radius >= 2.4f) idx = 1;
            cairo_set_source_surface(cr, st->spray_sprites[idx], (double)(sp->x - 6.0f), (double)(sp->y - 6.0f));
            cairo_paint_with_alpha(cr, (double)sp->alpha);
        }
    }

    // --- Pass 3.3: Firework Bursts & Multi-Color Sparkling Trails ---
    draw_firework_effects(cr, st);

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

    // Check if user clicked on an idle New Year firework standing on the panel -> ignite & launch!
    int hit_fw = -1;
    float best_dx = 24.0f;
    for (int i = 0; i < MAX_FIREWORKS; i++) {
        FireworkRocket *fw = &st->fireworks[i];
        if (!fw->active || fw->phase != FW_IDLE) continue;
        float dx = fabsf(x - fw->x);
        if (dx <= best_dx && y >= inst->bar_y - 48.0f && y <= inst->bar_y + 12.0f) {
            best_dx = dx;
            hit_fw = i;
        }
    }
    if (hit_fw >= 0) {
        FireworkRocket *fw = &st->fireworks[hit_fw];
        ignite_firework(fw, inst->bar_y, g_config.firework_height);
        st->pointer_down = false;
        SSWI_LOG("Firework ignited by click at x=%.0f! Target burst y=%.0f (color #%d)",
                 fw->x, fw->target_explode_y, fw->burst_color_idx);
        return;
    }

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
    st->drag_roll_angle = 0.0f;
}

static void winter_on_pointer_motion(SeasonInstance *inst, float x, float y, double time) {
    WinterState *st = (WinterState*)inst->priv;
    if (!st || !st->pointer_down) return;

    float move_dx = x - st->drag_cur_x;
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

    // Roll preview snowball rotation proportional to drag distance
    float cur_r = fminf(4.0f + st->drag_snow_gathered * 0.26f, 13.0f);
    st->drag_roll_angle += move_dx / fmaxf(4.5f, cur_r);

    // Gently sway any planted Christmas tree brushed by cursor
    for (int t = 0; t < MAX_TREES; t++) {
        if (st->trees[t].active) {
            ChristmasTree *tr = &st->trees[t];
            if (fabsf(x - tr->x) < 28.0f && y > inst->bar_y - 76.0f) {
                float imp = move_dx * 0.14f;
                if (imp > 10.0f) imp = 10.0f;
                if (imp < -10.0f) imp = -10.0f;
                tr->wobble_vel += imp;
            }
        }
    }

    // Scoop snow along path as cursor drags horizontally
    if (st->bar_snow && inst->width > 0) {
        int x0 = (int)fminf(st->drag_last_x, x);
        int x1 = (int)fmaxf(st->drag_last_x, x);
        if (x0 < 0) x0 = 0;
        if (x1 >= inst->width) x1 = inst->width - 1;

        float scooped_step = 0.0f;
        for (int cx = x0; cx <= x1; cx++) {
            if (st->bar_snow[cx] > 0.2f) {
                float scoop = fminf(st->bar_snow[cx], 0.75f);
                st->bar_snow[cx] -= scoop;
                st->drag_snow_gathered += scoop;
                scooped_step += scoop;
            }
        }

        // Kick crisp rolling snow crumbs backward when scooping snow
        if (scooped_step > 0.35f && fabsf(move_dx) > 1.5f) {
            float kick_dir = (move_dx >= 0.0f) ? -1.0f : 1.0f;
            emit_custom_spray(st, x + kick_dir * 4.0f, inst->bar_y - 3.0f,
                              kick_dir * sswi_randf(1.2f, 3.2f), -sswi_randf(1.8f, 4.2f),
                              sswi_randf(1.6f, 2.8f), 0.45f, 0.85f);
        }
    }
}

static void spawn_snowman_at(WinterState *st, int width, float bar_y, float x, int dir, float size_factor) {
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
    if (best_slot < 0) return;

    Snowman *sm = &st->snowmen[best_slot];
    sm->active = true;
    sm->x = x;
    sm->y = bar_y;
    sm->dir = dir;
    sm->base_r = 13.0f * size_factor;
    sm->mid_r = 8.5f * size_factor;
    sm->head_r = 5.5f * size_factor;

    int clear_r = (int)(sm->base_r + 2.0f);
    for (int cx = (int)x - clear_r; cx <= (int)x + clear_r; cx++) {
        if (cx >= 0 && cx < width) {
            st->bar_snow[cx] = 0.0f;
        }
    }

    sm->wobble = 0.28f * (float)dir;
    sm->wobble_vel = 11.0f;
    sm->life = 0.0f;
    sm->max_life = 180.0f;
    sm->melt_ratio = 1.0f;
    sm->build_progress = 0.0f;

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

    for (int k = 0; k < 10; k++) {
        emit_custom_spray(st,
            sm->x + sswi_randf(-sm->base_r, sm->base_r),
            bar_y - 2.0f,
            sswi_randf(-3.0f, 3.0f),
            -sswi_randf(3.0f, 7.5f),
            sswi_randf(2.0f, 3.6f),
            0.65f, 0.88f);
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
        if (cfg->fountain_height == 0) {
            if (st->drag_snow_gathered > 0.0f && (int)x >= 0 && (int)x < inst->width) {
                st->bar_snow[(int)x] += st->drag_snow_gathered;
            }
            st->drag_snow_gathered = 0.0f;
            return;
        }

        // Action A: Upward Snow Splash / Fountain (ONLY where actual snow exists!)
        float min_x = st->drag_min_x - 18.0f;
        float max_x = st->drag_max_x + 18.0f;
        if (min_x < 0.0f) min_x = 0.0f;
        if (max_x > (float)inst->width) max_x = (float)inst->width;

        int ix0 = (int)min_x;
        int ix1 = (int)max_x;
        float snow_in_zone = 0.0f;
        float peak_snow = 0.0f;
        for (int cx = ix0; cx <= ix1; cx++) {
            if (cx >= 0 && cx < inst->width) {
                snow_in_zone += st->bar_snow[cx] * 0.5f;
                if (st->bar_snow[cx] > peak_snow) peak_snow = st->bar_snow[cx];
            }
        }

        float total_snow = st->drag_snow_gathered + snow_in_zone;
        if (total_snow < 4.0f || (peak_snow < 0.8f && st->drag_snow_gathered < 3.0f)) {
            if (st->drag_snow_gathered > 0.0f && (int)x >= 0 && (int)x < inst->width) {
                st->bar_snow[(int)x] += st->drag_snow_gathered;
            }
            st->drag_snow_gathered = 0.0f;
            return;
        }

        // Clear snowdrift in launched region
        for (int cx = ix0; cx <= ix1; cx++) {
            if (cx >= 0 && cx < inst->width) {
                st->bar_snow[cx] = fmaxf(0.0f, st->bar_snow[cx] - 16.0f);
            }
        }

        int n_particles = (int)(total_snow * 0.85f);
        if (n_particles < 12) n_particles = 12;
        if (n_particles > 100) n_particles = 100;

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
            float life = sswi_randf(2.8f, 4.0f);
            float alpha = sswi_randf(0.85f, 1.0f);
            emit_custom_spray(st, px, py, vx, vy, r, life, alpha);
        }
        st->drag_snow_gathered = 0.0f;
        SSWI_LOG("Snow flicked UP! Launched %d particles across x=[%.0f, %.0f] (level %d)",
                 n_particles, min_x, max_x, cfg->fountain_height);
    } else {
        // Action B: Horizontal drag without upward flick -> Assemble Snowman!
        if (st->drag_snow_gathered >= 8.0f) {
            float size_factor = 0.75f + fminf(st->drag_snow_gathered / 35.0f, 0.55f);
            spawn_snowman_at(st, inst->width, bar_y, x, (dx >= 0) ? 1 : -1, size_factor);
            SSWI_LOG("Built snowman at x=%.0f from gathered bar snow (size=%.2f, gathered=%.1f)",
                     x, size_factor, st->drag_snow_gathered);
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
        for (int t = 0; t < MAX_TREES; t++) {
            st->trees[t].active = false;
        }
        for (int f = 0; f < MAX_FIREWORKS; f++) {
            st->fireworks[f].active = false;
        }
        st->auto_firework_timer = sswi_randf(45.0f, 75.0f);
        st->auto_fw_batch_rem = 0;
        st->auto_fw_step_timer = 0.0f;
        st->auto_snowman_timer = sswi_randf(40.0f, 75.0f);
        SSWI_LOG("Snow cleared from navigation bar; snowmen, trees, and fireworks removed.");
    } else if (strcmp(action, "snowman") == 0) {
        spawn_snowman_at(st, inst->width, inst->bar_y, inst->width * 0.5f, 1, 1.0f);
        SSWI_LOG("Manual snowman spawned at center x=%.0f", inst->width * 0.5f);
    } else if (strcmp(action, "tree") == 0 || strcmp(action, "TREE") == 0) {
        int slot = -1;
        for (int t = 0; t < MAX_TREES; t++) {
            if (!st->trees[t].active) {
                slot = t;
                break;
            }
        }
        if (slot < 0) {
            slot = st->tree_head;
            st->tree_head = (st->tree_head + 1) % MAX_TREES;
        }

        float margin = 90.0f;
        float tx = inst->width * 0.30f;
        if (inst->width > 220) {
            for (int attempt = 0; attempt < 24; attempt++) {
                float cand = sswi_randf(margin, (float)inst->width - margin);
                bool clear = true;
                for (int t = 0; t < MAX_TREES; t++) {
                    if (st->trees[t].active && t != slot && fabsf(cand - st->trees[t].x) < 75.0f) {
                        clear = false;
                        break;
                    }
                }
                for (int s = 0; s < MAX_SNOWMEN; s++) {
                    if (st->snowmen[s].active && fabsf(cand - st->snowmen[s].x) < 55.0f) {
                        clear = false;
                        break;
                    }
                }
                tx = cand;
                if (clear) break;
            }
        }

        ChristmasTree *tr = &st->trees[slot];
        tr->active = true;
        tr->x = tx;
        tr->y = inst->bar_y;
        tr->scale = sswi_randf(0.94f, 1.08f);
        tr->grow_progress = 0.0f;
        tr->wobble = 0.18f;
        tr->wobble_vel = -6.0f;
        tr->light_phase = sswi_randf(0.0f, 6.28f);
        tr->seed = (uint32_t)rand();

        for (int k = 0; k < 14; k++) {
            emit_custom_spray(st,
                tr->x + sswi_randf(-18.0f, 18.0f),
                inst->bar_y - sswi_randf(4.0f, 36.0f),
                sswi_randf(-3.5f, 3.5f),
                -sswi_randf(3.0f, 8.0f),
                sswi_randf(1.8f, 3.2f),
                0.75f, 0.90f);
        }
        SSWI_LOG("Decorated Christmas tree with gifts planted at x=%.0f!", tr->x);
    } else if (strcmp(action, "firework") == 0 || strcmp(action, "FIREWORK") == 0) {
        FireworkRocket *fw = spawn_firework_on_bar(st, inst->width, inst->bar_y);
        SSWI_LOG("Red-white New Year firework placed on bar at x=%.0f!", fw->x);
    }
}

static void winter_destroy(SeasonInstance *inst) {
    if (!inst) return;
    WinterState *st = (WinterState*)inst->priv;
    if (st) {
        for (int k = 0; k < 3; k++) {
            if (st->flake_sprites[k]) cairo_surface_destroy(st->flake_sprites[k]);
        }
        if (st->tractor_body_sprite) cairo_surface_destroy(st->tractor_body_sprite);
        if (st->tractor_wheel_rear) cairo_surface_destroy(st->tractor_wheel_rear);
        if (st->tractor_wheel_front) cairo_surface_destroy(st->tractor_wheel_front);
        if (st->smoke_sprite) cairo_surface_destroy(st->smoke_sprite);
        for (int k = 0; k < 4; k++) {
            if (st->spray_sprites[k]) cairo_surface_destroy(st->spray_sprites[k]);
        }
        if (st->firework_rocket_sprite) cairo_surface_destroy(st->firework_rocket_sprite);
        for (int c = 0; c < 6; c++) {
            if (st->fw_spark_sprites[c]) cairo_surface_destroy(st->fw_spark_sprites[c]);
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
