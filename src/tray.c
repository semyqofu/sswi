#include "tray.h"
#include "layer.h"
#include "config.h"
#include "utils.h"

TrayManager g_tray_mgr = {0};

static void on_toggle_snow(GtkCheckMenuItem *item, gpointer user_data) {
    gboolean active = gtk_check_menu_item_get_active(item);
    if (active != g_layer_mgr.enabled) {
        layer_manager_set_enabled(active);
        g_config.enabled = active;
        config_save(&g_config);
    }
}

static void on_call_tractor(GtkMenuItem *item, gpointer user_data) {
    layer_manager_trigger_action("tractor");
}

static void on_spawn_snowman(GtkMenuItem *item, gpointer user_data) {
    layer_manager_trigger_action("snowman");
}

static void on_clear_snow(GtkMenuItem *item, gpointer user_data) {
    layer_manager_trigger_action("clear");
}

static void on_density_changed(GtkRadioMenuItem *item, gpointer user_data) {
    if (!gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item))) return;
    int density = GPOINTER_TO_INT(user_data);
    config_apply_density(&g_config, density);
    config_save(&g_config);
    SSWI_LOG("Density changed to: %d (%d flakes)", density, g_config.max_flakes);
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

static void on_toggle_accumulation(GtkCheckMenuItem *item, gpointer user_data) {
    g_config.snow_accumulation = gtk_check_menu_item_get_active(item);
    config_save(&g_config);
    SSWI_LOG("Snow accumulation: %s", g_config.snow_accumulation ? "ON" : "OFF");
}

static void on_toggle_auto_tractor(GtkCheckMenuItem *item, gpointer user_data) {
    g_config.auto_tractor = gtk_check_menu_item_get_active(item);
    config_save(&g_config);
    SSWI_LOG("Auto-tractor: %s", g_config.auto_tractor ? "ON" : "OFF");
}

static void on_fps_changed(GtkRadioMenuItem *item, gpointer user_data) {
    if (!gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item))) return;
    int fps_val = GPOINTER_TO_INT(user_data);
    g_config.target_fps = fps_val;
    config_save(&g_config);
    SSWI_LOG("Target FPS set to: %d", fps_val);
}

static void on_season_changed(GtkRadioMenuItem *item, gpointer user_data) {
    if (!gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item))) return;
    const char *season_name = (const char*)user_data;
    if (strcmp(g_config.season, season_name) != 0) {
        layer_manager_set_season(season_name);
        SSWI_LOG("Season changed from tray to: %s", season_name);
    }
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
            float target = lwin->is_fullscreen ? (float)lwin->height : (float)(lwin->height - lwin->bar_h + g_config.panel_offset_y);
            if (target > (float)lwin->height) target = (float)lwin->height;
            lwin->season_inst->target_bar_y = target;
        }
    }
}

