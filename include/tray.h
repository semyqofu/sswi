#ifndef SSWI_TRAY_H
#define SSWI_TRAY_H

#include "common.h"
#include <libayatana-appindicator/app-indicator.h>

typedef struct {
    AppIndicator *indicator;
    GtkWidget *menu;
    GtkWidget *item_toggle_snow;
    GtkWidget *item_accumulate_snow;
    GtkWidget *item_auto_tractor;
} TrayManager;

extern TrayManager g_tray_mgr;

void tray_init(void);
void tray_rebuild_menu(void);
void tray_update_ui(void);
void tray_destroy(void);

#endif // SSWI_TRAY_H
