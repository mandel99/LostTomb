/* City score for the mission result. */
#include "pharaoh/scenario/city_score.h"

#include "pharaoh/building/type_queries.h"
#include "pharaoh/scenario/player_record.h"

#include <stddef.h>

static const PharaohBuildingTypeRecord *score_building(const PharaohCityScoreContext *c, int32_t id)
{
    return (const PharaohBuildingTypeRecord *)(const void *)c->buildings + id;
}

static const PharaohScenarioPlayerRuntime *score_player(const PharaohCityScoreContext *c)
{
    return (const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player;
}

static int32_t slot_progress(const PharaohCityScoreContext *c, const PharaohCityScoreOperations *o,
    const PharaohScenarioPlayerRuntime *player, int32_t id, int32_t *progress)
{
    const int32_t type = score_building(c, id)->building_type;

    switch (type) {
    case 0xb7:
        *progress = o->pyramid_progress(o->user_data, id);
        return 1;
    case 0xcf:
    case 0xd0:
        *progress = score_building(c, id)->pyramid_work_phase;
        return 1;
    case 0xd2:
        *progress = player->sphinx_stage * 100 / 16;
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
    const PharaohScenarioPlayerRuntime *p;
    int32_t bonus = 0, ratings;
    double value;

    for (int32_t slot = 0; slot < 3; ++slot) {
        int32_t progress;
        p = score_player(c);
        const int32_t id = p->monument_building_ids[slot];
        if (id > 0 && slot_progress(c, o, p, id, &progress) && progress == 100) {
            p = score_player(c);
            bonus += c->monument_points[(size_t)p->monument_definition_ids[slot] * 8u];
        }
    }
    p = score_player(c);
    ratings = p->kingdom_rating + p->prosperity_rating + p->culture_rating;
    value = (double)ratings * ((double)p->population * 0.002);
    value += (double)bonus * 20.0 * ((double)bonus / ((double)(periods * periods) * 0.00015625));
    value += (double)p->treasury / ((double)periods * (1.0 / 30.0));
    value *= ((double)p->difficulty + 1.0) * (1.0 / 3.0);
    return (int32_t)value - p->city_score_base;
}
