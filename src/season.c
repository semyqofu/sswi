#include "season.h"
#include <string.h>

const SeasonOps* season_get_ops(const char *name) {
    if (!name || strcmp(name, "winter") == 0) {
        return &g_winter_ops;
    }
    if (strcmp(name, "spring") == 0) {
        return &g_spring_ops;
    }
    if (strcmp(name, "summer") == 0) {
        return &g_summer_ops;
    }
    if (strcmp(name, "autumn") == 0 || strcmp(name, "fall") == 0) {
        return &g_autumn_ops;
    }
    return &g_winter_ops;
}

#define MAX_RIBBON_PTS 72

/* Fill a closed variable-width air-stream ribbon along centerline samples */
static void draw_tapered_ribbon(cairo_t *cr, const double *px, const double *py, int n,
                                double max_half_w, double r1, double g1, double b1, double a1,
                                double r2, double g2, double b2, double a2) {
    if (n < 3) return;
    if (n > MAX_RIBBON_PTS) n = MAX_RIBBON_PTS;

    double ux[MAX_RIBBON_PTS], uy[MAX_RIBBON_PTS], lx[MAX_RIBBON_PTS], ly[MAX_RIBBON_PTS];
    double min_x = px[0], max_x = px[0];

    for (int i = 0; i < n; i++) {
        if (px[i] < min_x) min_x = px[i];
        if (px[i] > max_x) max_x = px[i];

        double tx, ty;
        if (i == 0) {
            tx = px[1] - px[0];
            ty = py[1] - py[0];
        } else if (i == n - 1) {
            tx = px[n - 1] - px[n - 2];
            ty = py[n - 1] - py[n - 2];
        } else {
            tx = px[i + 1] - px[i - 1];
            ty = py[i + 1] - py[i - 1];
        }
        double len = sqrt(tx * tx + ty * ty);
        double nx = (len > 1e-6) ? (-ty / len) : 0.0;
        double ny = (len > 1e-6) ? (tx / len) : -1.0;

        double t = (double)i / (double)(n - 1);
        double profile = pow(sin(t * M_PI), 0.72) * (1.0 - 0.35 * t);
        double hw = max_half_w * profile;

        ux[i] = px[i] + nx * hw;
        uy[i] = py[i] + ny * hw;
        lx[i] = px[i] - nx * hw;
        ly[i] = py[i] - ny * hw;
    }

    if (max_x - min_x < 4.0) max_x = min_x + 4.0;

    cairo_pattern_t *grad = cairo_pattern_create_linear(min_x, 0.0, max_x, 0.0);
    cairo_pattern_add_color_stop_rgba(grad, 0.0, r1, g1, b1, 0.0);
    cairo_pattern_add_color_stop_rgba(grad, 0.25, r1, g1, b1, a1);
    cairo_pattern_add_color_stop_rgba(grad, 0.65, r2, g2, b2, a2);
    cairo_pattern_add_color_stop_rgba(grad, 0.90, r2, g2, b2, a2 * 0.85);
    cairo_pattern_add_color_stop_rgba(grad, 1.0, r2, g2, b2, a2 * 0.35);

    cairo_new_path(cr);
    cairo_move_to(cr, ux[0], uy[0]);
    for (int i = 1; i < n; i++) {
        cairo_line_to(cr, ux[i], uy[i]);
    }
    for (int i = n - 1; i >= 0; i--) {
        cairo_line_to(cr, lx[i], ly[i]);
    }
    cairo_close_path(cr);
    cairo_set_source(cr, grad);
    cairo_fill(cr);
    cairo_pattern_destroy(grad);
}

