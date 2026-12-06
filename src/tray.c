#include "tray.h"
#include "layer.h"
#include "config.h"
#include "utils.h"

TrayManager g_tray_mgr = {0};

static void on_toggle_active(GtkCheckMenuItem *item, gpointer user_data) {
    gboolean active = gtk_check_menu_item_get_active(item);
    if (active != g_layer_mgr.enabled) {
        layer_manager_set_enabled(active);
        g_config.enabled = active;
        config_save(&g_config);
    }
}

static void on_season_changed(GtkRadioMenuItem *item, gpointer user_data) {
    if (!gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item))) return;
    const char *season_name = (const char*)user_data;
    if (strcmp(g_config.season, season_name) != 0) {
        layer_manager_set_season(season_name);
        SSWI_LOG("Season changed from tray to: %s", season_name);
    }
}

static void on_call_tractor(GtkMenuItem *item, gpointer user_data) {
    layer_manager_trigger_action("tractor");
}

static void on_spawn_snowman(GtkMenuItem *item, gpointer user_data) {
    layer_manager_trigger_action("snowman");
}

static void on_plant_tree(GtkMenuItem *item, gpointer user_data) {
    layer_manager_trigger_action("tree");
}

static gboolean tray_rebuild_idle_cb(gpointer user_data);

static void on_spawn_firework(GtkMenuItem *item, gpointer user_data) {
    layer_manager_trigger_action("firework");
}

static void on_firework_height_changed(GtkRadioMenuItem *item, gpointer user_data) {
    if (!gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item))) return;
    int fh = GPOINTER_TO_INT(user_data);
    if (fh < 1) fh = 1;
    if (fh > 4) fh = 4;
    if (g_config.firework_height == fh) return;
    g_config.firework_height = fh;
    config_save(&g_config);
    SSWI_LOG("Firework explosion height level set to: %d", fh);
    g_idle_add(tray_rebuild_idle_cb, NULL);
}

static void on_clear_action(GtkMenuItem *item, gpointer user_data) {
    layer_manager_trigger_action("clear");
}

static void on_spring_breeze(GtkMenuItem *item, gpointer user_data) {
    layer_manager_trigger_action("breeze");
}

static void on_spring_bloom(GtkMenuItem *item, gpointer user_data) {
    layer_manager_trigger_action("bloom");
}

static void on_summer_swarm(GtkMenuItem *item, gpointer user_data) {
    layer_manager_trigger_action("swarm");
}

static void on_summer_bloom(GtkMenuItem *item, gpointer user_data) {
    layer_manager_trigger_action("bloom");
}

static void on_autumn_gust(GtkMenuItem *item, gpointer user_data) {
    layer_manager_trigger_action("gust");
}

static void on_density_changed(GtkRadioMenuItem *item, gpointer user_data) {
    if (!gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item))) return;
    int density = GPOINTER_TO_INT(user_data);
    config_apply_density(&g_config, density);
    config_save(&g_config);
    SSWI_LOG("Density changed to: %d (%d particles)", density, g_config.max_flakes);
}

static void on_wind_changed(GtkRadioMenuItem *item, gpointer user_data) {
    if (!gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item))) return;
    int wind_idx = GPOINTER_TO_INT(user_data);
    float wind_vals[] = {0.0f, 0.6f, 1.4f, 2.5f};
    if (wind_idx >= 0 && wind_idx < 4) {
        g_config.wind = wind_vals[wind_idx];
        config_save(&g_config);
        SSWI_LOG("Wind changed to: %.2f", g_config.wind);
    }
}

static void on_speed_changed(GtkRadioMenuItem *item, gpointer user_data) {
    if (!gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item))) return;
    int speed_idx = GPOINTER_TO_INT(user_data);
    float speed_vals[] = {0.4f, 0.7f, 1.0f, 1.4f, 2.0f};
    if (speed_idx >= 0 && speed_idx < 5) {
        g_config.speed_factor = speed_vals[speed_idx];
        config_save(&g_config);
        SSWI_LOG("Speed factor changed to: %.2fx", g_config.speed_factor);
    }
}

static void on_toggle_accumulation(GtkCheckMenuItem *item, gpointer user_data) {
    g_config.snow_accumulation = gtk_check_menu_item_get_active(item);
    config_save(&g_config);
    SSWI_LOG("Dock accumulation: %s", g_config.snow_accumulation ? "ON" : "OFF");
}

static void on_toggle_foliage_bed(GtkCheckMenuItem *item, gpointer user_data) {
    g_config.foliage_bed = gtk_check_menu_item_get_active(item);
    config_save(&g_config);
    SSWI_LOG("Dock foliage bed: %s", g_config.foliage_bed ? "ON" : "OFF");
}

static gboolean tray_rebuild_idle_cb(gpointer user_data) {
    tray_rebuild_menu();
    return G_SOURCE_REMOVE;
}

static void on_autumn_mode_changed(GtkRadioMenuItem *item, gpointer user_data) {
    if (!gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item))) return;
    int mode = GPOINTER_TO_INT(user_data); // 0: leaves only, 1: rain + leaves, 2: rain only
    bool new_leaves = (mode != 2);
    bool new_rain = (mode != 0);
    if (g_config.autumn_leaves == new_leaves && g_config.autumn_rain == new_rain) return;
    g_config.autumn_leaves = new_leaves;
    g_config.autumn_rain = new_rain;
    config_save(&g_config);
    SSWI_LOG("Autumn weather mode changed: leaves=%s, rain=%s",
             new_leaves ? "ON" : "OFF", new_rain ? "ON" : "OFF");
    g_idle_add(tray_rebuild_idle_cb, NULL);
}

