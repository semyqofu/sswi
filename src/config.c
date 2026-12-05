#include "config.h"
#include <glib.h>
#include <glib/gstdio.h>

AppConfig g_config;
static char s_config_path[512] = {0};

const char* config_get_path(void) {
    if (s_config_path[0] != '\0') {
        return s_config_path;
    }
    const char *config_dir = g_get_user_config_dir();
    g_snprintf(s_config_path, sizeof(s_config_path), "%s/sswi/config.ini", config_dir);
    return s_config_path;
}

void config_apply_density(AppConfig *cfg, int density) {
    if (density < 1) density = 1;
    if (density > 6) density = 6;
    cfg->density = density;
    switch (density) {
        case 1: // Minimal / Zen
            cfg->max_flakes = 25;
            break;
        case 2: // Very Light
            cfg->max_flakes = 50;
            break;
        case 3: // Light
            cfg->max_flakes = 100;
            break;
        case 4: // Medium
            cfg->max_flakes = 200;
            break;
        case 5: // Heavy
            cfg->max_flakes = 400;
            break;
        case 6: // Blizzard
            cfg->max_flakes = 800;
            break;
    }
}

void config_set_exact_flakes(AppConfig *cfg, int flakes) {
    if (flakes < 5) flakes = 5;
    if (flakes > 1200) flakes = 1200;
    cfg->max_flakes = flakes;
    // Map to closest preset or 0 for custom
    if (flakes <= 35) cfg->density = 1;
    else if (flakes <= 75) cfg->density = 2;
    else if (flakes <= 150) cfg->density = 3;
    else if (flakes <= 300) cfg->density = 4;
    else if (flakes <= 600) cfg->density = 5;
    else cfg->density = 6;
}

void config_set_defaults(AppConfig *cfg) {
    cfg->enabled = true;
    strncpy(cfg->season, "winter", sizeof(cfg->season) - 1);
    cfg->season[sizeof(cfg->season) - 1] = '\0';
    config_apply_density(cfg, 3); // Light (100 flakes)
    cfg->wind = 0.6f;
    cfg->speed_factor = 1.0f;
    cfg->snow_accumulation = true;
    cfg->snow_max_height = 26.0f;
    cfg->snow_melt_rate = 0.02f; // Very slow natural settling, persists until tractor clears
    cfg->auto_tractor = true;
    cfg->auto_tractor_thresh = 18.0f;
    cfg->panel_height = 40; // Default to 40px
    cfg->panel_offset_y = 6.0f; // Shift down by 6px for rounded dock margin in end4pc
    cfg->panel_at_top = false;
    cfg->target_fps = 0; // 0 = Follow monitor native refresh rates (VSync, 60/100/144+ Hz)
    cfg->fountain_height = 2; // 0=Off, 1=Low(~150px), 2=Medium(~260px, Default), 3=High(~420px), 4=Max(~600px)
    cfg->foliage_bed = true; // Default to having a soft organic bed under petals/leaves on dock
    cfg->autumn_rain = false;
    cfg->autumn_leaves = true;
    cfg->summer_mode = 0; // 0: Balanced (meadow + fireflies)
    cfg->firework_height = 2; // 1: Low, 2: Medium (~380px), 3: High, 4: Max
    cfg->auto_fireworks = true;
    cfg->auto_snowmen = true;
}

