#include "common.h"
#include "config.h"
#include "layer.h"
#include "tray.h"
#include "ipc.h"
#include <signal.h>

static void print_usage(const char *prog) {
    printf("SSWI (System Season Weather Interactive) v%s\n", SSWI_VERSION);
    printf("Interactive seasonal weather system overlay for Hyprland/Wayland\n\n");
    printf("Usage: %s [OPTIONS]\n\n", prog);
    printf("Daemon Controls:\n");
    printf("  (no arguments)       Start SSWI daemon (or report if already running)\n");
    printf("  -d, --daemon         Start SSWI in background mode\n");
    printf("  -q, --quit           Stop the running SSWI daemon\n");
    printf("  -s, --status         Print current status of the running daemon\n\n");
    printf("Interactive Actions:\n");
    printf("  --season <name>      Switch active season (winter, spring, summer, autumn)\n");
    printf("  -t, --tractor        🚜 Call snowplow tractor (or wind sweep/gust for spring & autumn)\n");
    printf("  --sweep, --gust      💨 Sweep leaves/petals from the panel with a wind vortex\n");
    printf("  --snowman            ⛄ Spawn a cute snowman on the navigation bar\n");
    printf("  --tree               🎄 Plant a decorated Christmas tree with gifts on the bar\n");
    printf("  --firework           🎆 Place a clickable red-white New Year firework on the bar\n");
    printf("  --bloom              🌼 Grow meadow flowers & dandelions on the bar (spring/summer)\n");
    printf("  --swarm              ✨🦋 Summon fireflies & butterflies (summer)\n");
    printf("  --toggle             ❄️ Toggle precipitation/season effects on/off\n");
    printf("  --enable             Turn season effects on\n");
    printf("  --disable            Pause season effects (0.0%% CPU usage)\n");
    printf("  --clear              🧹 Clear accumulated mounds/leaves from the navigation bar\n\n");
    printf("Settings Overrides:\n");
    printf("  --density <1-6>      Set snowfall/foliage density (1:Zen(25), 2:Very Light(50), 3:Light(100), 4:Med(200), 5:Heavy(400), 6:Blizzard(800))\n");
    printf("  --flakes <N>         Set exact number of particles (e.g. 15, 30, 80)\n");
    printf("  --panel <px|auto>    Set bottom bar height in px (0 = top bar / bottom edge, auto = detect)\n");
    printf("  --offset <N>         Set vertical bar offset (default 6 for end4pc rounded dock)\n");
    printf("  --fps <N>            Set target FPS (0: Monitor Native / VSync, 30, 40, 60)\n");
    printf("  --fountain <0-4>     Set particle flick fountain height (0:Off, 1:Low, 2:Med, 3:High, 4:Max)\n");
    printf("  --firework-height <1-4> Set firework burst height level (1:220px, 2:380px, 3:540px, 4:720px)\n");
    printf("  --auto-fireworks <m> Enable/disable auto-spawning (3-4) & 15s auto-launch fireworks (1|0|toggle)\n");
    printf("  --auto-snowmen <m>   Enable/disable random snowmen auto-spawn up to 4 (1|0|toggle)\n");
    printf("  --max-snow <px>      Set maximum snow drift height in pixels (6-150)\n");
    printf("  --bed <1|0|toggle>   Enable/disable organic foliage/meadow bed on panel\n");
    printf("  --rain <mode>        Configure autumn rain (on, off, only, both, toggle)\n");
    printf("  --summer-mode <mode> Configure summer atmosphere (balanced/0, meadow/1, night/2)\n");
    printf("  --wind <0-3>         Set wind force (0:Calm, 1:Breeze, 2:Fresh, 3:Storm)\n");
    printf("  --speed <float>      Set fall speed factor (0.4:Zen, 0.7:Slow, 1.0:Normal, 1.4:Fast, 2.0:Storm)\n");
    printf("  -h, --help           Show this help message\n");
    printf("  -v, --version        Show version information\n\n");
    printf("Examples for Hyprland keybinds (~/.config/hypr/hyprland.conf):\n");
    printf("  bind = $mainMod, S, exec, sswi --toggle\n");
    printf("  bind = $mainMod, T, exec, sswi --tractor\n");
}

static void sig_handler(int sig) {
    SSWI_LOG("Caught signal %d, exiting cleanly...", sig);
    gtk_main_quit();
}