static void on_summer_mode_changed(GtkRadioMenuItem *item, gpointer user_data) {
    if (!gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item))) return;
    int mode = GPOINTER_TO_INT(user_data); // 0: balanced, 1: sunny meadow, 2: firefly night
    if (mode < 0 || mode > 2) mode = 0;
    if (g_config.summer_mode == mode) return;
    g_config.summer_mode = mode;
    config_save(&g_config);
    SSWI_LOG("Summer atmosphere mode changed to: %d", mode);
    g_idle_add(tray_rebuild_idle_cb, NULL);
}

static void on_toggle_auto_tractor(GtkCheckMenuItem *item, gpointer user_data) {
    g_config.auto_tractor = gtk_check_menu_item_get_active(item);
    config_save(&g_config);
    SSWI_LOG("Auto-tractor: %s", g_config.auto_tractor ? "ON" : "OFF");
}

static void on_toggle_auto_fireworks(GtkCheckMenuItem *item, gpointer user_data) {
    g_config.auto_fireworks = gtk_check_menu_item_get_active(item);
    config_save(&g_config);
    SSWI_LOG("Auto-fireworks: %s", g_config.auto_fireworks ? "ON" : "OFF");
}

static void on_toggle_auto_snowmen(GtkCheckMenuItem *item, gpointer user_data) {
    g_config.auto_snowmen = gtk_check_menu_item_get_active(item);
    config_save(&g_config);
    SSWI_LOG("Auto-snowmen: %s", g_config.auto_snowmen ? "ON" : "OFF");
}

static void on_snow_max_height_changed(GtkRadioMenuItem *item, gpointer user_data) {
    if (!gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item))) return;
    int max_h = GPOINTER_TO_INT(user_data);
    if (max_h < 6) max_h = 6;
    if (max_h > 150) max_h = 150;
    if ((int)roundf(g_config.snow_max_height) == max_h) return;
    g_config.snow_max_height = (float)max_h;
    g_config.auto_tractor_thresh = fmaxf(4.0f, roundf((float)max_h * 0.70f));
    config_save(&g_config);
    SSWI_LOG("Max snow drift height set to: %d px (auto-tractor thresh: %.0f px)",
             max_h, g_config.auto_tractor_thresh);
    g_idle_add(tray_rebuild_idle_cb, NULL);
}

static void on_fps_changed(GtkRadioMenuItem *item, gpointer user_data) {
    if (!gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item))) return;
    int fps_val = GPOINTER_TO_INT(user_data);
    g_config.target_fps = fps_val;
    config_save(&g_config);
    SSWI_LOG("Target FPS set to: %d", fps_val);
}

static void on_fountain_height_changed(GtkRadioMenuItem *item, gpointer user_data) {
    if (!gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item))) return;
    int h = GPOINTER_TO_INT(user_data);
    g_config.fountain_height = h;
    config_save(&g_config);
    SSWI_LOG("Fountain flight height set to level %d", h);
}

static void on_panel_offset_changed(GtkRadioMenuItem *item, gpointer user_data) {
    if (!gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item))) return;
    int offset_val = GPOINTER_TO_INT(user_data);
    g_config.panel_offset_y = (float)offset_val;
    config_save(&g_config);
    SSWI_LOG("Panel vertical offset set to: +%d px", offset_val);

    for (GList *l = g_layer_mgr.windows; l != NULL; l = l->next) {
        LayerWindow *lwin = (LayerWindow*)l->data;
        if (lwin && lwin->season_inst) {
            float target = layer_calculate_target_bar_y(lwin->height, lwin->bar_h, lwin->is_fullscreen);
            lwin->season_inst->target_bar_y = target;
        }
    }
}

static void on_panel_height_changed(GtkRadioMenuItem *item, gpointer user_data) {
    if (!gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item))) return;
    int panel_h = GPOINTER_TO_INT(user_data);
    g_config.panel_height = panel_h;
    config_save(&g_config);
    SSWI_LOG("Panel height set to: %d px", panel_h);

    for (GList *l = g_layer_mgr.windows; l != NULL; l = l->next) {
        LayerWindow *lwin = (LayerWindow*)l->data;
        if (!lwin) continue;
        int bar_y = 0, bar_h = 0;
        if (panel_h > 0) {
            bar_h = panel_h;
            bar_y = lwin->height - bar_h;
        } else {
            utils_detect_bar(lwin->monitor_model, lwin->height, &bar_y, &bar_h);
        }
        lwin->bar_y = (float)bar_y;
        lwin->bar_h = bar_h;

        float target = layer_calculate_target_bar_y(lwin->height, bar_h, lwin->is_fullscreen);

        if (lwin->season_inst) {
            lwin->season_inst->target_bar_y = target;
            lwin->season_inst->ops->resize(lwin->season_inst, lwin->width, lwin->height, target, bar_h);
        }
        layer_window_update_input_region(lwin);
    }
}

static void on_open_config(GtkMenuItem *item, gpointer user_data) {
    char cmd[512];
    g_snprintf(cmd, sizeof(cmd), "xdg-open \"%s\" &", config_get_path());
    if (system(cmd) == -1) {
        SSWI_WARN("Failed to open config with xdg-open");
    }
}

static void on_quit_app(GtkMenuItem *item, gpointer user_data) {
    SSWI_LOG("Quitting SSWI...");
    gtk_main_quit();
}

