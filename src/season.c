#include "season.h"
#include <string.h>

const SeasonOps* season_get_ops(const char *name) {
    if (!name || strcmp(name, "winter") == 0) {
        return &g_winter_ops;
    }
    // Future seasons (spring, summer, autumn) can be registered here!
    return &g_winter_ops;
}