/* Sample a C1-continuous wind streamline ending in a tight curling eddy spiral */
static void sample_spiral_wind_path(double *ox, double *oy, int n,
                                    double x0, double y0, double cx, double cy,
                                    double spiral_r, double turns, double phase_wave, double wave_amp) {
    int n_bez = (int)(n * 0.52);
    if (n_bez < 6) n_bez = 6;

    /* Spiral mouth is bottom of circle (cx, cy + spiral_r) moving +X initially */
    double sx = cx;
    double sy = cy + spiral_r;
    double x1 = x0 + (sx - x0) * 0.45;
    double y1 = y0 - wave_amp * 0.4 + sin(phase_wave) * wave_amp;
    double x2 = sx - spiral_r * 2.2;
    double y2 = sy;

    for (int i = 0; i < n; i++) {
        if (i <= n_bez) {
            double u = (double)i / (double)n_bez;
            double mu = 1.0 - u;
            ox[i] = mu * mu * mu * x0 + 3.0 * mu * mu * u * x1 + 3.0 * mu * u * u * x2 + u * u * u * sx;
            oy[i] = mu * mu * mu * y0 + 3.0 * mu * mu * u * y1 + 3.0 * mu * u * u * y2 + u * u * u * sy;
            oy[i] += sin(u * M_PI) * cos(phase_wave + u * 3.0) * (wave_amp * 0.4);
        } else {
            double v = (double)(i - n_bez) / (double)(n - 1 - n_bez);
            double theta = (M_PI * 0.5) - v * turns * (2.0 * M_PI);
            double r = spiral_r * (1.0 - 0.85 * pow(v, 0.85));
            ox[i] = cx + cos(theta) * r;
            oy[i] = cy + sin(theta) * r;
        }
    }
}

/* Sample a fast ground-skimming cubic wind streamline */
static void sample_bezier_wind_path(double *ox, double *oy, int n,
                                    double x0, double y0, double x1, double y1,
                                    double x2, double y2, double x3, double y3,
                                    double phase_wave, double wave_amp) {
    for (int i = 0; i < n; i++) {
        double u = (double)i / (double)(n - 1);
        double mu = 1.0 - u;
        ox[i] = mu * mu * mu * x0 + 3.0 * mu * mu * u * x1 + 3.0 * mu * u * u * x2 + u * u * u * x3;
        oy[i] = mu * mu * mu * y0 + 3.0 * mu * mu * u * y1 + 3.0 * mu * u * u * y2 + u * u * u * y3;
        oy[i] += sin(u * M_PI) * sin(phase_wave + u * 4.2) * wave_amp;
    }
}