static void on_panel_height_changed(GtkRadioMenuItem *item, gpointer user_data) {
    if (!gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(item))) return;
    int height_val = GPOINTER_TO_INT(user_data);
    g_config.panel_height = height_val;
    config_save(&g_config);
    SSWI_LOG("Panel height set to: %d px (0=auto)", height_val);

    // Refresh bars on all windows
    for (GList *l = g_layer_mgr.windows; l != NULL; l = l->next) {
        LayerWindow *lwin = (LayerWindow*)l->data;
        if (lwin) {
            int bar_y = lwin->height - 40 + (int)g_config.panel_offset_y;
            int bar_h = 40;
            utils_detect_bar(lwin->monitor_name, lwin->height, &bar_y, &bar_h);
            lwin->bar_y = (float)bar_y;
            lwin->bar_h = bar_h;
            float target = lwin->is_fullscreen ? (float)lwin->height : (float)(lwin->height - bar_h + g_config.panel_offset_y);
            if (target > (float)lwin->height) target = (float)lwin->height;
            if (lwin->season_inst) {
                lwin->season_inst->target_bar_y = target;
                lwin->season_inst->ops->resize(lwin->season_inst, lwin->width, lwin->height, target, bar_h);
            }
        }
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

    // 1. Toggle Snow
    GtkWidget *item_toggle = gtk_check_menu_item_new_with_label("❄️ Снегопад (Вкл / Выкл)");
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item_toggle), g_config.enabled);
    g_signal_connect(item_toggle, "toggled", G_CALLBACK(on_toggle_snow), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_toggle);
    g_tray_mgr.item_toggle_snow = item_toggle;

    // 2. Call Tractor
    GtkWidget *item_tractor = gtk_menu_item_new_with_label("🚜 Вызвать снегоуборочный трактор");
    g_signal_connect(item_tractor, "activate", G_CALLBACK(on_call_tractor), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_tractor);

    // 2.5 Spawn Snowman
    GtkWidget *item_snowman = gtk_menu_item_new_with_label("⛄ Слепить снеговика");
    g_signal_connect(item_snowman, "activate", G_CALLBACK(on_spawn_snowman), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_snowman);

    // 3. Clear Snow
    GtkWidget *item_clear = gtk_menu_item_new_with_label("🧹 Счистить снег и снеговиков");
    g_signal_connect(item_clear, "activate", G_CALLBACK(on_clear_snow), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_clear);

    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());

    // Season Submenu
    GtkWidget *item_season = gtk_menu_item_new_with_label("🌍 Сезон (Время года)");
    GtkWidget *season_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_season), season_menu);

    GSList *season_group = NULL;
    const char *season_keys[] = {"winter", "spring", "summer", "autumn"};
    const char *season_labels[] = {
        "❄️ Зима (Снегопад, сугробы, трактор)",
        "🌸 Весна (Сакура, лепестки, ростки)",
        "☀️ Лето (Светлячки, пушинки, солнце)",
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

    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());

    // 4. Density Submenu
    GtkWidget *item_density = gtk_menu_item_new_with_label("🌨️ Интенсивность снега");
    GtkWidget *density_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_density), density_menu);

    GSList *density_group = NULL;
    const char *density_labels[] = {
        "1. Дзен / Минимальный (25 хлопьев)",
        "2. Очень легкий снежок (50 хлопьев)",
        "3. Легкий снегопад (100 хлопьев)",
        "4. Умеренный снегопад (200 хлопьев)",
        "5. Обильный снег (400 хлопьев)",
        "6. Зимняя метель (800 хлопьев)"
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

    // 5. Wind Submenu
    GtkWidget *item_wind = gtk_menu_item_new_with_label("🌬️ Сила ветра");
    GtkWidget *wind_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_wind), wind_menu);

    GSList *wind_group = NULL;
    const char *wind_labels[] = {
        "🍃 Штиль (падают вертикально)",
        "💨 Легкий бриз (мягкий дрейф)",
        "🌪️ Свежий ветер (наклонный снег)",
        "❄️ Штормовой ветер"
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

    // 6. Snow Drifts / Accumulation Submenu
    GtkWidget *item_drifts = gtk_menu_item_new_with_label("🏔️ Сугробы на панели");
    GtkWidget *drifts_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_drifts), drifts_menu);

    GtkWidget *item_acc = gtk_check_menu_item_new_with_label("Накапливать снег на панели");
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item_acc), g_config.snow_accumulation);
    g_signal_connect(item_acc, "toggled", G_CALLBACK(on_toggle_accumulation), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(drifts_menu), item_acc);
    g_tray_mgr.item_accumulate_snow = item_acc;

    GtkWidget *item_auto_tr = gtk_check_menu_item_new_with_label("Авто-вызов трактора при завалах");
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item_auto_tr), g_config.auto_tractor);
    g_signal_connect(item_auto_tr, "toggled", G_CALLBACK(on_toggle_auto_tractor), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(drifts_menu), item_auto_tr);
    g_tray_mgr.item_auto_tractor = item_auto_tr;

    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_drifts);

    // 7. Panel Height Submenu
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

    // 8. Panel Vertical Offset Submenu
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

    // 9. FPS / Performance Submenu
    GtkWidget *item_fps = gtk_menu_item_new_with_label("⚡ Частота кадров (FPS / Нагрузка)");
    GtkWidget *fps_menu = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item_fps), fps_menu);

    GSList *fps_group = NULL;
    int fps_options[] = {30, 40, 60};
    const char *fps_labels[] = {
        "30 FPS (Эко-режим, минимум нагрузки)",
        "40 FPS (Сбалансировано)",
        "60 FPS (Высокая плавность)"
    };
    for (int i = 0; i < 3; i++) {
        GtkWidget *radio = gtk_radio_menu_item_new_with_label(fps_group, fps_labels[i]);
        fps_group = gtk_radio_menu_item_get_group(GTK_RADIO_MENU_ITEM(radio));
        if (g_config.target_fps == fps_options[i]) {
            gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(radio), TRUE);
        }
        g_signal_connect(radio, "toggled", G_CALLBACK(on_fps_changed), GINT_TO_POINTER(fps_options[i]));
        gtk_menu_shell_append(GTK_MENU_SHELL(fps_menu), radio);
    }
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_fps);

    // 10. Fountain Height Submenu
    GtkWidget *item_fountain = gtk_menu_item_new_with_label("⛲ Высота взмаха снега (фонтан)");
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

    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());

    // 8. Open Config
    GtkWidget *item_cfg = gtk_menu_item_new_with_label("⚙️ Открыть конфиг (config.ini)");
    g_signal_connect(item_cfg, "activate", G_CALLBACK(on_open_config), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_cfg);

    // 9. Exit
    GtkWidget *item_quit = gtk_menu_item_new_with_label("🚪 Выход");
    g_signal_connect(item_quit, "activate", G_CALLBACK(on_quit_app), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item_quit);

    gtk_widget_show_all(menu);
    app_indicator_set_menu(indicator, GTK_MENU(menu));
    SSWI_LOG("Tray initialized successfully");
}

void tray_update_ui(void) {
    if (g_tray_mgr.item_toggle_snow) {
        g_signal_handlers_block_by_func(g_tray_mgr.item_toggle_snow, on_toggle_snow, NULL);
        gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(g_tray_mgr.item_toggle_snow), g_config.enabled);
        g_signal_handlers_unblock_by_func(g_tray_mgr.item_toggle_snow, on_toggle_snow, NULL);
    }
}

void tray_destroy(void) {
    if (g_tray_mgr.indicator) {
        g_object_unref(g_tray_mgr.indicator);
        g_tray_mgr.indicator = NULL;
    }
}