int main(int argc, char **argv) {
    setlinebuf(stdout);
    setlinebuf(stderr);
    srand((unsigned int)time(NULL));

    // Parse command line arguments
    if (argc > 1) {
        const char *arg = argv[1];
        if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
        if (strcmp(arg, "-v") == 0 || strcmp(arg, "--version") == 0) {
            printf("SSWI %s (System Season Weather Interactive)\n", SSWI_VERSION);
            return 0;
        }

        // Action commands forwarded to running daemon via IPC
        char resp[512] = {0};
        if (strcmp(arg, "-t") == 0 || strcmp(arg, "--tractor") == 0 ||
            strcmp(arg, "--sweep") == 0 || strcmp(arg, "--gust") == 0) {
            if (ipc_send_command("TRACTOR", resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running. Start it with 'sswi' first.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--toggle") == 0) {
            if (ipc_send_command("TOGGLE", resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--enable") == 0) {
            if (ipc_send_command("ENABLE", resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--disable") == 0) {
            if (ipc_send_command("DISABLE", resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--clear") == 0) {
            if (ipc_send_command("CLEAR", resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--snowman") == 0) {
            if (ipc_send_command("SNOWMAN", resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--tree") == 0) {
            if (ipc_send_command("TREE", resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--firework") == 0) {
            if (ipc_send_command("FIREWORK", resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--bloom") == 0) {
            if (ipc_send_command("BLOOM", resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--swarm") == 0) {
            if (ipc_send_command("SWARM", resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "-s") == 0 || strcmp(arg, "--status") == 0) {
            if (ipc_send_command("STATUS", resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                printf("SSWI status: Daemon is NOT running.\n");
                return 0;
            }
        }
        if (strcmp(arg, "-q") == 0 || strcmp(arg, "--quit") == 0) {
            if (ipc_send_command("QUIT", resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                printf("SSWI daemon is already stopped.\n");
                return 0;
            }
        }
        if (strcmp(arg, "--density") == 0 && argc > 2) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "DENSITY:%s", argv[2]);
            if (ipc_send_command(cmd, resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if ((strcmp(arg, "--flakes") == 0 || strcmp(arg, "-f") == 0) && argc > 2) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "FLAKES:%s", argv[2]);
            if (ipc_send_command(cmd, resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--offset") == 0 && argc > 2) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "OFFSET:%s", argv[2]);
            if (ipc_send_command(cmd, resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if ((strcmp(arg, "--panel") == 0 || strcmp(arg, "--panel-height") == 0) && argc > 2) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "PANEL:%s", argv[2]);
            if (ipc_send_command(cmd, resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--fountain") == 0 && argc > 2) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "FOUNTAIN:%s", argv[2]);
            if (ipc_send_command(cmd, resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if ((strcmp(arg, "--max-snow") == 0 || strcmp(arg, "--snow-height") == 0) && argc > 2) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "MAXSNOW:%s", argv[2]);
            if (ipc_send_command(cmd, resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--firework-height") == 0 && argc > 2) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "FWHEIGHT:%s", argv[2]);
            if (ipc_send_command(cmd, resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--auto-fireworks") == 0 && argc > 2) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "AUTOFW:%s", argv[2]);
            if (ipc_send_command(cmd, resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--auto-snowmen") == 0 && argc > 2) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "AUTOSNOWMEN:%s", argv[2]);
            if (ipc_send_command(cmd, resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--wind") == 0 && argc > 2) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "WIND:%s", argv[2]);
            if (ipc_send_command(cmd, resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--season") == 0 && argc > 2) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "SEASON:%s", argv[2]);
            if (ipc_send_command(cmd, resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--fps") == 0 && argc > 2) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "FPS:%s", argv[2]);
            if (ipc_send_command(cmd, resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--speed") == 0 && argc > 2) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "SPEED:%s", argv[2]);
            if (ipc_send_command(cmd, resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--bed") == 0 && argc > 2) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "BED:%s", argv[2]);
            if (ipc_send_command(cmd, resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--rain") == 0 && argc > 2) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "RAIN:%s", argv[2]);
            if (ipc_send_command(cmd, resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "--summer-mode") == 0 && argc > 2) {
            char cmd[64];
            snprintf(cmd, sizeof(cmd), "SUMMERMODE:%s", argv[2]);
            if (ipc_send_command(cmd, resp, sizeof(resp))) {
                printf("%s", resp);
                return 0;
            } else {
                fprintf(stderr, "Error: SSWI daemon is not running.\n");
                return 1;
            }
        }
        if (strcmp(arg, "-d") != 0 && strcmp(arg, "--daemon") != 0) {
            fprintf(stderr, "Unknown option: %s\nRun '%s --help' for usage.\n", arg, argv[0]);
            return 1;
        }
    }

    // Try to start IPC server; if already running, notify user
    if (!ipc_server_init()) {
        printf("SSWI is already running! You can control it from the system tray,\n");
        printf("or use commands like:\n");
        printf("  sswi --tractor   (call snowplow tractor)\n");
        printf("  sswi --toggle    (toggle snowfall)\n");
        printf("  sswi --clear     (clear snow from bar)\n");
        printf("  sswi --quit      (quit daemon)\n");
        return 0;
    }

    // Initialize GTK
    gtk_init(&argc, &argv);

    // Setup signal handlers for clean exit
    signal(SIGINT, sig_handler);
    signal(SIGTERM, sig_handler);

    // Load configuration
    config_load(&g_config);

    SSWI_LOG("Starting SSWI v%s (Season: %s)", SSWI_VERSION, g_config.season);

    // Initialize Layer Manager (creates overlay windows for each monitor)
    layer_manager_init();

    // Initialize System Tray
    tray_init();

    // Run GTK event loop
    gtk_main();

    // Clean shutdown
    SSWI_LOG("Shutting down SSWI...");
    tray_destroy();
    layer_manager_destroy();
    ipc_server_shutdown();
    config_save(&g_config);

    return 0;
}