void season_render_wind_gust_themed(cairo_t *cr, float sweep_x, float bar_y, float phase, float dir, int theme) {
    cairo_save(cr);
    cairo_translate(cr, (double)sweep_x, (double)bar_y);
    if (dir < 0.0f) {
        cairo_scale(cr, -1.0, 1.0);
    }

    double ph = (double)phase;

    // Color theme palette:
    // 0: Spring (sakura breeze mist)
    // 1: Autumn (golden warm gale)
    // 2: Summer (sunlit meadow breeze: warm honey mist + fresh mint/gold tint)
    double mist_r = 0.94, mist_g = 0.97, mist_b = 1.00;
    double tint_r = 1.00, tint_g = 0.78, tint_b = 0.89;
    if (theme == SSWI_GUST_AUTUMN) {
        mist_r = 1.00; mist_g = 0.92; mist_b = 0.74;
        tint_r = 1.00; tint_g = 0.68; tint_b = 0.28;
    } else if (theme == SSWI_GUST_SUMMER) {
        mist_r = 0.96; mist_g = 1.00; mist_b = 0.84;
        tint_r = 0.98; tint_g = 0.86; tint_b = 0.34;
    }

    // 1. Volumetric Atmospheric Air-Wave Envelope (soft stretched radial mist clouds)
    cairo_save(cr);
    cairo_translate(cr, -42.0, -24.0);
    cairo_scale(cr, 3.2, 0.65);
    cairo_pattern_t *cloud1 = cairo_pattern_create_radial(0.0, 0.0, 2.0, 0.0, 0.0, 62.0);
    cairo_pattern_add_color_stop_rgba(cloud1, 0.0, mist_r, mist_g, mist_b, 0.12);
    cairo_pattern_add_color_stop_rgba(cloud1, 0.45, tint_r, tint_g, tint_b, 0.06);
    cairo_pattern_add_color_stop_rgba(cloud1, 0.78, tint_r, tint_g, tint_b, 0.015);
    cairo_pattern_add_color_stop_rgba(cloud1, 1.0, tint_r, tint_g, tint_b, 0.0);
    cairo_set_source(cr, cloud1);
    cairo_arc(cr, 0.0, 0.0, 62.0, 0.0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(cloud1);
    cairo_restore(cr);

    cairo_save(cr);
    cairo_translate(cr, 24.0, -38.0 + sin(ph * 0.7) * 4.0);
    cairo_scale(cr, 2.1, 0.85);
    cairo_pattern_t *cloud2 = cairo_pattern_create_radial(0.0, 0.0, 2.0, 0.0, 0.0, 48.0);
    cairo_pattern_add_color_stop_rgba(cloud2, 0.0, 1.0, 1.0, 1.0, 0.11);
    cairo_pattern_add_color_stop_rgba(cloud2, 0.45, tint_r, tint_g, tint_b, 0.05);
    cairo_pattern_add_color_stop_rgba(cloud2, 0.78, tint_r, tint_g, tint_b, 0.012);
    cairo_pattern_add_color_stop_rgba(cloud2, 1.0, tint_r, tint_g, tint_b, 0.0);
    cairo_set_source(cr, cloud2);
    cairo_arc(cr, 0.0, 0.0, 48.0, 0.0, 2.0 * M_PI);
    cairo_fill(cr);
    cairo_pattern_destroy(cloud2);
    cairo_restore(cr);

    // 2. Layered Tapered Aerodynamic Ribbons + Smooth Spiraling Vortex Eddies
    double px[MAX_RIBBON_PTS], py[MAX_RIBBON_PTS];

    // Ribbon A: Main sweeping eddy curling smoothly into a classic wind spiral
    sample_spiral_wind_path(px, py, 68,
                            -175.0, -5.0 + sin(ph) * 2.5,
                            46.0 + cos(ph * 0.6) * 5.0, -34.0 + sin(ph * 0.8) * 3.5,
                            18.5 + sin(ph * 0.9) * 2.0, 1.32, ph, 4.2);
    draw_tapered_ribbon(cr, px, py, 68, 4.4,
                        mist_r, mist_g, mist_b, 0.34,
                        1.0, 0.98, 0.98, 0.50);
    draw_tapered_ribbon(cr, px, py, 68, 1.4,
                        1.0, 1.0, 1.0, 0.42,
                        tint_r, tint_g, tint_b, 0.58);

    // Ribbon B: High sweeping upper spiral catching lofted petals/leaves
    sample_spiral_wind_path(px, py, 64,
                            -140.0, -28.0 + cos(ph * 0.9) * 3.0,
                            12.0 + sin(ph * 0.7) * 5.0, -64.0 + cos(ph) * 4.0,
                            14.5, 1.25, ph + 1.4, 3.6);
    draw_tapered_ribbon(cr, px, py, 64, 3.4,
                        tint_r, tint_g, tint_b, 0.28,
                        1.0, 0.98, 0.96, 0.44);
    draw_tapered_ribbon(cr, px, py, 64, 1.1,
                        1.0, 1.0, 1.0, 0.36,
                        1.0, 1.0, 1.0, 0.54);

    // Ribbon C: Fast low ground-skimming air blast clearing the dock edge
    sample_bezier_wind_path(px, py, 36,
                            -225.0, -7.0,
                            -120.0, -15.0 + sin(ph * 1.2) * 3.5,
                            -10.0, -3.0,
                            82.0, -13.0 + cos(ph) * 3.0,
                            ph + 0.8, 3.0);
    draw_tapered_ribbon(cr, px, py, 36, 3.6,
                        mist_r, mist_g, mist_b, 0.26,
                        tint_r, tint_g, tint_b, 0.42);
    draw_tapered_ribbon(cr, px, py, 36, 1.1,
                        1.0, 1.0, 1.0, 0.36,
                        1.0, 1.0, 1.0, 0.48);

    // Ribbon D: Forward leading air lip curving smoothly forward
    sample_bezier_wind_path(px, py, 32,
                            -85.0, -22.0,
                            -15.0, -44.0 + sin(ph * 0.85) * 4.0,
                            45.0, -50.0,
                            96.0, -28.0,
                            ph + 2.1, 3.2);
    draw_tapered_ribbon(cr, px, py, 32, 2.5,
                        tint_r, tint_g, tint_b, 0.24,
                        1.0, 1.0, 1.0, 0.38);

    // 3. Sharp Aerodynamic Speed Streaks trailing behind the gust head
    for (int s = 0; s < 5; s++) {
        double sx = -195.0 + s * 36.0 + sin(ph * 1.4 + s) * 14.0;
        double sy = -10.0 - s * 11.0 + cos(ph * 1.1 + s * 1.7) * 4.0;
        double slen = 42.0 + (s % 3) * 18.0;
        sample_bezier_wind_path(px, py, 14,
                                sx, sy,
                                sx + slen * 0.35, sy - 2.5,
                                sx + slen * 0.70, sy + 1.5,
                                sx + slen, sy - 2.0,
                                ph + s, 1.4);
        draw_tapered_ribbon(cr, px, py, 14, 1.15,
                            1.0, 1.0, 1.0, 0.28,
                            tint_r, tint_g, tint_b, 0.40);
    }

    // 4. Swirling Micro-Foliage Flecks (genuine mini petals / dry leaf shards) + Glowing Motes
    for (int m = 0; m < 10; m++) {
        double m_ang = ph * (1.8 + (m % 3) * 0.35) + m * 0.628;
        double orbit_x = -20.0 + sin(m_ang * 0.5 + m) * 75.0 + cos(m_ang) * 22.0;
        double orbit_y = -30.0 - (m % 4) * 10.0 + sin(m_ang) * 16.0;

        // Soft glowing dust / pollen mote
        if (m % 2 == 0) {
            cairo_pattern_t *mote = cairo_pattern_create_radial(orbit_x, orbit_y, 0.2, orbit_x, orbit_y, 4.2);
            cairo_pattern_add_color_stop_rgba(mote, 0.0, 1.0, 1.0, 0.96, 0.75);
            cairo_pattern_add_color_stop_rgba(mote, 0.45, tint_r, tint_g, tint_b, 0.38);
            cairo_pattern_add_color_stop_rgba(mote, 1.0, tint_r, tint_g, tint_b, 0.0);
            cairo_set_source(cr, mote);
            cairo_arc(cr, orbit_x, orbit_y, 4.2, 0.0, 2.0 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(mote);
        } else {
            // Crisp miniature swirling petal (spring) or curved leaf shard (autumn)
            cairo_save(cr);
            cairo_translate(cr, orbit_x, orbit_y);
            cairo_rotate(cr, m_ang * 1.4);
            double sc = 0.75 + 0.35 * cos(ph * 2.2 + m);
            cairo_scale(cr, 1.0, fabs(sc) < 0.25 ? 0.25 : sc);

            if (theme == SSWI_GUST_SPRING) {
                // Miniature curved sakura petal
                cairo_move_to(cr, 0.0, 3.0);
                cairo_curve_to(cr, -2.8, 1.5, -3.2, -1.5, -1.2, -3.5);
                cairo_line_to(cr, 0.0, -2.3);
                cairo_line_to(cr, 1.2, -3.5);
                cairo_curve_to(cr, 3.2, -1.5, 2.8, 1.5, 0.0, 3.0);
                cairo_close_path(cr);
                cairo_set_source_rgba(cr, 1.0, 0.76, 0.87, 0.85);
                cairo_fill(cr);
            } else if (theme == SSWI_GUST_SUMMER) {
                if (m % 4 == 1) {
                    // Miniature dandelion parachute seed
                    cairo_set_source_rgba(cr, 1.0, 0.99, 0.92, 0.90);
                    cairo_set_line_width(cr, 0.75);
                    cairo_move_to(cr, 0.0, 3.5);
                    cairo_line_to(cr, 0.0, -0.5);
                    cairo_move_to(cr, 0.0, -0.5);
                    cairo_line_to(cr, -3.0, -3.2);
                    cairo_move_to(cr, 0.0, -0.5);
                    cairo_line_to(cr, 0.0, -3.8);
                    cairo_move_to(cr, 0.0, -0.5);
                    cairo_line_to(cr, 3.0, -3.2);
                    cairo_stroke(cr);
                    cairo_set_source_rgba(cr, 0.88, 0.74, 0.42, 0.95);
                    cairo_arc(cr, 0.0, 3.6, 0.9, 0.0, 2.0 * M_PI);
                    cairo_fill(cr);
                } else {
                    // Crisp green grass blade / white daisy petal
                    cairo_move_to(cr, -4.5, 0.0);
                    cairo_curve_to(cr, -1.0, -2.2, 2.0, -1.8, 4.5, 0.2);
                    cairo_curve_to(cr, 1.5, 1.6, -1.5, 1.4, -4.5, 0.0);
                    cairo_close_path(cr);
                    if (m % 4 == 3) {
                        cairo_set_source_rgba(cr, 1.0, 0.98, 0.88, 0.88);
                    } else {
                        cairo_set_source_rgba(cr, 0.56, 0.90, 0.36, 0.85);
                    }
                    cairo_fill(cr);
                }
            } else {
                // Miniature curved autumn leaf shard
                cairo_move_to(cr, -4.2, 0.2);
                cairo_curve_to(cr, -1.2, -3.0, 2.0, -2.5, 4.2, -0.4);
                cairo_curve_to(cr, 1.8, 2.4, -1.5, 2.2, -4.2, 0.2);
                cairo_close_path(cr);
                if (m % 3 == 1) {
                    cairo_set_source_rgba(cr, 0.96, 0.42, 0.14, 0.85);
                } else {
                    cairo_set_source_rgba(cr, 0.98, 0.72, 0.16, 0.85);
                }
                cairo_fill(cr);
            }
            cairo_restore(cr);
        }
    }

    cairo_restore(cr);
}

void season_render_wind_gust(cairo_t *cr, float sweep_x, float bar_y, float phase, float dir, bool is_spring) {
    season_render_wind_gust_themed(cr, sweep_x, bar_y, phase, dir, is_spring ? SSWI_GUST_SPRING : SSWI_GUST_AUTUMN);
}

void season_render_foliage_bed_tile(cairo_t *cr, const float *bar_heights, int bar_len,
                                    cairo_surface_t *bed_tile, float bar_y, int width, float alpha,
                                    double sh_r, double sh_g, double sh_b) {
    if (!bar_heights || !bed_tile || width <= 0 || bar_len <= 0) return;

    float max_h = 0.0f;
    for (int x = 0; x < width && x < bar_len; x += 12) {
        if (bar_heights[x] > max_h) max_h = bar_heights[x];
    }
    if (max_h <= 0.15f) return;

    cairo_save(cr);

    cairo_new_path(cr);
    cairo_move_to(cr, 0.0, (double)(bar_y + 4.0f));
    for (int x = 0; x <= width; x += 4) {
        int idx = (x < bar_len) ? x : (bar_len - 1);
        float h = (idx >= 0) ? bar_heights[idx] : 0.0f;
        float top_y = (h <= 0.1f) ? (bar_y + 4.0f) : (bar_y - fminf(24.0f, h * 3.6f + 2.5f));
        cairo_line_to(cr, (double)x, (double)top_y);
    }
    cairo_line_to(cr, (double)width, (double)(bar_y + 4.0f));
    cairo_close_path(cr);
    cairo_clip(cr);

    cairo_pattern_t *sh = cairo_pattern_create_linear(0.0, (double)(bar_y - 2.0f), 0.0, (double)(bar_y + 4.0f));
    cairo_pattern_add_color_stop_rgba(sh, 0.0, sh_r, sh_g, sh_b, 0.0);
    cairo_pattern_add_color_stop_rgba(sh, 0.45, sh_r, sh_g, sh_b, (double)alpha * 0.24);
    cairo_pattern_add_color_stop_rgba(sh, 1.0, sh_r, sh_g, sh_b, 0.0);
    cairo_set_source(cr, sh);
    cairo_rectangle(cr, 0.0, (double)(bar_y - 2.0f), (double)width, 6.0);
    cairo_fill(cr);
    cairo_pattern_destroy(sh);

    cairo_set_source_surface(cr, bed_tile, 0.0, (double)(bar_y - 34.0f));
    cairo_pattern_set_extend(cairo_get_source(cr), CAIRO_EXTEND_REPEAT);
    cairo_paint_with_alpha(cr, (double)alpha);

    cairo_restore(cr);
}