bool config_load(AppConfig *cfg) {
    config_set_defaults(cfg);

    const char *path = config_get_path();
    if (!g_file_test(path, G_FILE_TEST_EXISTS)) {
        config_save(cfg);
        return true;
    }

    GKeyFile *kf = g_key_file_new();
    GError *error = NULL;
    if (!g_key_file_load_from_file(kf, path, G_KEY_FILE_NONE, &error)) {
        SSWI_WARN("Failed to load config from %s: %s", path, error ? error->message : "unknown");
        if (error) g_error_free(error);
        g_key_file_free(kf);
        return false;
    }

    const char *grp = "general";
    if (g_key_file_has_group(kf, grp)) {
        if (g_key_file_has_key(kf, grp, "enabled", NULL))
            cfg->enabled = g_key_file_get_boolean(kf, grp, "enabled", NULL);
        if (g_key_file_has_key(kf, grp, "season", NULL)) {
            char *s = g_key_file_get_string(kf, grp, "season", NULL);
            if (s) {
                strncpy(cfg->season, s, sizeof(cfg->season) - 1);
                g_free(s);
            }
        }
        if (g_key_file_has_key(kf, grp, "density", NULL))
            config_apply_density(cfg, g_key_file_get_integer(kf, grp, "density", NULL));
        if (g_key_file_has_key(kf, grp, "max_flakes", NULL))
            cfg->max_flakes = g_key_file_get_integer(kf, grp, "max_flakes", NULL);
        if (g_key_file_has_key(kf, grp, "wind", NULL))
            cfg->wind = (float)g_key_file_get_double(kf, grp, "wind", NULL);
        if (g_key_file_has_key(kf, grp, "speed_factor", NULL))
            cfg->speed_factor = (float)g_key_file_get_double(kf, grp, "speed_factor", NULL);
        if (g_key_file_has_key(kf, grp, "snow_accumulation", NULL))
            cfg->snow_accumulation = g_key_file_get_boolean(kf, grp, "snow_accumulation", NULL);
        if (g_key_file_has_key(kf, grp, "snow_max_height", NULL))
            cfg->snow_max_height = (float)g_key_file_get_double(kf, grp, "snow_max_height", NULL);
        if (g_key_file_has_key(kf, grp, "snow_melt_rate", NULL))
            cfg->snow_melt_rate = (float)g_key_file_get_double(kf, grp, "snow_melt_rate", NULL);
        if (g_key_file_has_key(kf, grp, "auto_tractor", NULL))
            cfg->auto_tractor = g_key_file_get_boolean(kf, grp, "auto_tractor", NULL);
        if (g_key_file_has_key(kf, grp, "auto_tractor_thresh", NULL))
            cfg->auto_tractor_thresh = (float)g_key_file_get_double(kf, grp, "auto_tractor_thresh", NULL);
        if (g_key_file_has_key(kf, grp, "panel_height", NULL))
            cfg->panel_height = g_key_file_get_integer(kf, grp, "panel_height", NULL);
        if (g_key_file_has_key(kf, grp, "panel_offset_y", NULL))
            cfg->panel_offset_y = (float)g_key_file_get_double(kf, grp, "panel_offset_y", NULL);
        if (g_key_file_has_key(kf, grp, "panel_at_top", NULL))
            cfg->panel_at_top = g_key_file_get_boolean(kf, grp, "panel_at_top", NULL);
        if (g_key_file_has_key(kf, grp, "target_fps", NULL))
            cfg->target_fps = g_key_file_get_integer(kf, grp, "target_fps", NULL);
        if (g_key_file_has_key(kf, grp, "fountain_height", NULL))
            cfg->fountain_height = g_key_file_get_integer(kf, grp, "fountain_height", NULL);
        if (g_key_file_has_key(kf, grp, "foliage_bed", NULL))
            cfg->foliage_bed = g_key_file_get_boolean(kf, grp, "foliage_bed", NULL);
        if (g_key_file_has_key(kf, grp, "autumn_rain", NULL))
            cfg->autumn_rain = g_key_file_get_boolean(kf, grp, "autumn_rain", NULL);
        if (g_key_file_has_key(kf, grp, "autumn_leaves", NULL))
            cfg->autumn_leaves = g_key_file_get_boolean(kf, grp, "autumn_leaves", NULL);
        if (!cfg->autumn_rain && !cfg->autumn_leaves) {
            cfg->autumn_leaves = true;
        }
        if (g_key_file_has_key(kf, grp, "summer_mode", NULL)) {
            cfg->summer_mode = g_key_file_get_integer(kf, grp, "summer_mode", NULL);
            if (cfg->summer_mode < 0 || cfg->summer_mode > 2) cfg->summer_mode = 0;
        }
        if (g_key_file_has_key(kf, grp, "firework_height", NULL)) {
            cfg->firework_height = g_key_file_get_integer(kf, grp, "firework_height", NULL);
            if (cfg->firework_height < 1 || cfg->firework_height > 4) cfg->firework_height = 2;
        }
        if (g_key_file_has_key(kf, grp, "auto_fireworks", NULL))
            cfg->auto_fireworks = g_key_file_get_boolean(kf, grp, "auto_fireworks", NULL);
        if (g_key_file_has_key(kf, grp, "auto_snowmen", NULL))
            cfg->auto_snowmen = g_key_file_get_boolean(kf, grp, "auto_snowmen", NULL);
    }

    g_key_file_free(kf);
    SSWI_LOG("Loaded configuration from %s", path);
    return true;
}

