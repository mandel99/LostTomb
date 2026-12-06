/* Nearest targetable walker within a missile range. */
#include "pharaoh/walker/walker_target_search.h"

enum { WALKER_RECORDS = 2000, STATE_ACTIVE = 1, ACTION_4 = 4, TARGET_TYPE = 0x5d };

static int32_t difference(int32_t a, int32_t b)
{
    return a > b ? a - b : a < b ? b - a : 0;
}

int32_t pharaoh_walker_find_nearest_type_5d_in_range(const PharaohWalkerTargetSearchContext *c,
    int32_t x, int32_t y, int32_t max_distance)
{
    int32_t best = 0;

    *c->nearest_distance = max_distance;
    for (int32_t id = 1; id < WALKER_RECORDS; ++id) {
        const PharaohWalkerQueryRecord *w = &c->walkers[id];
        int32_t dx, dy, distance;

        if (w->state != STATE_ACTIVE || w->action_state == ACTION_4 || w->type != TARGET_TYPE) {
            continue;
        }
        dx = difference(x, w->x);
        *c->distance_x = dx;
        dy = difference(y, w->y);
        *c->distance_y = dy;
        distance = dx < dy ? dy : dx;
        if (distance < *c->nearest_distance &&
                pharaoh_walker_projectile_path_clear(c->path, x, y, w->x, w->y) != 0) {
            *c->nearest_distance = distance;
            best = id;
        }
    }
    if (best == 0) {
        return 0;
    }
    *c->result_y = c->walkers[best].y;
    *c->result_x = c->walkers[best].x;
    return best;
}
