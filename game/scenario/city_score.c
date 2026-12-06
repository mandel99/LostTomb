/* City score for the mission result. */
#include "pharaoh/scenario/city_score.h"

#include <stddef.h>
#include <string.h>

static int32_t get32(const uint8_t *p, size_t o)
{
    int32_t v;
    memcpy(&v, p + o, sizeof v);
    return v;
}

static int16_t get16(const uint8_t *p, size_t o)
{
    int16_t v;
    memcpy(&v, p + o, sizeof v);
    return v;
}

static int32_t slot_progress(const PharaohCityScoreContext *c, const PharaohCityScoreOperations *o,
    const uint8_t *player, int32_t id, int32_t *progress)
{
    const int32_t type = get16(c->buildings + (size_t)id * 0x108u, 0x10);

    switch (type) {
    case 0xb7:
        *progress = o->pyramid_progress(o->user_data, id);
        return 1;
    case 0xcf:
    case 0xd0:
        *progress = c->buildings[(size_t)id * 0x108u + 0x55];
        return 1;
    case 0xd2:
        *progress = get16(player, 0x433a) * 100 / 16;
        return 1;
    case 0xd5: case 0xde: case 0xe1: case 0xe3: case 0xe4: case 0xe5:
    case 0xe6: case 0xea: case 0xeb: case 0xec:
        *progress = o->monument_progress(o->user_data, type, id);
        return 1;
    default:
        return 0;
    }
}

int32_t pharaoh_city_score(const PharaohCityScoreContext *c, const PharaohCityScoreOperations *o,
    int32_t periods)
{
    const uint8_t *p;
    int32_t bonus = 0, ratings;
    double value;

    for (int32_t slot = 0; slot < 3; ++slot) {
        int32_t progress;
        p = c->players + (size_t)*c->current_player * 0x49d8u;
        const int32_t id = get32(p, 0x473c + (size_t)slot * 4u);
        if (id > 0 && slot_progress(c, o, p, id, &progress) && progress == 100) {
            p = c->players + (size_t)*c->current_player * 0x49d8u;
            bonus += c->monument_points[(size_t)get32(p, 0x4730 + (size_t)slot * 4u) * 8u];
        }
    }
    p = c->players + (size_t)*c->current_player * 0x49d8u;
    ratings = get32(p, 0x42d8) + get32(p, 0x42d0) + get32(p, 0x42cc);
    value = (double)ratings * ((double)get32(p, 0x24) * 0.002);
    value += (double)bonus * 20.0 * ((double)bonus / ((double)(periods * periods) * 0.00015625));
    value += (double)get32(p, 0x0c) / ((double)periods * (1.0 / 30.0));
    value *= ((double)get32(p, 0x47a8) + 1.0) * (1.0 / 3.0);
    return (int32_t)value - get32(p, 0x44a0);
}