bool config_save(const AppConfig *cfg) {
    const char *path = config_get_path();
    char *dir = g_path_get_dirname(path);
    g_mkdir_with_parents(dir, 0755);
    g_free(dir);

    GKeyFile *kf = g_key_file_new();
    const char *grp = "general";
    g_key_file_set_boolean(kf, grp, "enabled", cfg->enabled);
    g_key_file_set_string(kf, grp, "season", cfg->season);
    g_key_file_set_integer(kf, grp, "density", cfg->density);
    g_key_file_set_integer(kf, grp, "max_flakes", cfg->max_flakes);
    g_key_file_set_double(kf, grp, "wind", (double)cfg->wind);
    g_key_file_set_double(kf, grp, "speed_factor", (double)cfg->speed_factor);
    g_key_file_set_boolean(kf, grp, "snow_accumulation", cfg->snow_accumulation);
    g_key_file_set_double(kf, grp, "snow_max_height", (double)cfg->snow_max_height);
    g_key_file_set_double(kf, grp, "snow_melt_rate", (double)cfg->snow_melt_rate);
    g_key_file_set_boolean(kf, grp, "auto_tractor", cfg->auto_tractor);
    g_key_file_set_double(kf, grp, "auto_tractor_thresh", (double)cfg->auto_tractor_thresh);
    g_key_file_set_integer(kf, grp, "panel_height", cfg->panel_height);
    g_key_file_set_double(kf, grp, "panel_offset_y", (double)cfg->panel_offset_y);
    g_key_file_set_boolean(kf, grp, "panel_at_top", cfg->panel_at_top);
    g_key_file_set_integer(kf, grp, "target_fps", cfg->target_fps);
    g_key_file_set_integer(kf, grp, "fountain_height", cfg->fountain_height);
    g_key_file_set_boolean(kf, grp, "foliage_bed", cfg->foliage_bed);
    g_key_file_set_boolean(kf, grp, "autumn_rain", cfg->autumn_rain);
    g_key_file_set_boolean(kf, grp, "autumn_leaves", cfg->autumn_leaves);
    g_key_file_set_integer(kf, grp, "summer_mode", cfg->summer_mode);
    g_key_file_set_integer(kf, grp, "firework_height", cfg->firework_height);
    g_key_file_set_boolean(kf, grp, "auto_fireworks", cfg->auto_fireworks);
    g_key_file_set_boolean(kf, grp, "auto_snowmen", cfg->auto_snowmen);

    GError *error = NULL;
    if (!g_key_file_save_to_file(kf, path, &error)) {
        SSWI_WARN("Failed to save config to %s: %s", path, error ? error->message : "unknown");
        if (error) g_error_free(error);
        g_key_file_free(kf);
        return false;
    }

    g_key_file_free(kf);
    SSWI_LOG("Saved configuration to %s", path);
    return true;
}
