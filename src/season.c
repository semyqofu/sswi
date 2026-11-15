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