void tray_rebuild_menu(void) {
    if (!g_tray_mgr.menu || !g_tray_mgr.indicator) return;

    // 1. Update indicator icon based on season
    if (strcmp(g_config.season, "spring") == 0) {
        app_indicator_set_icon(g_tray_mgr.indicator, "weather-clear");
    } else if (strcmp(g_config.season, "summer") == 0) {
        app_indicator_set_icon(g_tray_mgr.indicator, "weather-clear-night");
    } else if (strcmp(g_config.season, "autumn") == 0) {
        app_indicator_set_icon(g_tray_mgr.indicator, "weather-clouds");
    } else {
        app_indicator_set_icon(g_tray_mgr.indicator, "weather-snow");
    }

    // 2. Clear current menu items
    GList *children = gtk_container_get_children(GTK_CONTAINER(g_tray_mgr.menu));
    for (GList *iter = children; iter != NULL; iter = g_list_next(iter)) {
        gtk_widget_destroy(GTK_WIDGET(iter->data));
    }
    g_list_free(children);

    GtkWidget *menu = g_tray_mgr.menu;
    bool is_winter = (strcmp(g_config.season, "winter") == 0 || strlen(g_config.season) == 0);
    bool is_spring = (strcmp(g_config.season, "spring") == 0);
    bool is_summer = (strcmp(g_config.season, "summer") == 0);
    bool is_autumn = (strcmp(g_config.season, "autumn") == 0);

    // --- 1. Toggle Active for Current Season ---
    const char *toggle_label = "❄️ Снегопад (Вкл / Выкл)";
    if (is_spring) toggle_label = "🌸 Цветение сакуры (Вкл / Выкл)";
    else if (is_summer) {
        if (g_config.summer_mode == 1) {
            toggle_label = "🦋 Летний луг и бабочки (Вкл / Выкл)";
        } else if (g_config.summer_mode == 2) {
            toggle_label = "✨ Летняя ночь и светлячки (Вкл / Выкл)";
        } else {
            toggle_label = "☀️ Летняя атмосфера (Вкл / Выкл)";
        }
    } else if (is_autumn) {
        if (g_config.autumn_rain && !g_config.autumn_leaves) {
            toggle_label = "🌧️ Осенний дождь (Вкл / Выкл)";
        } else if (g_config.autumn_rain && g_config.autumn_leaves) {
            toggle_label = "🌧️🍂 Осень: дождь и листья (Вкл / Выкл)";
        } else {
            toggle_label = "🍂 Осенний листопад (Вкл / Выкл)";
        }
    }

    GtkWidget *item_toggle = gtk_check_menu_item_new_with_label(toggle_label);
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item_toggle), g_config.enabled);
    g_signal_connect(item_toggle, "toggled", G_CALLBACK(on_toggle_active), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_toggle);
    g_tray_mgr.item_toggle_snow = item_toggle;

    // --- 2. Season-Specific Interactive Items ---
    if (is_winter) {
        GtkWidget *item_tractor = gtk_menu_item_new_with_label("🚜 Вызвать снегоуборочный трактор");
        g_signal_connect(item_tractor, "activate", G_CALLBACK(on_call_tractor), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_tractor);

        GtkWidget *item_snowman = gtk_menu_item_new_with_label("⛄ Слепить снеговика");
        g_signal_connect(item_snowman, "activate", G_CALLBACK(on_spawn_snowman), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_snowman);

        GtkWidget *item_tree = gtk_menu_item_new_with_label("🎄 Посадить наряженную ёлку с подарками");
        g_signal_connect(item_tree, "activate", G_CALLBACK(on_plant_tree), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_tree);

        GtkWidget *item_fw = gtk_menu_item_new_with_label("🎆 Поставить новогодний фейерверк (клик — запуск)");
        g_signal_connect(item_fw, "activate", G_CALLBACK(on_spawn_firework), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_fw);

        static const int fw_px_vals[] = {220, 380, 540, 720};
        int cur_fw_idx = (g_config.firework_height >= 1 && g_config.firework_height <= 4) ? (g_config.firework_height - 1) : 1;
        char fw_h_title[96];
        g_snprintf(fw_h_title, sizeof(fw_h_title), "🎇 Высота взрыва фейерверка (%d px)", fw_px_vals[cur_fw_idx]);
        GtkWidget *item_fw_h = gtk_menu_item_new_with_label(fw_h_title);
        GtkWidget *fw_h_menu = gtk_menu_new();
        gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_fw_h), fw_h_menu);

        GSList *fw_group = NULL;
        const char *fw_labels[] = {
            "1. Низкая (~220 px)",
            "2. Средняя (~380 px, По умолчанию)",
            "3. Высокая (~540 px)",
            "4. Под самый верх (~720 px)"
        };
        for (int i = 0; i < 4; i++) {
            GtkWidget *radio = gtk_radio_menu_item_new_with_label(fw_group, fw_labels[i]);
            fw_group = gtk_radio_menu_item_get_group(GTK_RADIO_MENU_ITEM(radio));
            if (g_config.firework_height == (i + 1)) {
                gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(radio), TRUE);
            }
            g_signal_connect(radio, "toggled", G_CALLBACK(on_firework_height_changed), GINT_TO_POINTER(i + 1));
            gtk_menu_shell_append(GTK_MENU_SHELL(fw_h_menu), radio);
        }
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_fw_h);

        GtkWidget *item_auto_ny = gtk_menu_item_new_with_label("🎉 Авто-спавн (Фейерверки / Снеговики)");
        GtkWidget *auto_ny_menu = gtk_menu_new();
        gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_auto_ny), auto_ny_menu);

        GtkWidget *item_auto_fw = gtk_check_menu_item_new_with_label("🎆 Авто-фейерверки (3–4 шт., взлёт через 15с)");
        gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item_auto_fw), g_config.auto_fireworks);
        g_signal_connect(item_auto_fw, "toggled", G_CALLBACK(on_toggle_auto_fireworks), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(auto_ny_menu), item_auto_fw);

        GtkWidget *item_auto_sm = gtk_check_menu_item_new_with_label("⛄ Случайные снеговики (до 4 штук)");
        gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item_auto_sm), g_config.auto_snowmen);
        g_signal_connect(item_auto_sm, "toggled", G_CALLBACK(on_toggle_auto_snowmen), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(auto_ny_menu), item_auto_sm);

        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_auto_ny);

        GtkWidget *item_clear = gtk_menu_item_new_with_label("🧹 Счистить снег, снеговиков, ёлки и фейерверки");
        g_signal_connect(item_clear, "activate", G_CALLBACK(on_clear_action), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_clear);
    } else if (is_spring) {
        GtkWidget *item_tractor = gtk_menu_item_new_with_label("🌸💨 Весенний вихрь (сдуть лепестки)");
        g_signal_connect(item_tractor, "activate", G_CALLBACK(on_call_tractor), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_tractor);

        GtkWidget *item_breeze = gtk_menu_item_new_with_label("💨 Порыв весеннего ветра (вихрь лепестков)");
        g_signal_connect(item_breeze, "activate", G_CALLBACK(on_spring_breeze), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_breeze);

        GtkWidget *item_bloom = gtk_menu_item_new_with_label("🌱 Распустить цветы на панели");
        g_signal_connect(item_bloom, "activate", G_CALLBACK(on_spring_bloom), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_bloom);

        GtkWidget *item_clear = gtk_menu_item_new_with_label("🧹 Смести лепестки с панели");
        g_signal_connect(item_clear, "activate", G_CALLBACK(on_clear_action), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_clear);
    } else if (is_summer) {
        GtkWidget *item_mode = gtk_menu_item_new_with_label("🌻 Атмосфера лета (Луг / Ночь)");
        GtkWidget *mode_menu = gtk_menu_new();
        gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_mode), mode_menu);

        GSList *smode_group = NULL;
        const char *smode_labels[] = {
            "☀️✨ Луг, бабочки и светлячки",
            "🦋🌼 Солнечный луг (бабочки и одуванчики)",
            "🌙✨ Тёплая ночь (светлячки и звёздная пыльца)"
        };
        for (int i = 0; i < 3; i++) {
            GtkWidget *radio = gtk_radio_menu_item_new_with_label(smode_group, smode_labels[i]);
            smode_group = gtk_radio_menu_item_get_group(GTK_RADIO_MENU_ITEM(radio));
            if (i == g_config.summer_mode) {
                gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(radio), TRUE);
            }
            g_signal_connect(radio, "toggled", G_CALLBACK(on_summer_mode_changed), GINT_TO_POINTER(i));
            gtk_menu_shell_append(GTK_MENU_SHELL(mode_menu), radio);
        }
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_mode);

        GtkWidget *item_tractor = gtk_menu_item_new_with_label("☀️💨 Летний вихрь (сдуть одуванчики)");
        g_signal_connect(item_tractor, "activate", G_CALLBACK(on_call_tractor), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_tractor);

        GtkWidget *item_swarm = gtk_menu_item_new_with_label("✨🦋 Приманить светлячков и бабочек");
        g_signal_connect(item_swarm, "activate", G_CALLBACK(on_summer_swarm), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_swarm);

        GtkWidget *item_bloom = gtk_menu_item_new_with_label("🌼 Вырастить цветы и одуванчики на панели");
        g_signal_connect(item_bloom, "activate", G_CALLBACK(on_summer_bloom), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_bloom);

        GtkWidget *item_breeze = gtk_menu_item_new_with_label("💨 Тёплый порыв ветра");
        g_signal_connect(item_breeze, "activate", G_CALLBACK(on_spring_breeze), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_breeze);

        GtkWidget *item_clear = gtk_menu_item_new_with_label("🧹 Убрать цветы и траву с панели");
        g_signal_connect(item_clear, "activate", G_CALLBACK(on_clear_action), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_clear);
    } else if (is_autumn) {
        GtkWidget *item_mode = gtk_menu_item_new_with_label("🌦️ Погода в осени (Листья / Дождь)");
        GtkWidget *mode_menu = gtk_menu_new();
        gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_mode), mode_menu);

        int cur_mode = 0;
        if (g_config.autumn_rain && g_config.autumn_leaves) cur_mode = 1;
        else if (g_config.autumn_rain && !g_config.autumn_leaves) cur_mode = 2;

        GSList *mode_group = NULL;
        const char *mode_labels[] = {
            "🍂 Только листопад",
            "🌧️🍂 Дождь и листопад",
            "🌧️ Только осенний дождь"
        };
        for (int i = 0; i < 3; i++) {
            GtkWidget *radio = gtk_radio_menu_item_new_with_label(mode_group, mode_labels[i]);
            mode_group = gtk_radio_menu_item_get_group(GTK_RADIO_MENU_ITEM(radio));
            if (i == cur_mode) {
                gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(radio), TRUE);
            }
            g_signal_connect(radio, "toggled", G_CALLBACK(on_autumn_mode_changed), GINT_TO_POINTER(i));
            gtk_menu_shell_append(GTK_MENU_SHELL(mode_menu), radio);
        }
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_mode);

        GtkWidget *item_tractor = gtk_menu_item_new_with_label("🍂💨 Осенний шквал (сдуть листья)");
        g_signal_connect(item_tractor, "activate", G_CALLBACK(on_call_tractor), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_tractor);

        GtkWidget *item_gust = gtk_menu_item_new_with_label("💨 Осенний порыв ветра (листоворот)");
        g_signal_connect(item_gust, "activate", G_CALLBACK(on_autumn_gust), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_gust);

        GtkWidget *item_clear = gtk_menu_item_new_with_label("🧹 Смести листья с панели");
        g_signal_connect(item_clear, "activate", G_CALLBACK(on_clear_action), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_clear);
    }

    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());

    // --- 3. Season Switcher Submenu ---
    GtkWidget *item_season = gtk_menu_item_new_with_label("🌍 Сезон (Время года)");
    GtkWidget *season_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_season), season_menu);

    GSList *season_group = NULL;
    const char *season_keys[] = {"winter", "spring", "summer", "autumn"};
    const char *season_labels[] = {
        "❄️ Зима (Снегопад, сугробы, трактор)",
        "🌸 Весна (Сакура, лепестки, ростки)",
        "☀️ Лето (Бабочки, одуванчики, светлячки, луг)",
        "🍂 Осень (Листопад, осенний ветер)"
    };
    for (int i = 0; i < 4; i++) {
        GtkWidget *radio = gtk_radio_menu_item_new_with_label(season_group, season_labels[i]);
        season_group = gtk_radio_menu_item_get_group(GTK_RADIO_MENU_ITEM(radio));
        if (strcmp(g_config.season, season_keys[i]) == 0) {
            gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(radio), TRUE);
        }
        g_signal_connect(radio, "toggled", G_CALLBACK(on_season_changed), (gpointer)season_keys[i]);
        gtk_menu_shell_append(GTK_MENU_SHELL(season_menu), radio);
    }
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_season);

    // --- 4. Density Submenu ---
    const char *density_title = "🌨️ Интенсивность снега";
    if (is_spring) density_title = "🌸 Плотность цветения сакуры";
    else if (is_summer) density_title = "🦋 Количество пушинок, бабочек и светлячков";
    else if (is_autumn) {
        if (g_config.autumn_rain && !g_config.autumn_leaves) {
            density_title = "🌧️ Интенсивность дождя";
        } else if (g_config.autumn_rain) {
            density_title = "🌧️🍂 Интенсивность дождя и листьев";
        } else {
            density_title = "🍂 Интенсивность листопада";
        }
    }

    GtkWidget *item_density = gtk_menu_item_new_with_label(density_title);
    GtkWidget *density_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_density), density_menu);

    GSList *density_group = NULL;
    const char *density_labels[] = {
        "1. Дзен / Минимальный (25 частиц)",
        "2. Очень легкий (50 частиц)",
        "3. Умеренный (100 частиц)",
        "4. Заметный (200 частиц)",
        "5. Обильный (400 частиц)",
        "6. Максимальный (800 частиц)"
    };
    for (int i = 1; i <= 6; i++) {
        GtkWidget *radio = gtk_radio_menu_item_new_with_label(density_group, density_labels[i - 1]);
        density_group = gtk_radio_menu_item_get_group(GTK_RADIO_MENU_ITEM(radio));
        if (i == g_config.density) {
            gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(radio), TRUE);
        }
        g_signal_connect(radio, "toggled", G_CALLBACK(on_density_changed), GINT_TO_POINTER(i));
        gtk_menu_shell_append(GTK_MENU_SHELL(density_menu), radio);
    }
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_density);

    // --- 5. Dock Accumulation Submenu (Winter, Spring, Summer, Autumn) ---
    if (is_winter || is_spring || is_summer || is_autumn) {
        const char *drifts_title = "🏔️ Сугробы на панели";
        const char *accum_label = "Накапливать снег на панели";
        if (is_spring) {
            drifts_title = "🌸 Оседание лепестков на панели";
            accum_label = "Оставлять лепестки и ростки на панели";
        } else if (is_summer) {
            drifts_title = "🌿 Луг и цветы на панели";
            accum_label = "Выращивать луговые цветы и одуванчики";
        } else if (is_autumn) {
            drifts_title = "🍂 Опавшие листья на панели";
            accum_label = "Собирать слой листьев на панели";
        }

        GtkWidget *item_drifts = gtk_menu_item_new_with_label(drifts_title);
        GtkWidget *drifts_menu = gtk_menu_new();
        gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_drifts), drifts_menu);

        GtkWidget *item_acc = gtk_check_menu_item_new_with_label(accum_label);
        gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item_acc), g_config.snow_accumulation);
        g_signal_connect(item_acc, "toggled", G_CALLBACK(on_toggle_accumulation), NULL);
        gtk_menu_shell_append(GTK_MENU_SHELL(drifts_menu), item_acc);
        g_tray_mgr.item_accumulate_snow = item_acc;

        if (is_spring || is_summer || is_autumn) {
            const char *bed_label = "🍂 Осенняя подстилка из листвы";
            if (is_spring) bed_label = "🌸 Мягкая подстилка из лепестков";
            else if (is_summer) bed_label = "🌿 Сочная травяная подстилка на панели";
            GtkWidget *item_bed = gtk_check_menu_item_new_with_label(bed_label);
            gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item_bed), g_config.foliage_bed);
            g_signal_connect(item_bed, "toggled", G_CALLBACK(on_toggle_foliage_bed), NULL);
            gtk_menu_shell_append(GTK_MENU_SHELL(drifts_menu), item_bed);
        }

        if (is_winter) {
            GtkWidget *item_auto_tr = gtk_check_menu_item_new_with_label("Авто-вызов трактора при завалах");
            gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item_auto_tr), g_config.auto_tractor);
            g_signal_connect(item_auto_tr, "toggled", G_CALLBACK(on_toggle_auto_tractor), NULL);
            gtk_menu_shell_append(GTK_MENU_SHELL(drifts_menu), item_auto_tr);
            g_tray_mgr.item_auto_tractor = item_auto_tr;

            int cur_snow_h = (int)roundf(g_config.snow_max_height);
            char max_h_title[96];
            g_snprintf(max_h_title, sizeof(max_h_title), "📏 Макс. высота сугробов (%d px)", cur_snow_h);
            GtkWidget *item_max_h = gtk_menu_item_new_with_label(max_h_title);
            GtkWidget *max_h_menu = gtk_menu_new();
            gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_max_h), max_h_menu);

            GSList *snow_h_group = NULL;
            const int snow_h_opts[] = {12, 20, 26, 38, 55, 80};
            const char *snow_h_labels[] = {
                "12 px (Низкие сугробы)",
                "20 px (Небольшие сугробы)",
                "26 px (Стандартные, По умолчанию)",
                "38 px (Высокие сугробы)",
                "55 px (Глубокие сугробы)",
                "80 px (Гигантские завалы)"
            };
            bool matched_preset = false;
            for (int i = 0; i < 6; i++) {
                GtkWidget *radio = gtk_radio_menu_item_new_with_label(snow_h_group, snow_h_labels[i]);
                snow_h_group = gtk_radio_menu_item_get_group(GTK_RADIO_MENU_ITEM(radio));
                if (fabsf(g_config.snow_max_height - (float)snow_h_opts[i]) < 0.5f) {
                    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(radio), TRUE);
                    matched_preset = true;
                }
                g_signal_connect(radio, "toggled", G_CALLBACK(on_snow_max_height_changed), GINT_TO_POINTER(snow_h_opts[i]));
                gtk_menu_shell_append(GTK_MENU_SHELL(max_h_menu), radio);
            }
            if (!matched_preset) {
                char custom_label[64];
                g_snprintf(custom_label, sizeof(custom_label), "%d px (Из конфига)", cur_snow_h);
                GtkWidget *radio = gtk_radio_menu_item_new_with_label(snow_h_group, custom_label);
                gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(radio), TRUE);
                g_signal_connect(radio, "toggled", G_CALLBACK(on_snow_max_height_changed), GINT_TO_POINTER(cur_snow_h));
                gtk_menu_shell_append(GTK_MENU_SHELL(max_h_menu), radio);
            }
            gtk_menu_shell_append(GTK_MENU_SHELL(drifts_menu), item_max_h);
        }

        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_drifts);
    }

    // --- 6. Fountain Height Submenu (Winter, Spring, Summer, Autumn) ---
    if (is_winter || is_spring || is_summer || is_autumn) {
        const char *fountain_title = "⛲ Высота взмаха снега (фонтан)";
        if (is_spring) fountain_title = "⛲ Высота взмаха лепестков (фонтан)";
        else if (is_summer) fountain_title = "⛲ Высота взмаха пушинок и искр (фонтан)";
        else if (is_autumn) fountain_title = "⛲ Высота взмаха листьев (фонтан)";

        GtkWidget *item_fountain = gtk_menu_item_new_with_label(fountain_title);
        GtkWidget *fountain_menu = gtk_menu_new();
        gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_fountain), fountain_menu);

        GSList *fountain_group = NULL;
        int fountain_options[] = {1, 2, 3, 4, 0};
        const char *fountain_labels[] = {
            "1. Компактная (~150 px)",
            "2. Умеренная (~260 px, По умолчанию)",
            "3. Высокая (~420 px)",
            "4. Максимальная (~600 px)",
            "0. Отключить взмах"
        };
        for (int i = 0; i < 5; i++) {
            GtkWidget *radio = gtk_radio_menu_item_new_with_label(fountain_group, fountain_labels[i]);
            fountain_group = gtk_radio_menu_item_get_group(GTK_RADIO_MENU_ITEM(radio));
            if (g_config.fountain_height == fountain_options[i]) {
                gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(radio), TRUE);
            }
            g_signal_connect(radio, "toggled", G_CALLBACK(on_fountain_height_changed), GINT_TO_POINTER(fountain_options[i]));
            gtk_menu_shell_append(GTK_MENU_SHELL(fountain_menu), radio);
        }
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_fountain);
    }

    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());

    // --- 7. Wind Submenu ---
    GtkWidget *item_wind = gtk_menu_item_new_with_label("🌬️ Сила ветра");
    GtkWidget *wind_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_wind), wind_menu);

    GSList *wind_group = NULL;
    const char *wind_labels[] = {
        "🍃 Штиль (падают вертикально)",
        "💨 Легкий бриз (мягкий дрейф)",
        "🌪️ Свежий ветер (наклонное движение)",
        "🌬️ Штормовой ветер"
    };
    int current_wind_idx = 1;
    if (g_config.wind < 0.2f) current_wind_idx = 0;
    else if (g_config.wind < 1.0f) current_wind_idx = 1;
    else if (g_config.wind < 2.0f) current_wind_idx = 2;
    else current_wind_idx = 3;

    for (int i = 0; i < 4; i++) {
        GtkWidget *radio = gtk_radio_menu_item_new_with_label(wind_group, wind_labels[i]);
        wind_group = gtk_radio_menu_item_get_group(GTK_RADIO_MENU_ITEM(radio));
        if (i == current_wind_idx) {
            gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(radio), TRUE);
        }
        g_signal_connect(radio, "toggled", G_CALLBACK(on_wind_changed), GINT_TO_POINTER(i));
        gtk_menu_shell_append(GTK_MENU_SHELL(wind_menu), radio);
    }
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_wind);

    // --- 7.5. Falling Speed Submenu ---
    const char *speed_title = (strcmp(g_config.season, "winter") == 0) ?
        "⏱️ Скорость снегопада" : "⏱️ Скорость падения частиц";
    GtkWidget *item_speed = gtk_menu_item_new_with_label(speed_title);
    GtkWidget *speed_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_speed), speed_menu);

    GSList *speed_group = NULL;
    float speed_options[] = {0.4f, 0.7f, 1.0f, 1.4f, 2.0f};
    const char *speed_labels[] = {
        "0.4x (Очень медленно, невесомый вальс)",
        "0.7x (Медленно, спокойный снегопад)",
        "1.0x (Стандартная скорость)",
        "1.4x (Быстро, бодрый снегопад)",
        "2.0x (Шторм / Метель)"
    };
    int current_speed_idx = 2; // default 1.0x
    float min_speed_diff = 999.0f;
    for (int i = 0; i < 5; i++) {
        float diff = fabsf(g_config.speed_factor - speed_options[i]);
        if (diff < min_speed_diff) {
            min_speed_diff = diff;
            current_speed_idx = i;
        }
    }
    for (int i = 0; i < 5; i++) {
        GtkWidget *radio = gtk_radio_menu_item_new_with_label(speed_group, speed_labels[i]);
        speed_group = gtk_radio_menu_item_get_group(GTK_RADIO_MENU_ITEM(radio));
        if (i == current_speed_idx) {
            gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(radio), TRUE);
        }
        g_signal_connect(radio, "toggled", G_CALLBACK(on_speed_changed), GINT_TO_POINTER(i));
        gtk_menu_shell_append(GTK_MENU_SHELL(speed_menu), radio);
    }
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_speed);

    // --- 8. Panel Height Submenu ---
    GtkWidget *item_panel = gtk_menu_item_new_with_label("📏 Высота панели");
    GtkWidget *panel_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_panel), panel_menu);

    GSList *panel_group = NULL;
    int panel_options[] = {0, 40, 50, 63, 80};
    const char *panel_labels[] = {
        "Авто-определение (Hyprland / Quickshell)",
        "40 px (Компактная панель)",
        "50 px (Стандартная Waybar)",
        "63 px (end4 Quickshell Bar)",
        "80 px (Крупная панель / Док)"
    };
    for (int i = 0; i < 5; i++) {
        GtkWidget *radio = gtk_radio_menu_item_new_with_label(panel_group, panel_labels[i]);
        panel_group = gtk_radio_menu_item_get_group(GTK_RADIO_MENU_ITEM(radio));
        if (g_config.panel_height == panel_options[i]) {
            gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(radio), TRUE);
        }
        g_signal_connect(radio, "toggled", G_CALLBACK(on_panel_height_changed), GINT_TO_POINTER(panel_options[i]));
        gtk_menu_shell_append(GTK_MENU_SHELL(panel_menu), radio);
    }
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_panel);

    // --- 9. Panel Vertical Offset Submenu ---
    GtkWidget *item_offset = gtk_menu_item_new_with_label("📐 Смещение вниз (Закругление дока)");
    GtkWidget *offset_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_offset), offset_menu);

    GSList *offset_group = NULL;
    int offset_options[] = {0, 2, 4, 6, 8};
    const char *offset_labels[] = {
        "0 px (Без смещения)",
        "+2 px",
        "+4 px",
        "+6 px (Идеально для end4pc)",
        "+8 px"
    };
    for (int i = 0; i < 5; i++) {
        GtkWidget *radio = gtk_radio_menu_item_new_with_label(offset_group, offset_labels[i]);
        offset_group = gtk_radio_menu_item_get_group(GTK_RADIO_MENU_ITEM(radio));
        if ((int)g_config.panel_offset_y == offset_options[i]) {
            gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(radio), TRUE);
        }
        g_signal_connect(radio, "toggled", G_CALLBACK(on_panel_offset_changed), GINT_TO_POINTER(offset_options[i]));
        gtk_menu_shell_append(GTK_MENU_SHELL(offset_menu), radio);
    }
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_offset);

    // --- 10. FPS Submenu ---
    GtkWidget *item_fps = gtk_menu_item_new_with_label("⚡ Частота кадров (FPS / Нагрузка)");
    GtkWidget *fps_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_fps), fps_menu);

    // Detect connected monitors refresh rates for dynamic menu label
    char auto_label[128] = "📺 По частоте монитора (VSync)";
    GdkDisplay *display = gdk_display_get_default();
    if (display) {
        int n_mon = gdk_display_get_n_monitors(display);
        if (n_mon > 0) {
            char rates_buf[64] = "";
            int prev_hz = -1;
            bool multiple = false;
            for (int m = 0; m < n_mon; m++) {
                GdkMonitor *mon = gdk_display_get_monitor(display, m);
                int mhz = gdk_monitor_get_refresh_rate(mon);
                int hz = mhz > 0 ? (mhz + 500) / 1000 : 60;
                if (m == 0) {
                    g_snprintf(rates_buf, sizeof(rates_buf), "%d Гц", hz);
                    prev_hz = hz;
                } else if (hz != prev_hz) {
                    char temp[64];
                    g_snprintf(temp, sizeof(temp), "%s / %d Гц", rates_buf, hz);
                    g_strlcpy(rates_buf, temp, sizeof(rates_buf));
                    multiple = true;
                }
            }
            if (multiple || n_mon > 1) {
                g_snprintf(auto_label, sizeof(auto_label), "📺 По частоте каждого экрана (%s)", rates_buf);
            } else {
                g_snprintf(auto_label, sizeof(auto_label), "📺 По частоте экрана (%s)", rates_buf);
            }
        }
    }

    GSList *fps_group = NULL;
    int fps_options[] = {0, 60, 40, 30};
    const char *fps_labels[] = {
        auto_label,
        "60 FPS (Стандартный лимит)",
        "40 FPS (Сбалансированный, плавно)",
        "30 FPS (Эко-режим, минимум нагрузки)"
    };
    bool matched = false;
    for (int i = 0; i < 4; i++) {
        GtkWidget *radio = gtk_radio_menu_item_new_with_label(fps_group, fps_labels[i]);
        fps_group = gtk_radio_menu_item_get_group(GTK_RADIO_MENU_ITEM(radio));
        if (g_config.target_fps == fps_options[i]) {
            gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(radio), TRUE);
            matched = true;
        }
        g_signal_connect(radio, "toggled", G_CALLBACK(on_fps_changed), GINT_TO_POINTER(fps_options[i]));
        gtk_menu_shell_append(GTK_MENU_SHELL(fps_menu), radio);
    }

    // If custom FPS is configured and not in standard list (e.g. 100, 120, 144)
    if (!matched && g_config.target_fps > 0) {
        char custom_label[64];
        g_snprintf(custom_label, sizeof(custom_label), "%d FPS (Пользовательский)", g_config.target_fps);
        GtkWidget *radio = gtk_radio_menu_item_new_with_label(fps_group, custom_label);
        fps_group = gtk_radio_menu_item_get_group(GTK_RADIO_MENU_ITEM(radio));
        gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(radio), TRUE);
        g_signal_connect(radio, "toggled", G_CALLBACK(on_fps_changed), GINT_TO_POINTER(g_config.target_fps));
        gtk_menu_shell_append(GTK_MENU_SHELL(fps_menu), radio);
    }
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_fps);

    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());

    // --- 11. Config & Exit ---
    GtkWidget *item_cfg = gtk_menu_item_new_with_label("⚙️ Открыть конфиг (config.ini)");
    g_signal_connect(item_cfg, "activate", G_CALLBACK(on_open_config), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_cfg);

    GtkWidget *item_quit = gtk_menu_item_new_with_label("🚪 Выход");
    g_signal_connect(item_quit, "activate", G_CALLBACK(on_quit_app), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_quit);

    gtk_widget_show_all(menu);
}

