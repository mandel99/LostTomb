#include "pharaoh/simulation/flood_season_updates.h"
#include "pharaoh/core/integer_clamp.h"
#include <stddef.h>
_Static_assert(sizeof(PharaohFloodplainSettings) == 0x24, "settings stride");
_Static_assert(offsetof(PharaohFloodplainSettings, next_quality) == 0x1c, "quality field");
_Static_assert(offsetof(PharaohFloodWorld, lists) == 0x32c64, "native flood lists");
_Static_assert(sizeof(PharaohFloodList) == 0x1c, "native list stride");
/* 0x004BD550 */
void pharaoh_floodplain_settings_begin_season(const PharaohFloodSeasonContext *c)
{
    PharaohFloodplainSettings *s = c->settings;
    const PharaohFloodPlayer *p;
    int32_t duration = s->initial_duration;
    int32_t season = s->initial_season;
    int32_t quality = s->initial_quality;
    s->duration = duration;
    s->season = season;
    s->next_quality = quality;
    p = &c->players[*c->current_player];
    s->last_quality = pharaoh_floodplain_current_quality(s, c->buildings,
        p->osiris_complex_building, p->osiris_complex_count);
    pharaoh_floodplain_settings_roll_quality(s, c->random);
}
/* 0x004BE490: native this += 0x32C40; settings pointer is bound to this subobject. */
void pharaoh_floods_begin_season(const PharaohFloodSeasonContext *c)
{
    pharaoh_floodplain_settings_begin_season(c);
}
/* 0x004BED00 */
void pharaoh_floods_reduce_next_quality(const PharaohFloodSeasonContext *c)
{
    int32_t remainder = (int32_t)pharaoh_crt_random_next(c->crt_random) % 8;
    pharaoh_int32_add_clamped_0_100(&c->settings->next_quality, (-3 - remainder) * 10);
}
/* 0x004BED40 */
void pharaoh_floods_increase_next_quality(const PharaohFloodSeasonContext *c)
{
    int32_t remainder = (int32_t)pharaoh_crt_random_next(c->crt_random) % 8;
    pharaoh_int32_add_clamped_0_100(&c->settings->next_quality, (remainder + 3) * 10);
}
/* 0x004BE0D0 */
void pharaoh_flood_list_advance_recede_pass(PharaohFloodList *list,
    const PharaohFloodListAdvanceOperations *o)
{
    if (list->recede_passes < 5) {
        ++list->recede_passes;
        o->process(o->user_data, list, 0, 1, 1);
    }
}
static void construct_list(void *context, void *element)
{
    (void)context;
    pharaoh_flood_list_construct((PharaohFloodList *)element);
}
/* 0x004BD2D0 */
PharaohFloodWorld *pharaoh_flood_world_construct(const PharaohFloodWorldInitContext *c)
{
    pharaoh_floodplain_settings_set_defaults(c->settings);
    pharaoh_crt_ehvec_ctor(c->vector, c->world->lists, 0x1cu, 30,
        construct_list, c->destroy, c->element_context);
    return c->world;
}
/* 0x004BD280 */
PharaohFloodWorld *pharaoh_flood_world_initialize_global(const PharaohFloodWorldInitContext *c)
{
    return pharaoh_flood_world_construct(c);
}