void tray_init(void) {
    AppIndicator *indicator = app_indicator_new(
        "sswi",
        "weather-snow",
        APP_INDICATOR_CATEGORY_APPLICATION_STATUS
    );
    app_indicator_set_status(indicator, APP_INDICATOR_STATUS_ACTIVE);
    app_indicator_set_title(indicator, "SSWI");
    g_tray_mgr.indicator = indicator;

    GtkWidget *menu = gtk_menu_new();
    g_tray_mgr.menu = menu;
    app_indicator_set_menu(indicator, GTK_MENU(menu));

    tray_rebuild_menu();

    SSWI_LOG("Tray initialized successfully");
}

void tray_update_ui(void) {
    if (g_tray_mgr.item_toggle_snow) {
        g_signal_handlers_block_by_func(g_tray_mgr.item_toggle_snow, G_CALLBACK(on_toggle_active), NULL);
        gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(g_tray_mgr.item_toggle_snow), g_layer_mgr.enabled);
        g_signal_handlers_unblock_by_func(g_tray_mgr.item_toggle_snow, G_CALLBACK(on_toggle_active), NULL);
    }
    if (g_tray_mgr.item_accumulate_snow) {
        g_signal_handlers_block_by_func(g_tray_mgr.item_accumulate_snow, G_CALLBACK(on_toggle_accumulation), NULL);
        gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(g_tray_mgr.item_accumulate_snow), g_config.snow_accumulation);
        g_signal_handlers_unblock_by_func(g_tray_mgr.item_accumulate_snow, G_CALLBACK(on_toggle_accumulation), NULL);
    }
    if (g_tray_mgr.item_auto_tractor) {
        g_signal_handlers_block_by_func(g_tray_mgr.item_auto_tractor, G_CALLBACK(on_toggle_auto_tractor), NULL);
        gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(g_tray_mgr.item_auto_tractor), g_config.auto_tractor);
        g_signal_handlers_unblock_by_func(g_tray_mgr.item_auto_tractor, G_CALLBACK(on_toggle_auto_tractor), NULL);
    }
}

void tray_destroy(void) {
    if (g_tray_mgr.indicator) {
        g_object_unref(g_tray_mgr.indicator);
        g_tray_mgr.indicator = NULL;
    }
    SSWI_LOG("Tray destroyed");
}
